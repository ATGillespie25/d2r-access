"""The one pool of test games that all checks share: its rules (tools/background_run/turns.py) on a made-up clock, and
several checks at once from processes of their own, each with a build of its own, in games that the stand-in plays. No game
is started, and nothing of the owner's is read.

Usage: game_pool_tests.py <test-driver-tests.exe> [class ...]. ctest runs those with processes by themselves, for time's sake.
"""
import json
import os
from pathlib import Path
import random
import subprocess
import sys
import tempfile
import threading
import time
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import background_run_tests as base  # takes the stand-in from the command line, and puts the runner on the path
import desktop
import lock
import pool
import run as runner
import session as run
import turns
from check_script_tests import HEADER
from warm_copies_tests import Warm

LONG = 'do act\nallow <any>\n'


class World:
    """Checks that play scripts of given lengths in so many games. It asks the table as pool.py does, and looks after every
    game given whether the rules hold."""
    def __init__(self, test, games):
        self.test, self.games, self.now, self.table = test, games, 0, turns.Table()
        self.left, self.playing, self.loaded, self.log = {}, {}, {}, []  # `playing`: {copy: (name, when it ends)}

    def comes(self, name, scripts, caller=None, **wishes):
        self.table.join(turns.Asker(name, caller or name, caller or name, **wishes))
        self.left[name] = list(scripts)
        self.wish(name)
        self.look()

    def wish(self, name):
        asker = self.table.askers[name]
        asker.scripts = asker.starts = len(self.left[name])

    def look(self):
        self.table.begin_alone()
        free = [copy for copy in range(1, self.games + 1) if copy not in self.playing]
        for name, copy in self.table.shared_out(free, {copy: build for copy, build in self.loaded.items() if copy in free}):
            self.start(name, copy)

    def start(self, name, copy):
        asker, others = self.table.askers[name], [each for each in self.table.askers.values() if each.name != name]
        self.test.assertNotIn(copy, self.playing)
        if self.table.held(asker.caller) and not asker.alone:
            self.test.assertFalse([each.name for each in others if each.wants() and not each.alone and not self.table.held(each.caller)], f'{name} has two and they have none')
        if asker.alone or any(each.alone and each.holds for each in others):
            self.test.assertFalse(self.playing, 'alone is alone')
        self.table.give(name, copy)
        self.loaded[copy] = asker.build
        self.playing[copy] = name, self.now + self.left[name].pop(0)
        self.log.append((self.now, name, copy))
        self.wish(name)

    def step(self):
        """Until the next script ends. Whether there was one."""
        if not self.playing:
            return False
        copy = min(self.playing, key=lambda copy: self.playing[copy][1])
        name, self.now = self.playing.pop(copy)
        asker = self.table.askers.get(name)
        if asker:
            self.table.take_back(name, copy)
            if asker.alone and self.left[name]:
                self.start(name, copy)  # Place.keep
            elif not self.left[name] and not asker.holds:
                self.table.leave(name)
        self.look()
        return True

    def dies(self, name):
        for copy in self.table.askers[name].holds:
            del self.playing[copy]
        self.table.leave(name)
        self.look()

    def runs_out(self):
        while self.step():
            pass
        self.test.assertEqual(self.table.askers, {}, 'nobody is left waiting')

    def shares(self):
        out = {}
        for name, _ in self.playing.values():
            out[name] = out.get(name, 0) + 1
        return out


