"""Tests from copies of the game: how scripts are shared out, how a copy is made and removed, whose game is whose, and
several stand-ins (background_run_tests.py) playing at once. No game is started, and nothing of the owner's is read.

Usage: test_copies_tests.py <test-driver-tests.exe>
"""
import functools
import json
import os
from pathlib import Path
import shutil
import stat
import subprocess
import sys
import threading
import time
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import background_run_tests as base  # takes the stand-in from the command line, and puts the runner on the path
import copies
import desktop
import guard
import lanes
import pool
import run as runner
import session as run
from sharing import Job, keep_times, known_times, Queue
from check_script_tests import character_file, HEADER

ACT = HEADER + 'do act\ninterrupts act\nqueued something later\n'


def jobs(**seconds):
    """Named a, b and so on: those that begin with "own" share no game."""
    return [Job(Path(name), name, not name.startswith('own'), each) for name, each in seconds.items()]


class QueueTests(unittest.TestCase):
    def taken(self, queue, copy, ready=False):
        job = queue.take(copy, ready)
        return job and job.name

    def test_the_longest_first_and_the_unknown_before_it(self):
        queue = Queue(jobs(a=5, b=30, c=None, d=20))
        self.assertEqual([self.taken(queue, 1, True) for _ in range(5)], ['c', 'b', 'd', 'a', None])

    def test_in_order(self):
        queue = Queue(jobs(a=5, own=None, b=30), in_order=True)
        self.assertEqual([self.taken(queue, 0) for _ in range(3)], ['a', 'own', 'b'])

    def test_one_with_a_game_of_its_own_costs_a_start_anyway_so_it_goes_first(self):
        queue = Queue(jobs(a=50, b=40, own1=5, own2=6))
        self.assertEqual([self.taken(queue, copy) for copy in (1, 2, 3)], ['own2', 'own1', 'a'])

    def test_nor_is_it_left_for_last(self):
        queue = Queue(jobs(a=50, b=40, c=30, own=5))
        self.assertEqual([self.taken(queue, copy, True) for copy in (1, 2, 1, 2)], ['a', 'b', 'own', 'c'])
        queue = Queue(jobs(a=90, b=80, own=5))
        self.assertEqual([(self.taken(queue, 1, True), queue.done(1))[0] for _ in range(3)], ['a', 'b', 'own'], 'alone it makes no difference, but for one start less')

    def test_how_many_games_are_worth_starting(self):
        now = 0
        for given, wanted in ((dict(a=5), (1, 1)), (dict(a=5, b=5), (2, 1)), (dict(a=5, own1=5, own2=5), (1, 3))):
            with self.subTest(given):
                self.assertEqual(Queue(jobs(**given)).wishes(), wanted)
        queue = Queue(jobs(a=50, b=10, c=9), clock=lambda: now)
        self.taken(queue, 1)
        self.assertEqual(queue.wishes(), (2, 1), 'the other has a long one to play, and what waits earns one more')
        now = 85  # and now it is nearly through
        self.taken(queue, 2)
        self.assertEqual(queue.wishes(), (1, 0), 'a loaded one would do, a start would not')

    def test_a_script_given_back_is_played_by_another(self):
        queue = Queue(jobs(a=50))
        queue.take(1)
        self.assertEqual((queue.wishes(), queue.over()), ((0, 0), False))
        queue.give_back(1)
        self.assertEqual(self.taken(queue, 2), 'a')
        queue.done(2)
        self.assertTrue(queue.over())

    def test_halted(self):
        queue = Queue(jobs(a=1, b=1))
        queue.halt('why')
        queue.halt('later')
        self.assertIsNone(self.taken(queue, 1))
        self.assertEqual((queue.halted, len(queue.waiting), queue.wishes(), queue.over()), ('why', 2, (0, 0), True))

    def test_times_are_kept(self):
        with base.tempfile.TemporaryDirectory() as home:
            self.assertEqual(known_times(home), {})
            keep_times(home, {'a': 1.5})
            keep_times(home, {'b': 2})
            self.assertEqual(known_times(home), {'a': 1.5, 'b': 2.0})
            (Path(home) / 'times.json').write_text('[')
            self.assertEqual(known_times(home), {})


