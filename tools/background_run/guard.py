"""Owns one run of the game in the background from its first change to the last thing put back.

run.py starts it as a process of its own, so that all is put back however the runner ends. It makes the test's folders,
starts the game behind the other windows or on a desktop of its own, mutes it, watches that it disturbs nobody, and
undoes everything once it is over. It says what it does in guard.log. Not to be started by hand.
"""
import ctypes
import json
import os
from pathlib import Path
import sys
import threading
import time
import traceback

import audio
import desktop
from front import Front, STOLEN
from lock import held, Lock
from log_tail import LogTail
import own_desktop
from pace import Pace
from progress import Progress
import session as run
import warm

# How often it looks. The sound of a starting game is looked for as often as this, and later once a second.
LOOK_SECONDS = 0.05
# A look that takes longer is told, for nobody watches the game meanwhile: one took 15 s on 2026-12-31, why isn't known.
STOOD_SECONDS = 2
# After the game has gone behind again, it gets this long to let go of the pointer. Nothing signals that it won't.
LET_GO_SECONDS = 2
# How long the game gets to end by itself before it is ended. It took 1.4 s on 2026-12-30, and nothing signals that it
# refuses.
CLOSE_SECONDS = 25
# The loader starts the game and may end before it. No process this many looks in a row is the end.
GONE_LOOKS = 20


LOCK = 'guard.lock'  # held for as long as a guard lives, however it ends


def alive(home):
    return held(home, LOCK)


class Say:
    def __init__(self, home):
        # Three threads of a guard use it. Windows' C library appends by going to the end and then writing, so of two at once
        # the one wrote over the other, and a line was missing.
        self.path, self.writing = Path(home) / 'guard.log', threading.Lock()

    def __call__(self, text):
        with self.writing, open(self.path, 'a', encoding='utf-8') as log:
            log.write(f'{time.strftime("%H:%M:%S")} {text}\n')


