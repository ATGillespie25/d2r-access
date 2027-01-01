"""The test games that all checks share, from whatever worktree: who is in line, who plays in which copy, and whose turn is
next. docs/background/pool.md, "One pool of games". The rules are in turns.py.

There is no program that runs for it. The table is a file, and whoever wants something from it takes its lock, clears away
those that have ended, looks, writes and lets go, all in a few milliseconds. Each asker has a file locked for as long as
its process lives, so Windows says who is still there.

**Why it can't lock up:** whoever holds a game gives it back after one script and waits for nobody meanwhile, so every wait
ends when a script does. The table's lock is let go before anything is waited for.

A copy whose guard was ended is put back by the check that finds it, in a thread of its own. It holds the guard's lock for
that, so that only one does it, and the others, older versions of this tool too, see a copy whose game is ending.
"""
import contextlib
from dataclasses import dataclass
import json
import os
from pathlib import Path
import secrets
import shutil
import sys
import threading
import time

import copies
import desktop
import guard
from lock import held, Lock, patiently
import run as runner
import session as run
import turns
import warm

# How many games there are at once, for all together. docs/background/pool.md, "One pool of games", has what was measured.
GAMES = 7
# How many stay loaded once nobody is in line: two play a small check at once with no start, and each takes about 3 GB of
# memory and 3 to 4 GB of the graphics card (the owner asked that not all stay, 2026-12-31).
KEEP_LOADED = 2
FOLDER, TABLE, TABLE_LOCK, BUILDS = 'pool', 'table.json', 'table.lock', 'builds'
TRY_SECONDS = 0.005  # between two tries for the table, which nobody has for longer than it takes to read a few files


def _read(folder):
    try:
        return turns.Table.read(json.loads(patiently(lambda: (folder / TABLE).read_text(encoding='utf-8'))))
    except FileNotFoundError:
        return turns.Table()


def _lives(tie):
    pid, began = tie
    return desktop.ended(pid) is False and desktop.began(pid) == began


def heir(home, but=0):
    """A process other than `but` that loaded games are still kept for, or 0. Without the lock, for a guard asks this."""
    return next((tie[0] for tie in _read(Path(home) / FOLDER).ties if tie[0] != but and _lives(tie)), 0)


@dataclass
class Turn:
    copy: int
    ready: bool  # a game with the asker's build is loaded there