class CopyTests(base.Folders):
    def setUp(self):
        super().setUp()
        self.addCleanup(setattr, copies, 'LINKED_FROM', copies.LINKED_FROM)
        copies.LINKED_FROM = 100
        self.large = self.game / 'data/data/large.data'
        base.write(self.large, 'x' * 100)
        base.write(self.game / 'data/data/logs', 'small')
        base.write(self.game / 'D2R.exe', 'y' * 200)
        self.stage, self.copy = self.home / 'stages/one', self.home / 'lanes/1'
        base.write(self.stage / 'd2rloader/plugins/d2rl-d2r-access.dll', 'staged')
        base.write(self.stage / 'd2rloader/plugins/d2r-access/prism/prism.dll', 'staged')
        base.write(self.game / 'd2rloader/plugins/another.dll', 'another')

    def tearDown(self):
        for path in self.root.rglob('*'):
            if path.is_file():
                path.chmod(stat.S_IWRITE)  # or it could not be removed
        super().tearDown()

    def originals(self):
        return {name: data for name, data in base.files(self.root).items() if not name.startswith('home')}

    def test_links_what_is_large_and_copies_the_rest(self):
        self.assertTrue(copies.make(self.copy, self.game, self.stage))
        self.assertTrue(os.path.samefile(self.copy / 'data/data/large.data', self.large))
        self.assertFalse(os.path.samefile(self.copy / 'D2R.exe', self.game / 'D2R.exe'), 'only data is linked')
        plugins = self.copy / 'd2rloader/plugins'
        self.assertEqual((plugins / 'd2rl-d2r-access.dll').read_text(), 'staged')
        self.assertEqual((plugins / 'd2r-access/prism/prism.dll').read_text(), 'staged')
        self.assertEqual((plugins / 'another.dll').read_text(), 'another')
        self.assertTrue((self.copy / 'data/data/logs').exists())
        names = {path.name for path in self.copy.rglob('*')}
        self.assertFalse(names & {'state.json', 'D2R.text.bin', 'explored', 'd2r-access.log'})
        self.assertFalse(copies.make(self.copy, self.game, self.stage), 'nothing has changed')

    def test_made_anew_when_the_game_or_the_build_changes(self):
        copies.make(self.copy, self.game, self.stage)
        for path in (self.game / 'D2R.exe', self.stage / 'd2rloader/plugins/d2rl-d2r-access.dll', self.large):
            with self.subTest(path.name):
                path.write_text(path.read_text() + '!')
                self.assertTrue(copies.make(self.copy, self.game, self.stage))
                self.assertEqual((self.copy / path.relative_to(self.game if path.is_relative_to(self.game) else self.stage)).read_text(), path.read_text())
        (self.copy / copies.STAMP).unlink()
        self.assertTrue(copies.make(self.copy, self.game, self.stage), 'one that was never finished')

    def test_removing_takes_only_the_links(self):
        for path in (self.game / 'D2R.exe', self.game / 'd2rloader/plugins/another.dll'):
            path.chmod(stat.S_IREAD)  # as the loader's own files are
        before = self.originals()
        copies.make(self.copy, self.game, self.stage)
        self.assertEqual(self.large.stat().st_nlink, 2)
        copies.remove(self.copy)
        self.assertFalse(self.copy.exists())
        self.assertEqual((self.large.stat().st_nlink, self.originals()), (1, before))
        self.assertFalse(os.access(self.game / 'D2R.exe', os.W_OK), "the owner's keep their attributes")

    def test_a_linked_file_that_is_read_only_is_not_unlocked(self):
        copies.make(self.copy, self.game, self.stage)
        self.large.chmod(stat.S_IREAD)
        with self.assertRaises(PermissionError):
            copies.remove(self.copy)
        self.assertFalse(os.access(self.large, os.W_OK))
        self.assertTrue((self.copy / copies.MARK).exists(), 'still known as ours')

    def test_made_anew_while_a_program_still_stands_in_the_folder(self):
        copies.make(self.copy, self.game, self.stage)
        stands = self.helper('file = open("dxdiag.txt", "w"); print("here", flush=True); import time; time.sleep(600)', cwd=self.copy, stdout=subprocess.PIPE)
        self.addCleanup(stands.stdout.close)
        stands.stdout.readline()
        (self.stage / 'd2rloader/plugins/d2rl-d2r-access.dll').write_text('another')
        self.assertTrue(copies.make(self.copy, self.game, self.stage))
        self.assertEqual((self.copy / 'd2rloader/plugins/d2rl-d2r-access.dll').read_text(), 'another')
        stands.kill()
        stands.wait()
        copies.remove(self.copy)
        self.copy.mkdir()
        self.assertTrue(copies.make(self.copy, self.game, self.stage), 'an empty folder is nobody\'s')

    def test_another_folder_is_left(self):
        base.write(self.copy / 'x', 'x')
        with self.assertRaisesRegex(RuntimeError, 'not a test copy'):
            copies.make(self.copy, self.game, self.stage)
        self.assertTrue((self.copy / 'x').exists())

    def test_a_write_through_a_link_is_told(self):
        copies.make(self.copy, self.game, self.stage)
        self.assertEqual(copies.touched(self.copy), [])
        (self.game / 'D2R.exe').write_text('an update')
        self.assertEqual(copies.touched(self.copy), [], 'what was copied can not be written through')
        with open(self.copy / 'data/data/large.data', 'r+b') as through:
            through.write(b'?')
        os.utime(self.large, ns=(0, 10 ** 18))  # the clock may not have moved since the file was made
        self.assertEqual(copies.touched(self.copy), [f'game files: {self.large}'])
        self.session.game, self.session.copy = str(self.copy), 1
        own = self.home / 'copy-1'
        own.mkdir()
        run.prepare(self.session, own)
        self.assertEqual(run.undo(self.session, own, self.said.append), [f'game files: {self.large}'])
        self.assertTrue(any(line.startswith('CHANGED during the run, game files') for line in self.said))

    def test_which_build(self):
        other, dll = self.home / 'stages/two', 'd2rloader/plugins/d2rl-d2r-access.dll'
        base.write(other / dll, 'other')
        (self.home / 'stages/empty').mkdir()
        os.utime(self.stage / dll, (1000, 1000))
        stages = self.home / 'stages'
        self.assertEqual(copies.choose_build(None, self.game, stages), other)
        self.assertEqual(copies.choose_build(self.stage, self.game, stages), self.stage.resolve())
        self.assertEqual(copies.choose_build('installed', self.game, stages), self.game)
        self.assertEqual(copies.choose_build(None, self.game, self.home / 'nothing'), self.game)
        with self.assertRaisesRegex(RuntimeError, 'no build'):
            copies.choose_build(stages / 'empty', self.game, stages)
        self.assertRegex(copies.about(self.stage, self.game), r"stages.one, of 19\d\d-.*; the one installed in the owner's game is newer\.$")
        self.assertIn('the one installed in', copies.about(self.game, self.game))