class Guard:
    def __init__(self, session, home, say):
        self.session, self.home, self.say = session, Path(home), say
        self.mute, self.log = audio.Mute(), LogTail(session.log)
        self.behind, self.confined_since, self.sound_at = set(), None, 0
        self.front = Front(lambda: desktop.family(session.pids, session.names), say)
        self.progress = Progress(session.loader_log)
        self.testing = False
        self.display = desktop.Display()
        self.pace = Pace(say, self.display, desktop.idle_ms)
        self.rest = warm.Rest(session, home, say) if session.warm else None
        self.at_once = False  # the game is ended without being asked

    def pids(self, everything=None):
        pids = desktop.family(self.session.pids, self.session.names, everything)
        if not pids <= set(self.session.pids):
            self.session.pids = sorted(pids | set(self.session.pids))
            run.save(self.session, self.home)
        return pids

    def silence(self, pids):
        now = time.monotonic()
        if self.mute.held and now - self.sound_at < 1:
            return
        self.sound_at = now
        if new := self.mute.silence(pids, self.owe_sound):
            self.say(f'muted {new} sound session(s) of the game')

    def owe_sound(self):
        """Written down before the first mute, which outlives the game."""
        if not self.session.muted:
            self.session.muted = True
            run.save(self.session, self.home)

    def start(self):
        if self.session.desktop:
            if own_desktop.here() != self.session.desktop:  # the game would come up before the owner
                raise run.Refused(f'the run was to have a desktop of its own, and this is {own_desktop.here()}')
        else:
            self.front.start()  # before the game, to know who has the front
        process = desktop.launch_behind(self.session.command, self.session.game, self.session.environment())
        self.session.pids = [process.pid]
        run.save(self.session, self.home)
        if self.session.desktop:
            self.say(f'started process {process.pid} on a desktop of its own')
        else:
            had = desktop.keep_right_to_front()
            self.say(f'started process {process.pid}, not activated; '
                     + ('as our child it could have taken the front, and that right was taken back' if had else 'it got no right to the front from us'))
        return process  # kept, so that its number isn't given to another program meanwhile

    def trouble_with_windows(self, pids):
        """Why the run has to end, or None."""
        front = self.front.visited
        for other in desktop.windows(pids):
            if other not in self.behind:
                self.behind.add(other)
                if not front:
                    self.say(f'window {other:x} put behind the others: {desktop.put_behind(other)}')
        if self.session.desktop and (boxes := desktop.boxes(pids)):
            return f'the game shows a box, which nobody can see or answer on its desktop: {boxes[0]}'
        clip = desktop.clip()
        confined = not front and clip != desktop.whole_screen() and any(clip == desktop.client_on_screen(own) for own in desktop.windows(pids))
        if not confined:
            self.confined_since = None
        elif self.confined_since is None:
            self.confined_since = time.monotonic()
        elif time.monotonic() - self.confined_since > LET_GO_SECONDS:
            return 'the game kept the pointer in its window while behind'
        return None

    def trouble_with_mod(self):
        lines = self.log.lines()
        if lines and not (self.home / 'seen.json').exists():
            (self.home / 'seen.json').write_text(json.dumps(self.log.beginning()), encoding='utf-8')
        for line in lines:
            self.pace.line(line)
            if line.startswith('[test] test mode does not start'):
                return line
            self.testing = self.testing or line.startswith('[test] test mode, ')
            if line == 'd2r-access loaded.' and not self.testing:
                return 'the mod started without test mode, as in normal play'
        return self.progress.look(lines, bool(self.behind))

    def trouble_with_owner(self, everything):
        """The owner's game ends every game in a test copy, however that was started. A run in their own installation is
        not judged: its game is in their folder."""
        if not self.session.copy:
            return None
        running = desktop.programs(self.session.names, everything)
        if theirs := self.session.owners(running):
            self.at_once = True
            return f'{warm.OWNER_PLAYS}: {self.session.describe(theirs, running, everything)}'
        return None

    def handed_on(self):
        """Whether a loaded game stays, now that the process it was for has ended, because another uses the pool."""
        import pool  # here, for it imports the guard
        other = pool.heir(self.home.parent, self.session.until) if self.session.warm else 0
        if other:
            self.say(f'process {self.session.until} has ended, and process {other} still uses the pool')
            self.session.until = other
            run.save(self.session, self.home)
        return bool(other)

    def watch(self):
        """Until the run is over. Why it is."""
        gone, looked = 0, time.monotonic()
        while True:
            if self.front.stolen:  # it is ending the game already
                return STOLEN
            if (stood := time.monotonic() - looked) > STOOD_SECONDS:
                self.say(f'the guard itself stood still for {stood:.0f} s')
            looked = time.monotonic()
            everything = desktop.processes()
            pids = self.pids(everything)
            gone = 0 if pids else gone + 1
            if gone == GONE_LOOKS:
                return STOLEN if self.front.stolen else 'the game ended by itself'
            self.silence(pids)
            self.pace.look()
            # The owner's first: whatever else is wrong by then, their game is not kept waiting by ours.
            if reason := self.trouble_with_owner(everything) or self.trouble_with_windows(pids) or self.trouble_with_mod():
                return reason
            if self.rest and (reason := self.rest.look()):
                return reason
            if (self.home / 'stop').exists():
                return 'asked to stop'
            if self.session.until and desktop.ended(self.session.until) is not False and not self.handed_on():
                return f'process {self.session.until}, which this run was for, has ended'
            time.sleep(LOOK_SECONDS)

    def close(self):
        """Asks the game to end as its close button does, and ends it if it doesn't. One that took the front, or that is in
        the owner's way, isn't asked."""
        window = None if self.front.stolen or self.at_once else desktop.main_window(self.pids())
        if window:
            desktop.ask_to_close(window)
        since = time.monotonic()
        while pids := self.pids():
            self.silence(pids)
            if not window or self.front.stolen or time.monotonic() - since > CLOSE_SECONDS:
                self.say(f'ended process {", ".join(str(pid) for pid in sorted(pids))}, which {"was not asked" if self.at_once else "did not end by itself"}')
                desktop.end(pids)
                window, since = True, time.monotonic()
            time.sleep(LOOK_SECONDS)

    def unmute(self):
        if not self.mute.held:
            self.session.muted = False
            self.say('no sound of the game was found, so none was muted')
        elif self.mute.give_back():
            self.session.muted = False
            self.say('unmuted the game')
        else:
            self.say('PROBLEM: the game could not be unmuted. Start it and use "run.py restore", or the volume mixer.')
        run.save(self.session, self.home)

    def go(self, characters):
        reason = 'the guard failed'
        try:
            run.prepare(self.session, self.home, characters)
            process = self.start()
            reason = self.watch()
        except Exception:
            self.say('ERROR ' + traceback.format_exc())
        self.say(f'over: {reason}')
        self.session.ended = reason
        try:
            self.close()
        finally:
            self.unmute()
        run.undo(self.session, self.home, self.say, owner_plays=self.at_once)
        self.finish()

    def finish(self):
        self.front.close()
        self.display.close()
        if self.session.muted:
            run.save(self.session, self.home)
        else:
            run.forget(self.home)
            self.say('everything is put back')


def main():
    home, characters = Path(sys.argv[1]), sys.argv[2] if len(sys.argv) > 2 else None
    desktop.real_pixels()
    # A program that fails must not show Windows' box about it over the owner's work.
    ctypes.WinDLL('kernel32').SetErrorMode(0x1 | 0x2)
    say, lock = Say(home), Lock(home, LOCK)
    # Read only with the lock: before it, a check may still be putting back what we were to run.
    if not lock.take() or not (session := run.load(home)):
        return
    try:
        Guard(session, home, say).go(characters)
    except Exception:
        say('ERROR ' + traceback.format_exc())
        say('PROBLEM: not everything is put back. "run.py restore" goes on from here.')


if __name__ == '__main__':
    main()
