"""tools/background_run and the mod against a game that wants the front window: the stand-in of background_run_tests.py,
which does all a game might to get there.

Usage: background_front_tests.py <test-driver-tests.exe>

It starts itself again on a desktop of its own and runs there, so that nothing it does can reach whoever works at the
computer; the stand-in refuses to do such things anywhere else. What that desktop can't show: there Windows never says
that a window is in front, only that it is active in its thread, and Alt+Tab doesn't lead there. So the front is modelled
where a test needs it, and which window Windows chooses, and when it refuses, is only to be seen in the real game.
"""
import ctypes as C
from ctypes import wintypes as W
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import threading
import time
import unittest

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent / 'tools' / 'background_run')]
import own_desktop


def there():
    """The same tests on a desktop of their own. Their exit code."""
    with tempfile.TemporaryDirectory(prefix='d2r-access-front-') as folder:
        out = Path(folder) / 'out.txt'
        desktop = own_desktop.Desktop(f'{own_desktop.PREFIX}tests-{os.getpid()}')
        process = desktop.launch([sys.executable, '-B', __file__, *sys.argv[1:], str(out)], HERE, subprocess.CREATE_NO_WINDOW)
        while process.poll() is None:
            time.sleep(0.05)
        text = out.read_text(encoding='utf-8') if out.exists() else 'the tests did not start'
        print(text)
        return 0 if text.endswith('ALL PASSED\n') else 1


if __name__ == '__main__' and not own_desktop.here().startswith(own_desktop.PREFIX):
    sys.exit(there())

import background_run_tests as base  # takes the stand-in from the command line
import lanes
import client
import desktop
import front
import guard
import progress
import run as runner
import session as run

GAME, MINE, OTHER, SWITCHER = 1, 2, 3, 4  # windows; each belongs to the process of the same number


class Computer:
    """Windows, the owner's hands and the game, as desktop.py asks about them."""
    NAMES = ('foreground', 'window_pid', 'switching_keys', 'last_input', 'showing', 'bring_to_front', 'end')

    def __init__(self, test):
        self.window, self.keys, self.input = MINE, (False, False, False), 100
        self.running, self.closed, self.asked, self.allows = {GAME}, set(), [], lambda: True
        for name in self.NAMES:
            test.addCleanup(setattr, desktop, name, getattr(desktop, name))
            setattr(desktop, name, getattr(self, name))
        self.said = []
        self.front = front.Front(lambda: set(self.running), self.said.append)
        self.front.look()

    def foreground(self): return self.window
    def window_pid(self, window): return window
    def switching_keys(self): return self.keys
    def last_input(self): return self.input
    def showing(self, window): return window not in self.closed

    def bring_to_front(self, window):
        self.asked.append(window)
        if not self.allows():
            return False
        self.window = window
        return True

    def end(self, pids):
        self.running -= pids
        if self.window in pids:
            self.window = None

    def type(self, alt=False, tab=False, shift=False):
        self.keys, self.input = (alt, tab, shift), self.input + 1
        return self.front.look()

    def show(self, window):
        self.window = window
        return self.front.look()


