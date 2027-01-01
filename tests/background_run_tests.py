"""tools/background_run on made-up folders, with a stand-in for the game: test-driver-tests, which holds the mod's real
driver and pipe. No game is started, and nothing of the owner's is read.

Usage: background_run_tests.py <test-driver-tests.exe>
"""
import ast
import contextlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import threading
import time
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools' / 'background_run'))
import audio
import client
import desktop
import guard
import own_desktop
from log_tail import Added, LogTail
from pace import Pace
import run as runner
import session as run

STAND_IN = Path(sys.argv.pop(1)).resolve() if len(sys.argv) > 1 else None
SILENCE = '''
import io, time, wave, winsound
data = io.BytesIO()
with wave.open(data, 'wb') as sound:
    sound.setnchannels(1); sound.setsampwidth(2); sound.setframerate(8000); sound.writeframes(bytes(16000))
print('playing', flush=True)
for _ in range(600): winsound.PlaySound(data.getvalue(), winsound.SND_MEMORY)
'''


def write(path, text):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding='utf-8')


def files(root):
    return {str(path.relative_to(root)): path.read_bytes() for path in root.rglob('*') if path.is_file() and path.suffix not in ('.log', '.lock')}  # a lock that is held can't be read


class Folders(unittest.TestCase):
    def setUp(self):
        self.root = Path(tempfile.mkdtemp(prefix='d2r-access-run-'))
        self.game, self.saves, self.home = (self.root / name for name in ('game', 'saves', 'home'))
        self.home.mkdir()
        write(self.game / 'd2rloader/plugins/d2rl-d2r-access.dll', '')
        (self.game / 'd2rloader/plugins/d2rl-d2r-access.dll').write_bytes(b'xx' + run.VARIABLE.encode('utf-16-le') + b'xx')
        write(self.game / 'd2rloader/plugins/d2r-access/settings.txt', 'speech=1')
        write(self.game / 'd2rloader/plugins/d2r-access/explored/map', 'map')
        write(self.game / 'd2rloader/plugins/d2r-access/D2R.text.bin', 'code')
        write(self.game / 'd2rloader/config/d2rloader.toml', 'a=1')
        write(self.game / 'd2rloader/config/state.json', 'private')
        write(self.game / 'd2rloader/logs/d2r-access.log', '[2025-01-01 00:00:00.000] [INFO] [Plugin:d2r-access] [speech] interrupts: long ago\n')
        write(self.saves / 'Settings.json', '{"VSync": 1, "Window Mode": 1}')
        write(self.saves / 'Hero.d2s', 'hero')
        self.before = files(self.root)
        self.log = self.game / 'd2rloader/logs/d2r-access.log'
        # Under a name of its own: ctest may be running the same program as another test.
        name = f'd2r-stand-in-{os.getpid()}.exe'
        self.session = run.Session(game=str(self.game), saves=str(self.saves), names=[name], command=[str(self.home / name), 'serve', str(self.log)])
        if STAND_IN:
            shutil.copy2(STAND_IN, self.home / name)
        self.said = []

    def tearDown(self):
        shutil.rmtree(self.root, ignore_errors=True)

    def helper(self, *arguments, **options):
        """A Python of the test's own that is ended with it, and holds nothing of ctest's open."""
        process = subprocess.Popen([sys.executable, '-B', '-c', *arguments], creationflags=subprocess.CREATE_NO_WINDOW, **{'stdout': subprocess.DEVNULL, 'stderr': subprocess.DEVNULL} | options)
        self.addCleanup(process.wait)
        self.addCleanup(process.kill)
        return process

    def assertPutBack(self):
        left = {name: data for name, data in files(self.root).items() if not name.startswith('home')}
        self.assertEqual(left, self.before)
        self.assertFalse((self.saves / 'mods').exists())
        self.assertFalse((self.game / 'mods').exists())
        self.assertIsNone(run.load(self.home))


