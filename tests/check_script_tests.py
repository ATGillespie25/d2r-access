"""tools/background_run's check scripts: the format, the verdicts on log text as the game wrote it, getting to where a
script starts, and whole checks against the stand-in of background_run_tests.py.

Usage: check_script_tests.py <test-driver-tests.exe>
"""
import os
from pathlib import Path
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parent))
import background_run_tests as base  # takes the stand-in from the command line, and puts the runner on the path
import check
import desktop
import guard
import lanes
import roster
import script as scripts
import session as run

# From the run of 2026-12-30, 21:49, in the game: the lines after the named command, cut to those of note.
TO_MAIN_MENU = [
    '[test] begins 6 press space',
    '[ui] target="PanelManager" command="UnloadPanel" text="TitleScreenPanel"',
    '[ui] target="PanelManager" command="OpenExclusivePanel" text="MainMenuPanel"',
    '[speech] interrupts: Main menu',
    '[modal] MainMenuLinks: main menu news off',
    '[test] 6 press space: done',
    '[speech] queued: claudetest, Level 5 Paladin',
    '[pump] 32 ticks in 5250 ms, longest gap 266 ms',
]
BELT = [
    '[test] begins 32 do keyboard-repeat',
    '[interaction] HUDPanel -> "Key 1, Empty"',
    '[speech] interrupts: Key 1, Empty',
    '[cursor] order first: Belt -> Belt, stays, read again',
    '[speech] interrupts: Key 1, Empty',
    '[test] 32 do keyboard-repeat: done',
]
HEADER = 'start play\ncharacter claudetest\n'
WANTED = HEADER + 'press space\ninterrupts Main menu\nqueued claudetest, Level <n> Paladin\n'


def verdict(text, lines, answer='done'):
    script = scripts.parse(text, 'it')
    return scripts.judge(script, script.steps[0], lines, answer), script


def told(text, lines, answer='done'):
    found, script = verdict(text, lines, answer)
    return scripts.report(script, script.steps[0], found, lines, answer)


