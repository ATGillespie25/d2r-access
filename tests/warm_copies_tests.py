"""Test copies whose game stays loaded between checks (tools/background_run/warm.py), with the stand-in's own menus
(stand_in_menus.h). No game is started, and nothing of the owner's is read.

Usage: warm_copies_tests.py <test-driver-tests.exe> [class ...]. ctest runs EndTests by themselves, for time's sake.
"""
import ctypes as C
from ctypes import wintypes as W
import os
from pathlib import Path
import subprocess
import sys
import time
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import background_run_tests as base  # takes the stand-in from the command line, and puts the runner on the path
import copies
import desktop
import guard
import lanes
import pool
import roster
import run as runner
import session as run
import warm
from check_script_tests import character_file, HEADER
from test_copies_tests import ACT, SeveralTests as Several

AT_THE_TITLE = 'start title\ncharacter claudetest\npress space\n'


def closed_to_all(command, environment):
    """Starts a program that nobody else may open, from its first moment. (its pid, what ends it), for only we have a
    handle to it."""
    class Security(C.Structure):
        _fields_ = [('size', W.DWORD), ('descriptor', C.c_void_p), ('inherit', W.BOOL)]

    class Startup(C.Structure):
        _fields_ = [('size', W.DWORD), ('rest', C.c_byte * 100)]  # STARTUPINFOW, 104 bytes in all, all zero

    class Started(C.Structure):
        _fields_ = [('process', W.HANDLE), ('thread', W.HANDLE), ('pid', W.DWORD), ('tid', W.DWORD)]
    kernel32, advapi32 = C.WinDLL('kernel32', use_last_error=True), C.WinDLL('advapi32', use_last_error=True)
    security, startup, started = Security(C.sizeof(Security)), Startup(C.sizeof(Startup)), Started()
    if not advapi32.ConvertStringSecurityDescriptorToSecurityDescriptorW('D:', 1, C.byref(security, Security.descriptor.offset), None):
        raise C.WinError(C.get_last_error())  # "D:" is a list that allows nobody anything
    block = C.create_unicode_buffer(''.join(f'{name}={value}\0' for name, value in sorted(environment.items(), key=lambda each: each[0].upper())) + '\0')
    if not kernel32.CreateProcessW(None, C.create_unicode_buffer(subprocess.list2cmdline(map(str, command))), C.byref(security), None, False,
                                   subprocess.CREATE_NO_WINDOW | 0x400, block, None, C.byref(startup), C.byref(started)):  # a Unicode environment
        raise C.WinError(C.get_last_error())
    process = W.HANDLE(started.process)

    def end():
        kernel32.TerminateProcess(process, 1)
        kernel32.WaitForSingleObject(process, 0xFFFFFFFF)
        for handle in (process, W.HANDLE(started.thread)):
            kernel32.CloseHandle(handle)
        kernel32.LocalFree(C.c_void_p(security.descriptor))
    return started.pid, end


class TieTests(unittest.TestCase):
    def test_the_nearest_that_is_no_shell(self):
        for above, wanted in (
                ([(5, 'bash.exe'), (4, 'bash.exe'), (3, 'claude.exe'), (2, 'cmd.exe'), (1, 'explorer.exe')], 3),
                ([(5, 'pwsh.exe'), (4, 'cmd.exe'), (3, 'WindowsTerminal.exe'), (1, 'explorer.exe')], 3),
                ([(5, 'python.exe'), (4, 'pwsh.exe'), (1, 'explorer.exe')], 4),
                ([(5, 'bash.exe')], None),
                ([], None)):
            with self.subTest(above):
                self.assertEqual(warm.tie(above, {}), wanted)

    def test_the_assistant_that_names_itself_comes_first(self):
        above = [(5, 'bash.exe'), (3, 'WindowsTerminal.exe')]
        self.assertEqual(warm.tie(above, {warm.ASSISTANT: str(os.getpid())}), os.getpid())
        ended = self.enterContext(subprocess.Popen([sys.executable, '-c', ''], creationflags=subprocess.CREATE_NO_WINDOW))
        ended.wait()
        for named in (str(ended.pid), 'x', ''):
            self.assertEqual(warm.tie(above, {warm.ASSISTANT: named}), 3, 'it is over, or none')

    def test_windows_tells_who_started_whom(self):
        code = 'import sys; sys.path.insert(0, sys.argv[1]); import os, desktop; print(desktop.ancestors(os.getpid())[0][0])'
        out = subprocess.run([sys.executable, '-B', '-c', code, str(Path(desktop.__file__).parent)], capture_output=True, text=True, check=True, creationflags=subprocess.CREATE_NO_WINDOW).stdout
        self.assertIn(int(out), [os.getpid()] + [pid for pid, _, name in desktop.processes() if name.lower() == Path(sys.executable).name.lower()])


