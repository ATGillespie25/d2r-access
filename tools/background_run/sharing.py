"""Which copy of the game plays which script next. Nothing here talks to a game.

A copy that is free takes the next script, the longest known one first, so that no long one is left for the end. Starting a
game costs more than most scripts take, so scripts that share a game stay together, and a copy without such a game only
starts one if that is sooner than leaving the rest to those that have one.
"""
from dataclasses import dataclass
import json
from pathlib import Path
import threading
import time

# What a script costs beside its own steps, for estimates only: measured on 2026-12-31, a start 30 to 40 s with the way
# into play, and 10 s to leave the last script's game and enter the next.
START_SECONDS, NEXT_SECONDS = 40, 10
UNKNOWN_SECONDS = 10  # the steps of a script that has never passed here; most take 5 to 25


@dataclass(eq=False)
class Job:
    path: Path
    name: str
    shares: bool = False    # it can be played in a game that others are played in
    seconds: float = None   # that its steps took the last time it passed

    @property
    def cost(self):
        return NEXT_SECONDS + (UNKNOWN_SECONDS if self.seconds is None else self.seconds)


class Queue:
    def __init__(self, jobs, in_order=False, clock=time.monotonic):
        """`in_order` for one player that is to take them as they are given."""
        self.in_order, self.halted, self.clock = in_order, '', clock
        # Those of unknown length first, for one of them may be the longest.
        self.waiting = list(jobs) if in_order else sorted(jobs, key=lambda job: (job.seconds is not None, -(job.seconds or 0)))
        self.playing = {}  # copy: its job
        self.sharers = {}  # copy whose game is one that scripts share: when it should be done with its job
        self.changed = threading.Condition()

    def expect(self, copy, seconds):
        """This copy has a game that scripts share from the start, and it is ready after so long."""
        self.sharers[copy] = self.clock() + seconds

    def take(self, copy, shares=False, running=False):
        """The next job for this copy, or None. `running`: it has a game, and with `shares` one that scripts share. With
        a game running, None says that there is nothing for that game: end it and ask again. Without one, all is over;
        until then it waits, for a copy that fails gives its script back."""
        with self.changed:
            if not shares:
                self.sharers.pop(copy, None)
                self.changed.notify_all()
            while not self.halted:
                if job := self._next(copy, shares):
                    self.waiting.remove(job)
                    self.playing[copy] = job
                    if job.shares:
                        self.sharers[copy] = self.clock() + job.cost + (0 if shares else START_SECONDS - NEXT_SECONDS)
                    return job
                if running or not self.waiting and not self.playing:
                    return None
                self.changed.wait()
            return None

    def _next(self, copy, shares):
        if self.in_order:
            return next(iter(self.waiting), None)
        own = next((job for job in self.waiting if not job.shares), None)
        shared = [job for job in self.waiting if job.shares]
        if shares and shared:
            # With every copy at the shared ones, somebody has to begin with the others in time: a start in the end would be
            # waited for by all.
            others = len(self.sharers) - 1
            return own if own and others and sum(job.cost for job in shared) / others <= START_SECONDS + own.cost else shared[0]
        if own or not shared:
            return own
        # With its own game this copy could begin in START_SECONDS. Would the others be through with everything by then?
        others = [max(0.0, done - self.clock()) for sharer, done in self.sharers.items() if sharer != copy]
        if others and (sum(others) + sum(job.cost for job in shared)) / len(others) <= START_SECONDS:
            return None
        return shared[0]

    def done(self, copy):
        with self.changed:
            self.playing.pop(copy, None)
            self.changed.notify_all()

    def give_back(self, copy):
        """The copy could not play its job, which says nothing of the job."""
        with self.changed:
            if job := self.playing.pop(copy, None):
                self.waiting.insert(0, job)
            self.changed.notify_all()

    def leave(self, copy):
        """The copy plays no more."""
        self.give_back(copy)
        with self.changed:
            self.sharers.pop(copy, None)
            self.changed.notify_all()

    def halt(self, why):
        """Nobody takes another job."""
        with self.changed:
            self.halted = self.halted or why
            self.changed.notify_all()


def known_times(home):
    """{script: seconds} of earlier checks."""
    try:
        return {name: float(seconds) for name, seconds in json.loads((Path(home) / 'times.json').read_text(encoding='utf-8')).items()}
    except (OSError, ValueError, AttributeError, TypeError):
        return {}


def keep_times(home, times):
    if times:
        (Path(home) / 'times.json').write_text(json.dumps(known_times(home) | times, indent=1), encoding='utf-8')