class FormatTests(unittest.TestCase):
    def test_what_varies(self):
        for text, matching, not_matching in (
                ('Life <n>, <n> of <n>', 'Life 100, 93 of 93', 'Life full, 93 of 93'),
                ('<any>, <direction>, <n>', 'Warriv, down left, 7', 'Warriv, here'),
                ('Stash, <Personal|Shared>.', 'Stash, Shared.', 'Stash, Both.'),
                ('Waypoint (1)?', 'Waypoint (1)?', 'Waypoint 1')):
            with self.subTest(text):
                self.assertTrue(scripts.pattern(text).fullmatch(matching))
                self.assertFalse(scripts.pattern(text).fullmatch(not_matching))

    def test_mistakes_are_told_with_their_line(self):
        for text, why in (
                ('start play\ncharacter a\nsettle\nsays <number>', 'line 4: <number>'),
                ('start play\ncharacter a\nwait 3', 'line 3: "wait" is neither'),
                ('start play\ncharacter a\nconsole help', 'line 3: "console" is neither'),  # a script says what it wants, not how
                ('start camp', 'line 1: a script starts at'),
                ('start play\ncharacter a\nhold walk\nsays x\nrelease walk', 'line 4: what is said while a key is held'),
                ('start play\ncharacter a\nhold walk', 'never releases walk'),
                ('start play\ncharacter a\nwalked 5', '"walked" is for while a key is held'),
                ('start play\ncharacter a\nhold up\nsettle\nrelease up', 'line 4: "settle" does not go while up is held'),
                ('start play\ncharacter a\nhold shift\ndo act\nsays x\nrelease shift', 'line 5: what is said while a key is held'),
                ('character a\nsettle', 'where it starts'),
                ('start play\nsettle', 'its character'),
                ('start play\ncharacter ../x\nsettle', 'letters, digits'),
                ('start play\ncharacter a\nsays x', 'line 3: "says" belongs after')):
            with self.subTest(why), self.assertRaisesRegex(scripts.Mistake, why):
                scripts.parse(text, 'it')

    def test_the_scripts_that_come_with_it(self):
        scripted = Path(check.__file__).parent / 'scripts'
        paths = lanes.found([scripted])
        self.assertEqual(len(paths), 3)
        situations = lanes.found([scripted / 'situations'])
        self.assertEqual(lanes.found([scripted, scripted / 'situations']), paths + situations)
        self.assertEqual(len(situations), 7)
        paths += situations
        for path in paths:
            with self.subTest(path.name):
                scripts.parse(path.read_text(encoding='utf-8'), path.stem)


    def test_set_ups(self):
        script = scripts.parse(HEADER + 'given place blood-moor\ngiven clear\ndo act\nmake item gcv ground', 'it')
        self.assertEqual([(step.number, step.command) for step in script.givens], [(3, 'make place blood-moor'), (4, 'make clear')])
        self.assertTrue(script.own_game)
        self.assertTrue(scripts.parse(HEADER + 'make dead', 'it').own_game)
        self.assertEqual(scripts.parse(HEADER + 'console access-skill-text watch', 'it').steps[0].command, 'console access-skill-text watch')
        self.assertTrue(scripts.parse(HEADER + 'repeat 2 make skill-points 1', 'it').own_game)
        self.assertFalse(scripts.parse(HEADER + 'repeat 2 do act', 'it').own_game)
        repeats = [step.repeat for step in scripts.parse(HEADER + 'repeat 3 do act\nrepeat do act until enemies=0', 'it').steps]
        self.assertEqual(repeats, [scripts.Repeat('do act', times=3), scripts.Repeat('do act', until='enemies=0')])
        self.assertEqual(scripts.parse(HEADER + 'quick press down, do act', 'it').steps[0].quick, ['press down', 'do act'])
        for text, why in (
                (HEADER + 'quick press down', '"quick" takes two'),
                (HEADER + 'quick press down, settle', '"quick" takes two'),
                ('start main menu\ncharacter a\ngiven dead\nsettle', 'only "start play"'),
                (HEADER + 'settle\ngiven dead', 'belongs before the first command'),
                (HEADER + 'given silver 5\nsettle', 'no set-up "silver 5"'),
                (HEADER + 'make revealmap', 'no set-up'),
                (HEADER + 'repeat do act', '"repeat" takes'),
                (HEADER + 'repeat 2 until playing=1', 'only do, press, make'),
                (HEADER + 'repeat press down until says Ring', 'words of the status'),
                (HEADER + 'settle\nnever <=it>', '<=it> before any <it:'),
                (HEADER + 'settle\nsays <It:a>', 'is none of')):
            with self.subTest(why), self.assertRaisesRegex(scripts.Mistake, why):
                scripts.parse(text, 'it')


