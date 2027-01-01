"""What the guard asks Windows about processes, windows and the front, through ctypes.

Nothing here sends input or moves the pointer. The one window it brings to the front is the one the game took it from.
"""
import ctypes as C
from ctypes import wintypes as W
import subprocess
import uuid

user32 = C.WinDLL('user32', use_last_error=True)
kernel32 = C.WinDLL('kernel32', use_last_error=True)
powrprof = C.WinDLL('powrprof')


def bind(library, name, result, *arguments):
    function = getattr(library, name)
    function.restype, function.argtypes = result, arguments
    return function


_foreground = bind(user32, 'GetForegroundWindow', W.HWND)
_window_pid = bind(user32, 'GetWindowThreadProcessId', W.DWORD, W.HWND, C.POINTER(W.DWORD))
_visible = bind(user32, 'IsWindowVisible', W.BOOL, W.HWND)
_post = bind(user32, 'PostMessageW', W.BOOL, W.HWND, W.UINT, W.WPARAM, W.LPARAM)
_clip = bind(user32, 'GetClipCursor', W.BOOL, C.POINTER(W.RECT))
_client = bind(user32, 'GetClientRect', W.BOOL, W.HWND, C.POINTER(W.RECT))
_to_screen = bind(user32, 'ClientToScreen', W.BOOL, W.HWND, C.POINTER(W.POINT))
_position = bind(user32, 'SetWindowPos', W.BOOL, W.HWND, W.HWND, C.c_int, C.c_int, C.c_int, C.c_int, W.UINT)
_metric = bind(user32, 'GetSystemMetrics', C.c_int, C.c_int)
_dpi = bind(user32, 'SetProcessDpiAwarenessContext', W.BOOL, W.HANDLE)
_EnumProc = C.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)
_enum = bind(user32, 'EnumWindows', W.BOOL, _EnumProc, W.LPARAM)
_open = bind(kernel32, 'OpenProcess', W.HANDLE, W.DWORD, W.BOOL, W.DWORD)
_close = bind(kernel32, 'CloseHandle', W.BOOL, W.HANDLE)
_wait = bind(kernel32, 'WaitForSingleObject', W.DWORD, W.HANDLE, W.DWORD)
_program = bind(kernel32, 'QueryFullProcessImageNameW', W.BOOL, W.HANDLE, W.DWORD, W.LPWSTR, C.POINTER(W.DWORD))
_exit_code = bind(kernel32, 'GetExitCodeProcess', W.BOOL, W.HANDLE, C.POINTER(W.DWORD))
_times = bind(kernel32, 'GetProcessTimes', W.BOOL, W.HANDLE, C.c_void_p, C.c_void_p, C.c_void_p, C.c_void_p)
_terminate = bind(kernel32, 'TerminateProcess', W.BOOL, W.HANDLE, W.UINT)
_snapshot = bind(kernel32, 'CreateToolhelp32Snapshot', W.HANDLE, W.DWORD, W.DWORD)
_key = bind(user32, 'GetAsyncKeyState', W.SHORT, C.c_int)
_set_front = bind(user32, 'SetForegroundWindow', W.BOOL, W.HWND)
_allow_front = bind(user32, 'AllowSetForegroundWindow', W.BOOL, W.DWORD)
_class_name = bind(user32, 'GetClassNameW', C.c_int, W.HWND, W.LPWSTR, C.c_int)
_text = bind(user32, 'GetWindowTextW', C.c_int, W.HWND, W.LPWSTR, C.c_int)
_own_pid = bind(kernel32, 'GetCurrentProcessId', W.DWORD)
_ticks = bind(kernel32, 'GetTickCount', W.DWORD)

WM_CLOSE = 0x10
SW_SHOWNOACTIVATE = 4
HWND_BOTTOM = W.HWND(1)
# SWP: no size, no move, no activation, the owner stays, and don't wait for the window's own thread.
STAY_PUT = 0x1 | 0x2 | 0x10 | 0x200 | 0x4000
SYNCHRONIZE, PROCESS_TERMINATE, PROCESS_QUERY_LIMITED_INFORMATION = 0x100000, 0x1, 0x1000
VK_SHIFT, VK_TAB, VK_MENU = 0x10, 0x09, 0x12
STILL_ACTIVE = 259  # what GetExitCodeProcess gives for a process that hasn't begun to end
ERROR_INVALID_PARAMETER = 87  # what OpenProcess says of a pid that it finds no process for
DIALOG = '#32770'  # the class of every message box


class _LastInput(C.Structure):
    _fields_ = [('size', W.UINT), ('time', W.DWORD)]


class _Process(C.Structure):
    _fields_ = [('size', W.DWORD), ('usage', W.DWORD), ('pid', W.DWORD), ('heap', C.c_size_t), ('module', W.DWORD),
                ('threads', W.DWORD), ('parent', W.DWORD), ('priority', W.LONG), ('flags', W.DWORD), ('name', W.WCHAR * 260)]


