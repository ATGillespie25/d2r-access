"""The runner's end of the pipe: sends a command, waits for its answer, and collects what the mod logged of it."""
import ctypes as C
from ctypes import wintypes as W
import json
import msvcrt
from pathlib import Path
import re
import time

import desktop
import log_tail
from log_tail import LogTail
from script import shown

GREETING = 'd2r-access test 5'  # src/test_driver.cpp
# The log is written by a thread of its own and drops lines when flooded. Nothing signals that the line that marks the
# end of a command was one of them, so after this long another command is sent for another mark.
MARK_SECONDS = 2
SECURITY = 0x100000 | 0x10000  # SECURITY_SQOS_PRESENT | SECURITY_IDENTIFICATION: the other end may not act as us
READ_WRITE, OPEN_EXISTING, PIPE_BUSY = 0xC0000000, 3, 231
TELL_SECONDS = 1  # the mod lets go within milliseconds, so this long means that somebody is there; only what is told hangs on it
_create = desktop.bind(desktop.kernel32, 'CreateFileW', W.HANDLE, W.LPCWSTR, W.DWORD, W.DWORD, C.c_void_p, W.DWORD, W.DWORD, W.HANDLE)
_server = desktop.bind(desktop.kernel32, 'GetNamedPipeServerProcessId', W.BOOL, W.HANDLE, C.POINTER(W.DWORD))


class NotThere(Exception):
    """Nobody has opened the pipe yet."""


class Busy(NotThere):
    """Another has the pipe, which takes one at a time, or had it until a moment ago: the mod has yet to let go of it."""


def patient(session, home, running, tell=lambda text: None):
    """A Client, once whoever has the pipe is through, for as long as `running` says that there is a game. Somebody who
    really is at work there is told of, once."""
    since, told = time.monotonic(), False
    while True:
        try:
            return Client(session, home)
        except Busy:
            if not running():
                raise
            if not told and time.monotonic() - since > TELL_SECONDS:
                told = True
                tell('another program talks to the game, and has to be through first')
            time.sleep(0.02)


class Client:
    def __init__(self, session, home):
        handle = _create(session.pipe, READ_WRITE, 0, None, OPEN_EXISTING, SECURITY, None)
        if handle in (None, W.HANDLE(-1).value):
            if C.get_last_error() == PIPE_BUSY:
                raise Busy('another program talks to the game')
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
        self.follow(session.log, Path(home) / 'seen.json')

    def follow(self, log, seen):
        """From the first line that no runner before this one has printed. `last` is the command it came after."""
        self.seen, place = seen, json.loads(seen.read_text(encoding='utf-8'))
        self.last = place.pop('last', None)
        self.log = LogTail(log, **place)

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
        try:
            self.pipe.write(command.encode() + b'\n')
            number, _, answer = self.read().partition(' ')
        except OSError as problem:  # of a pipe whose other end has closed, Windows says more than one thing
            raise ConnectionError('the game has gone') from problem
        return int(number), answer

    def do(self, command):
        """(earlier, lines, answer): what came of the command before this one after it was answered, and of this one up to
        its answer. What the log has beyond that stays unread, for the next do() or unread(). Call printed() once the lines
        are out."""
        number, answer = self.ask(command)
        earlier, lines, since = [], None, time.monotonic()
        while True:
            line = self.log.line()
            if line is None:
                if time.monotonic() - since > MARK_SECONDS:
                    try:
                        self.ask('status')
                    except ConnectionError as gone:
                        gone.lines = earlier + (lines or [])  # read already, so unread() will not have them
                        raise
                    since = time.monotonic()
                time.sleep(0.02)
                continue
            began, ended = (re.match(r'\[test\] ' + word + r'(\d+) ', line) for word in ('begins ', ''))
            if began and int(began[1]) == number:
                lines = []
            (earlier if lines is None else lines).append(line)
            if ended and int(ended[1]) >= number:
                self.last = shown(command)
                # Without its beginning, which the log lost, nothing tells the two apart.
                return ([], earlier, answer) if lines is None else (earlier, lines, answer)

    def unread(self):
        """What is in the log by now and has not been given out."""
        return list(iter(self.log.line, None))

    def printed(self):
        """No later runner prints again what this one was given."""
        self.seen.write_text(json.dumps(self.log.place() | {'last': self.last}), encoding='utf-8')


def worth_reading(line):
    """What the player would have heard, and what a test should know of."""
    return line.startswith(('[speech] ', log_tail.CONTINUED)) or re.match(r'\[test\] (?!(begins )?\d+ )', line) is not None