class FrontTests(unittest.TestCase):
    def setUp(self):
        self.computer = Computer(self)
        self.front = self.computer.front

    def test_taken_while_nobody_types(self):
        self.assertTrue(self.computer.show(GAME))

    def test_taken_while_the_owner_types(self):
        self.computer.type()
        self.assertTrue(self.computer.show(GAME), 'a key a moment ago is no permission')

    def test_taken_when_another_window_closes(self):
        self.computer.show(OTHER)
        self.assertFalse(self.computer.show(None))
        self.assertTrue(self.computer.show(GAME))

    def test_alt_tab(self):
        self.computer.type(alt=True)
        self.computer.type(alt=True, tab=True)
        self.assertFalse(self.computer.show(SWITCHER))
        self.computer.type(alt=True)
        self.computer.type(tab=True)  # Alt comes up first
        self.computer.type()
        self.assertFalse(self.computer.show(GAME))
        self.assertTrue(self.front.visited)
        self.computer.type()
        self.assertFalse(self.computer.show(MINE))
        self.assertFalse(self.front.visited)
        self.assertEqual(self.computer.said, ['the owner brought the game to the front with Alt+Tab', 'the game is behind again'])
        self.assertTrue(self.computer.show(GAME), 'and once is not for ever')

    def test_alt_tab_to_a_slow_game(self):
        self.computer.type(alt=True, tab=True)
        self.computer.type()
        self.assertFalse(self.computer.show(None))
        self.computer.type()  # in the time until the game takes it up
        self.assertFalse(self.computer.show(GAME))

    def test_an_alt_tab_elsewhere_is_no_permission(self):
        self.computer.type(alt=True, tab=True)
        self.computer.type()
        self.computer.show(OTHER)
        self.computer.type()
        self.assertTrue(self.computer.show(GAME))

    def test_alt_and_tab_alone_are_not_it(self):
        self.computer.type(tab=True)
        self.computer.type()
        self.computer.type(alt=True)
        self.computer.type()
        self.assertTrue(self.computer.show(GAME))

    def test_given_back(self):
        self.computer.show(OTHER)
        self.computer.show(GAME)
        self.front.take_back()
        self.assertEqual((self.computer.window, self.computer.running), (OTHER, set()))
        self.assertIn('has it again', self.computer.said[-1])

    def test_given_back_though_windows_refuses_at_first_and_chooses_another(self):
        self.computer.allows = lambda: not self.computer.running
        self.computer.show(GAME)
        real = self.computer.end

        def end(pids):
            real(pids)
            self.computer.window = SWITCHER
        desktop.end = end
        self.front.take_back()
        self.assertEqual(self.computer.window, MINE)
        self.assertEqual(self.computer.running, set())

    def test_given_to_the_one_before_when_the_last_has_closed(self):
        self.computer.show(OTHER)
        self.computer.closed.add(OTHER)
        self.computer.show(GAME)
        self.front.take_back()
        self.assertEqual(self.computer.window, MINE)

    def test_an_owner_who_switches_meanwhile_is_not_called_back(self):
        self.computer.allows = lambda: False
        self.computer.show(GAME)
        self.computer.keys = (True, True, False)
        real = self.computer.end

        def end(pids):
            real(pids)
            self.computer.window = OTHER
        desktop.end = end
        self.front.take_back()
        self.assertEqual(self.computer.window, OTHER)
        self.assertIn('the owner has gone', self.computer.said[-1])

    def test_told_when_it_does_not_work(self):
        self.computer.allows = lambda: False
        self.computer.show(GAME)
        self.front.take_back()
        self.assertIn('PROBLEM', self.computer.said[-1])


class ProgressTests(base.Folders):
    def setUp(self):
        super().setUp()
        self.loader = self.game / 'd2rloader/logs/d2rloader.log'
        self.progress = progress.Progress(self.loader)

    def looks(self, count, lines=(), window=False):
        found = None
        for _ in range(count):
            found = self.progress.look(list(lines), window)
        return found

    def test_no_window(self):
        base.write(self.loader, 'Phase 12: GameContent')
        self.assertIsNone(self.looks(progress.LAG_LOOKS * 2), 'the log of the start before')
        self.assertIsNone(self.looks(1, [progress.LOADED]))
        self.assertIn('no window came', self.looks(progress.LAG_LOOKS))

    def test_no_updates(self):
        base.write(self.loader, 'Phase 12: GameContent')
        self.assertIsNone(self.looks(progress.LAG_LOOKS * 2, [progress.LOADED], True))
        base.write(self.loader, 'Phase 12: GameContent\nTitle screen opened.')
        self.assertIn('no updates came', self.looks(progress.LAG_LOOKS, window=True))

    def test_all_there(self):
        base.write(self.loader, 'Phase 12: GameContent\nTitle screen opened.')
        self.assertIsNone(self.looks(progress.LAG_LOOKS * 2, [progress.LOADED, progress.UPDATES], True))

    def test_silence(self):
        self.looks(1, [progress.LOADED, progress.UPDATES], True)
        self.assertIsNone(self.looks(progress.STILL_LOOKS - 1))
        self.assertIsNone(self.looks(1, ['[pump] 300 ticks in 5000 ms, longest gap 32 ms']))
        self.assertIn('hangs', self.looks(progress.STILL_LOOKS))