class VerdictTests(unittest.TestCase):
    def test_each_in_any_order(self):
        lines = ['[speech] queued: B', '[speech] queued: A']
        self.assertTrue(verdict(HEADER + 'settle\neach A\neach B', lines)[0].passed)
        self.assertFalse(verdict(HEADER + 'settle\neach A\neach A', lines)[0].passed)
        self.assertFalse(verdict(HEADER + 'settle\neach A', lines)[0].passed, 'the other was not expected')

    def test_what_a_step_keeps_holds_for_a_later_one(self):
        script = scripts.parse(HEADER + 'settle\nsays <taken:Ring|Cap>, <n>\nsettle\nnever <=taken>,\nallow <any>', 'it')
        first = scripts.judge(script, script.steps[0], ['[speech] queued: Cap, 3'], 'done')
        self.assertEqual(first.kept, {'taken': 'Cap'})
        self.assertFalse(scripts.judge(script, script.steps[1], ['[speech] queued: Cap, 2'], 'done', first.kept).passed)
        self.assertTrue(scripts.judge(script, script.steps[1], ['[speech] queued: Ring, 2'], 'done', first.kept).passed)

    def test_pass(self):
        self.assertTrue(verdict(WANTED, TO_MAIN_MENU)[0].passed)
        self.assertTrue(verdict(HEADER + 'press space\nallow <any>\nlog text="MainMenuPanel"\nnever Loading', TO_MAIN_MENU)[0].passed)

    def test_never_is_of_speech_only(self):
        lines = ['[speech] silent, told by a key, window: Character closed', '[speech] queued: Skill Tree']
        script = HEADER + 'press space\nnever closed\nsays Skill Tree'
        self.assertTrue(verdict(script, lines)[0].passed)
        self.assertFalse(verdict(script, lines + ['[speech] queued: Character closed'])[0].passed)

    def test_missing_line(self):
        self.assertEqual(told(WANTED + 'queued Press any key', TO_MAIN_MENU),
                         ['FAILED it: line 3, "press space": something expected did not come', '  expected: queued Press any key',
                          '  came: interrupts Main menu', '  came: queued claudetest, Level 5 Paladin'])
        self.assertIn('  came: [ui] target="PanelManager" command="UnloadPanel" text="TitleScreenPanel"',
                      told(WANTED + 'log text="CharacterCreatePanel"', TO_MAIN_MENU))
        self.assertFalse(verdict(HEADER + 'press space\nqueued Main menu\nallow <any>', TO_MAIN_MENU)[0].passed, 'it interrupted')
        self.assertTrue(verdict(HEADER + 'press space\nsays Main menu\nallow <any>', TO_MAIN_MENU)[0].passed)

    def test_more_than_expected(self):
        self.assertEqual(told(HEADER + 'do keyboard-repeat\ninterrupts Key <n>, Empty', BELT),
                         ['FAILED it: line 3, "do keyboard-repeat": more was said than expected', '  expected: interrupts Key <n>, Empty',
                          '  came: interrupts Key 1, Empty', '  came, not expected: interrupts Key 1, Empty'])
        self.assertTrue(verdict(HEADER + 'do keyboard-repeat\ninterrupts Key 1, Empty\ninterrupts Key 1, Empty', BELT)[0].passed)
        self.assertEqual(told(HEADER + 'settle', BELT[:3])[1:], ['  expected: nothing said', '  came, not expected: interrupts Key 1, Empty'])
        self.assertTrue(verdict('allow Key <n>, Empty\n' + HEADER + 'settle', BELT)[0].passed, 'allowed everywhere')

    def test_news_nobody_asked_for_is_no_fault(self):
        lines = ['[speech] interrupts: Nothing near', '[news] place found after 0 ms', '[speech] queued: Found, Den of Evil']
        found, _ = verdict(HEADER + 'do act\ninterrupts Nothing near', lines)
        self.assertTrue(found.passed)
        self.assertEqual(found.besides, [1])
        self.assertTrue(verdict(HEADER + 'do act\nsays Nothing near\nsays Found, <any>', lines)[0].passed, 'it can still be expected')
        self.assertFalse(verdict(HEADER + 'do act\nsays Nothing near\nnever Found', lines)[0].passed, 'and forbidden')
        self.assertFalse(verdict(HEADER + 'do act', lines)[0].passed, 'the answer to a key is as strict as ever')
        self.assertFalse(verdict(HEADER + 'do act\nsays Nothing near', lines + ['[speech] queued: Again'])[0].passed, 'only the line it is of')

    def test_wrong_order(self):
        text = HEADER + 'press space\nqueued claudetest, Level 5 Paladin\ninterrupts Main menu'
        found, _ = verdict(text, TO_MAIN_MENU)
        self.assertFalse(found.may_yet_pass, 'waiting will not mend it')
        self.assertEqual(told(text, TO_MAIN_MENU)[:2], ['FAILED it: line 3, "press space": the order is wrong', '  expected: interrupts Main menu'])

    def test_a_line_that_must_not_come(self):
        self.assertEqual(told(WANTED + 'never Level', TO_MAIN_MENU)[:2],
                         ['FAILED it: line 3, "press space": something came that must not', '  expected: never Level'])
        self.assertTrue(verdict(WANTED + 'never main menu news', TO_MAIN_MENU)[0].passed, 'the log says it, the mod does not')

    def test_refused_command(self):
        refusal = 'refused: it could reach other players'
        self.assertEqual(told(HEADER + 'press enter', [], refusal),
                         ['FAILED it: line 3, "press enter": the command was not done', '  expected: done', f'  came: {refusal}'])
        self.assertTrue(verdict(HEADER + 'press enter\nanswer refused', [], refusal)[0].passed, 'unless the script expects it')
        self.assertFalse(verdict(HEADER + 'press enter\nanswer refused', [], 'done')[0].passed)

    def test_a_phrase_of_two_lines(self):
        lines = ['[speech] queued: Cracked Javelin', '    Quantity: 68', '[speech] silent, held, readout: more']
        self.assertTrue(verdict(HEADER + 'settle\nqueued Cracked Javelin Quantity: <n>', lines)[0].passed)


