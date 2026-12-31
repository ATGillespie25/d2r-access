"""Watches that the game doesn't take the front window from whoever works at the computer, and gives it back if it does.

The game may be in front only if the owner brought it there with Alt+Tab. How long ago somebody typed says nothing about
that: a game that takes the front while the owner types is the worst case.
"""
import threading
import time

import desktop

STOLEN = 'the game took the front, which was not brought to it with Alt+Tab'
# Short beside any key press, so that no Alt+Tab passes between two looks.
LOOK_SECONDS = 0.01
REMEMBERED = 8  # windows, for when the last ones have closed. Policy.


class Switching:
    """Whether what happens now is the owner's Alt+Tab: they are at it, or nothing has been typed or moved since."""
    def __init__(self):
        self.under_way, self.ended_with = False, None

    def look(self):
        alt, tab, shift = desktop.switching_keys()
        if alt and tab:
            self.under_way = True
        elif self.under_way and not (alt or tab or shift):  # the last of them to come up is input too
            self.under_way, self.ended_with = False, desktop.last_input()

    def now(self):
        return self.under_way or (self.ended_with is not None and desktop.last_input() == self.ended_with)


class Front:
    def __init__(self, family, say):
        """`family` gives the game's processes."""
        self.family, self.say = family, say
        self.switching = Switching()
        self.window, self.had = None, []  # what is in front, and the others' windows that were, the last one first
        self.leaving = False              # nobody is in front, and it was Alt+Tab that made it so
        self.visited, self.stolen = False, False
        self.over = threading.Event()
        self.thread = threading.Thread(target=self._watch, daemon=True)

    def start(self):
        self.thread.start()

    def close(self):
        self.over.set()
        if self.thread.is_alive():
            self.thread.join()

    def _watch(self):
        while not self.over.is_set():
            if self.look():
                self.take_back()
                return
            time.sleep(LOOK_SECONDS)

    def look(self):
        """Whether the game has just taken the front."""
        self.switching.look()
        window = desktop.foreground()
        if window == self.window:
            return False
        before, self.window = self.window, window
        chosen = self.switching.now()
        if not window:  # for a moment, between two; a slow game may take longer to take it up
            self.leaving = chosen
            return False
        chosen, self.leaving = chosen or (not before and self.leaving), False
        if desktop.window_pid(window) not in self.family():
            self.had = [window, *(other for other in self.had if other != window)][:REMEMBERED]
            if self.visited:
                self.say('the game is behind again')
            self.visited = False
            return False
        if self.visited or chosen:  # visited: it goes from one window of its own to another
            if not self.visited:
                self.say('the owner brought the game to the front with Alt+Tab')
            self.visited = True
            return False
        return True

    def take_back(self):
        """Ends the game and gives the front to the window that had it. As long as it takes the game's processes to go:
        Windows may refuse while the game is in front, and allows it once nobody is."""
        self.stolen, since = True, time.monotonic()
        target = next((window for window in self.had if desktop.showing(window)), None)
        if target:
            desktop.bring_to_front(target)
        self.switching = Switching()
        while True:
            running = self.family()
            desktop.end(running)
            self.switching.look()
            front = desktop.foreground()
            if front and front == target:
                outcome = 'the window that had it has it again'
                break
            if front and desktop.window_pid(front) not in running and self.switching.now():
                outcome = 'the owner has gone to another window'
                break
            if target and desktop.bring_to_front(target) and not running:
                outcome = 'the window that had it has it again'
                break
            if not running:
                outcome = 'PROBLEM: the window that had it did not get it back; Windows chose the next one'
                break
            time.sleep(LOOK_SECONDS)
        self.say(f'{STOLEN}. Ended the game; {outcome}, after {(time.monotonic() - since) * 1000:.0f} ms')