class WhoseGameTests(base.Folders):
    def test_told_apart_by_the_path_of_the_program(self):
        root = self.home / 'lanes'
        one, two = (run.Session(game=str(root / str(copy)), copy=copy, copies=str(root)) for copy in (1, 2))
        owners = run.Session(game=str(self.game), copies=str(root))
        self.assertEqual((one.mod, owners.mod), ('d2ra-test-1', 'd2ra-test'))
        running = {1: str(root / '1/D2R.exe').upper(), 2: str(self.game / 'D2R.exe'), 3: None, 4: str(root) + '-of-the-owner\\D2R.exe'}
        self.assertEqual(one.in_the_way(running), {1, 2, 3, 4})
        self.assertEqual(two.in_the_way(running), {2, 3, 4}, 'a test may play beside it, the owner may not be disturbed')
        self.assertEqual(owners.in_the_way(running), {2, 3, 4})
        self.assertEqual(one.of_its_folder(running), {1})

    def test_windows_gives_the_path(self):
        process = self.helper('import time; time.sleep(600)')
        name = Path(sys.executable).name.lower()
        self.assertEqual(Path(desktop.programs([name])[process.pid]).name.lower(), name)
        self.assertIsNone(desktop.program(0))

    def stand_in(self, name, function):
        self.addCleanup(setattr, desktop, name, getattr(desktop, name))
        setattr(desktop, name, function)

    def test_a_game_that_is_about_to_go_is_nobodys(self):
        """A large one is listed for a moment after its path has gone, and passed for the owner's (2026-12-31)."""
        gone, stays = self.helper(''), self.helper('import time; time.sleep(600)')
        gone.wait()  # and it has its exit code for as long as we hold it
        self.stand_in('named', lambda names, everything=None: {gone.pid, stays.pid})
        self.stand_in('_program', lambda *asked: 0)  # Windows tells no path
        self.assertEqual(desktop.programs(['x']), {stays.pid: None}, 'one that Windows only tells nothing of still counts')

    def test_a_pid_without_a_process_is_nobodys(self):
        """A game that is only starting is listed before it can be opened, and one that has gone may still be in a list.
        Windows answers for both as for the pid 0, which can never be opened, and both passed for the owner's."""
        self.stand_in('named', lambda names, everything=None: {0})
        self.assertEqual(desktop.programs(['x']), {})
        self.assertIs(desktop.ask(0), False)

    def test_what_is_taken_for_the_owners_is_described(self):
        session = run.Session(copy=1, copies=str(self.home / 'lanes'))
        everything = [(1, 0, 'explorer.exe'), (2, 1, 'D2R.exe'), (3, 9, 'D2R.exe')]
        running = {2: str(self.game / 'D2R.exe'), 3: None}
        self.assertEqual(session.describe(session.owners(running), running, everything),
                         f'process 2, D2R.exe, started by process 1, explorer.exe, {self.game / "D2R.exe"}, which is outside the test copies in {session.copies}; '
                         'process 3, D2R.exe, started by process 9, which has ended, whose path Windows does not tell')