class Pool:
    def __init__(self, home, games=None, say=lambda line: print(line, file=sys.stderr, flush=True)):
        self.home, self.games, self.say = Path(home), games or GAMES, say
        self.healing, self.beyond_us = [], set()  # threads that put copies back, and the copies where that failed
        self.folder = self.home / FOLDER
        self.ended = []  # the copies whose games we have told to end, as the last in line

    @contextlib.contextmanager
    def table(self):
        """The table, for us alone and without those who have ended. What is changed in it is written at the end."""
        self.folder.mkdir(parents=True, exist_ok=True)
        lock = Lock(self.folder, TABLE_LOCK)
        try:
            while not lock.take():
                time.sleep(TRY_SECONDS)
            table = _read(self.folder)
            before, anybody = table.written(), bool(table.askers)
            for name in [name for name in table.askers if not held(self.folder, f'{name}.lock')]:
                self.forget(table, name)
            yield table
            if anybody and not table.askers:  # the last has left, or is found to have ended
                self.ended += self.trim(table)
            if table.written() != before:
                new = self.folder / f'{TABLE}.new'
                new.write_text(json.dumps(table.written(), indent=1), encoding='utf-8')
                patiently(lambda: os.replace(new, self.folder / TABLE))
        finally:
            lock.close()

    def forget(self, table, name):
        """Takes out a check that is through, or whose process has ended with a game in its hands."""
        holds = list(table.askers[name].holds)
        table.leave(name)
        for copy in holds:
            own = runner.copy_home(self.home, copy)
            if guard.alive(own):
                (own / warm.REST).write_text('')  # its guard brings the game back to the main menu
        for path in self.folder.glob(f'{name}.*'):
            with contextlib.suppress(OSError):
                path.unlink()
        wanted = {each.build for each in table.askers.values()}
        for build in (self.folder / BUILDS).glob('*'):
            if build.name not in wanted:
                shutil.rmtree(build, ignore_errors=True)

    def survey(self, table):
        """(free, loaded, quiet, out of use): the copies that nobody holds, {copy: build} of the games that run in them,
        whether all of those are at rest, and the copies where an earlier run was not put back."""
        free, loaded, quiet, broken = [], {}, True, []
        taken = {copy for each in table.askers.values() for copy in each.holds}
        for copy in range(1, self.games + 1):
            own = runner.copy_home(self.home, copy)
            if copy in taken:
                continue
            if guard.alive(own):
                if (own / 'stop').exists() or not table.game(copy).build:
                    quiet = False  # it is ending
                    continue
                loaded[copy] = table.game(copy).build
                quiet = quiet and (own / warm.AT_REST).exists()
            elif (own / 'run.json').exists():
                broken.append(copy)
                continue
            free.append(copy)
        return free, loaded, quiet, broken

    def heal(self, copy):
        """Begins to put back what a run left in this test copy whose guard is gone, and doesn't wait for it. Only with the
        table's lock. Whether it is seen to, by us or by another."""
        own = runner.copy_home(self.home, copy)
        if copy in self.beyond_us:
            return False
        ours = Lock(own, guard.LOCK)
        if not ours.take():
            ours.close()
            return True
        (own / 'stop').write_text('')  # with the lock and this, all take it for a game that is ending
        self.healing.append(threading.Thread(target=self._put_back, args=(copy, own, ours), name=f'putting back copy {copy}'))
        self.healing[-1].start()
        return True

    def _put_back(self, copy, own, lock):
        """As "run.py restore" does. In a thread of its own, for it joins the run's desktop."""
        try:
            session = run.load(own)
            if not session:
                return
            running = desktop.programs(session.names)
            if session.owners(running):
                raise run.Refused('the owner\'s game is running')
            self.say(f'Copy {copy} was left by a run that was cut off; it is being put back.')
            told = len(runner.said_by_guard(own))
            runner.put_back(session, own, guard.Say(own))
            for line in runner.said_by_guard(own)[told:]:
                if 'CHANGED' in line or 'PROBLEM' in line:
                    self.say(f'Copy {copy}: {line}')
            if run.load(own):
                raise run.Refused('not all of it could be put back')
        except Exception as problem:  # whatever it is, the check goes on without this copy
            self.beyond_us.add(copy)
            self.say(f'Copy {copy} could not be put back and is left out: {problem}. "run.py restore" is for a person to try.')
        finally:
            lock.close()

    def trim(self, table):
        """Tells the loaded games beyond KEEP_LOADED to end, the least recently used first, and none that "run.py warm" asked
        for. Only with the table's lock and without waiting: from its stop file on a copy is nobody's until its game has
        gone, also for the older versions of this tool. The copies."""
        loaded = self.survey(table)[1]
        spare = sorted((copy for copy in loaded if not warm.asked(runner.copy_home(self.home, copy))), key=lambda copy: (table.game(copy).used, copy))
        ending = spare[:max(0, len(loaded) - KEEP_LOADED)]
        for copy in ending:
            (runner.copy_home(self.home, copy) / 'stop').write_text('')
        return ending

    def join(self, caller, build='', folder='', tie=0, **wishes):
        """Our place at the end of the line. `build` is the game folder and the one with the mod, or nothing; `tie` a process
        that loaded games are to be kept for."""
        return Place(self, caller, build, folder, tie, wishes)

    def askers(self):
        """The checks that are in line or play, in the order they came."""
        with self.table() as table:
            return sorted(table.askers.values(), key=lambda each: each.came)

    def about(self):
        """A line for each check there is, for the listener."""
        with self.table() as table:
            out = []
            for each in sorted(table.askers.values(), key=lambda each: each.came):
                where = f'plays in {" and ".join(f"copy {copy}" for copy in sorted(each.holds))}' if each.holds else f'waits, with {table.ahead(each.name)} ahead'
                out.append(f'The check from {each.caller}{" that is to be alone" * each.alone} {where}.')
            return out

    def stop(self, caller=None, names=None):
        """Tells the checks of this caller, or all, or of them those of these `names`, to end, and ends the games they play in.
        {name: those copies}"""
        with self.table() as table:  # while nobody can give one of them to another
            asked = [each for each in table.askers.values() if caller in (None, each.caller) and (names is None or each.name in names)]
            for each in asked:
                (self.folder / f'{each.name}.stop').write_text('')
                for own in (runner.copy_home(self.home, copy) for copy in each.holds):
                    if guard.alive(own):
                        (own / 'stop').write_text('')
            return {each.name: list(each.holds) for each in asked}