class Replay:
    """A mod that answers each command of a list with the lines given for it: (command, lines, answer, earlier)."""
    def __init__(self, test, turns):
        self.test, self.turns, self.left = test, list(turns), []

    def do(self, command):
        self.test.assertTrue(self.turns, f'nothing more was thought of than {command}')
        wanted, *rest = self.turns.pop(0)
        self.test.assertEqual(command, wanted)
        lines, answer, earlier = (rest + [[], 'done', []][len(rest):])
        if isinstance(answer, Exception):
            self.left = lines
            raise answer
        return earlier, lines, answer

    def printed(self):
        pass

    def unread(self):
        return self.left


def settle(*lines, earlier=()):
    return 'settle', list(lines), 'settled', list(earlier)


class PlayTests(unittest.TestCase):
    def play(self, text, turns):
        mod = Replay(self, turns)
        game = check.Game(mod, run.Session())
        out = game.play(scripts.parse(HEADER + text, 'it'))
        self.assertEqual(mod.turns, [], 'every turn was taken')
        return out

    def test_pass_with_what_came_after_the_answer(self):
        self.assertIsNone(self.play('press space\ninterrupts Main menu\nqueued claudetest, Level <n> Paladin',
                                    [('press space', TO_MAIN_MENU[:-2]), settle(earlier=TO_MAIN_MENU[-2:]), settle()]))

    def test_waits_as_long_as_the_mod_goes_on(self):
        text = 'press enter\ninterrupts Loading\nqueued Rogue Encampment'
        self.assertIsNone(self.play(text, [('press enter', []), settle('[speech] interrupts: Loading'),
                                           settle('[speech] queued: Rogue Encampment'), settle()]))
        out = self.play(text, [('press enter', []), settle('[speech] interrupts: Loading'), settle('[pump] 1 ticks in 1 ms, longest gap 1 ms'),
                              status(playing=1)])
        self.assertEqual(out[1:], ['  expected: queued Rogue Encampment', '  came: interrupts Loading'], 'and no longer')

    def test_the_list_that_comes_between_two_commands(self):
        """2026-12-31, 03-leave-game, 1 of 12: only "Main menu" came. The list opens after a settle that heard nothing, so the
        status after it no longer has the game on its way."""
        opened = '[ui] target="PanelManager" command="OpenPanel" text="CharacterSelectPanel"'
        there = status(panels='MainMenuPanel,CharacterSelectPanel')
        self.assertIsNone(self.play('press enter\ninterrupts Main menu\nsays claudetest, Level <n> Paladin',
                                    [('press enter', []), settle('[speech] interrupts: Main menu'), settle(),
                                     status(panels='MainMenuPanel,MainMenuLoadingPanel'), settle(), (*there[:3], [opened]),
                                     settle('[speech] interrupts: claudetest, Level 5 Paladin'), settle()]))

    def test_what_comes_late_is_of_the_step_before(self):
        out = self.play('press tab\ninterrupts Belt\npress up\ninterrupts Bolts',
                        [('press tab', ['[speech] interrupts: Belt']), settle(), ('press up', [], 'done', ['[speech] queued: a tooltip'])])
        self.assertEqual(out[0], 'FAILED it: line 3, "press tab": more was said than expected')
        self.assertIn('  came, not expected: queued a tooltip', out)
        late = self.play('press tab', [('press tab', []), settle(), settle(earlier=['[speech] queued: at the very end'])])
        self.assertIn('  came, not expected: queued at the very end', late)

    def test_a_held_key(self):
        self.assertIsNone(self.play('hold walk\nrelease walk\nqueued stopped\ninterrupts walking',
                                    [('hold walk', []), ('release walk', [], 'done', ['[speech] queued: stopped']),
                                     settle('[speech] interrupts: walking'), settle()]))

    def test_what_comes_while_a_key_is_held(self):
        # Nothing settles meanwhile, and what the action brings is the release's.
        self.assertIsNone(self.play('hold shift\ndo skill-four\nrelease shift\ninterrupts Equipped',
                                    [('hold shift', []), ('do skill-four', []), ('release shift', [], 'done', ['[speech] interrupts: Equipped']), settle(), settle()]))
        # Or that of the command that waits for it.
        walk = 'hold up\nwalked 5\nsays Found, Den\nanswer walked <n> from\nrelease up'
        self.assertIsNone(self.play(walk, [('hold up', []), ('walked 5', ['[speech] queued: Found, Den'], 'walked 5 from 1,1 to 1,6'), ('release up', []), settle(), settle()]))
        out = self.play(walk, [('hold up', []), ('walked 5', ['[speech] queued: Found, Den'], 'stands after 0 from 1,1 to 1,1')])
        self.assertIn('  came: answer stands after 0 from 1,1 to 1,1', out)

    def test_a_typed_text_is_told_to_nobody(self):
        self.assertEqual(scripts.shown('type hunter2'), 'type 7 characters')
        self.assertEqual(scripts.shown('press enter'), 'press enter')
        out = self.play('type hunter2', [('type hunter2', [], 'refused: no text has the keys, after 0 characters')])
        self.assertNotIn('hunter2', ' '.join(out))

    def test_repeat(self):
        def status(words):
            return 'status', [], words, []
        said = ['[speech] interrupts: Dead']
        self.assertIsNone(self.play('repeat 2 do act\nsays Dead',
                                    [('do act', []), settle(), ('do act', []), settle(*said), settle()]))
        self.assertIsNone(self.play('repeat do act until enemies=0\nsays Dead',
                                    [('do act', []), settle(), status('enemies=1'), ('do act', said), settle(), status('enemies=0'), settle()]))
        out = self.play('repeat do act until enemies=0', [('do act', []), settle(), status('enemies=1 dead=1')])
        self.assertEqual(out[0], 'FAILED it: line 3, "repeat do act until enemies=0": the status never said it, in 1 rounds')

    def test_quick(self):
        self.assertIsNone(self.play('quick press down, press up\nsays Two\nsays One',
                                    [('press down', ['[speech] interrupts: Two']), ('press up', ['[speech] interrupts: One']), settle(), settle()]))
        out = self.play('quick press down, press sideways', [('press down', []), ('press sideways', [], 'error: unknown key sideways'), settle()])
        self.assertIn('the command was not done', out[0])

    def test_a_given_waits_for_nothing_said(self):
        mod = Replay(self, [('make dead', [], 'made dead'), ('make clear', [], 'made clear')])
        check.Game(mod, run.Session()).arrange(scripts.parse(HEADER + 'given dead\ngiven clear\nsettle', 'it'))
        self.assertEqual(mod.turns, [])
        mod = Replay(self, [('make dead', [], 'error: dead did not show')])
        with self.assertRaisesRegex(check.NotArranged, 'line 3, "given dead": error: dead did not show'):
            check.Game(mod, run.Session()).arrange(scripts.parse(HEADER + 'given dead\nsettle', 'it'))

    def test_until_under_a_held_key(self):
        def status(words):
            return 'status', [], words, []
        fight = 'hold act\nuntil enemies=0\nsays Pack dead\nrelease act'
        # A round in which nothing is new is a fight that goes on, and the last word may come after the last death.
        self.assertIsNone(self.play(fight, [('hold act', []), ('quiet', []), status('enemies=1'), ('quiet', []), status('enemies=1'), ('quiet', []), status('enemies=0'),
                                            ('quiet', ['[speech] queued: Pack dead']), ('release act', []), settle(), settle()]))
        out = self.play(fight, [('hold act', []), ('quiet', []), status('enemies=1 dead=1')])
        self.assertEqual(out[0], 'FAILED it: line 4, "until enemies=0": the status never said it')

    def test_until_a_status(self):
        def status(playing, *lines):
            return 'status', list(lines), f'playing={playing} loading=0 updates={playing}.0/s focus= panels=', []
        self.assertIsNone(self.play('until playing=1', [settle(), status(0), settle(), status(1), settle()]))
        out = self.play('until playing=1', [settle(), status(0), settle(), status(0)])
        self.assertEqual(out[:2], ['FAILED it: line 3, "until playing=1": the status never said it', '  expected: playing=1'])

    def test_the_game_ends_midway(self):
        out = self.play('press tab\ninterrupts Belt', [('press tab', ['[speech] interrupts: Be'], ConnectionError('the game has gone'))])
        self.assertEqual(out, ['FAILED it: line 3, "press tab": the game has gone', '  expected: interrupts Belt', '  came: interrupts Be'])