class CharacterTests(base.Folders):
    def test_one_comes_and_the_one_before_the_last_goes(self):
        source, saves = self.home / 'claudetest', self.session.folders()['saves']
        base.write(source / 'claudetest.key', 'keys')
        (source / 'claudetest.d2s').write_bytes(character_file('claudetest'))
        run.save(self.session, self.home)
        kept = warm.Kept(self.home, None, lambda name: source, 'claudetest')
        names = roster.build(saves, [('claudetest', source)] * warm.ROWS)
        kept.remember({'names': names, 'played': 0})
        self.assertEqual([kept.bring_in('claudetest') for _ in range(3)], ['claudetestac', 'claudetestad', 'claudetestae'])
        self.assertEqual(sorted(path.name for path in saves.iterdir()), ['claudetestad.d2s', 'claudetestad.key', 'claudetestae.d2s', 'claudetestae.key'])
        self.assertEqual((saves / 'claudetestae.d2s').read_bytes(), character_file('claudetestae'))
        self.assertEqual(warm.known(self.home)['played'], 3)
        with self.assertRaisesRegex(ValueError, 'no name is left'):
            roster.names(['a'], roster.names(['a'] * 676))


class BuildingTests(base.Folders):
    def test_a_build_under_way_is_not_taken(self):
        stage = self.home / 'stages/one'
        base.write(stage / 'd2rloader/plugins/d2rl-d2r-access.dll', 'half')
        holder = self.helper('''
import ctypes, sys, time
create = ctypes.WinDLL('kernel32').CreateFileW
create.restype = ctypes.c_void_p
create(sys.argv[1], 0xC0000000, 0, None, 4, 0x04000000, None)  # as build.ps1: nobody else, and it goes with us
print('held', flush=True)
time.sleep(600)
''', str(stage / copies.BUILDING), stdout=subprocess.PIPE, text=True)
        self.addCleanup(holder.stdout.close)
        holder.stdout.readline()
        with self.assertRaisesRegex(RuntimeError, 'still under way'):
            copies.choose_build(stage, self.game)
        self.assertEqual(copies.choose_build(None, self.game, self.home / 'stages'), self.game)
        with self.assertRaisesRegex(OSError, 'not finished'):
            copies.make(self.home / 'lanes/1', self.game, stage)
        holder.kill()
        holder.wait()
        self.assertEqual(copies.choose_build(stage, self.game), stage.resolve())
        self.assertTrue(copies.make(self.home / 'lanes/1', self.game, stage), 'and the copy that was begun is made anew')