class RuleTests(unittest.TestCase):
    def test_everybody_has_one_before_anybody_has_two_and_the_rest_is_even(self):
        world = World(self, 8)
        world.comes('a', [10] * 40)
        self.assertEqual(world.shares(), {'a': 8})
        world.comes('b', [10] * 40)
        world.comes('c', [10] * 40)
        self.assertEqual(world.table.ahead('c'), 1)
        for _ in range(8):
            world.step()
        self.assertEqual(sorted(world.shares().values()), [2, 3, 3])
        world.runs_out()

    def test_a_newcomer_waits_for_one_script(self):
        world = World(self, 4)
        world.comes('a', [7, 9, 11, 13] * 10)
        world.step()
        came = world.now
        world.comes('b', [1])
        world.runs_out()
        self.assertLessEqual(next(when for when, name, _ in world.log if name == 'b') - came, 13)

    def test_one_short_script_behind_forty_in_one_game(self):
        world = World(self, 1)
        world.comes('many', [10] * 40)
        world.comes('one', [1])
        world.runs_out()
        self.assertEqual([name for _, name, _ in world.log][:3], ['many', 'one', 'many'])

    def test_more_shells_win_nothing(self):
        world = World(self, 4)
        for place in range(3):
            world.comes(f'a{place}', [10] * 20, caller='a')
        world.comes('b', [10] * 20)
        for _ in range(8):
            world.step()
        shares = world.shares()
        self.assertEqual(shares.pop('b'), 2)
        self.assertEqual(sum(shares.values()), 2)
        world.runs_out()

    def test_more_callers_than_games_take_turns(self):
        world = World(self, 2)
        for name in 'abc':
            world.comes(name, [10] * 5)
        world.runs_out()
        order = [name for _, name, _ in world.log][1:12]
        for place in range(len(order) - 2):
            self.assertEqual(len(set(order[place:place + 3])), 3, order)

    def test_a_bound_only_lowers(self):
        world = World(self, 4)
        world.comes('a', [10] * 9, most=2)
        self.assertEqual(world.shares(), {'a': 2})
        world.comes('b', [10] * 9, most=9)
        self.assertEqual(world.shares(), {'a': 2, 'b': 2})

    def test_a_loaded_game_is_kept_between_those_who_have_as_many(self):
        world = World(self, 8)
        for name in 'abc':
            world.comes(name, [10] * 40)
        for _ in range(12):
            world.step()
        starts, had = 0, dict(world.loaded)
        for _ in range(40):
            world.step()
            starts += had != world.loaded
            had = dict(world.loaded)
        self.assertEqual(starts, 0, 'once the shares are even no game changes its build')

    def test_which_copy(self):
        table = turns.Table()
        table.join(turns.Asker('a', 'a', 'new', 'mine', scripts=1, starts=1))
        table.join(turns.Asker('b', 'b', 'theirs', 'other'))
        for copy, (build, folder) in enumerate([('theirs', 'other'), ('idle', 'x'), ('', ''), ('old', 'mine'), ('new', 'mine')], 1):
            table.games[copy] = turns.Game(build, folder, copy)
        loaded = {1: 'theirs', 2: 'idle', 4: 'old', 5: 'new'}
        chosen = []
        for _ in range(5):
            _, copy = table.turn([copy for copy in range(1, 6) if copy not in chosen], loaded)
            chosen.append(copy)
        self.assertEqual(chosen, [5, 4, 3, 2, 1], 'its own build, the old one of its folder, none, one nobody asks for, one somebody does')
        table.askers['a'].starts, table.askers['a'].holds = 0, [9]
        self.assertIsNone(table.turn([1, 2, 3, 4], loaded), 'a start is not worth it')
        table.askers['a'].avoids = [5]
        self.assertIsNone(table.turn([5], loaded))


class AloneTests(unittest.TestCase):
    def test_it_waits_until_the_others_have_ended_a_script_and_holds_newcomers_back(self):
        world = World(self, 4)
        world.comes('a', [10, 11, 12, 13] * 3)
        world.comes('alone', [5, 5], alone=True, most=1)
        self.assertEqual(world.table.ahead('alone'), 1)
        world.comes('b', [1])
        self.assertEqual(world.table.ahead('b'), 1)
        world.runs_out()
        names = [name for _, name, _ in world.log]
        self.assertEqual(names[:6], ['a'] * 4 + ['alone'] * 2)
        self.assertEqual(set(names[6:8]), {'a', 'b'})
        self.assertEqual(next(when for when, name, _ in world.log if name == 'alone'), 13)

    def test_two_of_them_and_the_others_in_between(self):
        world = World(self, 2)
        world.comes('a', [10] * 9)
        world.comes('one', [5, 5], alone=True, most=1)
        world.comes('two', [5, 5], alone=True, most=1)
        self.assertEqual([world.table.ahead(name) for name in ('one', 'two')], [1, 2])
        world.runs_out()
        names = [name for _, name, _ in world.log]
        self.assertEqual(names[:4], ['a', 'a', 'one', 'one'])
        between = names[names.index('one') + 2:names.index('two')]
        self.assertTrue(between and set(between) == {'a'}, names)

    def test_two_of_them_and_nobody_else(self):
        world = World(self, 2)
        world.comes('one', [5, 5], alone=True, most=1)
        world.comes('two', [5, 5], alone=True, most=1)
        world.runs_out()
        self.assertEqual([name for _, name, _ in world.log], ['one', 'one', 'two', 'two'])

    def test_one_that_waited_longer_comes_first(self):
        world = World(self, 1)
        world.comes('a', [10] * 3)
        world.comes('b', [10])
        world.comes('alone', [5], alone=True, most=1)
        world.runs_out()
        self.assertEqual([name for _, name, _ in world.log][:3], ['a', 'b', 'alone'])

    def test_one_that_dies_holds_nobody_up(self):
        for when in ('before its turn', 'in it'):
            world = World(self, 2)
            world.comes('a', [10] * 6)
            world.comes('alone', [5, 5], alone=True, most=1)
            if when == 'in it':
                while 'alone' not in world.shares():
                    world.step()
            world.dies('alone')
            world.runs_out()


