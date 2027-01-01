"""A whole check: finds the scripts, plays them in as many games at once as the pool gives it (pool.py), and tells what
came of it. docs/background/check-scripts.md and docs/background/pool.md."""
from collections import Counter
import functools
import os
from pathlib import Path
import re
import threading
import time
import traceback

import check
import copies
import desktop
import guard
import pool
import roster
import run as runner
import script as scripts
import session as run
import warm
from sharing import Job, keep_times, known_times, Queue

# A game that doesn't start gets one more try in its copy, for a start can go wrong by chance.
MOST_MISSES = 2
CALLER = Path(__file__).resolve().parents[2]  # each worktree has the tool in it, and is known by that


def found(paths):
    """The scripts of these files and folders, a folder's in the order of their names."""
    out = []
    for path in map(Path, paths):
        here = sorted(path.glob('*.txt')) if path.is_dir() else [path]
        if not here or not here[0].is_file():
            raise run.Refused(f'there is no script in {path}')
        out += here
    return out


def jobs_for(paths, times):
    """A job for each, under a name that no other has."""
    stems = Counter(path.stem.lower() for path in paths)
    names = [path.stem if stems[path.stem.lower()] == 1 else f'{path.parent.name}-{path.stem}' for path in paths]
    return [Job(path, name, seconds=times.get(name)) for path, name in zip(paths, names)]


def mark_shared(jobs, characters):
    """Marks the jobs that can be played in one game after another. [(job, its character)] of them."""
    out = []
    for job in jobs:
        try:
            script = scripts.parse(job.path.read_text(encoding='utf-8-sig'), job.name)
            if script.fresh or script.start == 'title':
                continue
            roster.renamed((characters(script.character) / f'{script.character}.d2s').read_bytes(), 'a')
        except (OSError, UnicodeError, ValueError, scripts.Mistake):
            continue  # told when its turn comes; of a character file that isn't understood no copy can be made
        job.shares = True
        out.append((job, script.character))
    return out


def one_game_for(sharing, characters, home):
    """What one game for all of these is started with, a copy of its character for every one. None if it isn't worth it."""
    if len(sharing) < 2:
        for job, _ in sharing:
            job.shares = False
        return None
    folder = Path(home) / 'copies'
    names = roster.build(folder, [(character, characters(character)) for _, character in sharing])
    return check.Shared(folder, [(name, character) for name, (_, character) in zip(names, sharing)])


class Here:
    """A place in no line, for the one game that a check has to itself: `pool.Place` as far as Check needs it."""
    ahead, broken, wished = 0, (), ()

    def __init__(self, stopped=lambda: False):
        self.held, self.avoided, self.stopped = False, False, stopped

    def ask(self, wish):
        if self.held or self.avoided or not sum(wish(0)):
            return None
        self.held = True
        return pool.Turn(0, False)

    def keep(self, copy, wish):
        return sum(wish(0)) > 0

    def give_back(self, copy, wish=None, avoid=False):
        self.held, self.avoided = False, avoid


class Lane(threading.Thread):
    """Plays scripts in one game, from the moment the pool gives it until the pool wants it back."""
    def __init__(self, whole, turn, job):
        super().__init__(name=f'copy {turn.copy}' if turn.copy else 'the game', daemon=True)
        self.whole, self.turn, self.job, self.told = whole, turn, job, []  # `told`: (where to, line) of the script at hand
        where = f' ({self.name})' if turn.copy else ''
        self.checker = whole.checker(turn.copy, out=lambda line: self.told.append((whole.out, line)),
                                     note=lambda line: self.told.append((whole.note, f'{line}{where}' if line.startswith('time ') else line)),
                                     now=lambda line: whole.tell([(whole.note, f'{line}{where}')]), halt=whole.queue.halt, halted=whole.halted)

    def tell(self):
        """All of one script together, what came of it first."""
        told, self.told = self.told, []
        self.whole.tell([one for one in told if one[0] is self.whole.out] + [one for one in told if one[0] is not self.whole.out])

    def run(self):
        queue, place, copy, avoid = self.whole.queue, self.whole.place, self.turn.copy, False
        try:
            if not self.turn.ready:
                self.whole.make_ready(copy)
            while self.job:
                avoid = self.play(queue, copy, self.job)
                self.tell()
                if avoid or self.whole.halted() or not place.keep(copy, queue.wishes):
                    break
                self.job = queue.take(copy, self.checker.shares)
        except run.GameRunning as problem:
            queue.halt(str(problem))
        except (run.Refused, OSError) as problem:  # the copy could not be made ready
            avoid = self.missed(queue, copy, problem)
        except Exception as problem:  # of ours: the others go on
            self.told.append((self.whole.out, f'FAILED {self.name}: it plays no more: {problem!r}'))
            self.told.append((self.whole.note, traceback.format_exc()))
            self.checker.clean, avoid, self.whole.misses[copy] = False, True, MOST_MISSES
            self.checker.end()
        finally:
            try:
                self.checker.hand_back()
            finally:
                queue.give_back(copy)
                place.give_back(copy, queue.wishes, avoid=avoid)
                self.whole.back(self)
                self.tell()

    def play(self, queue, copy, job):
        """Whether this copy is to play no more."""
        try:
            self.whole.verdicts[job.name] = verdict = self.checker.one(job.path, job.name, job.shares)
        except run.GameRunning as problem:
            queue.halt(str(problem))
            return False
        except check.NoGame as problem:
            return self.missed(queue, copy, problem)
        self.whole.misses.pop(copy, None)
        self.whole.players.add(copy)
        if verdict == 'passed':
            self.whole.times[job.name] = round(self.checker.played, 1)
        queue.done(copy)
        return False

    def missed(self, queue, copy, problem):
        self.whole.misses[copy] = misses = self.whole.misses.get(copy, 0) + 1
        last = misses == MOST_MISSES
        queue.give_back(copy)
        self.told.append((self.whole.note, f'{self.name}: no game for {self.job.name}{", and it plays no more" if last else ""}: {problem}'))
        return last