class SessionTests(Folders):
    def test_makes_and_takes_away(self):
        characters = self.root / 'home' / 'characters'
        write(characters / 'claudetest.d2s', 'test')
        run.prepare(self.session, self.home, characters)
        made = self.session.folders()
        self.assertEqual(json.loads((made['mod'] / 'd2ra-test.mpq/modinfo.json').read_text()), {'name': 'd2ra-test', 'savepath': 'd2ra-test/'})
        self.assertEqual((made['saves'] / 'claudetest.d2s').read_text(), 'test')
        self.assertEqual(json.loads((made['saves'] / 'Settings.json').read_text()), {'Window Mode': 1} | run.GAME_SETTINGS)
        self.assertFalse((made['saves'] / 'Hero.d2s').exists(), "the owner's characters stay out of it")
        self.assertEqual((made['data'] / 'settings.txt').read_text(), 'speech=1')
        # What the game and the loader do meanwhile.
        write(made['saves'] / 'claudetest.d2s', 'played')
        write(made['data'] / 'explored/x', 'x')
        write(self.session.backups / 'claudetest.d2s', 'copy')
        self.assertEqual(run.undo(self.session, self.home, self.said.append), [])
        run.forget(self.home)
        self.assertPutBack()

    def test_neither_dumps_nor_private_files_are_copied(self):
        run.prepare(self.session, self.home)
        names = {path.name for path in (self.home / 'before').rglob('*')}
        self.assertIn('d2rloader.toml', names)
        self.assertIn('map', names)
        self.assertFalse(names & {'state.json', 'D2R.text.bin'})

    def test_backups_and_folders_that_were_there_stay(self):
        write(self.session.backups / 'old', 'old')
        write(self.saves / 'D2RLoader Backups/other/x', 'x')
        (self.game / 'mods').mkdir()
        run.prepare(self.session, self.home)
        run.undo(self.session, self.home, self.said.append)
        self.assertTrue((self.session.backups / 'old').exists())
        self.assertTrue((self.saves / 'D2RLoader Backups/other/x').exists())
        self.assertTrue((self.game / 'mods').exists())

    def test_only_the_tests_own_backups_go(self):
        write(self.saves / 'D2RLoader Backups/other/x', 'x')
        run.prepare(self.session, self.home)
        write(self.session.backups / 'new', 'new')
        run.undo(self.session, self.home, self.said.append)
        self.assertFalse(self.session.backups.exists())
        self.assertTrue((self.saves / 'D2RLoader Backups/other/x').exists())

    def test_a_folder_without_the_mark_is_left(self):
        run.prepare(self.session, self.home)
        (self.session.folders()['mod'] / run.MARK).unlink()
        with self.assertRaises(run.Refused):
            run.undo(self.session, self.home, self.said.append)
        self.assertTrue(self.session.folders()['mod'].exists())

    def test_a_folder_that_leads_elsewhere_is_left(self):
        run.prepare(self.session, self.home)
        folder, elsewhere = self.session.folders()['saves'], self.root / 'elsewhere'
        shutil.move(folder, elsewhere)
        subprocess.run(['cmd', '/c', 'mklink', '/J', str(folder), str(elsewhere)], check=True, stdout=subprocess.DEVNULL, creationflags=subprocess.CREATE_NO_WINDOW)
        with self.assertRaises(run.Refused):
            run.undo(self.session, self.home, self.said.append)
        self.assertTrue((elsewhere / run.MARK).exists())
        folder.rmdir()

    def test_a_change_to_the_owners_files_is_told_and_the_copies_stay(self):
        run.prepare(self.session, self.home)
        write(self.saves / 'Hero.d2s', 'spoiled')
        write(self.saves / 'New.d2s', 'new')
        self.assertEqual(run.undo(self.session, self.home, self.said.append), ['saves: Hero.d2s', 'saves: New.d2s'])
        self.assertEqual((self.home / 'before/saves/Hero.d2s').read_text(), 'hero')
        self.assertEqual((self.saves / 'Hero.d2s').read_text(), 'spoiled', 'nothing is put back unasked')
        run.keep_copies(self.session, self.home)
        self.assertEqual([path.read_text() for path in self.home.glob('before-*/saves/Hero.d2s')], ['hero'], 'the next run keeps them too')

    def test_does_not_start(self):
        self.session.command[0] = sys.executable
        run.check(self.session, {})
        with self.assertRaisesRegex(run.GameRunning, 'running'):
            run.check(self.session, {4: None})
        for key, folder in self.session.folders().items():
            with self.subTest(key):
                folder.mkdir(parents=True)
                with self.assertRaisesRegex(run.Refused, 'there already'):
                    run.check(self.session, {})
                folder.rmdir()
        (self.game / 'd2rloader/plugins/d2rl-d2r-access.dll').write_bytes(b'an older build')
        with self.assertRaisesRegex(run.Refused, 'no test mode'):
            run.check(self.session, {})