class _Threads(C.Structure):
    _fields_ = [('size', W.DWORD), ('flags', W.DWORD), *((name, W.HWND) for name in ('active', 'focus', 'capture', 'menu', 'move', 'caret')), ('where', W.RECT)]


_gui = desktop.bind(desktop.user32, 'GetGUIThreadInfo', W.BOOL, W.DWORD, C.POINTER(_Threads))
_make = desktop.bind(desktop.user32, 'CreateWindowExW', W.HWND, W.DWORD, W.LPCWSTR, W.LPCWSTR, W.DWORD, C.c_int, C.c_int, C.c_int, C.c_int, W.HWND, W.HANDLE,
                     W.HANDLE, C.c_void_p)
VISIBLE_POPUP, NO_ACTIVATE = 0x90000000, 0x08000000


def window_of_ours(kind='Static'):
    return _make(NO_ACTIVATE, kind, 'a title', VISIBLE_POPUP, 0, 0, 64, 48, None, None, None, None)


def active(window):
    """Whether it is the active window of the thread it belongs to."""
    about = _Threads(C.sizeof(_Threads))
    return bool(_gui(desktop._window_pid(window, None), C.byref(about))) and about.active == window


@unittest.skipUnless(base.STAND_IN, 'needs test-driver-tests.exe')
class GrabTests(base.Folders):
    """The stand-in shows, raises and focuses its window, asks for the front, and has another window close, at its start
    and later."""
    def tearDown(self):
        if guard.alive(self.home):
            runner.stop(self.home, out=self.said.append)
        super().tearDown()

    def played(self, how):
        self.session.command.append(how)
        runner.start(self.session, self.home, out=self.said.append)
        out = []
        runner.send(self.home, ['settle', 'do grab', 'do close-another', 'settle'], everything=True, out=out.append)
        runner.stop(self.home, out=self.said.append)
        self.assertPutBack()
        return out, [line for line in out if line.startswith('[stand-in]')]

    def test_kept_behind(self):
        out, tries = self.played('grab')
        self.assertEqual(tries, ['[stand-in] at the start: active 0', '[stand-in] later: active 0', '[stand-in] another closed: active 0'])
        said = '\n'.join(out)
        self.assertIn('the window was kept from being activated, with another program in front', said)
        self.assertRegex(said, r'and 1 of the game\'s pointers to SetForegroundWindow')
        self.assertIn('the game asked for the front and did not get it', said)

    def test_without_the_mods_help_it_does_come(self):
        _, tries = self.played('bare')
        self.assertEqual(tries, ['[stand-in] at the start: active 31', '[stand-in] later: active 31', '[stand-in] another closed: active 1'],
                         'else the test above shows nothing')


