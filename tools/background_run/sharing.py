"""Which of a check's scripts is played next. Nothing here talks to a game, or knows of other checks (turns.py).

A copy that is free takes the next script, the longest known one first, so that no long one is left for the end. Starting a
game costs more than most scripts take, and a loaded one takes memory for as long as it stands, so a check only asks for one
more if the waiting work earns it.
"""
from dataclasses import dataclass
import json
import os
from pathlib import Path
import threading
import time

from lock import patiently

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
    """What one check has still to play. Which games it may use is for the pool to say (pool.py)."""
    def __init__(self, jobs, in_order=False, clock=time.monotonic):
        """`in_order` for one player that is to take them as they are given."""
        self.in_order, self.halted, self.clock = in_order, '', clock
        # Those of unknown length first, for one of them may be the longest.
        self.waiting = list(jobs) if in_order else sorted(jobs, key=lambda job: (job.seconds is not None, -(job.seconds or 0)))
        self.playing = {}  # copy: (its job, when it should be done with it)
        self.lock = threading.Lock()

    def over(self):
        with self.lock:
            return not self.playing and (not self.waiting or bool(self.halted))

    def wishes(self, loaded=0):
        """(scripts, starts): how many scripts wait that a loaded game could play at once, and how many games it is worth
        starting for what waits, beside the `loaded` ones with our build that stand free."""
        with self.lock:
            if self.halted:
                return 0, 0
            if self.in_order:
                return len(self.waiting), len(self.waiting)
            shared = [job for job in self.waiting if job.shares]
            # Of what is being played only the script counts, not the start before it.
            left = [min(job.cost, max(0.0, done - self.clock())) for job, done in self.playing.values() if job.shares]
            starts, players, seconds = 0, len(left) + loaded, sum(left) + sum(job.cost for job in shared)
            # One if there is no game to play in, and another only if each would still have a start's worth to play.
            while starts < len(shared) - loaded and (not players + starts or seconds / (players + starts + 1) >= START_SECONDS):
                starts += 1
            return len(shared), starts + len(self.waiting) - len(shared)

    def take(self, copy, ready=False):
        """The next job for this copy, or None. `ready`: it has a game that scripts share."""
        with self.lock:
            job = None if self.halted else self._next(ready)
            if job:
                self.waiting.remove(job)
                self.playing[copy] = job, self.clock() + job.cost + (0 if ready else START_SECONDS - NEXT_SECONDS)
            return job

    def _next(self, ready):
        if self.in_order:
            return next(iter(self.waiting), None)
        own = next((job for job in self.waiting if not job.shares), None)
        shared = [job for job in self.waiting if job.shares]
        if not ready or not shared:  # one that needs a start anyway comes before those that don't
            return own or next(iter(shared), None)
        # With every copy at the shared ones, somebody has to begin with the others in time: a start in the end would be
        # waited for by all.
        others = sum(job.shares for job, _ in self.playing.values())
        return own if own and others and sum(job.cost for job in shared) / others <= START_SECONDS + own.cost else shared[0]

    def done(self, copy):
        with self.lock:
            self.playing.pop(copy, None)

    def give_back(self, copy):
        """The copy could not play its job, which says nothing of the job."""
        with self.lock:
            if copy in self.playing:
                self.waiting.insert(0, self.playing.pop(copy)[0])

    def halt(self, why):
        """Nobody takes another job."""
        with self.lock:
            self.halted = self.halted or why


def known_times(home):
    """{script: seconds} of earlier checks."""
    try:
        return {name: float(seconds) for name, seconds in json.loads(patiently(lambda: (Path(home) / 'times.json').read_text(encoding='utf-8'))).items()}
    except (OSError, ValueError, AttributeError, TypeError):
        return {}


def keep_times(home, times):
    if times:
        # Whole or not at all. Of two checks that end in the same moment one may lose its times, which are only estimates.
        new = Path(home) / f'times-{os.getpid()}.new'
        new.write_text(json.dumps(known_times(home) | times, indent=1), encoding='utf-8')
        patiently(lambda: os.replace(new, Path(home) / 'times.json'))