class TogetherTests(base.Folders):
    """Two runs that share the owner's save folder, the one beginning before the other and ending before it."""
    def runs(self):
        out = []
        for copy in (1, 2):
            game, own = self.home / f'lanes/{copy}', self.home / f'copy-{copy}'
            game.mkdir(parents=True)
            own.mkdir()
            out.append((run.Session(game=str(game), saves=str(self.saves), copy=copy), own))
        return out

    def end(self, session, own):
        self.assertEqual(run.undo(session, own, self.said.append), [], "the other's folders are not taken for the owner's")
        run.forget(own)

    def test_the_last_removes_what_the_first_needed(self):
        first, second = self.runs()
        run.prepare(*first)
        run.prepare(*second)
        for session, _ in (first, second):
            base.write(session.backups / 'claudetest.d2s', 'copy')
        self.end(*first)
        self.assertTrue(second[0].folders()['saves'].exists())
        self.end(*second)
        self.assertFalse((self.saves / 'mods').exists())
        self.assertFalse((self.saves / 'D2RLoader Backups').exists())
        self.assertEqual({name: data for name, data in base.files(self.root).items() if not name.startswith('home')}, self.before)

    def test_what_the_owner_had_stays(self):
        base.write(self.saves / 'mods/theirs/hero.d2s', 'theirs')
        first, second = self.runs()
        run.prepare(*first)
        run.prepare(*second)
        self.end(*second)
        base.write(self.saves / 'mods/theirs/hero.d2s', 'spoiled')
        self.assertEqual(run.undo(*first, self.said.append), ['saves: mods\\theirs\\hero.d2s'], 'a real change is still found')
        self.assertTrue((self.saves / 'mods/theirs').exists())

    def test_a_run_that_was_forgotten_holds_nobody_up(self):
        first, second = self.runs()
        run.prepare(*first)
        run.prepare(*second)
        shutil.rmtree(second[0].folders()['saves'])
        run.forget(second[1])  # by hand
        self.end(*first)
        self.assertFalse((self.saves / 'mods').exists())


