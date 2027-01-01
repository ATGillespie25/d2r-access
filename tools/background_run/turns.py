"""Whose turn it is for which test game. Only the rules: nothing here knows a file, a game or a clock. docs/background/pool.md,
"One pool of games", says them for people.

The caller with the fewest games comes first, and among those with none the one that has waited longest. So everybody has
one before anybody has two, and the rest comes out even. pool.py asks after every script, with that script's game counted
as free, which is what shares the games out anew.
"""
import copy as copying
from dataclasses import asdict, dataclass, field


@dataclass
class Asker:
    """A check that is in line or plays."""
    name: str
    caller: str            # the worktree it comes from: all checks of one count together
    build: str = ''        # of the mod and the game, by what is in it
    folder: str = ''       # that the build was staged into
    came: int = 0          # on the table's count, as all that says when
    served: int = 0        # when it last got a game or gave one back; 0 for never
    scripts: int = 0       # that wait and could be played in a loaded game with its build
    starts: int = 0        # games it would start for what waits, as the way to be through soonest
    most: int = 0          # it takes no more games than this at once; 0 for no bound
    alone: bool = False    # it plays while nobody else does
    holds: list = field(default_factory=list)
    avoids: list = field(default_factory=list)  # copies in which no game has started for it

    def wants(self):
        return bool(self.scripts or self.starts) and not (self.most and len(self.holds) >= self.most)


@dataclass
class Game:
    """What was last started in a copy, whether or not it still runs."""
    build: str = ''        # '' for a game that only one script plays in
    folder: str = ''
    used: int = 0


@dataclass
class Table:
    count: int = 0                               # goes up with every arrival and every game given or given back
    askers: dict = field(default_factory=dict)   # {name: Asker}
    games: dict = field(default_factory=dict)    # {copy: Game}
    served: dict = field(default_factory=dict)   # {caller: when it last got a game or gave one back}
    alone: str = ''                              # the asker whose turn alone has begun
    after: int = 0                               # when the last of those was through
    ties: list = field(default_factory=list)     # [process, when it began] of those the loaded games are kept for

    @classmethod
    def read(cls, data):
        return cls(**data | {'askers': {name: Asker(**each) for name, each in data['askers'].items()},
                             'games': {int(copy): Game(**each) for copy, each in data['games'].items()}})

    def written(self):
        return asdict(self)

    # Who comes and goes.

    def join(self, asker):
        self.count += 1
        asker.came = self.count
        self.askers[asker.name] = asker

    def leave(self, name):
        for copy in list(self.askers[name].holds):
            self.take_back(name, copy)
        gone = self.askers.pop(name)
        if self.alone == name:
            self.alone, self.after = '', self.count
        if not any(each.caller == gone.caller for each in self.askers.values()):
            self.served.pop(gone.caller, None)

    def _serve(self, asker):
        self.count += 1
        asker.served = self.served[asker.caller] = self.count

    def give(self, name, copy):
        """And it has one thing less to wish for, so that no other game is kept free for the same script."""
        asker = self.askers[name]
        self._serve(asker)
        self.game(copy).used = self.count
        asker.holds.append(copy)
        asker.scripts, asker.starts = max(0, asker.scripts - 1), max(0, asker.starts - 1)

    def take_back(self, name, copy):
        """From now on it waits again, and after those that came while it played."""
        self.askers[name].holds.remove(copy)
        self._serve(self.askers[name])

    def game(self, copy):
        return self.games.setdefault(copy, Game())

    # Whose turn it is.

    def held(self, caller):
        return sum(len(each.holds) for each in self.askers.values() if each.caller == caller)

    def since(self, caller):
        """What it has waited since: the last game it had, or its coming."""
        return self.served.get(caller) or min(each.came for each in self.askers.values() if each.caller == caller)

    def owed(self, asker, alone):
        """Whether it gets a game before the turn of `alone` begins: one that has none and has waited longer, or was there
        already when the last turn alone ended."""
        return not asker.alone and asker.wants() and not self.held(asker.caller) and self.since(asker.caller) < max(alone.came, self.after)

    def begin_alone(self):
        """The asker whose turn alone it is, if it is anybody's. From then on nobody else gets a game until it leaves."""
        if not self.alone:
            waiting = min((each for each in self.askers.values() if each.alone and each.wants()), key=lambda each: each.came, default=None)
            if waiting and not any(self.owed(each, waiting) for each in self.askers.values()):
                self.alone = waiting.name
        return self.askers.get(self.alone)

    def _order(self, asker, fits=False):
        held = self.held(asker.caller)
        # A loaded game that fits decides only between callers that have as many, and at least one.
        return held, bool(held) and not fits, self.since(asker.caller), len(asker.holds), asker.served or asker.came

    def turn(self, free, loaded, quiet=True, had=None):
        """(name, copy) of who gets a game next and which, or None. `free`: the copies nobody holds; `loaded`: {copy:
        build} of the games that run in them; `quiet`: every one of those is at rest; `had`: the copy that was played in
        until now by whoever asks."""
        line = [each for each in self.askers.values() if not each.alone]
        if alone := self.begin_alone():
            if any(each.holds for each in self.askers.values() if each is not alone) or not (alone.holds or quiet):
                return None
            line = [alone]
        found = []
        for asker in line if free else ():
            fitting = [copy for copy in free if copy not in asker.avoids and asker.scripts and loaded.get(copy) == asker.build]
            # Whoever counted on a loaded game that another now has, and has none, starts one: its count is from before.
            starts = asker.starts or (asker.scripts and not asker.holds and not fitting)
            ways = [copy for copy in free if copy not in asker.avoids and (starts or copy in fitting)]
            if asker.wants() and ways:
                found.append((self._order(asker, bool(fitting)), asker, fitting or ways))
        if not found:
            return None
        _, asker, ways = min(found, key=lambda each: each[0])
        return asker.name, min(ways, key=lambda copy: (self._cost(asker, loaded.get(copy), self.game(copy)), copy != had, self.game(copy).used, copy))

    def _cost(self, asker, build, game):
        """What is lost by taking this copy, as a number to compare: the game loaded in it may be of use to somebody."""
        if not build:
            return 1
        if build == asker.build:
            return 0 if asker.scripts else 4
        if game.folder == asker.folder:
            return 0  # an older build from its own folder, which nobody can ask for any more
        return 3 if any(each.build == build for each in self.askers.values()) else 2

    def shared_out(self, free, loaded, quiet=True, had=None):
        """[(name, copy)] of all that would be given now, one after the other."""
        trial, free, out = copying.deepcopy(self), list(free), []
        while turn := trial.turn(free, loaded, quiet, had):
            trial.give(*turn)
            free.remove(turn[1])
            out.append(turn)
        return out

    def ahead(self, name):
        """How many checks get a game before this one does, or have to be through before it may play alone."""
        me, others = self.askers[name], [each for each in self.askers.values() if each.name != name]
        if me.alone:
            mine = self.alone == name
            return sum(bool(each.holds) or not mine and (each.alone and each.came < me.came or self.owed(each, me)) for each in others)
        before = {each.name for each in others if each.alone and (each.name == self.alone or each.wants() and not self.owed(me, each))}
        if me.wants():  # one of each caller, which then has one more than we
            before |= {each.caller for each in others if not each.alone and each.wants() and self._order(each) < self._order(me)}
        return len(before)