class ChanceTests(unittest.TestCase):
    def test_whatever_comes_and_goes_everybody_is_through_in_the_end(self):
        """The rules are looked at after every game given; here come orders that nobody thought of."""
        for seed in range(300):
            with self.subTest(seed):
                chance = random.Random(seed)
                world, names = World(self, chance.randint(1, 8)), iter(range(10 ** 6))
                last = {}
                for _ in range(chance.randint(5, 60)):
                    what = chance.random()
                    if what < 0.35 and len(world.table.askers) < 10:
                        alone = chance.random() < 0.3
                        world.comes(f'n{next(names)}', [chance.randint(1, 30) for _ in range(chance.randint(1, 12))], caller=f'c{chance.randint(1, 6)}',
                                    alone=alone, most=1 if alone else chance.choice((0, 0, 2)))
                    elif what < 0.42 and world.table.askers:
                        world.dies(chance.choice(sorted(world.table.askers)))
                    else:
                        world.step()
                    last = world.table.written()
                self.assertEqual(turns.Table.read(json.loads(json.dumps(last))), world.table, 'and it can be written down')
                world.runs_out()


class LockTests(unittest.TestCase):
    def test_looking_whether_it_is_held_never_takes_it(self):
        """A guard that began while somebody looked found its lock taken, and ended."""
        with tempfile.TemporaryDirectory() as folder:
            self.assertFalse(lock.held(folder, 'x'))
            ours, looking, over = lock.Lock(folder, 'x'), [], []

            def look():
                while not over:
                    lock.held(folder, 'x')
                    looking.append(1)
            threads = [threading.Thread(target=look) for _ in range(4)]
            for thread in threads:
                thread.start()
            while len(looking) < 100:
                time.sleep(0.001)
            try:
                for _ in range(300):
                    self.assertTrue(ours.take())
                    self.assertTrue(lock.held(folder, 'x'))
                    ours.close()
                    ours = lock.Lock(folder, 'x')
            finally:
                over.append(1)
                for thread in threads:
                    thread.join()
                ours.close()