_last_input = bind(user32, 'GetLastInputInfo', W.BOOL, C.POINTER(_LastInput))
_first = bind(kernel32, 'Process32FirstW', W.BOOL, W.HANDLE, C.POINTER(_Process))
_next = bind(kernel32, 'Process32NextW', W.BOOL, W.HANDLE, C.POINTER(_Process))


def real_pixels():
    """Coordinates as they are on the screen, not scaled for this process."""
    _dpi(C.c_void_p(-4))


def processes():
    """(pid, parent's pid, file name) of every process."""
    snapshot, entry, found = _snapshot(2, 0), _Process(), []
    entry.size = C.sizeof(_Process)
    more = _first(snapshot, C.byref(entry))
    while more:
        found.append((entry.pid, entry.parent, entry.name))
        more = _next(snapshot, C.byref(entry))
    _close(snapshot)
    return found


def named(names, everything=None):
    """The processes with one of these file names, given in lower case. `everything` is what processes() gave, for one who
    looks often and asks more than one thing of it."""
    return {pid for pid, _, name in everything or processes() if name.lower() in names}


def ask(pid):
    """The path of the program that this process runs; None if it runs and Windows won't say; False if there is no process
    to ask: it has gone or is about to, or is only just starting. One that starts is listed for a moment before it can be
    opened, and Windows then answers as for a pid that nothing has (2026-12-31). One that is closed to us, as a game
    started as administrator is, answers that we may not."""
    handle = _open(PROCESS_QUERY_LIMITED_INFORMATION, False, pid)
    if not handle:
        return False if C.get_last_error() == ERROR_INVALID_PARAMETER else None
    path, size, code = C.create_unicode_buffer(32768), W.DWORD(32768), W.DWORD(STILL_ACTIVE)
    found = _program(handle, 0, path, C.byref(size))
    if not found:  # a large game takes 40 to 110 ms to go (2026-12-31), has its exit code by then and no path any more
        _exit_code(handle, C.byref(code))
    _close(handle)
    return path.value if found else None if code.value == STILL_ACTIVE else False


def program(pid):
    """The path of the program that this process runs, or None if Windows doesn't say."""
    return ask(pid) or None


def programs(names, everything=None):
    """{pid: path of the program} of the processes with one of these file names that run. None is the path of one that
    Windows won't tell of. One that ask() finds no process for is left out, and whoever goes on looking meets it again if it
    was only starting."""
    found = {pid: ask(pid) for pid in named(names, everything)}
    if None in found.values():
        still = named(names)  # listed again only after the asking, so that one which has gone meanwhile is nobody's
        found = {pid: path for pid, path in found.items() if path is not None or pid in still}
    return {pid: path for pid, path in found.items() if path is not False}


def family(known, names, everything=None):
    """Those of `known` that still run, and what they started, as long as it has one of the names."""
    everything = everything or processes()
    found = {pid for pid, _, name in everything if pid in known and name.lower() in names}
    parents = set(known)
    while True:
        more = {pid for pid, parent, name in everything if parent in parents and name.lower() in names} - found
        if not more:
            return found
        found |= more
        parents |= more


def ended(pid):
    """Whether this process is over; None for a pid that can't be opened, which is one that is long gone."""
    handle = _open(SYNCHRONIZE, False, pid)
    if not handle:
        return None
    result = _wait(handle, 0)
    _close(handle)
    return result == 0


def began(pid):
    """When this process was started, on a clock that is good for comparing only; None if Windows doesn't say."""
    handle, times = _open(PROCESS_QUERY_LIMITED_INFORMATION, False, pid), [C.c_ulonglong() for _ in range(4)]
    if not handle:
        return None
    known = _times(handle, *(C.byref(each) for each in times))
    _close(handle)
    return times[0].value if known else None


def ancestors(pid):
    """(pid, file name) of the process that started this one, of the one that started that, and so on. It ends where one of
    them is gone: its number may be another's by now, which shows in that one being younger."""
    everything = {each: (parent, name) for each, parent, name in processes()}
    found, since = [], began(pid)
    while pid in everything:
        parent = everything[pid][0]
        when = began(parent) if parent in everything else None
        if when is None or since is None or when > since:
            break
        found.append((parent, everything[parent][1]))
        pid, since = parent, when
    return found


def terminate(pid):
    handle = _open(PROCESS_TERMINATE, False, pid)
    if handle:
        _terminate(handle, 1)
        _close(handle)


def end(pids):
    """Ends them at once, those that another one started first: the loader has a process that looks out for a crash of
    the game, and what it would show if it outlived it is not known."""
    parents = {pid: parent for pid, parent, _ in processes()}

    def depth(pid):
        above, steps = parents.get(pid), 0
        while above in pids and steps < len(pids):
            above, steps = parents.get(above), steps + 1
        return steps
    for pid in sorted(pids, key=depth, reverse=True):
        terminate(pid)


def window_pid(window):
    pid = W.DWORD()
    _window_pid(window, C.byref(pid))
    return pid.value