class Warm(Several):
    def setUp(self):
        super().setUp()
        (self.home / 'characters/claudetest/claudetest.d2s').write_bytes(character_file('claudetest'))
        self.stage = self.home / 'stage'
        self.build('one')
        self.host = self.helper('import time; time.sleep(600)')  # that the copies are for
        self.addCleanup(setattr, warm, 'tie', warm.tie)
        warm.tie = lambda: self.host.pid

    def build(self, text, stage=None):
        dll = (stage or self.stage) / 'd2rloader/plugins/d2rl-d2r-access.dll'
        base.write(dll, '')
        dll.write_bytes(text.encode() + run.VARIABLE.encode('utf-16-le'))

    def session_for(self, game=None, copy=0, **given):
        session = super().session_for(game, copy, **given)
        if not copy or copy in self.broken:
            return session
        session.command += ['menus', str(session.folders()['saves'])]
        return session

    def warm(self, number=2, **options):
        out = []
        options = {'build': self.stage, 'until': self.host.pid, 'games': 2} | options
        lanes.warm_up(number, self.home, characters=self.home / 'characters', out=out.append, root=self.root_of_copies, make_session=self.session_for, **options)
        return out

    def check(self, *texts, **options):
        self.out, self.notes = [], []
        return lanes.play_in_copies(self.paths(*texts), self.home, characters=self.home / 'characters', out=self.out.append, note=self.notes.append,
                                    root=self.root_of_copies, make_session=self.session_for, **{'build': self.stage, 'games': 2} | options)

    def own(self, copy):
        return self.home / f'copy-{copy}'

    def at_rest(self, *numbers):
        for copy in numbers:
            while not (self.own(copy) / warm.AT_REST).exists():
                self.assertTrue(guard.alive(self.own(copy)), runner.said_by_guard(self.own(copy)))
                time.sleep(0.05)

    def games(self):
        return {copy: session.token for copy, session in warm.standing(self.home).items()}

    def gone(self, *numbers):
        for copy in numbers:
            while guard.alive(self.own(copy)):
                time.sleep(0.05)

    def started(self):
        return [line for line in self.notes if line.startswith('Starting')]

    def entered(self, name):
        """What the stand-in logged of the characters that were played, as script `name` left it."""
        return [line.split('enters ')[1].strip() for line in (self.home / f'logs/{lanes.CALLER.name}/{name}.log').read_text().splitlines() if 'enters ' in line]

    def assertAllNew(self, names):
        for name in names:
            self.assertTrue(all(line.endswith(', new') for line in self.entered(name) or ['none']), f'{name}: {self.entered(name)}')


@unittest.skipUnless(base.STAND_IN, 'needs test-driver-tests.exe')
class WarmTests(Warm):
    """How a check uses them."""
    def test_a_check_plays_in_them_and_leaves_them_warm(self):
        self.assertEqual(len([line for line in self.warm() if line.startswith('Starting')]), 2)
        before = self.games()
        self.assertEqual(set(before), {1, 2})
        self.assertTrue(self.check(ACT, ACT, ACT), self.out)  # asked for at once: it waits for them
        self.assertEqual(self.started(), [])
        self.assertAllNew('012')
        self.at_rest(1, 2)
        self.assertTrue(self.check(ACT, ACT), self.out)
        self.assertEqual((self.started(), self.games()), ([], before))
        self.assertAllNew('01')
        self.assertLessEqual(max(len(self.entered(name)) for name in '01'), 2, 'the log that is kept is of this check')
        self.assertEqual(sum(warm.known(self.own(copy))['played'] for copy in (1, 2)), 5)
        self.at_rest(1, 2)
        said = self.said_of(runner.status)
        self.assertRegex(said[-3], r'^Copy 1 is warm: at the main menu, ready\. It has the build of \d{4}-\d\d-\d\d \d\d:\d\d from .*stage, has played \d scripts?, '
                                   rf'and ends with process {self.host.pid}, python\.exe, unless another uses the pool by then\.$')
        self.assertEqual((said[-2][:14], said[-1]), ('Copy 2 is warm', 'No other run.'))
        self.assertTrue(all('\n' not in line for line in said[-3:]))
        self.assertEqual([line.splitlines()[0] for line in self.said_of(runner.stop_checks)], ['Copy 1:', 'Copy 2:'])
        self.assertAllPutBack()

    def test_the_last_check_leaves_two_loaded_and_the_next_uses_them(self):
        self.assertTrue(self.check(*[ACT] * 8, games=3), self.out)
        self.assertEqual(len(self.started()), 3)
        self.assertIn('Nobody else is in line, so the pool ends 1 of its loaded games.', self.notes)
        self.assertTrue(self.check(ACT, ACT, games=3), self.out)  # at once, while the third may still be ending
        self.assertEqual(self.started(), [])
        while len(self.games()) > 2:
            time.sleep(0.05)
        self.assertEqual(len(self.games()), 2)

    def test_one_for_the_title_gets_a_game_of_its_own_that_ends(self):
        self.warm(1)
        self.assertTrue(self.check(ACT, AT_THE_TITLE), self.out)
        self.assertEqual([line[-8:] for line in self.started()], ['(copy 2)'])
        self.assertEqual(set(self.games()), {1})
        self.assertIsNone(run.load(self.own(2)))

    def test_what_a_check_starts_stays_for_the_next_and_a_failure_does_not(self):
        self.assertTrue(self.check(ACT), self.out)
        self.assertEqual((len(self.started()), set(self.games())), (1, {1}))
        before = self.games()
        self.assertTrue(self.check(ACT), self.out)
        self.assertEqual((self.started(), self.games()), ([], before))
        self.assertAllNew('0')
        self.assertFalse(self.check(ACT + 'queued nothing of the sort\n'))
        self.assertEqual(self.games(), {}, 'nobody gets a game that a failure has touched')