class Check:
    """`checker` makes a check.Checker for a copy, and `make_ready` brings the build into one that has another."""
    def __init__(self, jobs, home, out, note, place, checker, make_ready=lambda copy: None, copies=1, in_order=False):
        self.jobs, self.home, self.out, self.note = jobs, Path(home), out, note
        self.place, self.checker, self.make_ready, self.copies = place, checker, make_ready, copies
        self.queue, self.lanes = Queue(jobs, in_order), []
        self.verdicts, self.times, self.misses = {}, {}, {}
        self.players, self.clean, self.pace = set(), True, {}  # `pace`: {copy: (updates, milliseconds, the slowest five seconds)}
        self.writing = threading.Lock()

    def halted(self):
        """Why nothing more is to be started, or ''."""
        if self.place.stopped():
            self.queue.halt('"run.py stop" ended the check')
        return self.queue.halted

    def tell(self, lines):
        with self.writing:
            for write, line in lines:
                write(line)

    def back(self, lane):
        """The lane is through, and what it knows of its game is kept."""
        checker = lane.checker
        with self.writing:
            self.clean = self.clean and checker.clean
            if checker.milliseconds:
                updates, milliseconds, slowest = self.pace.get(lane.name, (0, 0, checker.slowest))
                self.pace[lane.name] = updates + checker.updates, milliseconds + checker.milliseconds, min(slowest, checker.slowest)

    def share(self):
        """Asks for games until every script has been played. The seconds that passed before the first."""
        began, waited, said = time.monotonic(), None, None
        while not self.queue.over():
            self.lanes = [lane for lane in self.lanes if lane.is_alive()]
            halted, wishes = self.halted(), self.queue.wishes()
            if turn := self.place.ask(self.queue.wishes) if any(wishes) or any(self.place.wished) else None:
                waited = time.monotonic() - began if waited is None else waited
                said = None
                if job := self.queue.take(turn.copy, turn.ready):
                    self.lanes.append(Lane(self, turn, job))
                    self.lanes[-1].start()
                else:  # another of ours has just taken the last one
                    self.place.give_back(turn.copy, self.queue.wishes)
                continue
            if not self.lanes and not halted:
                if len({*self.place.broken, *(copy for copy, misses in self.misses.items() if misses == MOST_MISSES)}) >= self.copies:
                    break
                if said != self.place.ahead:
                    said = self.place.ahead
                    self.tell([(self.out, waiting(said))])
            time.sleep(runner.LOOK_SECONDS)  # also what lets Ctrl+C through
        for lane in self.lanes:
            lane.join()
        return waited or 0

    def play(self):
        """Whether all passed and everything was put back."""
        began = time.monotonic()
        try:
            waited = self.share()
        except KeyboardInterrupt:
            self.queue.halt('the check was broken off')
            for lane in self.lanes:
                if lane.is_alive() and guard.alive(lane.checker.home):
                    (lane.checker.home / 'stop').write_text('')
            for lane in self.lanes:
                lane.join()
            raise
        for job in self.jobs:
            if job.name not in self.verdicts:
                self.verdicts[job.name] = 'not run'
                self.out(f'not run {job.name}: {self.queue.halted or "no copy was left to play it" + out_of_use(self.place.broken)}')
        for name, (updates, milliseconds, slowest) in sorted(self.pace.items()):
            self.note(f'{name}: {updates * 1000 / milliseconds:.0f} updates a second, {slowest:.0f} in its slowest five seconds')
        keep_times(self.home, self.times)
        self.total(time.monotonic() - began, waited)
        return all(verdict == 'passed' for verdict in self.verdicts.values()) and self.clean

    def total(self, seconds, waited):
        def spelled(seconds):
            return f'{int(seconds) // 60} min {int(seconds) % 60} s'
        count = Counter(self.verdicts.values())
        together = f' with {len(self.players)} copies' if len(self.players) > 1 else ''
        line = f' ({spelled(waited)} of it in line)' * (waited >= 1)
        self.out(f'{len(self.jobs)} script{"s" * (len(self.jobs) != 1)} in {spelled(seconds)}{line}{together}: '
                 + ', '.join(f'{count[verdict]} {verdict}' for verdict in ('passed', 'failed', 'not run') if count[verdict] or verdict == 'passed') + '.')
        if missed := [job.name for job in self.jobs if self.verdicts[job.name] != 'passed']:
            self.out(f'Did not pass: {", ".join(missed)}.')


