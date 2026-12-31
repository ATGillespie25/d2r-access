"""A whole check: finds the scripts, shares them out between copies of the game that play at the same time (sharing.py),
and tells what came of it. docs/testing.md, "Check scripts" and "Test copies"."""
from collections import Counter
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
from lock import Lock
import roster
import run as runner
import script as scripts
import session as run
from sharing import Job, keep_times, known_times, Queue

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


def share_a_game(jobs, characters, home, note):
    """Marks the jobs that can be played in one game after another, and makes what such a game is started with: a copy of
    its character for every one of them. None if there are none, or if a character's file is not understood."""
    sharing = []
    for job in jobs:
        try:
            script = scripts.parse(job.path.read_text(encoding='utf-8-sig'), job.name)
        except (OSError, UnicodeError, scripts.Mistake):
            continue  # told when its turn comes
        if not script.fresh and script.start != 'title' and (characters(script.character) / f'{script.character}.d2s').is_file():
            sharing.append((job, script.character))
    if len(sharing) < 2:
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
        finally:
            try:
                checker.end()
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
                checker.end()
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


def make_copies(number, home, build, root, game, note):
    """The game folders of test copies 1 to `number`, each ready to be played in."""
    out = []
    for copy in range(1, number + 1):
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


def play_in_copies(paths, home, **options):
    """As `_play_in_copies`, and only one such check at a time."""
    home = Path(home)
    home.mkdir(parents=True, exist_ok=True)
    lock = Lock(home, runner.CHECK_LOCK)
    if not lock.take():
        lock.close()
        raise run.Refused('another check is under way; "run.py stop" ends it')
    try:
        (home / runner.STOP_CHECK).unlink(missing_ok=True)
        return _play_in_copies(found(paths), home, **options)
    finally:
        (home / runner.STOP_CHECK).unlink(missing_ok=True)
        lock.close()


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
    first = sessions(0, game)() if game else sessions(1, installed)()
    if first.in_the_way(desktop.programs(first.names)):
        raise run.GameRunning('Diablo is running already, so no test starts')
    if game:
        places = [(0, home, game)]
    else:
        build = copies.choose_build(build, installed)
        out(copies.about(build, installed))
        made = make_copies(number, home, build, root, installed, note)
        places = [(copy, runner.copy_home(home, copy), place) for copy, place in enumerate(made, 1)]
    shared = None if fresh else share_a_game(whole.jobs, folder, home, note)
    for copy, own, place in places:
        whole.add(copy, own, characters=folder, make_session=sessions(copy, place), shared=shared, logs=home / 'logs')
    return whole.play()