class LogTests(Folders):
    def test_follows_a_log_that_starts_afresh(self):
        tail = LogTail(self.log)
        self.assertEqual(tail.lines(), [])
        with open(self.log, 'ab') as log:
            log.write('[x] [Plugin:d2r-access] [speech] queued: Déjà\r\n[x] [Loader] other\r\n[x] [Plugin:d2r-access] ha'.encode())
        self.assertEqual(tail.lines(), ['[speech] queued: Déjà'])
        place = tail.place()
        with open(self.log, 'ab') as log:
            log.write(b'lf\r\n')
        self.assertEqual(tail.lines(), ['half'])
        self.assertEqual(LogTail(self.log, **place).lines(), ['half'], 'another reader goes on where the first was')
        with open(self.log, 'ab') as log:
            log.write(b'[x] [Plugin:d2r-access] [speech] queued: two\nlines\r\n[x] [Plugin:d2r-access] next\r\n')
        self.assertEqual(tail.line(), '[speech] queued: two')
        self.assertEqual(LogTail(self.log, **tail.place()).lines(), ['    lines', 'next'], 'a line not given out yet is still to be read')
        self.assertTrue(client.worth_reading('    lines'), 'a text of two lines is read to its end')
        self.assertEqual(tail.lines(), ['    lines', 'next'])
        self.log.write_bytes(b'[2026-01-01 00:00:00.000] [INFO] [Plugin:d2r-access] ' + b'n' * 4000 + b'\n')  # longer than the old one was
        self.assertEqual([line[0] for line in tail.lines()], ['n'], 'a new log is read from its start')
        self.assertEqual(tail.beginning()['offset'], 0)


class SayTests(Folders):
    def test_no_line_is_lost_between_threads(self):
        """Without the lock 25 of 1500 were (2026-12-31)."""
        say = guard.Say(self.home)
        threads = [threading.Thread(target=lambda name=name: [say(f'{name} {place}') for place in range(500)]) for name in 'abc']
        for thread in threads:
            thread.start()
        for thread in threads:
            thread.join()
        self.assertEqual(len(set(line.split(' ', 1)[1] for line in runner.said_by_guard(self.home))), 1500)


def logged(*texts):
    return ''.join(f'[2026-12-30 21:15:02.{place:03}] [INFO] [Plugin:d2r-access] {text}\r\n' for place, text in enumerate(texts)).encode()


class Scripted(client.Client):
    """The runner's end with a mod that writes a given piece of log to each command, all of it before it answers."""
    def __init__(self, log, seen, pieces, number):
        self.path, self.pieces, self.number = log, pieces, number
        self.follow(log, seen)

    def ask(self, command):
        with open(self.path, 'ab') as log:
            log.write(self.pieces.pop(0))
        self.number += 1
        return self.number, 'done'


