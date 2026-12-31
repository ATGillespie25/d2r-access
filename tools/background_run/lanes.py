"""A whole check: finds the scripts, shares them out between copies of the game that play at the same time (sharing.py),
and tells what came of it. docs/testing.md, "Check scripts" and "Test copies"."""
from collections import Counter
import contextlib
import functools
import os
from pathlib import Path
import threading
import time
import traceback

import check
import copies
import desktop
import guard
from lock import held, Lock
import roster
import run as runner
import script as scripts
import session as run
import warm
from sharing import Job, keep_times, known_times, Queue, START_SECONDS

# The fastest of 1 to 4, and as smooth as one alone: docs/testing.md, "Test copies", has what was measured.
COPIES = 4
# A game that doesn't start gets one more try in its copy, for a start can go wrong by chance.
MOST_MISSES = 2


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


def share_a_game(jobs, characters, home, note, least=2):
    """Marks the jobs that can be played in one game after another, and makes what such a game is started with: a copy of
    its character for every one of them. None if there are fewer than `least`, or if a character's file is not
    understood."""
    sharing = []
    for job in jobs:
        try:
            script = scripts.parse(job.path.read_text(encoding='utf-8-sig'), job.name)
        except (OSError, UnicodeError, scripts.Mistake):
            continue  # told when its turn comes
        if not script.fresh and script.start != 'title' and (characters(script.character) / f'{script.character}.d2s').is_file():
            sharing.append((job, script.character))
    if len(sharing) < least:
        return None
    folder = Path(home) / 'copies'
    try:
        names = roster.build(folder, [(character, characters(character)) for _, character in sharing])
    except (OSError, ValueError) as problem:
        note(f'each script gets a game of its own: {problem}')
        return None
    for job, _ in sharing:
        job.shares = True
    return check.Shared(folder, [(name, character) for name, (_, character) in zip(names, sharing)])


class Lane(threading.Thread):
    """One player of scripts: a test copy, or the one run that there is."""
    def __init__(self, whole, number, home, **given):
        super().__init__(name=f'copy {number}' if number else 'the game', daemon=True)
        self.whole, self.number, self.told = whole, number, []  # `told`: (where to, line) of the script at hand
        where = f' ({self.name})' if number else ''
        self.checker = check.Checker(home, out=lambda line: self.told.append((whole.out, line)),
                                     note=lambda line: self.told.append((whole.note, f'{line}{where}' if line.startswith('time ') else line)),
                                     now=lambda line: whole.tell([(whole.note, f'{line}{where}')]), halt=whole.queue.halt, halted=whole.halted, **given)

    def tell(self):
        """All of one script together, what came of it first."""
        told, self.told = self.told, []
        self.whole.tell([one for one in told if one[0] is self.whole.out] + [one for one in told if one[0] is not self.whole.out])

    def run(self):
        queue, checker = self.whole.queue, self.checker
        try:
            self.play(queue, checker)
        except Exception as problem:  # of ours: the others go on
            self.told.append((self.whole.out, f'FAILED {self.name}: it plays no more: {problem!r}'))
            self.told.append((self.whole.note, traceback.format_exc()))
            checker.clean = False
            checker.end()
        finally:
            try:
                checker.hand_back()
            finally:
                queue.leave(self.number)
                self.tell()

    def play(self, queue, checker):
        misses = 0
        while True:
            job = None if self.whole.halted() else queue.take(self.number, checker.shares, checker.ours)
            if not job:
                if not checker.ours:
                    return
                checker.hand_back()
                self.tell()
                continue
            try:
                self.whole.verdicts[job.name] = verdict = checker.one(job.path, job.name, job.shares)
            except run.GameRunning as problem:
                queue.halt(str(problem))
            except check.NoGame as problem:
                misses += 1
                last = misses == MOST_MISSES
                queue.give_back(self.number)
                self.told.append((self.whole.note, f'{self.name}: no game for {job.name}{", and it plays no more" if last else ""}: {problem}'))
                self.tell()
                if last:
                    return
                continue
            else:
                misses = 0
                self.whole.players.add(self.number)
                if verdict == 'passed':
                    self.whole.times[job.name] = round(checker.played, 1)
                queue.done(self.number)
            self.tell()