def status(playing=0, panels='', focus='', loading=0):
    return 'status', [], f'playing={playing} loading={loading} front=0 focus={focus} panels={panels}', []


TITLE = status(panels='TitleScreenPanel')
MENU = status(panels='MainMenuPanel,CharacterSelectPanel', focus='ListItem0')
LOADING = status(panels='MainMenuPanel,CharacterSelectPanel,LoadScreenPanel')
PLAY = status(playing=1, panels='HUDPanel')
STASH = status(panels='HUDPanel,BankExpansionLayout', focus='grid')


class PlaceTests(base.Folders):
    def reach(self, target, turns):
        mod = Replay(self, turns)
        game = check.Game(mod, self.session)
        self.log.write_bytes(base.logged('d2r-access loaded.', check.TITLE_READY + ' "loaded"'))
        game.reach(target)
        self.assertEqual(mod.turns, [])

    def test_from_the_title_into_the_game(self):
        self.reach('play', [settle(), TITLE, ('press space',), settle(), MENU, ('press enter',), settle(), LOADING, settle(), PLAY])

    def test_shuts_what_is_open(self):
        self.reach('play', [settle(), STASH, ('press escape',), settle(), PLAY])

    def test_says_where_it_is_when_there_is_no_way(self):
        for target, turns, why in (
                ('main menu', [settle(), PLAY], 'in play, and this script starts at the main menu'),
                ('play', [settle(), status(panels='MainMenuPanel,CharacterSelectPanel', focus='TCP')], 'at the main menu, and this script starts in play'),
                ('play', [settle(), STASH, ('press escape',), settle(), STASH], 'with a window open')):
            with self.subTest(why), self.assertRaisesRegex(check.CannotGet, why):
                self.reach(target, turns)

    def test_a_title_that_takes_no_key_yet_is_waited_for(self):
        mod = Replay(self, [settle(), TITLE, settle(), TITLE])
        game, said = check.Game(mod, self.session), []
        ready = iter((False, True))
        game.title_ready = lambda: next(ready)
        self.assertEqual(game.look(said.append)[0], 'title')
        self.assertEqual(said, ['waiting for the title screen'])

    def test_the_title_of_an_earlier_session_is_not_this_one(self):
        game = check.Game(None, self.session)
        self.log.write_bytes(base.logged(check.TITLE_READY + ' "loaded"', 'd2r-access loaded.'))
        self.assertFalse(game.title_ready())