class EveryLineOnceTests(Folders):
    # As the first live run logged it: what the key did stands after the line that ends the command, and both came in
    # one write.
    PIECES = [
        ['[test] begins 11 press tab', '[test] 11 press tab: done', '[cursor] order next list: ListItem0 -> TCP',
         '[speech] interrupts: Multiplayer, button'],
        ['[pump] 34 ticks in 5063 ms, longest gap 266 ms', '[test] begins 12 settle', '[speech] queued: Ladder', '[test] 12 settle: settled'],
        ['[test] begins 13 press left', '[cursor] order previous list: TCP -> ListItem0', '[test] 13 press left: done', '[speech] interrupts: Hero'],
    ]

    def setUp(self):
        super().setUp()
        self.log.write_bytes(logged('d2r-access loaded.'))
        self.seen = self.home / 'seen.json'
        self.seen.write_text(json.dumps({'offset': 0, 'head': ''}), encoding='utf-8')
        self.addCleanup(setattr, client, 'Client', client.Client)
        self.addCleanup(setattr, guard, 'alive', guard.alive)
        guard.alive = lambda home: True
        run.save(self.session, self.home)

    def send(self, commands, number, everything=True, pieces=None):
        out, pieces = [], [logged(*piece) for piece in pieces or self.PIECES[number - 10:][:len(commands)]]
        client.Client = lambda session, home: contextlib.nullcontext(Scripted(self.log, self.seen, pieces, number))
        runner.send(self.home, commands, everything, out.append)
        return out

    def everything(self):
        return ['d2r-access loaded.'] + [line for piece in self.PIECES for line in piece]

    def test_with_the_loaders_own_log(self):
        self.session.loader_log.write_text('before\n')
        self.assertEqual(Added(self.home / 'none').lines(), [])
        added = Added(self.session.loader_log)
        with open(self.session.loader_log, 'ab') as log:
            log.write(b'[a] whole\r\nha')
            log.flush()
            self.assertEqual(added.lines(), ['[a] whole'])
            log.write(b'lf\n')
        self.assertEqual(added.lines(), ['half'], 'a line comes once it is whole')
        self.assertEqual(added.lines(), [])

        def write_too(line):
            out.append(line)
            if line == '> press tab':
                with open(self.session.loader_log, 'ab') as log:
                    log.write(b'Unknown cheat\n')
        out, pieces = [], [logged(*piece) for piece in self.PIECES[:1]]
        client.Client = lambda session, home: contextlib.nullcontext(Scripted(self.log, self.seen, pieces, 10))
        runner.send(self.home, ['press tab'], True, write_too, loader=True)
        self.assertEqual([line for line in out if line.startswith('|')], ['| Unknown cheat'])

    def test_in_one_send(self):
        out = self.send(['press tab', 'settle', 'press left'], 10)
        self.assertEqual([line for line in out if line[0] not in '>='], self.everything(), 'every line, once and in order')
        at = out.index
        self.assertTrue(at('> press tab') < at('[speech] interrupts: Multiplayer, button') < at('> settle') < at('[speech] queued: Ladder')
                        < at('> press left') < at('[speech] interrupts: Hero'), out)

    def test_across_sends(self):
        out = [self.send([command], 10 + place) for place, command in enumerate(['press tab', 'settle', 'press left'])]
        self.assertEqual([line for part in out for line in part if line[0] not in '>='], self.everything(), 'every line, once and in order')
        self.assertIn('[speech] interrupts: Multiplayer, button', out[0], 'also what comes after the answer in the same write')
        self.assertEqual(out[1][:3], ['> still of press tab', '[pump] 34 ticks in 5063 ms, longest gap 266 ms', '> settle'])

    def test_speech_alone(self):
        self.assertEqual(self.send(['press tab', 'settle'], 10, everything=False),
                         ['> press tab', '= done', '[speech] interrupts: Multiplayer, button', '> settle', '[speech] queued: Ladder', '= done'])

    def test_a_line_that_comes_while_nobody_reads(self):
        self.send(['press tab'], 10)
        with open(self.log, 'ab') as log:
            log.write(logged('[speech] interrupts: a tooltip'))
        self.assertEqual(self.send(['settle'], 11, everything=False)[:3], ['> still of press tab', '[speech] interrupts: a tooltip', '> settle'])

    def test_the_log_lost_the_beginning(self):
        out = self.send(['press tab'], 10, pieces=[['[speech] interrupts: Multiplayer, button', '[test] 11 press tab: done']])
        self.assertIn('[speech] interrupts: Multiplayer, button', out)

    def test_the_game_goes_in_the_middle(self):
        out, pieces = [], [logged('[test] begins 11 press tab', '[speech] interrupts: last words')]

        class Gone(Scripted):
            def ask(self, command):
                super().ask(command)
                raise ConnectionError('the game has gone')
        client.Client = lambda session, home: contextlib.nullcontext(Gone(self.log, self.seen, pieces, 10))
        with self.assertRaises(ConnectionError):
            runner.send(self.home, ['press tab'], out=out.append)
        self.assertEqual(out, ['[speech] interrupts: last words'])