def waiting(ahead):
    """The one line for whoever waits."""
    return f'Waiting for a game: {ahead} check{"s" * (ahead != 1)} ahead.' if ahead else 'Waiting for a game: nobody ahead, the next free one is ours.'


def out_of_use(broken):
    return f': cop{"ies" if len(broken) > 1 else "y"} {" and ".join(map(str, broken))} {"are" if len(broken) > 1 else "is"} out of use until "run.py restore"' if broken else ''


def play_here(paths, home, out, note):
    """In the run that "run.py start" began, in the order given."""
    return Check(jobs_for(found(paths), {}), home, out, note, Here(), lambda copy, **given: check.Checker(home, **given), in_order=True).play()


def nobody_plays(session):
    everything = desktop.processes()
    running = desktop.programs(session.names, everything)
    if theirs := session.owners(running):
        raise run.GameRunning(f'Diablo is running already, so no test starts: {session.describe(theirs, running, everything)}')


def warm_session(make_session, copy, place, root, build, until):
    return make_session(game=str(place), copy=copy, copies=str(root), until=until, desktop=run.desktop_name('own'), warm=True,
                        build=str(build), built=copies.built(build))


class Workshop:
    """Makes the pool's copies and the games in them, for one check. `build` is the folder that was named, and what is played
    is what was in it when the check came into line."""
    def __init__(self, home, root, installed, build, place, make_session, characters, note):
        self.home, self.root, self.installed, self.build, self.place = Path(home), Path(root), installed, build, place
        self.make_session, self.characters, self.note = make_session, characters, note
        self.when, self.tie = copies.built(place.folder), warm.tie() or os.getpid()
        self.asked = set()  # copies whose game "run.py warm" asked for, and which we end to start one with our build

    def own(self, copy):
        return runner.copy_home(self.home, copy)

    def make_ready(self, copy):
        """The build into this copy, whose game ends for it."""
        own, folder = self.own(copy), self.root / str(copy)
        if guard.alive(own):
            if warm.asked(own):  # what was asked for is a loaded game, so the new one counts as that
                self.asked.add(copy)
            warm.end([own])
        own.mkdir(parents=True, exist_ok=True)
        try:
            if copies.make(folder, self.installed, self.place.folder):
                self.note(f'Made test copy {copy} in {folder}.')
        except (OSError, RuntimeError) as problem:
            raise run.Refused(f'test copy {copy} could not be made: {problem}') from problem

    def alone(self, copy, kind='own'):
        """The session of a game for one script. It ends with this process, however this one ends."""
        self.place.loads(copy, shared=False)
        return self.make_session(game=str(self.root / str(copy)), copy=copy, copies=str(self.root), until=os.getpid(), desktop=run.desktop_name(kind))

    def kept(self, copy, first):
        def make():
            self.place.loads(copy)
            session = warm_session(self.make_session, copy, self.root / str(copy), self.root, self.place.folder, self.tie)
            session.build = str(self.build)
            return session
        return warm.Kept(self.own(copy), make, self.characters, first, lambda: copy in self.asked)


