"""How many games the pool brings up and how many it leaves loaded (tools/background_run: Queue.wishes in sharing.py, and
pool.py), with whether everybody still gets a fair turn. Whole checks are played on a made-up clock through the real table
on disk, the real Queue and the real Place; only the copies are made up. No game or process is started.

"python pool_demand_tests.py times" prints how long each caller of each case waited and when it was through.
"""
from dataclasses import dataclass, fields
import json
from pathlib import Path
import random
import sys
import tempfile
import threading
import unittest
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / 'tools/background_run'))
import guard
import pool
import run as runner
import session as run
import sharing
from sharing import Job, Queue, START_SECONDS
import turns
import warm


class Copies(pool.Pool):
    """The pool, whose copies and their games are only written down here."""
    def __init__(self, home, games):
        super().__init__(home, games)
        self.up = {}  # copy: the build of the game there, '' for one that only one script plays in

    def survey(self, table):
        taken = {copy for each in table.askers.values() for copy in each.holds}
        free = [copy for copy in range(1, self.games + 1) if copy not in taken and self.up.get(copy) != '']
        return free, {copy: self.up[copy] for copy in free if copy in self.up}, True, []

    def trim(self, table):
        return []  # no game to end: TrimTests do that


@dataclass
class Playing:
    job: Job
    ends: float


class Caller:
    """One check: `share` is lanes.Check.share, and `ended` what its lane does after a script."""
    def __init__(self, world, name, build, seconds, own=0):
        self.world, self.name, self.build = world, name, build
        jobs = [Job(Path(f'{name}-{place}'), f'{name}-{place}', place >= own, each) for place, each in enumerate(seconds)]
        self.queue = Queue(jobs, clock=lambda: world.now)
        self.came, self.first, self.through, self.playing, self.place, self.passed = None, None, None, {}, None, 0

    def join(self):
        self.came = self.world.now
        self.place = self.world.pool.join(self.name)
        self.place.build = self.build
        with self.world.pool.table() as table:
            table.askers[self.place.name].build = self.build

    def holds_none_and_has_work(self):
        return self.through is None and self.came is not None and bool(self.queue.waiting) and not self.playing

    def start(self, copy, job, ready):
        up = self.world.pool.up
        if not (ready and job.shares):
            self.place.loads(copy, shared=job.shares)
            self.world.starts += 1
            self.world.evicted += bool(up.get(copy)) and up[copy] != self.build
        up[copy] = self.build if job.shares else ''
        self.first = self.world.now if self.first is None else self.first
        self.playing[copy] = Playing(job, self.world.now + job.seconds + (sharing.NEXT_SECONDS if ready and job.shares else START_SECONDS))

    def share(self):
        """Whether anything came of asking."""
        if self.came is None or self.through is not None:
            return False
        if self.queue.over() and not self.playing:
            self.through = self.world.now
            self.place.leave()
            return True
        if not (any(self.queue.wishes()) or any(self.place.wished)) or not (turn := self.place.ask(self.queue.wishes)):
            return False
        if job := self.queue.take(turn.copy, turn.ready):
            self.start(turn.copy, job, turn.ready)
        else:
            self.place.give_back(turn.copy, self.queue.wishes)
        return True

    def ended(self, copy):
        job = self.playing.pop(copy).job
        self.queue.done(copy)
        self.passed += 1
        if self.place.keep(copy, self.queue.wishes) and (next_job := self.queue.take(copy, job.shares)):
            self.start(copy, next_job, job.shares)
            return
        if not job.shares:
            del self.world.pool.up[copy]  # its game ends with the script
        self.place.give_back(copy, self.queue.wishes)