def character_file(name):
    data = bytearray(0x200)
    data[:4] = bytes((0x55, 0xAA, 0x55, 0xAA))
    data[roster.NAME_AT:roster.NAME_AT + len(name)] = name.encode()
    data[roster.CHECKSUM_AT:roster.CHECKSUM_AT + 4] = roster.checksum(data).to_bytes(4, 'little')
    return bytes(data)


class RosterTests(unittest.TestCase):
    def test_a_copy_has_its_own_name_and_a_right_checksum(self):
        copy = roster.renamed(character_file('claudetest'), 'claudetestaa')
        self.assertEqual(copy, character_file('claudetestaa'))
        for bad in (b'text', character_file('a')[:-1] + b'x'):
            with self.assertRaises(ValueError):
                roster.renamed(bad, 'b')

    def test_names(self):
        self.assertEqual(roster.names(['claudetest', 'claudetest', 'abcdefghijklmno']), ['claudetestaa', 'claudetestab', 'abcdefghijklmac'])
        self.assertEqual(roster.names(['a', 'aaa']), ['aab', 'aaaac'], 'none is one that is there')

    def test_build(self):
        with tempfile.TemporaryDirectory() as temporary:
            source, out = Path(temporary) / 'source', Path(temporary) / 'out'
            source.mkdir()
            (source / 'one.d2s').write_bytes(character_file('one'))
            (source / 'one.key').write_text('keys')
            (source / 'stash.d2i').write_text('shared')
            self.assertEqual(roster.build(out, [('one', source), ('one', source)]), ['oneaa', 'oneab'])
            self.assertEqual(sorted(path.name for path in out.iterdir()),
                             ['oneaa.d2s', 'oneaa.key', 'oneab.d2s', 'oneab.key', 'stash.d2i'])
            played = [int.from_bytes((out / name).read_bytes()[roster.PLAYED_AT:][:4], 'little') for name in ('oneaa.d2s', 'oneab.d2s')]
            self.assertEqual(played[1] - played[0], 1, 'the last script is the last played')


