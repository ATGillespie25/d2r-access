"""Whether a run gets anywhere: a window, updates, and lines in the logs. On a desktop of its own nobody would see that
it doesn't, and a game that never comes would be waited for without end."""
from pathlib import Path

LOADED, UPDATES = 'd2r-access loaded.', 'UI pump: running.'  # src/plugin.cpp, src/ui_thread_pump.cpp
# The loader's own log (1.4.1). The game's window and graphics are made in the phase before the first, and the mod's
# updates begin before the second; both hold for the starts of 2026-12-30.
GRAPHICS_UP, TITLE_UP = 'Phase 12: GameContent', 'Title screen opened.'
# Each log is written by a thread of its own, and nothing tells that a line that was logged is in the file by now. So
# many looks of the guard, which are about a second.
LAG_LOOKS = 20
# Nothing signals a game that hangs. The longest silence of both logs seen in a start was 2.1 s, and after that the mod
# writes its pace every 5 seconds. A minute's looks leave room for a first start that reads everything from the disk.
STILL_LOOKS = 1200


class Progress:
    def __init__(self, loader_log):
        self.loader_log = Path(loader_log)
        self.loaded = self.updates = self.windowed = False
        self.size, self.still, self.missing = None, 0, 0

    def _loader(self):
        """The loader's log of this start: it begins it anew, and the mod is loaded only after that."""
        try:
            return self.loader_log.read_text(encoding='utf-8', errors='replace') if self.loaded else ''
        except OSError:
            return ''

    def _size(self):
        try:
            return self.loader_log.stat().st_size
        except OSError:
            return None

    def look(self, lines, has_window):
        """`lines`: what the mod has logged since the last look. Why the run gets nowhere, or None."""
        self.loaded = self.loaded or LOADED in lines
        self.updates = self.updates or UPDATES in lines
        self.windowed = self.windowed or has_window
        size = self._size()
        self.still = 0 if lines or size != self.size else self.still + 1
        self.size = size
        if self.still >= STILL_LOOKS:
            return 'the game hangs: for a minute neither the mod nor the loader has logged anything'
        if self.updates and self.windowed:
            return None
        said = self._loader()
        reason = ('no window came: the loader says that the graphics are up, and the game has none' if not self.windowed and GRAPHICS_UP in said
                  else 'no updates came: the loader says that the title screen is open, and the mod was never called' if not self.updates and TITLE_UP in said
                  else None)
        self.missing = self.missing + 1 if reason else 0
        return reason if self.missing >= LAG_LOOKS else None
