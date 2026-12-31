"""How fast the game updates, and what seems to decide it: the first runs went at 7 updates a second and not at 60, with
the display switched off (docs/engine-facts.md, "Running behind other windows"). It only tells of it."""
import re

PUMP = re.compile(r'\[pump\] (\d+) ticks in (\d+) ms, longest gap (\d+) ms')  # src/ui_thread_pump.cpp, every 5 seconds
MARKED = 2  # a change by this factor is told; policy: a loading level alone changes less for long


class Pace:
    def __init__(self, say, display, idle_ms):
        self.say, self.display, self.idle_ms = say, display, idle_ms
        self.shown, self.rate = None, None

    def about(self):
        return f'the display is {self.shown or "in a state not known yet"}, and the last key or mouse was {self.idle_ms() // 1000} s ago'

    def look(self):
        if self.display.state != self.shown:
            self.shown = self.display.state
            self.say(self.about())

    def line(self, line):
        """One of the mod's log."""
        pump = PUMP.match(line)
        if not pump or not int(pump[2]):
            return
        rate = int(pump[1]) * 1000 / int(pump[2])
        if self.rate is None or rate >= self.rate * MARKED or rate * MARKED <= self.rate:
            self.say(f'the game makes {rate:.1f} updates a second, {pump[3]} ms at the longest between two; {self.about()}')
            self.rate = rate
