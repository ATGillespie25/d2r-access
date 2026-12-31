"""Reads what the mod adds to its log, whole lines only, over a log that starts afresh with the game."""
from pathlib import Path

PLUGIN = b'[Plugin:d2r-access] '
HEAD = 40  # bytes that hold the time of the first line, by which a new log is told from the old one, however long it is


class LogTail:
    def __init__(self, path, offset=None, head=None):
        """From `offset` in the log that begins with `head`, or from its end as it is now."""
        self.path, self.rest = Path(path), b''
        self.head, self.offset = b'', 0
        self.head, size = self._look()
        self.offset = self.start = size
        if offset is not None:
            self.offset = self.start = offset
            self.head = head.encode('latin-1') if head else self.head

    def _look(self):
        """Its first bytes and its size. The same as before while a writer has it to itself, which is for a moment."""
        try:
            with open(self.path, 'rb') as log:
                return log.read(HEAD), log.seek(0, 2)
        except FileNotFoundError:
            return b'', 0
        except PermissionError:
            return self.head, self.offset

    def lines(self):
        """What has been added since the last call: each line without its time and the loader's own marks."""
        head, size = self._look()
        if size < self.offset or not head.startswith(self.head):
            self.offset, self.start, self.rest = 0, 0, b''
        self.head = head
        if size == self.offset:
            return []
        with open(self.path, 'rb') as log:
            log.seek(self.offset)
            added = log.read()
        self.offset += len(added)
        *whole, self.rest = (self.rest + added).split(b'\n')
        return [line.partition(PLUGIN)[2].decode('utf-8', 'replace').rstrip('\r') for line in whole if PLUGIN in line]

    def place(self):
        """Where the next reader goes on: the first byte not yet given out."""
        return {'offset': self.offset - len(self.rest), 'head': self.head.decode('latin-1')}

    def beginning(self):
        """Where this reader began, for one who wants all of it."""
        return {'offset': self.start, 'head': self.head.decode('latin-1')}