@unittest.skipUnless(base.STAND_IN, 'needs test-driver-tests.exe')
class TheftTests(base.Folders):
    """A real guard and a game that nothing keeps behind. The front is modelled: the game has it once its window is
    active, Windows lets nobody else have it until the game has gone, and then chooses a third window."""
    def setUp(self):
        super().setUp()
        self.owners, self.third = window_of_ours(), window_of_ours()
        self.chosen, self.modelled = self.owners, False
        for name in ('foreground', 'bring_to_front'):
            self.addCleanup(setattr, desktop, name, getattr(desktop, name))
            setattr(desktop, name, getattr(self, name))
        self.session.command.append('bare')
        self.guard = None

    def games(self):
        """The game's window, if it is the one in front."""
        pids = set(run.load(self.home).pids) if self.modelled and run.load(self.home) else set()
        window = next((window for window in desktop.windows(pids) if active(window)), None)
        if window:
            self.chosen = self.third
        return window

    def foreground(self):
        return self.games() or self.chosen

    def bring_to_front(self, window):
        if self.games():
            return False
        self.chosen = window
        return True

    def launch(self):
        run.save(self.session, self.home)
        self.guard = guard.Guard(self.session, self.home, guard.Say(self.home))
        thread = threading.Thread(target=self.guard.go, args=(None,))
        thread.start()
        return thread

    def assertGivenBack(self, thread):
        thread.join()
        said = '\n'.join(runner.said_by_guard(self.home))
        self.assertIn(f'over: {front.STOLEN}', said)
        self.assertRegex(said, r'the window that had it has it again, after \d+ ms')
        self.assertEqual(self.chosen, self.owners)
        self.assertIn('byte for byte', said)
        self.assertPutBack()
        print(next(line for line in said.splitlines() if ' ms' in line))

    def test_at_the_start(self):
        self.modelled = True
        self.assertGivenBack(self.launch())

    def test_in_the_middle(self):
        thread = self.launch()
        while not (self.home / 'seen.json').exists():
            time.sleep(0.01)
        while True:
            try:
                connection = client.Client(run.load(self.home), self.home)
                break
            except client.NotThere:
                time.sleep(0.01)
        with connection:
            self.assertEqual(connection.do('do act')[2], 'done')
            self.modelled = True
            with self.assertRaises(ConnectionError):  # and with that the runner ends
                while True:
                    connection.do('do act')
        self.assertGivenBack(thread)

    def test_no_other_game_is_started(self):
        base.write(self.home / 'characters/claudetest/claudetest.d2s', 'test')
        out, starts = [], []

        def start(session, home, characters, note):
            starts.append(1)
            base.write(Path(home) / 'guard.log', f'22:09:50 over: {front.STOLEN}')
            raise run.Refused('the game did not get as far as listening')
        self.addCleanup(setattr, runner, 'start', runner.start)
        runner.start = start
        paths = [self.home / '0.txt', self.home / '1.txt']
        for path in paths:
            base.write(path, 'start play\ncharacter claudetest\nsettle\n')
        self.assertFalse(lanes.play_in_copies(paths, self.home, game=self.game, characters=self.home / 'characters', out=out.append, make_session=lambda **_: self.session))
        self.assertEqual(len(starts), 1)
        self.assertEqual([line for line in out if line.startswith('not run') and 'so no other is started' in line], out[:2])


@unittest.skipUnless(base.STAND_IN, 'needs test-driver-tests.exe')
class NothingComesTests(base.Folders):
    def test_a_game_without_a_window_is_ended(self):
        base.write(self.game / 'd2rloader/logs/d2rloader.log', 'Phase 12: GameContent')
        self.before = {name: data for name, data in base.files(self.root).items() if not name.startswith('home')}
        self.session.command.append('windowless')
        # The mod listens, for all that: what the runner started goes on, and the guard ends it a second later.
        runner.start(self.session, self.home, out=self.said.append)
        while guard.alive(self.home):
            time.sleep(0.05)
        self.assertIn('over: no window came', '\n'.join(runner.said_by_guard(self.home)))
        self.assertPutBack()

    def test_a_box_is_found(self):
        window_of_ours('#32770')
        self.assertEqual(desktop.boxes({os.getpid()}), ['a title'])


if __name__ == '__main__':
    with open(sys.argv.pop(), 'w', encoding='utf-8') as out:
        sys.stdout = out
        done = unittest.main(testRunner=unittest.TextTestRunner(out), exit=False)
        out.write('ALL PASSED\n' if done.result.wasSuccessful() and done.result.testsRun else 'FAILED\n')