class Check:
    def __init__(self, jobs, home, out, note, in_order=False):
        self.jobs, self.home, self.out, self.note = jobs, Path(home), out, note
        self.queue, self.in_order = Queue(jobs, in_order), in_order
        self.verdicts, self.times, self.lanes = {}, {}, []
        self.players = set()  # the copies that played anything
        self.writing = threading.Lock()

    def halted(self):
        """Why nothing more is to be started, or ''. "run.py stop" says so by a file."""
        if not self.in_order and (self.home / runner.STOP_CHECK).exists():
            self.queue.halt('"run.py stop" ended the check')
        return self.queue.halted

    def tell(self, lines):
        with self.writing:
            for write, line in lines:
                write(line)

    def add(self, number, home, **given):
        self.lanes.append(Lane(self, number, home, **given))

    def play(self):
        """Whether all passed and everything was put back."""
        began = time.monotonic()
        for lane in self.lanes:
            lane.start()
        try:
            while any(lane.is_alive() for lane in self.lanes):
                for lane in self.lanes:
                    lane.join(runner.LOOK_SECONDS)  # never without an end: Ctrl+C would not get through
        except KeyboardInterrupt:
            self.queue.halt('the check was broken off')
            for lane in self.lanes:
                if lane.checker.ours or guard.alive(lane.checker.home):
                    (lane.checker.home / 'stop').write_text('')
            for lane in self.lanes:
                lane.join()
            raise
        for job in self.jobs:
            if job.name not in self.verdicts:
                self.verdicts[job.name] = 'not run'
                self.out(f'not run {job.name}: {self.queue.halted or "no copy was left to play it"}')
        for lane in self.lanes:
            if lane.checker.milliseconds:
                self.note(f'{lane.name}: {lane.checker.updates * 1000 / lane.checker.milliseconds:.0f} updates a second, '
                          f'{lane.checker.slowest:.0f} in its slowest five seconds')
        if self.times:
            keep_times(self.home, self.times)
        self.total(time.monotonic() - began)
        return all(verdict == 'passed' for verdict in self.verdicts.values()) and all(lane.checker.clean for lane in self.lanes)

    def total(self, seconds):
        count = Counter(self.verdicts.values())
        together = f' with {len(self.players)} copies' if len(self.players) > 1 else ''
        self.out(f'{len(self.jobs)} script{"s" * (len(self.jobs) != 1)} in {int(seconds) // 60} min {int(seconds) % 60} s{together}: '
                 + ', '.join(f'{count[verdict]} {verdict}' for verdict in ('passed', 'failed', 'not run') if count[verdict] or verdict == 'passed') + '.')
        if missed := [job.name for job in self.jobs if self.verdicts[job.name] != 'passed']:
            self.out(f'Did not pass: {", ".join(missed)}.')


def play_here(paths, home, out, note):
    """In the run that "run.py start" began, in the order given."""
    whole = Check(jobs_for(found(paths), {}), home, out, note, in_order=True)
    whole.add(0, home)
    return whole.play()


def make_copies(numbers, home, build, root, game, note):
    """The game folders of these test copies, each ready to be played in."""
    out = []
    for copy in numbers:
        own = runner.copy_home(home, copy)
        if guard.alive(own):
            raise run.Refused(f'copy {copy} is in use; "run.py stop" ends that')
        if run.load(own):
            raise run.Refused(f'an earlier run in copy {copy} was not put back; "run.py restore" does it')
        own.mkdir(parents=True, exist_ok=True)
        folder = Path(root) / str(copy)
        try:
            if copies.make(folder, game, build):
                note(f'Made test copy {copy} in {folder}.')
        except OSError as problem:
            raise run.Refused(f'test copy {copy} could not be made: {problem}') from problem
        out.append(folder)
    return out