def play_in_copies(paths, home, saves=None, characters=None, game=None, build=None, most=None, alone=False, out=print, note=lambda line: None,
                   desktop_kind='own', fresh=False, root=run.COPIES, make_session=run.Session, games=None, caller=CALLER):
    """In the pool's games, or with `game` in that installation, one game at a time. `saves` is a folder or prepared
    character that every script gets instead of its own. `most` can only lower the check's share of the games."""
    if most is not None and most < 1:
        raise run.Refused('--copies takes 1 or more')
    home = Path(home)
    home.mkdir(parents=True, exist_ok=True)
    if guard.alive(home):
        raise run.Refused('a run is under way; "run.py stop" ends it, or leave --saves away to check in it')
    jobs, share = jobs_for(found(paths), known_times(home)), pool.Pool(home, games, note)
    logs = home / 'logs' / re.sub(r'[^\w.-]', '_', Path(caller).name)
    logs.mkdir(parents=True, exist_ok=True)

    @functools.cache
    def folder(name):
        return run.character_folder(saves or name, characters)
    sharing = [] if fresh or desktop_kind == 'shared' else mark_shared(jobs, folder)
    installed = make_session().game
    if game:
        return _play_in_installation(jobs, home, game, sharing, folder, out, note, desktop_kind, root, make_session, share, caller, logs)
    nobody_plays(make_session(copy=1, copies=str(root)))
    build = copies.choose_build(build, installed)
    out(copies.about(build, installed))
    with share.join(caller, (installed, build), build, warm.tie() or 0, most=1 if alone or desktop_kind == 'shared' else most or 0, alone=alone) as place:
        shop = Workshop(home, root, installed, build, place, make_session, folder, note)
        first = sharing[0][1] if sharing else None

        def checker(copy, **given):
            return check.Checker(shop.own(copy), characters=folder, make_session=lambda: shop.alone(copy, desktop_kind), logs=logs, kept=shop.kept(copy, first), **given)
        passed = Check(jobs, home, out, note, place, checker, shop.make_ready, share.games).play()
    if share.ended:
        note(f'Nobody else is in line, so the pool ends {len(share.ended)} of its loaded games.')
    note(f'The mod\'s log of each script is in {logs}.')
    return passed


def _play_in_installation(jobs, home, game, sharing, folder, out, note, desktop_kind, root, make_session, share, caller, logs):
    """As if the owner played: no script of anybody's may be under way beside it, so it has its turn alone."""
    def session():
        return make_session(game=str(game), copy=0, copies=str(root), until=os.getpid(), desktop=run.desktop_name(desktop_kind))
    first, everything = session(), desktop.processes()
    running = desktop.programs(first.names, everything)
    if found := first.in_the_way(running):
        raise run.GameRunning(f'Diablo is running already, so no test starts: {first.describe(found, running, everything)}')
    shared = one_game_for(sharing, folder, home)
    with share.join(caller, alone=True, most=1) as place:
        said = None
        while not (turn := None if place.stopped() else place.ask(lambda loaded: (0, 1))) and not place.stopped():
            if said != place.ahead:
                said = place.ahead
                out(waiting(said))
            time.sleep(runner.LOOK_SECONDS)
        try:
            return Check(jobs, home, out, note, Here(place.stopped),
                         lambda copy, **given: check.Checker(home, characters=folder, make_session=session, shared=shared, logs=logs, **given)).play()
        finally:
            if turn:
                place.give_back(turn.copy)


def warm_up(number, home, build=None, until=None, characters=run.CHARACTERS, out=print, root=run.COPIES, make_session=run.Session, games=None, caller=CALLER):
    """Sees to it that `number` games are loaded with this build, and returns while they load. It takes nothing that a check
    is waiting for."""
    share = pool.Pool(home, games, out)
    if not 1 <= number <= share.games:
        raise run.Refused(f'1 to {share.games} games can be loaded; "run.py stop --all" ends them')
    until = until or warm.tie()
    if not until:
        raise run.Refused('nothing tells which process the games are for: name it with --with-pid')
    if share.askers():
        raise run.Refused('checks are under way, and have the games they need; ask again when they are over')
    first, installed = warm.someone(characters), make_session().game
    nobody_plays(make_session(copy=1, copies=str(root)))
    build = copies.choose_build(build, installed)
    out(copies.about(build, installed))
    with share.join(caller, (installed, build), build, until) as place:
        shop = Workshop(home, root, installed, build, place, make_session, lambda name: run.character_folder(name, characters), out)
        shop.tie = until
        while (missing := number - place.fitting()) > 0 and not place.stopped():
            if not (turn := place.ask(lambda loaded: (0, missing))):
                if not any(thread.is_alive() for thread in share.healing):  # no copy is on its way back
                    break
                time.sleep(runner.LOOK_SECONDS)
                continue
            try:
                shop.make_ready(turn.copy)
                shop.kept(turn.copy, first).launch(out)
            finally:
                place.give_back(turn.copy)
        place.asks_for(number)
    if missing > 0:
        raise run.Refused(f'{number - missing} of {number} games are loaded, and there was no copy for more{out_of_use(place.broken)}')
    for name, own in runner.homes(home):
        session = run.load(own) if name and guard.alive(own) else None
        if session and session.warm:
            out(warm.about(name, own, session))