@unittest.skipUnless(base.STAND_IN, 'needs test-driver-tests.exe')
class SeveralTests(base.Folders):
    """Whole checks in copies of a made-up installation, each stand-in on a desktop of its own."""
    def setUp(self):
        super().setUp()
        self.addCleanup(setattr, copies, 'LINKED_FROM', copies.LINKED_FROM)
        copies.LINKED_FROM = 100
        base.write(self.game / 'data/large.data', 'x' * 100)
        self.addCleanup(shutil.rmtree, self.root, ignore_errors=True)  # after the processes that held programs in it
        self.name = f'd2r-stand-in-{os.getpid()}.exe'
        shutil.copy2(base.STAND_IN, self.game / self.name)
        self.before = {name: data for name, data in base.files(self.root).items() if not name.startswith('home')}
        (self.home / 'characters/claudetest').mkdir(parents=True)
        (self.home / 'characters/claudetest/claudetest.d2s').write_bytes(b'not a character')  # so each gets its own game
        self.root_of_copies, self.out, self.notes, self.broken = self.home / 'lanes', [], [], ()

    def tearDown(self):
        self.stop()
        super().tearDown()

    def stop(self):
        try:
            runner.stop_checks(self.home, out=self.said.append)
        except run.Refused:
            pass

    def session_for(self, game=None, copy=0, **given):
        game = Path(game or self.game)
        log = game / 'd2rloader/logs/d2r-access.log'
        if copy:
            log.parent.mkdir(parents=True, exist_ok=True)  # as the loader does
            if game != self.game:
                log.unlink(missing_ok=True)  # the stand-in's clock stands still, so its next log could pass for this one
        command = [str(game / self.name), 'serve', str(log)] + ['plain'] * (copy in self.broken)
        return run.Session(game=str(game), saves=str(self.saves), names=[self.name], command=command, copy=copy, **given)

    def paths(self, *texts):
        out = [self.home / f'{place}.txt' for place in range(len(texts))]
        for path, text in zip(out, texts):
            base.write(path, text)
        return out

    def play(self, *texts, games=2):
        return lanes.play_in_copies(self.paths(*texts), self.home, characters=self.home / 'characters', build='installed', games=games,
                                    out=self.out.append, note=self.notes.append, root=self.root_of_copies, make_session=self.session_for)

    def assertAllPutBack(self):
        self.assertPutBack()
        self.assertFalse(desktop.programs([self.name]))
        for copy in (1, 2):
            self.assertIsNone(run.load(self.home / f'copy-{copy}'))
        self.assertEqual(self.said_of(runner.status)[-1], 'No run.')

    def said_of(self, action):
        out = []
        action(self.home, out=out.append)
        return out

    def test_two_at_once(self):
        self.assertTrue(self.play(ACT, ACT, ACT))
        self.assertIn('Mod build played: the one installed in', self.out[0])
        self.assertEqual(sorted(self.out[1:-1]), ['passed 0', 'passed 1', 'passed 2'])
        self.assertRegex(self.out[-1], r'^3 scripts in 0 min \d+ s with 2 copies: 3 passed\.$')
        self.assertEqual({line.split('(')[1] for line in self.notes if line.startswith('Starting')}, {'copy 1)', 'copy 2)'})
        self.assertEqual(set(known_times(self.home)), {'0', '1', '2'})
        self.assertAllPutBack()

    def test_a_copy_that_does_not_start_leaves_its_scripts_to_the_other(self):
        self.broken = (1,)
        self.assertTrue(self.play(ACT, ACT, ACT))
        self.assertEqual(sorted(self.out[1:-1]), ['passed 0', 'passed 1', 'passed 2'])
        self.assertTrue(any('copy 1: no game for' in line and 'it plays no more' in line for line in self.notes), self.notes)
        self.assertAllPutBack()

    def test_no_copy_starts(self):
        self.broken = (1, 2)
        self.assertFalse(self.play(ACT, ACT))
        self.assertEqual(self.out[1:3], ['not run 0: no copy was left to play it', 'not run 1: no copy was left to play it'])
        self.assertIn('0 passed, 2 not run', self.out[3])
        self.assertAllPutBack()

    def test_each_failure_stands_together(self):
        wrong = ACT + 'queued nothing of the sort\n'
        self.assertFalse(self.play(wrong, wrong, ACT, wrong))
        for name in ('0', '1', '3'):
            at = self.out.index(f'FAILED {name}: line 3, "do act": something expected did not come')
            self.assertEqual(self.out[at + 1:at + 4], ['  expected: queued nothing of the sort', '  came: interrupts act', '  came: queued something later'])
        self.assertEqual(self.out[-1], 'Did not pass: 0, 1, 3.')
        self.assertAllPutBack()

    def test_nothing_starts_while_the_owner_plays(self):
        owners = subprocess.Popen([self.game / self.name, 'serve', self.home / 'owners.log'], creationflags=subprocess.CREATE_NO_WINDOW,
                                  stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, env=os.environ | {run.VARIABLE: 'd2ra-test/' + '0' * 32})
        self.addCleanup(owners.wait)
        self.addCleanup(owners.kill)
        with self.assertRaisesRegex(run.GameRunning, 'running already'):
            self.play(ACT)
        self.assertEqual(self.out, [])
        with self.assertRaises(run.GameRunning):  # also when they begin in the middle of a check
            runner.start(self.session_for(self.root_of_copies / '1', 1, copies=str(self.root_of_copies)), self.home)

    def checking(self):
        """A process of its own that checks two scripts without end, once both play."""
        endless = HEADER + 'repeat 99 do act\nallow <any>\n'
        paths = self.paths(endless, endless)
        code = f'''
import sys
sys.argv[1:] = [{str(base.STAND_IN)!r}]
sys.path.insert(0, {str(Path(__file__).parent)!r})
import test_copies_tests as tests
from pathlib import Path
case = tests.SeveralTests()
case.game, case.saves, case.home, case.name, case.broken = Path({str(self.game)!r}), Path({str(self.saves)!r}), Path({str(self.home)!r}), {self.name!r}, ()
tests.copies.LINKED_FROM = 100
say = lambda line: print(line, flush=True)
tests.lanes.play_in_copies({[str(path) for path in paths]!r}, case.home, characters=case.home / 'characters', build='installed', games=2,
                           out=say, note=say, root=case.home / 'lanes', make_session=case.session_for)
'''
        process = self.helper(code, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        self.addCleanup(process.stdout.close)
        while not all((self.home / f'copy-{copy}/seen.json').exists() for copy in (1, 2)):
            self.assertIsNone(process.poll(), process.poll() is not None and process.stdout.read())
            time.sleep(0.05)
        return process

    def test_stop_ends_the_check_and_every_game(self):
        process = self.checking()
        self.assertEqual(self.said_of(runner.status)[-1], 'A run is under way: Copy 1, Copy 2.')
        said = self.said_of(functools.partial(runner.stop_checks, caller=str(lanes.CALLER)))
        self.assertEqual([line.splitlines()[0] for line in said], ['Copy 1:', 'Copy 2:'])
        told = process.stdout.read()
        self.assertIn('not run 0: "run.py stop" ended the check', told)
        self.assertIn('not run 1: "run.py stop" ended the check', told)
        self.assertAllPutBack()
        self.assertTrue(self.play(ACT), 'the next check is not held up')

    def test_a_runner_that_is_killed_leaves_nothing(self):
        process = self.checking()
        process.kill()
        process.wait()
        while any(guard.alive(self.home / f'copy-{copy}') for copy in (1, 2)):
            time.sleep(0.05)
        self.assertEqual(pool.Pool(self.home).askers(), [])
        self.assertAllPutBack()

    def test_restore_after_the_guards_of_all_copies_were_killed(self):
        process = self.checking()
        guards = [pid for pid, parent, name in desktop.processes() if parent == process.pid and name.lower().startswith('python')]
        self.assertEqual(len(guards), 2)
        process.kill()
        process.wait()
        for pid in guards:
            desktop.terminate(pid)
        while any(guard.alive(self.home / f'copy-{copy}') for copy in (1, 2)):
            time.sleep(0.05)
        self.assertEqual(self.said_of(runner.status)[-1], 'An earlier run was not put back: Copy 1, Copy 2.')
        with self.assertRaisesRegex(run.Refused, 'restore'):
            runner.stop_checks(self.home)
        self.assertFalse(self.play(ACT))
        self.assertEqual(self.out[1], 'not run 0: no copy was left to play it: copies 1 and 2 are out of use until "run.py restore"')
        restorer = self.helper(f'import sys; from pathlib import Path; sys.path.insert(0, {str(Path(runner.__file__).parent)!r}); import run; run.restore_all(Path({str(self.home)!r}))',
                               stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        self.addCleanup(restorer.stdout.close)
        self.assertIn('Copy 2:', restorer.stdout.read())
        restorer.wait()
        self.assertAllPutBack()

    def test_scripts_share_a_game_in_each_copy(self):
        """The stand-in has no menus, so only how the scripts are marked and what a game would be started with."""
        (self.home / 'characters/claudetest/claudetest.d2s').write_bytes(character_file('claudetest'))
        found = lanes.jobs_for(self.paths(ACT, ACT, 'fresh\n' + ACT, ACT.replace('start play', 'start title')), {'0': 3.0})
        characters = lambda name: self.home / 'characters' / name
        shared = lanes.one_game_for(lanes.mark_shared(found, characters), characters, self.home)
        self.assertEqual([(job.shares, job.seconds) for job in found], [(True, 3.0), (True, None), (False, None), (False, None)])
        self.assertEqual(shared.names, [('claudetestaa', 'claudetest'), ('claudetestab', 'claudetest')])

    def test_names(self):
        paths = [Path('a/01-x.txt'), Path('b/01-x.txt'), Path('b/02-y.txt')]
        self.assertEqual([job.name for job in lanes.jobs_for(paths, {})], ['a-01-x', 'b-01-x', '02-y'])


if __name__ == '__main__':
    unittest.main()