@contextlib.contextmanager
def alone(home, warming=False):
    """The test copies to ourselves. Refused while a check has them; copies that are being made warm are waited for, which is
    a matter of seconds."""
    home = Path(home)
    home.mkdir(parents=True, exist_ok=True)
    ours, making = Lock(home, runner.CHECK_LOCK), Lock(home, warm.LOCK)
    try:
        while warming and not making.take():
            time.sleep(runner.LOOK_SECONDS)
        refused = 0
        while not ours.take():
            refused += warming or not held(home, warm.LOCK)
            if refused > 1:  # once may be somebody who only looks whether it is held
                raise run.Refused('a check is under way; ask for warm copies when it is over' if warming else 'another check is under way; "run.py stop" ends it')
            time.sleep(runner.LOOK_SECONDS)
        (home / runner.STOP_CHECK).unlink(missing_ok=True)
        yield
        (home / runner.STOP_CHECK).unlink(missing_ok=True)
    finally:
        ours.close()
        making.close()


def play_in_copies(paths, home, **options):
    """As `_play_in_copies`, and only one such check at a time."""
    with alone(home):
        return _play_in_copies(found(paths), Path(home), **options)


def sort_out(home, root, wanted, build, tied):
    """(the warm copies that have this very build, those that are ours to renew, all others that are warm), as numbers.
    Ours are those that end with the same process as what we would start, and those whose build came from this folder: it
    is there no more."""
    sessions = warm.standing(home)
    good = [copy for copy in sessions if copies.current(Path(root) / str(copy), wanted)]
    old = [copy for copy, session in sessions.items() if copy not in good and (session.until == tied or Path(session.build) == Path(build))]
    return good, old, [copy for copy in sessions if copy not in good + old]


def free(home, most):
    """The test copies up to this number that are not warm."""
    return [copy for copy in range(1, most + 1) if copy not in warm.standing(home)]


def warm_up(number, home, build=None, until=None, characters=run.CHARACTERS, out=print, root=run.COPIES, make_session=run.Session):
    """`number` test copies loaded with this build, and returns while they load. Those that have it stay as they are."""
    if not 1 <= number <= COPIES:
        raise run.Refused(f'1 to {COPIES} copies can be kept warm; "run.py stop" ends them')
    until = until or warm.tie()
    if not until:
        raise run.Refused('nothing tells which process the copies are for: name it with --with-pid')
    with alone(home, warming=True):
        home, installed = Path(home), make_session().game
        nobody_plays(make_session(copy=1, copies=str(root)))
        build = copies.choose_build(build, installed)
        out(copies.about(build, installed))
        good, old, others = sort_out(home, root, copies.wanted_from(installed, build), build, until)
        new = (old + free(home, COPIES) + others)[:max(0, number - len(good))]
        too_many = [copy for copy, session in warm.standing(home).items() if copy in good[number:] and session.until == until]
        warm.end([runner.copy_home(home, copy) for copy in {*old, *too_many, *(copy for copy in others if copy in new)}])
        first = warm.someone(characters)
        for copy, place in zip(new, make_copies(new, home, build, root, installed, out)):
            if (home / runner.STOP_CHECK).exists():
                raise run.Refused('"run.py stop" ended this')
            make = functools.partial(warm_session, make_session, copy, place, root, build, until)
            warm.Kept(runner.copy_home(home, copy), make, lambda name: run.character_folder(name, characters), first).launch(out)
        for copy, session in warm.standing(home).items():
            out(warm.about(f'Copy {copy}', runner.copy_home(home, copy), session))


def warm_session(make_session, copy, place, root, build, until):
    return make_session(game=str(place), copy=copy, copies=str(root), until=until, desktop=run.desktop_name('own'), warm=True,
                        build=str(build), built=copies.built(build))