class Together(Warm):
    """Checks from processes of their own, as assistants in several worktrees make them. What each game was given for is
    written into a journal under the table's lock, so its order is the true one."""
    def setUp(self):
        super().setUp()
        self.journal = self.home / 'journal.txt'

    def caller(self, name, *texts, games=2, build=None, **options):
        """A check from the worktree `name`, with a build of its own."""
        stage = self.home / f'stage-{build or name}'
        if not stage.exists():
            self.build(build or name, stage)
        paths = []
        for place, text in enumerate(texts):
            paths.append(self.home / f'{name}-{place}.txt')
            base.write(paths[-1], text)
        code = f'''
import json, sys
sys.argv[1:] = [{str(base.STAND_IN)!r}]
sys.path.insert(0, {str(Path(__file__).parent)!r})
import game_pool_tests as tests
from pathlib import Path
case = tests.Together()
case.game, case.saves, case.home, case.name, case.broken = Path({str(self.game)!r}), Path({str(self.saves)!r}), Path({str(self.home)!r}), {self.name!r}, ()
import copies, lanes, turns, warm
copies.LINKED_FROM, warm.tie = 100, lambda: {self.host.pid}
give = turns.Table.give
def noted(table, name, copy):
    give(table, name, copy)
    if table.real:
        with open({str(self.journal)!r}, 'a') as journal:
            held = {{}}
            for each in table.askers.values():
                held.setdefault(Path(each.caller).name, []).extend(each.holds)
            waiting = [Path(each.caller).name for each in table.askers.values() if each.wants() and not each.alone]
            journal.write(json.dumps([Path(table.askers[name].caller).name, copy, held, waiting]) + '\\n')
turns.Table.give = noted
turns.Table.real = True
share = turns.Table.shared_out
def trial(table, *rest):
    turns.Table.real = False
    try:
        return share(table, *rest)
    finally:
        turns.Table.real = True
turns.Table.shared_out = trial
say = lambda line: print(line, flush=True)
good = lanes.play_in_copies({[str(path) for path in paths]!r}, case.home, characters=case.home / 'characters', build={str(stage)!r}, games={games}, out=say, note=say,
                            root=case.home / 'lanes', make_session=case.session_for, caller={str(self.home / 'worktrees' / name)!r}, **{options!r})
sys.exit(0 if good else 1)
'''
        process = self.helper(code, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        self.addCleanup(process.stdout.close)
        return process

    def through(self, *processes):
        """What each said, all having passed."""
        out = [process.communicate()[0] for process in processes]
        for process, said in zip(processes, out):
            self.assertEqual(process.returncode, 0, said)
        return out

    def given(self):
        return [json.loads(line) for line in self.journal.read_text().splitlines()] if self.journal.exists() else []

    def until(self, there, *processes):
        while not there():
            for process in processes:
                self.assertIsNone(process.poll(), process.poll() is not None and process.stdout.read())
            time.sleep(0.02)

    def assertFair(self, games):
        for who, _, held, waiting in self.given():
            copies = [copy for each in held.values() for copy in each]
            self.assertEqual(len(copies), len(set(copies)))
            if len(held[who]) > 1:  # with two free at once, the other may not have taken its own yet
                without = {each for each in waiting if not held[each]}
                self.assertLessEqual(len(without), games - len(copies), f'{who} got a second one, and nothing is left for {without}: {held}')


@unittest.skipUnless(base.STAND_IN, 'needs test-driver-tests.exe')
class TurnTests(Together):
    def test_three_with_a_build_each_that_come_at_different_moments(self):
        first = self.caller('first', *[HEADER + LONG] * 7, games=3)
        self.until(lambda: len(self.given()) > 2, first)
        second = self.caller('second', *[HEADER + LONG] * 4, games=3)
        self.until(lambda: any(who == 'second' for who, *_ in self.given()), first)
        third = self.caller('third', *[HEADER + LONG] * 2, games=3)
        out = self.through(first, second, third)
        self.assertFair(3)
        self.assertIn('Waiting for a game: nobody ahead, the next free one is ours.\n', out[1])
        order = [who for who, *_ in self.given()]
        self.assertLess(order.index('third'), len(order) - order[::-1].index('first'), 'it did not wait for the first to be through')
        self.assertEqual(self.said_of(runner.status)[-1], 'No other run.')
        while len(self.games()) > pool.KEEP_LOADED:  # the last to leave told the others to end
            time.sleep(0.05)
        self.assertEqual(len(self.games()), pool.KEEP_LOADED, 'two stay for whoever is next')
        for name, build in (('first', b'first'), ('second', b'second'), ('third', b'third')):
            self.assertIn(f'stage-{name}', out[('first', 'second', 'third').index(name)])


@unittest.skipUnless(base.STAND_IN, 'needs test-driver-tests.exe')
class BehindTests(Together):
    def test_one_script_behind_six(self):
        many = self.caller('many', *[HEADER + LONG] * 6, games=1)
        self.until(lambda: len(self.given()) > 1, many)
        before = len(self.given())
        one = self.caller('one', HEADER + LONG, games=1)
        self.through(one)
        self.assertIsNone(many.poll())
        self.through(many)
        self.assertFair(1)
        order = [who for who, *_ in self.given()]
        self.assertEqual(order.count('many'), 6, order)
        self.assertGreaterEqual(order.index('one'), before)
        waited = [who for who, _, _, waiting in self.given()[:order.index('one')] if 'one' in waiting]
        self.assertEqual(waited, [], 'no script began while it was in line')


@unittest.skipUnless(base.STAND_IN, 'needs test-driver-tests.exe')
class LeavingTests(Together):
    def test_one_that_dies_while_it_holds_and_one_that_dies_while_it_waits(self):
        endless = HEADER + 'repeat 99 do act\nallow <any>\n'
        holds = self.caller('holds', endless, games=1)
        self.until(lambda: self.given() and (self.home / 'copy-1/seen.json').exists() and not (self.home / 'copy-1' / 'at-rest').exists(), holds)
        waits = self.caller('waits', HEADER + LONG, games=1)
        self.until(lambda: len(pool.Pool(self.home).askers()) == 2, holds, waits)
        last = self.caller('last', HEADER + LONG, games=1)
        self.until(lambda: len(pool.Pool(self.home).askers()) == 3, holds, waits, last)
        for process in (waits, holds):
            process.kill()
            process.wait()
        self.through(last)
        self.assertEqual([who for who, *_ in self.given()], ['holds', 'last'])
        self.assertEqual(list((self.home / 'pool').glob('*.lock')), [self.home / 'pool/table.lock'], 'nothing of theirs is left')

    def test_the_owner_starts_to_play_in_the_middle(self):
        endless = HEADER + 'repeat 99 do act\nallow <any>\n'
        plays = self.caller('plays', *[endless] * 4, games=2)  # enough work for two games
        self.until(lambda: len(self.given()) == 2 and all((self.home / f'copy-{copy}/seen.json').exists() for copy in (1, 2)), plays)
        waits = self.caller('waits', endless, games=2)
        self.until(lambda: len(pool.Pool(self.home).askers()) == 2, plays, waits)
        owners = subprocess.Popen([self.game / self.name, 'serve', self.home / 'owners.log'], creationflags=subprocess.CREATE_NO_WINDOW,
                                  stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, env=os.environ | {run.VARIABLE: 'd2ra-test/' + '0' * 32})
        try:
            out = [process.communicate()[0] for process in (plays, waits)]
            self.assertIsNone(owners.poll())
            self.assertEqual((plays.returncode, waits.returncode), (1, 1), out)
            for said in out:
                self.assertRegex(said, r'not run \w+-0: (the owner has started Diablo|Diablo is running already|the game is running already)')
            self.assertFalse([pid for pid, path in desktop.programs([self.name]).items() if pid != owners.pid])
        finally:
            owners.kill()
            owners.wait()
        self.assertAllPutBack()

    def test_stop_ends_only_the_checks_from_here(self):
        endless = HEADER + 'repeat 99 do act\nallow <any>\n'
        ours, theirs = self.caller('ours', endless), self.caller('theirs', HEADER + 'repeat 20 do act\nallow <any>\n')
        self.until(lambda: len(self.given()) == 2 and all((self.home / f'copy-{copy}/seen.json').exists() for copy in (1, 2)), ours, theirs)
        said = self.said_of(lambda home, out: runner.stop_checks(home, str(self.home / 'worktrees/ours'), out))
        self.assertIn('The pool still has 1 games loaded', said[-1])
        self.assertIn('not run ours-0: "run.py stop" ended the check', ours.communicate()[0])
        self.through(theirs)


@unittest.skipUnless(base.STAND_IN, 'needs test-driver-tests.exe')
class AloneTogetherTests(Together):
    def test_two_that_want_to_be_alone_and_one_that_does_not(self):
        ordinary = self.caller('ordinary', *[HEADER + LONG] * 6)
        self.until(lambda: len(self.given()) > 1, ordinary)
        one = self.caller('one', *[HEADER + LONG] * 2, alone=True)
        two = self.caller('two', *[HEADER + LONG] * 2, alone=True)
        self.through(ordinary, one, two)
        order = []
        for who, _, held, _ in self.given():
            order.append(who)
            if who != 'ordinary':
                self.assertEqual({name for name, copies in held.items() if copies}, {who}, 'nobody plays beside it')
        first = min(order.index('one'), order.index('two'))
        self.assertEqual(order[first], order[first + 1], 'nobody comes between its scripts')
        last = max(order.index('one'), order.index('two'))
        self.assertIn('ordinary', order[first:last], order)

# Those of the class they build on are run by its own file.
for name in [name for name in dir(Warm) if name.startswith('test_')]:
    setattr(Together, name, None)
del Warm


if __name__ == '__main__':
    unittest.main()
