"""A desktop of Windows that nobody looks at, for a run's windows. docs/engine-facts.md, "A desktop of its own".

This is an object of its own beside the one the owner works on (CreateDesktop), not one of Task View's. A window on it
can't be in front where the owner is. Nothing here ever switches to it.
"""
import ctypes as C
from ctypes import wintypes as W
import os
import subprocess

from desktop import bind, ended, kernel32, user32

PREFIX = 'd2r-access-'  # tests/test_driver_tests.cpp knows it: only there does the stand-in try to get to the front
GENERIC_ALL, READ_OBJECTS = 0x10000000, 0x1
OBJECT_NAME = 2  # UOI_NAME


class _StartupInfo(C.Structure):
    _fields_ = [('size', W.DWORD), ('reserved', W.LPWSTR), ('desktop', W.LPWSTR), ('title', W.LPWSTR),
                *((name, W.DWORD) for name in ('x', 'y', 'width', 'height', 'columns', 'rows', 'fill', 'flags')),
                ('show', W.WORD), ('more', W.WORD), ('data', C.c_void_p), ('input', W.HANDLE), ('output', W.HANDLE), ('error', W.HANDLE)]


class _ProcessInfo(C.Structure):
    _fields_ = [('process', W.HANDLE), ('thread', W.HANDLE), ('pid', W.DWORD), ('thread_id', W.DWORD)]


_create = bind(user32, 'CreateDesktopW', W.HANDLE, W.LPCWSTR, W.LPCWSTR, C.c_void_p, W.DWORD, W.DWORD, C.c_void_p)
_open = bind(user32, 'OpenDesktopW', W.HANDLE, W.LPCWSTR, W.DWORD, W.BOOL, W.DWORD)
_close = bind(user32, 'CloseDesktop', W.BOOL, W.HANDLE)
_join = bind(user32, 'SetThreadDesktop', W.BOOL, W.HANDLE)
_of_thread = bind(user32, 'GetThreadDesktop', W.HANDLE, W.DWORD)
_about = bind(user32, 'GetUserObjectInformationW', W.BOOL, W.HANDLE, C.c_int, C.c_void_p, W.DWORD, C.POINTER(W.DWORD))
_this_thread = bind(kernel32, 'GetCurrentThreadId', W.DWORD)
_start = bind(kernel32, 'CreateProcessW', W.BOOL, W.LPCWSTR, W.LPWSTR, C.c_void_p, C.c_void_p, W.BOOL, W.DWORD, C.c_void_p, W.LPCWSTR,
              C.POINTER(_StartupInfo), C.POINTER(_ProcessInfo))
_close_handle = bind(kernel32, 'CloseHandle', W.BOOL, W.HANDLE)


def here():
    """The name of the desktop that this thread's windows would be on. The owner's is "Default"."""
    name, size = C.create_unicode_buffer(256), W.DWORD()
    return name.value if _about(_of_thread(_this_thread()), OBJECT_NAME, name, C.sizeof(name), C.byref(size)) else ''


def exists(name):
    handle = _open(name, 0, False, READ_OBJECTS)
    if handle:
        _close(handle)
    return bool(handle)


def join(name):
    """Moves this thread there, for window messages don't go from one desktop to another. False if it is gone."""
    handle = _open(name, 0, False, GENERIC_ALL)
    return bool(handle and _join(handle))


class Process:
    """What of a Popen its user needs."""
    def __init__(self, info):
        _close_handle(info.thread)
        self.pid, self._handle = info.pid, info.process  # kept, so that its number isn't given to another meanwhile

    def poll(self):
        """None while it runs, as Popen.poll."""
        return 0 if ended(self.pid) is not False else None

    def __del__(self):
        _close_handle(self._handle)


class Desktop:
    """Windows removes it once its last handle is closed and the last program on it has ended. A program that is just
    starting isn't on it yet: closed too soon, the desktop goes and the program with it."""
    def __init__(self, name):
        if not name.startswith(PREFIX):
            raise ValueError(f'not a name for a desktop of ours: {name}')
        self.name, self._handle = name, _create(name, None, None, 0, GENERIC_ALL, None)
        if not self._handle:
            raise RuntimeError(f'Windows made no desktop for the run: {C.WinError(C.get_last_error())}')

    def __enter__(self):
        return self

    def __exit__(self, *_):
        self.close()

    def close(self):
        """Lets go of it. What runs there keeps it."""
        if self._handle:
            _close(self._handle)
            self._handle = None

    def launch(self, command, folder, flags):
        """Starts a program there, and with it all that it starts. Python's own subprocess can't: its STARTUPINFO drops
        lpDesktop without a word, and the windows come up before the owner."""
        start, info = _StartupInfo(desktop=self.name), _ProcessInfo()
        start.size = C.sizeof(start)
        line = C.create_unicode_buffer(subprocess.list2cmdline([os.fspath(part) for part in command]))
        if not _start(None, line, None, None, False, flags, None, os.fspath(folder), C.byref(start), C.byref(info)):
            raise C.WinError(C.get_last_error())
        return Process(info)