@unittest.skipUnless(STAND_IN, 'needs test-driver-tests.exe')
class RunTests(Folders):
    def tearDown(self):
        if guard.alive(self.home):
            runner.stop(self.home)
        super().tearDown()

    def guard_says(self):
        return '\n'.join(runner.said_by_guard(self.home))

    def wait_for_guard(self):
        while guard.alive(self.home):
            time.sleep(0.05)

    def wait_for_desktop_to_go(self):
        """It goes with the run, when the last program on it has ended: a moment after the guard lets go of its lock, and
        nothing signals it. One that stays runs into ctest's limit."""
        while own_desktop.exists(self.session.desktop):
            time.sleep(0.05)

    def test_a_whole_run(self):
        front = desktop.foreground()
        runner.start(self.session, self.home, out=self.said.append)
        self.assertTrue((self.saves / 'mods/d2ra-test').exists())
        with self.assertRaisesRegex(run.Refused, 'under way'):
            runner.start(self.session, self.home, out=self.said.append)
        out = []
        self.assertTrue(runner.send(self.home, ['do act', 'settle'], out=out.append))
        self.assertEqual([line for line in out if not line.startswith('[test]')],
                         ['> from the start', '[speech] interrupts: Title Screen', '> do act', '[speech] interrupts: act', '= done',
                          '> settle', '[speech] queued: something later', '= settled'])
        out.clear()
        self.assertFalse(runner.send(self.home, ['do nothing-such', 'press left'], out=out.append))
        self.assertEqual(out, ['> do nothing-such', '= error: no action has that name', '> press left', '= done'], 'nothing is said twice')
        # What the mod says once the runner has gone is the next one's to print.
        self.assertTrue(runner.send(self.home, ['do act'], out=out.append))
        time.sleep(1)
        out.clear()
        self.assertTrue(runner.send(self.home, ['press left'], out=out.append))
        self.assertEqual(out, ['> still of do act', '[speech] queued: something later', '> press left', '= done'])
        # The stand-in never comes to the front. Somebody at the computer may have changed windows meanwhile.
        self.assertNotIn(desktop.window_pid(desktop.foreground()), run.load(self.home).pids, f'in front before: {front}')
        runner.stop(self.home)
        self.assertIn('everything is put back', self.guard_says())
        self.assertPutBack()

    def test_waits_for_whoever_has_the_pipe(self):
        """The mod takes a moment to let go of the last client, and refuses the next one until then (2026-12-31)."""
        runner.start(self.session, self.home, out=self.said.append)
        out = []
        with client.patient(run.load(self.home), self.home, lambda: True):
            with self.assertRaises(client.Busy):
                client.Client(run.load(self.home), self.home)
            sending = threading.Thread(target=lambda: out.append(runner.send(self.home, ['do act'], out=self.said.append)))
            sending.start()
            time.sleep(0.2)
            self.assertTrue(sending.is_alive())
        sending.join()
        self.assertEqual(out, [True])
        runner.stop(self.home, out=self.said.append)

    def test_on_a_desktop_of_its_own(self):
        self.session.desktop = own_desktop.PREFIX + f'test-{os.getpid()}'
        self.session.command.append('grab')  # which the stand-in does nowhere else
        runner.start(self.session, self.home, out=self.said.append)
        self.assertEqual(self.said, ['Starting Diablo II: Resurrected now, on a desktop of its own.'])
        self.assertTrue(own_desktop.exists(self.session.desktop))
        self.assertEqual(own_desktop.here(), 'Default')
        pids = set(run.load(self.home).pids)
        self.assertFalse(desktop.windows(pids), 'no window where the owner is')
        while 'put behind the others: True' not in self.guard_says():  # and one that the guard finds where it is
            self.assertTrue(guard.alive(self.home), self.guard_says())
            time.sleep(0.05)
        self.assertTrue(runner.send(self.home, ['do act', 'press left', 'settle'], out=self.said.append))
        self.assertIn('[speech] interrupts: act', self.said)
        runner.stop(self.home, out=self.said.append)
        self.assertNotIn('did not end by itself', self.guard_says())  # so it got the message that asks it to
        self.assertPutBack()
        self.wait_for_desktop_to_go()

    def test_restore_on_a_desktop_of_its_own(self):
        self.session.desktop = own_desktop.PREFIX + f'test-{os.getpid()}'
        runner.start(self.session, self.home, out=self.said.append)
        guards = [pid for pid, parent, name in desktop.processes() if parent == os.getpid() and name.lower().startswith('python')]
        self.assertEqual(len(guards), 1)
        desktop.terminate(guards[0])
        self.wait_for_guard()
        restorer = self.helper(f'import sys; from pathlib import Path; sys.path.insert(0, {str(Path(runner.__file__).parent)!r}); import run; run.restore(Path({str(self.home)!r}))')
        restorer.wait()
        self.assertNotIn('did not end by itself', self.guard_says())
        self.assertPutBack()
        self.wait_for_desktop_to_go()

    def test_outlives_the_runner_and_ends_with_the_process_it_was_for(self):
        host = self.helper('import time; time.sleep(600)')
        self.session.until = host.pid
        starter = f'''
import json, sys
sys.path.insert(0, {str(Path(runner.__file__).parent)!r})
import run, session
run.start(session.Session(**json.loads(sys.argv[1])), {str(self.home)!r})
print('started', flush=True)
import time; time.sleep(600)
'''
        killed = self.helper(starter, json.dumps(vars(self.session)), stdout=subprocess.PIPE, text=True)
        self.addCleanup(killed.stdout.close)
        self.assertIn('Starting Diablo II', killed.stdout.readline(), 'told before the game is there')
        self.assertEqual(killed.stdout.readline(), 'started\n')
        killed.kill()
        killed.wait()
        self.assertTrue(guard.alive(self.home))
        self.assertTrue(runner.send(self.home, ['status'], out=self.said.append))
        host.kill()
        host.wait()
        self.wait_for_guard()
        self.assertIn('has ended', self.guard_says())
        self.assertPutBack()

    def test_restore_after_a_guard_that_was_killed(self):
        runner.start(self.session, self.home, out=self.said.append)
        guards = [pid for pid, parent, name in desktop.processes() if parent == os.getpid() and name.lower().startswith('python')]
        self.assertEqual(len(guards), 1)
        desktop.terminate(guards[0])
        self.wait_for_guard()
        self.assertTrue(desktop.family(self.session.pids or run.load(self.home).pids, self.session.names), 'the game runs on')
        with self.assertRaisesRegex(run.Refused, 'restore'):
            runner.stop(self.home)
        with self.assertRaisesRegex(run.Refused, 'not put back'):
            runner.start(self.session, self.home, out=self.said.append)
        runner.restore(self.home)
        self.assertPutBack()
        self.assertFalse(guard.alive(self.home))

    def test_a_mod_without_test_mode_is_closed_at_once(self):
        self.session.command.append('plain')
        with self.assertRaisesRegex(run.Refused, 'without test mode'):
            runner.start(self.session, self.home, out=self.said.append)
        self.assertPutBack()

    def test_a_game_that_ends_by_itself(self):
        runner.start(self.session, self.home, out=self.said.append)
        pids = run.load(self.home).pids
        desktop.ask_to_close(desktop.main_window(set(pids)))
        self.wait_for_guard()
        self.assertIn('ended by itself', self.guard_says())
        self.assertPutBack()