def windows(pids):
    """The visible windows of these processes, the front one first."""
    found = []

    @_EnumProc
    def look(window, _):
        if _visible(window) and window_pid(window) in pids:
            found.append(window)
        return True
    _enum(look, 0)
    return found


def foreground():
    return _foreground()


def showing(window):
    return bool(_visible(window))


def bring_to_front(window):
    """Whether Windows let us."""
    return bool(_set_front(window))


def keep_right_to_front():
    """Takes the right to come to the front from every program we have passed it on to by starting it, and keeps it. False
    if we have none, and so passed on none. docs/engine-facts.md, "Who may take the front"."""
    return bool(_allow_front(_own_pid()))


def switching_keys():
    """Whether Alt, Tab and Shift are down. No other key of the owner's is ever looked at."""
    return tuple(_key(code) < 0 for code in (VK_MENU, VK_TAB, VK_SHIFT))


def boxes(pids):
    """The titles of the message boxes these processes show."""
    found = []
    for window in windows(pids):
        name, title = C.create_unicode_buffer(16), C.create_unicode_buffer(200)
        _class_name(window, name, len(name))
        if name.value == DIALOG:
            _text(window, title, len(title))
            found.append(title.value)
    return found


def client_on_screen(window):
    size, corner = W.RECT(), W.POINT(0, 0)
    _client(window, C.byref(size))
    _to_screen(window, C.byref(corner))
    return corner.x, corner.y, corner.x + size.right, corner.y + size.bottom


def main_window(pids):
    """The largest, which is the game's own."""
    def area(window):
        left, top, right, bottom = client_on_screen(window)
        return (right - left) * (bottom - top)
    return max(windows(pids), key=area, default=None)


def put_behind(window):
    return bool(_position(window, HWND_BOTTOM, 0, 0, 0, 0, STAY_PUT))


def ask_to_close(window):
    _post(window, WM_CLOSE, 0, 0)


def clip():
    rect = W.RECT()
    _clip(C.byref(rect))
    return rect.left, rect.top, rect.right, rect.bottom


def whole_screen():
    left, top, width, height = (_metric(index) for index in (76, 77, 78, 79))  # SM_XVIRTUALSCREEN and on
    return left, top, left + width, top + height


def last_input():
    """When Windows last saw input from anywhere, on its own clock."""
    last = _LastInput(C.sizeof(_LastInput))
    _last_input(C.byref(last))
    return last.time


def idle_ms():
    return (_ticks() - last_input()) & 0xFFFFFFFF


class Display:
    """Whether the computer's display is on, as Windows tells whoever asks to be told. It tells of the state it is in
    now a moment after that, and of each change."""
    _Told = C.WINFUNCTYPE(W.ULONG, C.c_void_p, W.ULONG, C.c_void_p)
    STATES = {0: 'off', 1: 'on', 2: 'dimmed'}
    CONSOLE_DISPLAY_STATE = uuid.UUID('6fe69556-704a-47a0-8f24-c28d936fda47')  # GUID_CONSOLE_DISPLAY_STATE, winnt.h
    DEVICE_NOTIFY_CALLBACK, PBT_POWERSETTINGCHANGE, DATA = 2, 0x8013, 20       # powrprof.h, winuser.h; POWERBROADCAST_SETTING.Data

    class _Recipient(C.Structure):
        _fields_ = [('told', C.c_void_p), ('context', C.c_void_p)]

    def __init__(self):
        self.state, self._handle = None, C.c_void_p()  # None: not told yet
        self._told = self._Told(self._tell)            # kept: Windows calls it for as long as it is registered
        recipient = self._Recipient(C.cast(self._told, C.c_void_p), None)
        guid = (C.c_ubyte * 16).from_buffer_copy(self.CONSOLE_DISPLAY_STATE.bytes_le)
        _register(C.byref(guid), self.DEVICE_NOTIFY_CALLBACK, C.byref(recipient), C.byref(self._handle))

    def _tell(self, _, kind, setting):
        if kind == self.PBT_POWERSETTINGCHANGE and setting:
            self.state = self.STATES.get(W.DWORD.from_address(setting + self.DATA).value)
        return 0

    def close(self):
        if self._handle:
            _unregister(self._handle)
            self._handle = C.c_void_p()


_register = bind(powrprof, 'PowerSettingRegisterNotification', W.DWORD, C.c_void_p, W.DWORD, C.c_void_p, C.POINTER(C.c_void_p))
_unregister = bind(powrprof, 'PowerSettingUnregisterNotification', W.DWORD, C.c_void_p)


def launch_behind(command, folder, environment):
    """Starts a program whose window is not to be activated, and doesn't tie it to ours. The game has no console, so
    CREATE_NO_WINDOW does nothing to it. The stand-in of the tests has one, and its window took the owner's focus."""
    show = subprocess.STARTUPINFO()
    show.dwFlags |= subprocess.STARTF_USESHOWWINDOW
    show.wShowWindow = SW_SHOWNOACTIVATE
    return subprocess.Popen(command, cwd=folder, env=environment, startupinfo=show, close_fds=True, creationflags=subprocess.CREATE_NO_WINDOW,
                            stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