@unittest.skipUnless(base.STAND_IN, 'needs test-driver-tests.exe')
class BuildTests(Warm):
    """Games with one build and checks with another."""
    def test_a_new_build_takes_the_place_of_the_old(self):
        self.warm()
        before = self.games()
        self.assertEqual(self.warm()[1:], [line for line in self.said_of(runner.status) if ' is warm' in line], 'they stay as they are')
        self.assertEqual(self.games(), before)
        self.build('two, and longer')
        self.warm()
        after = self.games()
        self.assertEqual(set(after), {1, 2})
        self.assertFalse(set(after.values()) & set(before.values()))
        self.assertTrue((self.root_of_copies / '1/d2rloader/plugins/d2rl-d2r-access.dll').read_bytes().startswith(b'two'))
        self.build('three')
        self.assertTrue(self.check(ACT, games=3))
        self.assertEqual(set(self.games()), {1, 2}, 'the old build of the same folder is of use to nobody, so its game goes and not a free copy')
        self.assertTrue((self.root_of_copies / '1/d2rloader/plugins/d2rl-d2r-access.dll').read_bytes().startswith(b'three'))

    def test_what_was_asked_for_stays_however_many_through_a_new_build(self):
        self.warm(3, games=3)
        self.build('two, and longer')
        self.assertTrue(self.check(*[ACT] * 8, games=3), self.out)
        self.assertEqual(len(self.started()), 3, 'all three had the old build')
        self.assertNotIn('Nobody else', ' '.join(self.notes))
        self.at_rest(1, 2, 3)
        self.assertEqual(set(self.games()), {1, 2, 3})

    def test_a_check_plays_what_it_was_given_though_the_next_build_is_there(self):
        """The folder is built into again while its scripts are under way."""
        real = lanes.Workshop.make_ready

        def make_ready(shop, copy):
            self.build('the next')
            real(shop, copy)
        lanes.Workshop.make_ready = make_ready
        self.addCleanup(setattr, lanes.Workshop, 'make_ready', real)
        self.assertTrue(self.check(ACT), self.out)
        self.assertTrue((self.root_of_copies / '1/d2rloader/plugins/d2rl-d2r-access.dll').read_bytes().startswith(b'one'))
        self.assertEqual(list((self.home / 'pool/builds').iterdir()), [], 'and nothing of it is left')

    def test_a_game_with_another_build_goes_only_when_no_copy_is_free(self):
        self.warm(1)
        theirs, stage = self.games(), self.home / 'another'
        self.build('another', stage)
        self.assertTrue(self.check(ACT, build=stage), self.out)
        self.assertEqual({copy: token for copy, token in self.games().items() if copy == 1}, theirs)
        self.assertEqual(set(self.games()), {1, 2})
        self.build('a third', self.home / 'third')
        self.assertTrue(self.check(ACT, build=self.home / 'third'), self.out)
        self.assertNotIn(1, [copy for copy, token in self.games().items() if token == theirs[1]], 'the one that was not used for longest')