class PaceTests(unittest.TestCase):
    def test_a_change_is_told_with_what_it_may_hang_on(self):
        class Shown:
            state = None
        said, display = [], Shown()
        pace = Pace(said.append, display, lambda: 1_920_500)
        pace.look()
        self.assertEqual(said, [], 'nothing is known yet')
        display.state = 'off'
        pace.look()
        pace.look()
        self.assertEqual(said, ['the display is off, and the last key or mouse was 1920 s ago'])
        for line in ('[pump] 34 ticks in 5063 ms, longest gap 266 ms', '[speech] queued: [pump] 1 ticks in 1 ms, longest gap 1 ms', '[pump] 40 ticks in 5063 ms, longest gap 266 ms'):
            pace.line(line)
        self.assertEqual(said[1:], ['the game makes 6.7 updates a second, 266 ms at the longest between two; the display is off, and the last key or mouse was 1920 s ago'])
        display.state = 'on'
        pace.look()
        pace.line('[pump] 301 ticks in 5015 ms, longest gap 31 ms')
        self.assertEqual(len(said), 4)
        self.assertTrue(said[3].startswith('the game makes 60.0 updates a second') and 'the display is on' in said[3])

    def test_windows_tells_of_the_display(self):
        display = desktop.Display()
        try:
            for _ in range(100):
                if display.state:
                    break
                time.sleep(0.05)
            self.assertIn(display.state, ('on', 'off', 'dimmed'))
        finally:
            display.close()