class World:
    def __init__(self, test, home, games, seed=0, warm_builds=()):
        self.test, self.pool, self.now, self.chance = test, Copies(home, games), 0, random.Random(seed)
        self.callers, self.starts, self.evicted, self.most_ends_waited, self.waited = [], 0, 0, 0, {}
        self.pool.up = dict(enumerate(warm_builds, 1))

    def add(self, at, name, build, seconds, own=0):
        self.callers.append((at, Caller(self, name, build, seconds, own)))

    def settle(self):
        """Everybody asks, in no particular order, until nothing more comes of it."""
        busy = True
        while busy:
            order = [caller for _, caller in self.callers]
            self.chance.shuffle(order)
            busy = any([caller.share() for caller in order])

    def look(self):
        """What has to hold whenever all have asked."""
        there = [caller for _, caller in self.callers if caller.came is not None and caller.through is None]
        held = {caller.name: len(caller.playing) for caller in there}
        empty = self.pool.games - sum(held.values())
        for caller in there:
            if caller.holds_none_and_has_work():
                self.test.assertEqual(empty, 0, f'at {self.now} {caller.name} waits while a copy is empty; held: {held}')
                if len(there) <= self.pool.games:
                    self.test.assertLessEqual(self.waited.get(caller.name, 0), 1, f'at {self.now} {caller.name} waits for more than one script')

    def play(self):
        """{name: (seconds until its first game, when it was through)}"""
        coming = sorted(self.callers, key=lambda each: each[0])
        arrivals = list(coming)
        with mock.patch.object(turns.Table, 'give', self.fairly(turns.Table.give)):
            while True:
                ends = [(playing.ends, caller.name, copy, caller) for _, caller in self.callers for copy, playing in caller.playing.items()]
                arrival = arrivals[0][0] if arrivals else None
                if arrival is not None and (not ends or arrival <= min(ends)[0]):
                    self.now = arrival
                    arrivals.pop(0)[1].join()
                elif ends:
                    self.now, _, copy, caller = min(ends)
                    for _, each in self.callers:
                        if each.holds_none_and_has_work():
                            self.waited[each.name] = self.waited.get(each.name, 0) + 1
                    caller.ended(copy)
                else:
                    break
                self.settle()
                for _, each in self.callers:
                    if not each.holds_none_and_has_work():
                        self.waited.pop(each.name, None)
                self.look()
        for _, caller in self.callers:
            self.test.assertIsNotNone(caller.through, f'{caller.name} never got through')
        return {caller.name: (round(caller.first - caller.came), round(caller.through)) for _, caller in self.callers}

    def fairly(self, give):
        def checked(table, name, copy):
            me = table.askers[name]
            # Not on a trial of what would be given: only what is taken counts.
            if table.real and table.held(me.caller):
                without = [each.caller for each in table.askers.values() if each.caller != me.caller and each.wants() and not table.held(each.caller)]
                self.test.assertEqual(without, [], f'at {self.now} {me.caller} gets another one')
            give(table, name, copy)
        return checked


def scripts(number, seed=0):
    chance = random.Random(seed)
    return [chance.choice((2, 3, 4, 5, 7, 9, 12, 17, 22)) for _ in range(number)]


# name: (copies, builds of the games loaded at first, [(when it comes, caller, build, seconds, how many need a game of their own)])
CASES = {
    'a large check, then two scripts of another build': (7, (), [(0, 'large', 'A', scripts(60), 0), (100, 'small', 'B', [5, 5], 0)]),
    'one large and two small at once': (7, (), [(0, 'large', 'A', scripts(60), 0), (0, 'small', 'B', [5, 5], 0), (0, 'other', 'C', [9, 4, 3], 0)]),
    'two of one build and one loaded game': (7, ('A',), [(0, 'one', 'A', [5], 0), (0, 'two', 'A', [5], 0)]),
    'two of one build, one loaded game, and a large one': (3, ('A',), [(0, 'large', 'B', scripts(20), 0), (0, 'one', 'A', [5, 5], 0), (0, 'two', 'A', [5, 5], 0)]),
    'more callers than copies': (2, (), [(0, 'one', 'A', scripts(6, 1), 0), (0, 'two', 'B', scripts(6, 2), 0), (0, 'three', 'C', scripts(6, 3), 0)]),
    'nine callers and seven copies': (7, (), [(0, f'c{n}', f'B{n}', scripts(4, n), 0) for n in range(9)]),
    'only scripts with games of their own, behind a large check': (7, (), [(0, 'large', 'A', scripts(60), 0), (100, 'fresh', 'B', [5, 5, 5], 3)]),
    'some with games of their own, and little else': (7, (), [(0, 'mixed', 'A', [5, 5, 5, 3, 3, 3], 3)]),
}


def play(test, name, seed=0):
    games, loaded, callers = CASES[name]
    with tempfile.TemporaryDirectory() as home:
        world = World(test, home, games, seed, loaded)
        for at, caller, build, seconds, own in callers:
            world.add(at, caller, build, seconds, own)
        turns.Table.real = False
        share = turns.Table.shared_out

        def taken(table, *rest):
            turns.Table.real = False
            return share(table, *rest)
        # pool.py gives for real after the trial.
        give = pool.Place._give

        def real(place, *rest):
            turns.Table.real = True
            try:
                give(place, *rest)
            finally:
                turns.Table.real = False
        with mock.patch.object(turns.Table, 'shared_out', taken), mock.patch.object(pool.Place, '_give', real):
            out = world.play()
        return out, world.starts, world.evicted


