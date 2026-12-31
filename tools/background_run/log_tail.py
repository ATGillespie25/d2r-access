"""Reads what the mod adds to its log, whole lines only, over a log that starts afresh with the game."""
from collections import deque
from pathlib import Path

PLUGIN = b'[Plugin:d2r-access] '
HEAD = 40  # bytes that hold the time of the first line, by which a new log is told from the old one, however long it is
CONTINUED = '    '  # stands before a line that goes on with the text of the one before it


class LogTail:
    def __init__(self, path, offset=None, head=None):
        """From `offset` in the log that begins with `head`, or from its end as it is now."""
        self.path = Path(path)
        self.head, self.offset, self.rest = b'', 0, b''
        self.unread = deque()  # (line, where the one after it begins)
        self.given = 0         # where the first line not yet given out begins
        try:
            with open(self.path, 'rb') as log:
                self.head, self.offset = log.read(HEAD), log.seek(0, 2)
        except (FileNotFoundError, PermissionError):
            pass
        if offset is not None:
            self.offset = offset
            self.head = head.encode('latin-1') if head else self.head
        self.given = self.start = self.offset

    def _read(self):
        """Takes in what has been added."""
        try:
            with open(self.path, 'rb') as log:
                head, size = log.read(HEAD), log.seek(0, 2)
                if size < self.offset or not head.startswith(self.head):
                    self.offset = self.start = self.given = 0
                    self.rest = b''
                self.head = head
                log.seek(self.offset)
                added = log.read()
        except (FileNotFoundError, PermissionError):  # a writer has it to itself, which is for a moment
            return
        begins = self.offset - len(self.rest)
        self.offset += len(added)
        *whole, self.rest = (self.rest + added).split(b'\n')
        for line in whole:
            begins += len(line) + 1
            _, ours, text = line.partition(PLUGIN)
            text = (text if ours else line).decode('utf-8', 'replace').rstrip('\r')
            if ours:
                self.unread.append((text, begins))
            elif text and not text.startswith('['):  # which every line of another writer does
                self.unread.append((CONTINUED + text, begins))

    def line(self):
        """The next line, without its time and the loader's own marks; None when there is none yet."""
        if not self.unread:
            self._read()
        if not self.unread:
            return None
        text, self.given = self.unread.popleft()
        return text

    def lines(self):
        """Every line there is by now."""
        return list(iter(self.line, None))

    def place(self):
        """Where the next reader goes on: after the last line given out."""
        return {'offset': self.given, 'head': self.head.decode('latin-1')}

    def beginning(self):
        """Where this reader began, for one who wants all of it."""
        return {'offset': self.start, 'head': self.head.decode('latin-1')}


class Added:
    """What any log gets from now on, whole lines as they stand there. It must not start afresh meanwhile."""
    def __init__(self, path):
        self.path, self.rest = Path(path), b''
        self.offset = self.path.stat().st_size if self.path.exists() else 0

    def lines(self):
        try:
            with open(self.path, 'rb') as log:
                log.seek(self.offset)
                added = log.read()
        except (FileNotFoundError, PermissionError):  # a writer has it to itself, which is for a moment
            return []
        self.offset += len(added)
        *whole, self.rest = (self.rest + added).split(b'\n')
        return [line.decode('utf-8', 'replace').rstrip('\r') for line in whole]
