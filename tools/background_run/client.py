"""The runner's end of the pipe: sends a command, waits for its answer, and collects what the mod said meanwhile."""
import ctypes as C
from ctypes import wintypes as W
import json
import msvcrt
from pathlib import Path
import re
import time

import desktop
from log_tail import LogTail

GREETING = 'd2r-access test 1'  # src/test_driver.cpp
# The log is written by a thread of its own and drops lines when flooded. Nothing signals that the line that marks the
# end of a command was one of them, so after this long another command is sent for another mark.
MARK_SECONDS = 2
SECURITY = 0x100000 | 0x10000  # SECURITY_SQOS_PRESENT | SECURITY_IDENTIFICATION: the other end may not act as us
READ_WRITE, OPEN_EXISTING = 0xC0000000, 3
_create = desktop.bind(desktop.kernel32, 'CreateFileW', W.HANDLE, W.LPCWSTR, W.DWORD, W.DWORD, C.c_void_p, W.DWORD, W.DWORD, W.HANDLE)
_server = desktop.bind(desktop.kernel32, 'GetNamedPipeServerProcessId', W.BOOL, W.HANDLE, C.POINTER(W.DWORD))


class NotThere(Exception):
    """Nobody has opened the pipe yet."""


class Client:
    def __init__(self, session, home):
        handle = _create(session.pipe, READ_WRITE, 0, None, OPEN_EXISTING, SECURITY, None)
        if handle in (None, W.HANDLE(-1).value):
            raise NotThere(f'the mod can not be reached: {C.WinError(C.get_last_error())}')
        self.pipe = open(msvcrt.open_osfhandle(handle, 0), 'r+b', buffering=0)
        pid = W.DWORD()
        _server(handle, C.byref(pid))
        if pid.value not in session.pids:
            self.close()
            raise RuntimeError(f'the pipe belongs to process {pid.value}, which is none of this run')
        self.rest = b''
        if (greeting := self.read()) != GREETING:
            raise RuntimeError(f'not a mod this runner knows how to talk to: {greeting!r}')
        self.seen = Path(home) / 'seen.json'
        self.log = LogTail(session.log, **json.loads(self.seen.read_text(encoding='utf-8')))

    def close(self):
        self.pipe.close()

    def __enter__(self):
        return self

    def __exit__(self, *_):
        self.close()

    def read(self):
        while b'\n' not in self.rest:
            more = self.pipe.read(4096)
            if not more:
                raise ConnectionError('the game has gone')
            self.rest += more
        line, _, self.rest = self.rest.partition(b'\n')
        return line.decode('utf-8', 'replace')

    def ask(self, command):
        """(number, answer). Waits for as long as the mod takes."""
        if not command.isascii() or '\n' in command:
            raise ValueError('a command is one line of plain letters')
        self.pipe.write(command.encode() + b'\n')
        number, _, answer = self.read().partition(' ')
        return int(number), answer

    def do(self, command):
        """The answer, and every line of the mod's log from the last command's up to the end of this one's."""
        number, answer = self.ask(command)
        lines, since = [], time.monotonic()
        while True:
            for line in self.log.lines():
                lines.append(line)
                mark = re.match(r'\[test\] (\d+) ', line)
                if mark and int(mark[1]) >= number:
                    self.seen.write_text(json.dumps(self.log.place()), encoding='utf-8')
                    return answer, lines
            if time.monotonic() - since > MARK_SECONDS:
                self.ask('status')
                since = time.monotonic()
            time.sleep(0.02)


def worth_reading(line):
    """What the player would have heard, and what a test should know of."""
    return line.startswith('[speech] ') or re.match(r'\[test\] (?!\d+ )', line) is not None