class FairTests(unittest.TestCase):
    def test_everybody_gets_a_turn_whatever_the_order_of_asking(self):
        for name in CASES:
            for seed in range(5):
                with self.subTest(name, seed=seed):
                    play(self, name, seed)

    def test_no_builds_push_each_other_out_where_there_are_copies_enough(self):
        """A newcomer takes a copy over once, and the one it took it from may take it back once. Never after every script."""
        for name in ('a large check, then two scripts of another build', 'one large and two small at once', 'two of one build and one loaded game'):
            with self.subTest(name):
                self.assertLessEqual(play(self, name)[2], 2 * (len(CASES[name][2]) - 1))

    def test_whoever_counted_on_a_loaded_game_that_another_has_starts_one(self):
        table = turns.Table()
        table.join(turns.Asker('a', 'a', 'A', scripts=1))
        self.assertEqual(table.turn([1], {}), ('a', 1))
        table.askers['a'].holds = [2]
        self.assertIsNone(table.turn([1], {}), 'with a game of its own it waits for that')


def jobs(*seconds, own=0):
    return [Job(Path(str(place)), str(place), place >= own, each) for place, each in enumerate(seconds)]


class DemandTests(unittest.TestCase):
    def starts(self, *seconds, loaded=0, **given):
        return Queue(jobs(*seconds, **given)).wishes(loaded)[1]

    def test_tiny_checks_start_little(self):
        self.assertEqual([self.starts(*[5] * number) for number in (1, 2, 3, 4, 7, 8)], [1, 1, 1, 1, 2, 3])

    def test_a_large_one_brings_up_all_at_once(self):
        self.assertGreaterEqual(self.starts(*[10] * 60), pool.GAMES)

    def test_it_grows_with_the_work(self):
        self.assertEqual([self.starts(*[30] * number) for number in (1, 2, 4, 8)], [1, 2, 4, 8])

    def test_loaded_games_come_before_new_ones(self):
        self.assertEqual([self.starts(*[30] * 4, loaded=loaded) for loaded in (0, 1, 3, 4, 7)], [4, 3, 1, 0, 0])

    def test_what_is_playing_counts_without_its_start(self):
        queue = Queue(jobs(30, 5, 5), clock=lambda: 0)
        queue.take(1)
        self.assertEqual(queue.wishes(), (2, 0), '40 s of the script and 30 of the others are not two starts’ worth')

    def test_games_of_their_own_are_all_asked_for_and_add_no_shared_one(self):
        self.assertEqual(Queue(jobs(5, 5, 5, 5, 5, own=3)).wishes(), (2, 4))