@unittest.skipUnless(base.STAND_IN, 'needs test-driver-tests.exe')
class EndTests(Warm):
    """What ends them, and what is left then."""
    def test_the_owner_starts_to_play(self):
        self.warm()
        self.at_rest(1, 2)
        owners = subprocess.Popen([self.game / self.name, 'serve', self.home / 'owners.log'], creationflags=subprocess.CREATE_NO_WINDOW,
                                  stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, env=os.environ | {run.VARIABLE: 'd2ra-test/' + '0' * 32})
        try:
            self.gone(1, 2)
            self.assertIsNone(owners.poll())
            self.assertRegex('\n'.join(runner.said_by_guard(self.own(1))),
                             f'over: {warm.OWNER_PLAYS}: process {owners.pid}, .*, which is outside the test copies in ')
            for ask in (self.warm, lambda: self.check(ACT)):
                with self.assertRaises(run.GameRunning):
                    ask()
        finally:
            owners.kill()
            owners.wait()
        self.assertAllPutBack()

    def test_the_owner_starts_in_the_middle_of_a_script(self):
        self.warm(1)
        real, owners = lanes.check.Game.do, []

        def do(game, command):
            if command == 'do act' and not owners:
                owners.append(subprocess.Popen([self.game / self.name, 'serve', self.home / 'owners.log'], creationflags=subprocess.CREATE_NO_WINDOW,
                                               stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, env=os.environ | {run.VARIABLE: 'd2ra-test/' + '0' * 32}))
                while desktop.family(run.load(self.own(1)).pids, [self.name]):
                    time.sleep(0.05)
            return real(game, command)
        lanes.check.Game.do = do
        self.addCleanup(setattr, lanes.check.Game, 'do', real)
        try:
            self.assertFalse(self.check(ACT, ACT, games=1))
        finally:
            owners[0].kill()
            owners[0].wait()
        self.gone(1)  # the check has its answer before the guard is through with putting back
        for name, line in zip('01', self.out[1:3]):
            self.assertRegex(line, f'^not run {name}: {warm.OWNER_PLAYS}: process {owners[0].pid}, .*, which is outside the test copies in ')
        self.assertAllPutBack()

    def owner_comes(self, owners):
        owners.append(subprocess.Popen([self.game / self.name, 'serve', self.home / 'owners.log'], creationflags=subprocess.CREATE_NO_WINDOW,
                                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, env=os.environ | {run.VARIABLE: 'd2ra-test/' + '0' * 32}))
        self.addCleanup(owners[-1].wait)
        self.addCleanup(owners[-1].kill)

    def assertEndedForTheOwner(self, owners, text, moment, **options):
        """A check of one script, which has a game of its own: the owner comes at `moment`, and with it that game ends."""
        real, at, command = getattr(*moment[:2]), moment[1], moment[2]

        def then(*given):
            if not owners and (command is None or given[-1] == command):
                self.owner_comes(owners)
                # Ten seconds and on: a game that is not ended would be waited for for good, and the test could not say so.
                since = time.monotonic()
                while desktop.family(run.load(self.own(1)).pids, [self.name]) and time.monotonic() - since < 10:
                    time.sleep(0.05)
            return real(*given)
        setattr(moment[0], at, then)
        try:
            passed = self.check(text, games=1, **options)
        finally:
            setattr(moment[0], at, real)
            left_alone = bool(owners) and owners[0].poll() is None
            for theirs in owners:  # now, or the next case would meet it
                theirs.kill()
                theirs.wait()
        self.assertFalse(passed, self.out)
        self.gone(1)  # the check has its answer before the guard is through with putting back
        self.assertTrue(left_alone, "the owner's is left alone")
        self.assertRegex(self.out[1], f'^not run 0: {warm.OWNER_PLAYS}: process {owners[0].pid}, .*, which is outside the test copies in ')
        self.assertIn('which was not asked', '\n'.join(runner.said_by_guard(self.own(1))))
        self.assertFalse(any(line.startswith('FAILED') for line in self.out), self.out)
        self.assertAllPutBack()

    def test_the_owner_starts_beside_a_script_with_a_game_of_its_own(self):
        act = (lanes.check.Game, 'do', 'do act')
        for text, options in (('fresh\n' + ACT, {}), (AT_THE_TITLE + 'do act\nallow <any>\n', {}), (ACT, {'desktop_kind': 'shared'})):
            with self.subTest(text.split()[:2], **options):
                self.assertEndedForTheOwner([], text, act, **options)

    def test_the_owner_starts_while_a_game_for_one_script_is_starting(self):
        self.assertEndedForTheOwner([], 'fresh\n' + ACT, (runner, 'wait_for_mod', None))

    def test_a_run_in_the_owners_installation_is_not_taken_for_theirs(self):
        self.assertTrue(self.check(ACT, game=self.game), self.out)
        self.assertNotIn(warm.OWNER_PLAYS, '\n'.join(runner.said_by_guard(self.home)))

    def test_a_game_of_the_owners_that_is_closed_to_us(self):
        """As one that was started as administrator is: it runs, and Windows tells nothing of it."""
        self.warm()
        self.at_rest(1, 2)
        pid, end = closed_to_all([self.game / self.name, 'serve', self.home / 'owners.log'], os.environ | {run.VARIABLE: 'd2ra-test/' + '0' * 32})
        try:
            self.assertEqual(desktop.programs([self.name])[pid], None)
            self.gone(1, 2)
            self.assertRegex('\n'.join(runner.said_by_guard(self.own(1))),
                             f'over: {warm.OWNER_PLAYS}: process {pid}, .*, whose path Windows does not tell')
            with self.assertRaisesRegex(run.GameRunning, 'whose path Windows does not tell'):
                self.check(ACT)
        finally:
            end()
        self.assertAllPutBack()

    def test_what_the_owners_game_writes_is_not_ours(self):
        run.prepare(self.session, self.home)
        base.write(self.saves / 'Hero.d2s', 'played')
        self.assertEqual(run.undo(self.session, self.home, self.said.append, owner_plays=True), [])
        self.assertFalse(any('CHANGED' in line for line in self.said))
        self.assertTrue(any('may have written these: saves: Hero.d2s' in line for line in self.said))
        self.assertEqual((self.home / 'before/saves/Hero.d2s').read_text(), 'hero', 'kept, for nobody can tell')

    def test_they_end_with_the_process_they_are_for(self):
        self.warm()
        self.host.kill()
        self.host.wait()
        self.gone(1, 2)
        self.assertIn('has ended', '\n'.join(runner.said_by_guard(self.own(1))))
        self.assertAllPutBack()

    def test_they_stay_while_another_uses_the_pool(self):
        self.warm()
        other = self.helper('import time; time.sleep(600)')
        tie, warm.tie = warm.tie, lambda: other.pid
        self.assertTrue(self.check(ACT), self.out)
        warm.tie = tie
        before = self.games()
        self.host.kill()
        self.host.wait()
        while any(run.load(self.own(copy)).until != other.pid for copy in (1, 2)):
            time.sleep(0.05)
        self.assertEqual(self.games(), before)
        other.kill()
        other.wait()
        self.gone(1, 2)
        self.assertAllPutBack()

    def test_a_check_that_is_killed_leaves_them_for_the_next(self):
        self.warm()
        self.at_rest(1, 2)
        before = self.games()
        endless = HEADER + 'repeat 99 do act\nallow <any>\n'
        code = f'''
import sys
sys.argv[1:] = [{str(base.STAND_IN)!r}]
sys.path.insert(0, {str(Path(__file__).parent)!r})
import warm_copies_tests as tests
from pathlib import Path
case = tests.EndTests()
case.game, case.saves, case.home, case.name, case.broken = Path({str(self.game)!r}), Path({str(self.saves)!r}), Path({str(self.home)!r}), {self.name!r}, ()
case.root_of_copies, case.stage, tests.copies.LINKED_FROM, tests.warm.tie = case.home / 'lanes', case.home / 'stage', 100, lambda: {self.host.pid}
case.check({endless!r}, {endless!r})
'''
        killed = self.helper(code)
        while any((self.own(copy) / warm.AT_REST).exists() or warm.known(self.own(copy))['played'] == 0 for copy in (1, 2)):
            self.assertIsNone(killed.poll())
            time.sleep(0.05)
        self.assertIn('in use by a check', self.said_of(runner.status)[-2])
        with self.assertRaisesRegex(run.Refused, 'checks are under way'):
            self.warm()
        killed.kill()
        killed.wait()
        self.assertEqual(pool.Pool(self.home).askers(), [])
        self.assertEqual(self.games(), before)
        self.assertTrue(self.check(ACT, ACT), self.out)
        self.assertEqual((self.started(), self.games()), ([], before))
        self.assertAllNew('01')

    def test_restore_after_a_guard_was_killed(self):
        self.warm()
        self.at_rest(1, 2)
        guards = [pid for pid, parent, name in desktop.processes() if parent == os.getpid() and name.lower().startswith('pythonw')]
        self.assertEqual(len(guards), 2)
        for pid in guards:
            desktop.terminate(pid)
        self.gone(1, 2)
        self.assertEqual(self.said_of(runner.status)[-1], 'An earlier run was not put back: Copy 1, Copy 2.')
        restorer = self.helper(f'import sys; from pathlib import Path; sys.path.insert(0, {str(Path(runner.__file__).parent)!r}); import run; run.restore_all(Path({str(self.home)!r}))')
        restorer.wait()
        self.assertAllPutBack()

    def test_a_check_puts_back_what_guards_that_were_killed_have_left(self):
        self.warm()
        self.at_rest(1, 2)
        for pid, parent, name in desktop.processes():
            if parent == os.getpid() and name.lower().startswith('pythonw'):
                desktop.terminate(pid)
        self.gone(1, 2)
        self.assertTrue(self.check(ACT, ACT), self.out)
        self.assertEqual(len([line for line in self.notes if 'it is being put back' in line]), 2, self.notes)
        self.assertEqual([line for line in self.said_of(runner.stop_checks) if 'PROBLEM' in line], [])
        self.assertAllPutBack()

    def test_a_check_ended_between_writing_the_run_down_and_its_guard_coming_up(self):
        code = f'''
import sys, time
sys.argv[1:] = [{str(base.STAND_IN)!r}]
sys.path.insert(0, {str(Path(__file__).parent)!r})
import warm_copies_tests as tests
from pathlib import Path
case = tests.EndTests()
case.game, case.saves, case.home, case.name, case.broken = Path({str(self.game)!r}), Path({str(self.saves)!r}), Path({str(self.home)!r}), {self.name!r}, ()
case.root_of_copies, case.stage, tests.copies.LINKED_FROM, tests.warm.tie = case.home / 'lanes', case.home / 'stage', 100, lambda: {self.host.pid}
tests.runner.launch_guard = lambda *given: time.sleep(600)
case.check({ACT!r}, games=1)
'''
        killed = self.helper(code)
        while not run.load(self.own(1)):
            self.assertIsNone(killed.poll())
            time.sleep(0.05)
        killed.kill()
        killed.wait()
        self.assertEqual(self.said_of(runner.status)[-1], 'An earlier run was not put back: Copy 1.')
        self.assertTrue(self.check(ACT, games=1), self.out)
        self.assertIn('Copy 1 was left by a run that was cut off; it is being put back.', self.notes)
        self.said_of(runner.stop_checks)
        self.assertAllPutBack()

    def test_no_character_or_nobody_to_end_with(self):
        warm.tie = lambda: None
        with self.assertRaisesRegex(run.Refused, '--with-pid'):
            self.warm(until=None)
        with self.assertRaisesRegex(run.Refused, '1 to'):
            self.warm(0)
        (self.home / 'characters/claudetest/claudetest.d2s').unlink()
        with self.assertRaisesRegex(run.Refused, 'no prepared character'):
            self.warm()


# Those of the class they build on are run by its own file. Warm itself has none, and game_pool_tests.py builds on it.
for name in [name for name in dir(Several) if name.startswith('test_')]:
    setattr(Warm, name, None)
del Several


if __name__ == '__main__':
    unittest.main()