PAUSED = status(panels='HUDPanel,PauseLayout', focus='ReturnToGame')


class LeaveTests(unittest.TestCase):
    def test_saves_and_leaves_by_the_games_menu(self):
        loading = status(panels='MainMenuPanel,MainMenuLoadingPanel')
        mod = Replay(self, [settle(), PLAY, ('press escape',), settle(), PAUSED, ('press up',), settle(),
                            status(panels='HUDPanel,PauseLayout', focus='Exit'), ('press enter',), settle(), loading, settle(), MENU])
        check.Game(mod, run.Session()).leave()
        self.assertEqual(mod.turns, [])

    def test_the_list_is_walked_to_the_name_and_read_under_the_known_one(self):
        mod = Replay(self, [settle(), MENU, ('press up', ['[speech] interrupts: claudetestab, Level 5 Paladin']),
                            ('press up',), settle('[speech] interrupts: claudetestaa, Level 5 Paladin'),
                            ('press enter', ['[speech] interrupts: claudetestaa says: hello'])])
        game = check.Game(mod, run.Session())
        game.choose('claudetestaa', 2)
        game.alias = 'claudetestaa', 'claudetest'
        self.assertEqual(game.do('press enter')[1], ['[speech] interrupts: claudetest says: hello'])

    def test_the_list_is_gone_round_again_until_the_game_has_read_the_folder(self):
        def up(name):
            return 'press up', [f'[speech] interrupts: {name}, Level 5 Paladin']
        mod = Replay(self, [settle(), MENU, up('oneaa'), up('oneab'),
                            up('oneab'), settle('[speech] interrupts: oneaa, Level 5 Paladin'),  # read again under the cursor
                            up('oneac'), settle()])
        with mock.patch.object(check.time, 'sleep') as slept:
            check.Game(mod, run.Session()).choose('oneac', 2)
        self.assertEqual(mod.turns, [])
        slept.assert_called_once_with(check.FOLDER_READ_SECONDS)

    def test_a_character_that_never_comes_is_given_up(self):
        turn = [('press up', ['[speech] interrupts: oneaa, Level 5 Paladin'])]
        mod = Replay(self, [settle(), MENU, *turn, *(turn + [settle()]) * (check.MOST_TURNS - 1)])
        with mock.patch.object(check.time, 'sleep'), self.assertRaisesRegex(check.CannotGet, 'never says oneac'):
            check.Game(mod, run.Session()).choose('oneac', 1)
        self.assertEqual(mod.turns, [])