class Place:
    """One check's place in the line, for as long as this process lives or until leave()."""
    def __init__(self, pool, caller, build, folder, tie, wishes):
        self.pool, self.name, self.ahead, self.broken = pool, f'{os.getpid()}-{secrets.token_hex(4)}', 0, []
        self.wished = 0, 0  # as the table has it, for others go by it
        wanted = copies.wanted_from(*build) if build else {}
        self.build = copies.fingerprint(wanted) if build else ''
        self.folder = pool.folder / BUILDS / self.build  # with the mod as it is now
        with pool.table() as table:
            self.lock = Lock(pool.folder, f'{self.name}.lock')
            self.lock.take()
            try:
                if build:
                    copies.hand_in(build[1], self.folder)
            except BaseException:
                self.lock.close()
                raise
            table.join(turns.Asker(self.name, str(caller), self.build, str(folder), **wishes))
            table.ties = [each for each in table.ties if each[0] != tie and _lives(each)] + ([[tie, desktop.began(tie)]] if tie else [])
        if build and copies.fingerprint(copies.wanted_from(build[0], self.folder)) != self.build:
            self.leave()
            raise RuntimeError(f'{build[1]} has changed meanwhile, so its build is not finished')

    def _wish(self, me, scripts, starts):
        self.wished = me.scripts, me.starts = scripts, starts

    def _give(self, table, me, copy):
        table.give(self.name, copy)
        self.wished = me.scripts, me.starts

    def _survey(self, table, me, wish):
        """Writes down what we wish for, as the copies are now. `wish` gives (scripts, starts), as in turns.Asker, from the
        number of loaded games with our build that we could have."""
        free, loaded, quiet, broken = self.pool.survey(table)
        self.broken = [copy for copy in broken if not self.pool.heal(copy)]
        self._wish(me, *wish(sum(bool(self.build) and loaded.get(copy) == self.build for copy in free if copy not in me.avoids)))
        return free, loaded, quiet

    def _turns(self, table, me, wish, had=None):
        """([(name, copy)] of all that is given now, the games loaded)."""
        free, loaded, quiet = self._survey(table, me, wish)
        table.begin_alone()  # on the table itself, for what is shared out is only tried on a copy of it
        return table.shared_out(free, loaded, quiet or had is not None, had), loaded

    def ask(self, wish):
        """A Turn, or None if it isn't ours. `wish` as for _survey."""
        with self.pool.table() as table:
            me = table.askers[self.name]
            given, loaded = self._turns(table, me, wish)
            copy = next((copy for name, copy in given if name == self.name), None)
            if copy is None:
                self.ahead = table.ahead(self.name)
                return None
            self._give(table, me, copy)
            return Turn(copy, bool(self.build) and loaded.get(copy) == self.build)

    def keep(self, copy, wish):
        """After a script: whether the game is still ours for the next one, with all others looked at anew. If not, give it
        back."""
        with self.pool.table() as table:
            me = table.askers[self.name]
            table.take_back(self.name, copy)
            given, _ = self._turns(table, me, wish, copy)
            if (self.name, copy) in given:
                self._give(table, me, copy)
                return True
            me.holds.append(copy)
            return False

    def loads(self, copy, shared=True):
        """Says that we are about to start a game in this copy, and whether others may play in it after us."""
        with self.pool.table() as table:
            game = table.game(copy)
            game.build, game.folder = (self.build, table.askers[self.name].folder) if shared else ('', '')

    def give_back(self, copy, wish=lambda loaded: (0, 0), avoid=False):
        with self.pool.table() as table:
            me = table.askers[self.name]
            table.take_back(self.name, copy)
            me.avoids += [copy] * avoid
            self._survey(table, me, wish)

    def fitting(self):
        """How many games with our build are loaded and free."""
        with self.pool.table() as table:
            return list(self.pool.survey(table)[1].values()).count(self.build)

    def asks_for(self, number):
        """Marks so many of the loaded games with our build as asked for, which are then not ended for being too many."""
        with self.pool.table() as table:
            loaded = self.pool.survey(table)[1]
            for copy in sorted((copy for copy, build in loaded.items() if build == self.build), key=lambda copy: -table.game(copy).used)[:number]:
                warm.mark_asked(runner.copy_home(self.pool.home, copy))

    def stopped(self):
        return (self.pool.folder / f'{self.name}.stop').exists()

    def leave(self):
        with self.pool.table() as table:
            self.lock.close()
            self.pool.forget(table, self.name)

    def __enter__(self):
        return self

    def __exit__(self, *_):
        self.leave()