class NoWindowTests(unittest.TestCase):
    def test_no_program_is_started_with_a_console_window(self):
        """On 2026-12-30 the stand-in's console windows took the focus from the owner, who was working."""
        here = Path(__file__).resolve().parent
        for source in (Path(__file__), here / 'check_script_tests.py', here / 'background_front_tests.py', here / 'test_copies_tests.py', here / 'warm_copies_tests.py', here / 'game_pool_tests.py', *(here.parent / 'tools/background_run').glob('*.py')):
            for call in ast.walk(ast.parse(source.read_text(encoding='utf-8'))):
                if isinstance(call, ast.Call) and isinstance(call.func, ast.Attribute) and ast.unparse(call.func.value) == 'subprocess' \
                        and call.func.attr in ('Popen', 'run', 'call', 'check_call', 'check_output'):
                    self.assertIn('creationflags', [option.arg for option in call.keywords], f'{source.name}:{call.lineno}')


class SoundTests(unittest.TestCase):
    def test_mutes_one_program_and_gives_it_back_after_its_end(self):
        player = subprocess.Popen([sys.executable, '-c', SILENCE], stdout=subprocess.PIPE, text=True, creationflags=subprocess.CREATE_NO_WINDOW)
        try:
            player.stdout.readline()
            mute, owed = audio.Mute(), []
            for _ in range(100):  # the session appears a moment after the first sound; none at all without a sound card
                if mute.silence({player.pid}, lambda: owed.append(1)):
                    break
                time.sleep(0.05)
            if not mute.held:
                self.skipTest('this computer opened no sound session')
            self.assertTrue(owed)
            self.assertTrue(all(audio.muted(volume) for volume in mute.held.values()))
            self.assertEqual(mute.silence({player.pid}), 0, 'once is enough')
        finally:
            player.kill()
            player.wait()
            player.stdout.close()
        self.assertTrue(mute.give_back())
        self.assertFalse(any(audio.muted(volume) for volume in mute.held.values()))


if __name__ == '__main__':
    unittest.main()