def nobody_plays(session):
    if session.owners(desktop.programs(session.names)):
        raise run.GameRunning('Diablo is running already, so no test starts')


def _play_in_copies(scripted, home, saves=None, characters=None, game=None, build=None, number=None, out=print, note=lambda line: None,
                    desktop_kind='own', fresh=False, root=run.COPIES, make_session=run.Session):
    """In games it starts and ends: in test copies, or with `game` in that installation, one at a time. `saves` is a folder
    or prepared character that every script gets instead of its own."""
    alone = game or desktop_kind == 'shared'  # with its windows before the owner, one game is enough to keep behind
    if number is not None and (number < 1 or alone and number > 1):
        raise run.Refused('--copies takes 1 or more; more than 1 not with --game or --desktop shared')
    if guard.alive(home):
        raise run.Refused('a run is under way; "run.py stop" ends it, or leave --saves away to check in it')
    whole = Check(jobs_for(scripted, known_times(home)), home, out, note)
    number = min(number or (1 if alone else COPIES), len(whole.jobs))

    @functools.cache
    def folder(name):
        return run.character_folder(saves or name, characters)

    def sessions(copy, place):
        # Each run ends with this process, however this one ends.
        return lambda: make_session(game=str(place), copy=copy, copies=str(root), until=os.getpid(), desktop=run.desktop_name(desktop_kind))
    installed = make_session().game
    if game:
        first = sessions(0, game)()
        if first.in_the_way(desktop.programs(first.names)):
            raise run.GameRunning('Diablo is running already, so no test starts')
        whole.add(0, home, characters=folder, make_session=sessions(0, game), shared=None if fresh else share_a_game(whole.jobs, folder, home, note), logs=home / 'logs')
        return whole.play()
    nobody_plays(sessions(1, installed)())
    build = copies.choose_build(build, installed)
    out(copies.about(build, installed))
    good, old, others = sort_out(home, root, copies.wanted_from(installed, build), build, warm.tie())
    until = {copy: session.until for copy, session in warm.standing(home).items() if copy in good + old}
    shared = None if fresh else share_a_game(whole.jobs, folder, home, note, least=1 if until else 2)
    # Those that stay warm play the scripts that share a game, and others take over a warm one only when no copy is free.
    keeping = (good + old)[:min(number, sum(job.shares for job in whole.jobs))]
    numbers = (keeping + free(home, max(number, COPIES)) + others + [copy for copy in until if copy not in keeping])[:number]
    ready = [copy for copy in keeping if copy in good]
    warm.end([runner.copy_home(home, copy) for copy in {*old, *numbers}.intersection([*until, *others]).difference(ready)])
    make_copies([copy for copy in numbers if copy not in ready], home, build, root, installed, note)

    def kept(copy):
        make = functools.partial(warm_session, make_session, copy, Path(root) / str(copy), root, build, until[copy])
        return warm.Kept(runner.copy_home(home, copy), make, folder, shared.names[0][1] if shared else warm.someone(characters or run.CHARACTERS))
    for copy in numbers:
        whole.add(copy, runner.copy_home(home, copy), characters=folder, make_session=sessions(copy, Path(root) / str(copy)), shared=shared,
                  logs=home / 'logs', kept=kept(copy) if copy in keeping else None)
        if copy in ready:
            whole.queue.expect(copy, 0 if (runner.copy_home(home, copy) / warm.AT_REST).exists() else START_SECONDS)
    passed = whole.play()
    for copy in until if not whole.halted() else ():
        try:
            if not kept(copy).up() and desktop.ended(until[copy]) is False:
                make_copies([copy], home, build, root, installed, note)
                kept(copy).launch(note)
        except (run.Refused, RuntimeError) as problem:
            note(f'copy {copy} does not stay warm: {problem}')
    return passed