class TrimTests(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.home, self.alive = Path(folder.name), set()
        self.share = pool.Pool(self.home, 7)
        patch = mock.patch.object(guard, 'alive', lambda home: Path(home) in self.alive)
        patch.start()
        self.addCleanup(patch.stop)

    def own(self, copy):
        return runner.copy_home(self.home, copy)

    def loaded(self, *copies, asked=()):
        """Warm games in these copies, used in the order given."""
        with self.share.table() as table:
            for copy in copies:
                table.count += 1
                table.games[copy] = turns.Game('A', '', table.count)
        for copy in copies:
            self.own(copy).mkdir(parents=True)
            run.save(run.Session(game=str(self.home), copy=copy, warm=True), self.own(copy))
            warm.Kept(self.own(copy), None, None, None).remember({'names': [], 'played': 0})
            if copy in asked:
                warm.mark_asked(self.own(copy))
            self.alive.add(self.own(copy))

    def told_to_end(self):
        return sorted(int(path.parent.name[5:]) for path in self.home.glob('copy-*/stop'))

    def test_the_last_to_leave_ends_all_but_two_the_longest_unused_first(self):
        self.loaded(3, 1, 4, 2, 5)
        with self.share.join('a'):
            with self.share.join('b'):
                pass
            self.assertEqual(self.told_to_end(), [], 'somebody is still in line')
        self.assertEqual(self.told_to_end(), [1, 3, 4])
        self.assertEqual(sorted(self.share.ended), [1, 3, 4])

    def test_two_or_fewer_stay(self):
        self.loaded(1, 2)
        with self.share.join('a'):
            pass
        self.assertEqual(self.told_to_end(), [])

    def test_those_asked_for_stay_and_count_among_the_two(self):
        self.loaded(1, 2, 3, 4, asked=(1,))
        with self.share.join('a'):
            pass
        self.assertEqual(self.told_to_end(), [2, 3])

    def test_as_many_as_were_asked_for_stay(self):
        self.loaded(1, 2, 3, 4, asked=(1, 2, 3))
        with self.share.join('a'):
            pass
        self.assertEqual(self.told_to_end(), [4])

    def test_one_that_was_killed_is_seen_to_at_the_next_use(self):
        self.loaded(1, 2, 3)
        place = self.share.join('a')
        place.lock.close()  # as Windows does when its process ends
        self.assertEqual(self.told_to_end(), [])
        self.assertEqual(self.share.askers(), [])
        self.assertEqual(self.told_to_end(), [1])

    def test_whoever_joins_meanwhile_is_given_none_that_is_ending(self):
        self.loaded(1, 2, 3)
        with self.share.join('a'):
            pass
        with self.share.join('b'), self.share.table() as table:
            free, loaded, quiet, _ = self.share.survey(table)
            self.assertEqual((free, sorted(loaded), quiet), ([2, 3, 4, 5, 6, 7], [2, 3], False))
        self.alive.discard(self.own(1))
        run.forget(self.own(1))  # the last thing its guard does
        with self.share.table() as table:
            self.assertIn(1, self.share.survey(table)[0], 'free once its game has gone')


class HealTests(unittest.TestCase):
    """Copies whose run was left behind. The putting back itself is made up here; warm_copies_tests.py does it for real."""
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.home = Path(folder.name)
        self.own = runner.copy_home(self.home, 1)
        self.own.mkdir()
        run.save(run.Session(game=str(self.home), copy=1), self.own)
        self.calls, self.may_end, self.said = [], threading.Event(), []
        self.addCleanup(self.may_end.set)
        self.fails = False
        patch = mock.patch.object(runner, 'put_back', self.put_back)
        patch.start()
        self.addCleanup(patch.stop)

    def put_back(self, session, home, say):
        self.calls.append(session.copy)
        self.may_end.wait()
        if self.fails:
            raise OSError('no')
        run.forget(home)

    def place(self):
        share = pool.Pool(self.home, 1, self.said.append)
        place = share.join('w')
        self.addCleanup(place.leave)
        return share, place

    def ask(self, place):
        return place.ask(lambda loaded: (0, 1))

    def over(self, *shares):
        self.may_end.set()
        for share in shares:
            for thread in share.healing:
                thread.join()

    def test_one_of_two_puts_it_back_and_neither_waits(self):
        (first, one), (second, two) = self.place(), self.place()
        self.assertIsNone(self.ask(one))
        self.assertIsNone(self.ask(two))  # the other is at it, and this returns all the same
        self.assertIsNone(self.ask(one))
        self.assertEqual((one.broken, two.broken), ([], []), 'no reason to give up')
        with second.table() as table:
            self.assertEqual(second.survey(table)[:3], ([], {}, False), 'nobody takes it meanwhile')
        self.over(first, second)
        self.assertEqual(self.calls, [1])
        self.assertEqual(self.ask(one).copy, 1, "the one that came first")

    def test_one_that_can_not_be_put_back_is_left_out(self):
        self.fails = True
        share, place = self.place()
        self.ask(place)
        self.over(share)
        self.assertIsNone(self.ask(place))
        self.assertEqual((place.broken, self.calls), ([1], [1]), 'and it is not tried again')
        self.assertIn('could not be put back', self.said[-1])

    def test_the_owners_installation_is_never_touched(self):
        run.forget(self.own)
        run.save(run.Session(game=str(self.home)), self.home)
        _, place = self.place()
        self.assertEqual(self.ask(place).copy, 1)
        self.assertEqual(self.calls, [])


class OlderToolsTests(unittest.TestCase):
    def test_the_table_has_what_older_versions_read_and_no_more(self):
        """They make each entry from all that is written of it, so a new field would be an error to them."""
        self.assertEqual([[each.name for each in fields(kind)] for kind in (turns.Table, turns.Asker, turns.Game)], [
            ['count', 'askers', 'games', 'served', 'alone', 'after', 'ties'],
            ['name', 'caller', 'build', 'folder', 'came', 'served', 'scripts', 'starts', 'most', 'alone', 'holds', 'avoids'],
            ['build', 'folder', 'used']])

    def test_a_table_of_an_older_version_is_read(self):
        asker = {'name': 'a', 'caller': 'w', 'build': 'A', 'folder': '', 'came': 1, 'served': 2, 'scripts': 8, 'starts': 8, 'most': 0, 'alone': False, 'holds': [1], 'avoids': []}
        table = turns.Table.read(json.loads(json.dumps({'count': 2, 'askers': {'a': asker}, 'games': {'1': {'build': 'A', 'folder': '', 'used': 2}},
                                                        'served': {'w': 2}, 'alone': '', 'after': 0, 'ties': []})))
        self.assertEqual((table.askers['a'].starts, table.games[1].used), (8, 2))


def times():
    for name in CASES:
        out, starts, evicted = play(unittest.TestCase(), name)
        shown = '; '.join(f'{who} waited {waited} s, through at {through} s' for who, (waited, through) in out.items())
        if len(out) > 4:
            shown = f'longest wait {max(waited for waited, _ in out.values())} s, all through at {max(through for _, through in out.values())} s'
        print(f'{name}: {shown}. {starts} starts, {evicted} of them over another build.')


if __name__ == '__main__':
    if sys.argv[1:] == ['times']:
        times()
    else:
        unittest.main()