@unittest.skipUnless(base.STAND_IN, 'needs test-driver-tests.exe')
class CheckTests(base.Folders):
    """The stand-in says it is in play, says "act" for the action act, and "something later" after that."""
    ACT = HEADER + 'do act\ninterrupts act\nqueued something later\n'

    def setUp(self):
        super().setUp()
        base.write(self.home / 'characters/claudetest/claudetest.d2s', 'test')
        self.out, self.starts = [], 0

    def tearDown(self):
        if guard.alive(self.home):
            check.runner.stop(self.home, out=self.said.append)
        super().tearDown()

    def play(self, *texts, desktop_kind='own'):
        """In the made-up installation, one game at a time. What was told, without the total."""
        def make(**given):
            self.starts += 'until' in given
            return run.Session(**vars(self.session) | {'token': run.Session().token, 'pids': [], 'made': []} | given)
        self.starts = -1  # one is made only to look whether a game is running
        good = lanes.play_in_copies(self.scripts(*texts), self.home, game=self.game, characters=self.home / 'characters', out=self.out.append, make_session=make, desktop_kind=desktop_kind)
        self.assertRegex(self.out.pop() if good else ' '.join((self.out.pop(-2), self.out.pop())), r'^\d+ scripts? in 0 min \d+ s: \d+ passed')
        return good

    def scripts(self, *texts):
        paths = [self.home / f'{place}.txt' for place in range(len(texts))]
        for path, text in zip(paths, texts):
            base.write(path, text)
        return paths

    def test_passes_in_one_game_and_puts_it_back(self):
        self.assertTrue(self.play(self.ACT, self.ACT))
        self.assertEqual(self.out, ['passed 0', 'passed 1'])
        self.assertEqual(self.starts, 1)
        self.assertPutBack()

    def test_a_failure_does_not_reach_the_next_script(self):
        texts = (self.ACT + 'queued nothing of the sort\n', HEADER + 'do nothing-such\n', HEADER + 'do act\ninterrupts act\n',
                 self.ACT.replace('play', 'main menu'), self.ACT.replace('claudetest', 'nobody'), 'nonsense', self.ACT)
        self.assertFalse(self.play(*texts))
        self.assertEqual([line for line in self.out if not line.startswith(' ')], [
            'FAILED 0: line 3, "do act": something expected did not come',
            'FAILED 1: line 3, "do nothing-such": the command was not done',
            'FAILED 2: line 3, "do act": more was said than expected',
            'not run 3: the game is in play, and this script starts at the main menu',
            f'not run 4: there is no nobody.d2s in {self.home / "characters" / "nobody"}',
            'FAILED 5: line 1: "nonsense" is neither a command nor an expectation',
            'passed 6'])
        self.assertIn('  came, not expected: queued something later', self.out)
        self.assertPutBack()

    def test_in_a_run_that_is_there(self):
        check.runner.start(self.session, self.home)
        base.write(self.session.folders()['saves'] / 'claudetest.d2s', 'test')
        paths = self.scripts(self.ACT + 'queued nothing of the sort\n', self.ACT)
        self.assertFalse(lanes.play_here(paths[:1], self.home, self.out.append, self.said.append))
        self.assertTrue(lanes.play_here(paths[1:], self.home, self.out.append, self.said.append))
        self.assertEqual(self.out[-2], 'passed 1')
        self.assertTrue(guard.alive(self.home), 'a run it did not start goes on')
        check.runner.stop(self.home, out=self.said.append)
        self.assertPutBack()

    def test_set_ups(self):
        given = HEADER + 'given clear\ndo act\ninterrupts act\nqueued something later\n'
        texts = (given, given, HEADER + 'given dead\ndo act\n', HEADER + 'make dead\n', self.ACT)
        self.assertFalse(self.play(*texts))
        self.assertEqual([line for line in self.out if not line.startswith(' ')], [
            'passed 0', 'passed 1',
            'not run 2: the situation did not come about: line 3, "given dead": error: dead did not show; before 0, now 0',
            'FAILED 3: line 3, "make dead": the command was not done', 'passed 4'])
        self.assertEqual(self.starts, 5, 'a script with set-ups shares its game with no other')
        self.assertPutBack()

    def test_the_game_ends_midway(self):
        real = check.Game.do

        def do(game, command):
            if command == 'do act':
                desktop.ask_to_close(desktop.main_window(set(run.load(self.home).pids)))
                while desktop.family(game.session.pids or run.load(self.home).pids, game.session.names):
                    check.time.sleep(0.05)
            return real(game, command)
        check.Game.do = do
        self.addCleanup(setattr, check.Game, 'do', real)
        self.assertFalse(self.play(self.ACT, desktop_kind='shared'))  # where this thread finds its window
        self.assertTrue(self.out[0].startswith('FAILED 0: line 3, "do act": '), self.out)
        self.assertPutBack()


if __name__ == '__main__':
    unittest.main()
