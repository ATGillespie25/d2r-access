"""Mutes the sound of single processes with Windows' Core Audio, as the volume mixer does.

Windows remembers a mute when a program ends muted. So a reference to every session is kept, and with it the sound can be
put back even after the program has gone (tried on 2026-12-30).
"""
import ctypes as C
import uuid

ole32 = C.OleDLL('ole32')
Pointer, PointerOut = C.c_void_p, C.POINTER(C.c_void_p)


class Guid(C.Structure):
    _fields_ = [('bytes', C.c_ubyte * 16)]

    def __init__(self, text):
        super().__init__((C.c_ubyte * 16)(*uuid.UUID(text).bytes_le))


GuidIn = C.POINTER(Guid)
MMDeviceEnumerator = Guid('BCDE0395-E52F-467C-8E3D-C4579291692E')
IMMDeviceEnumerator = Guid('A95664D2-9614-4F35-A746-DE8DB63617E6')
IAudioSessionManager2 = Guid('77AA99A0-1BD6-484F-8BC7-2C654C9A9B6F')
IAudioSessionControl2 = Guid('BFB7FF88-7239-4FC9-8FA2-07C950BE9C6D')
ISimpleAudioVolume = Guid('87CE5498-68D6-44E5-9215-6DA47EF883D8')
ANY_CONTEXT = 23
RENDER, ACTIVE = 0, 1


def _method(interface, index, result, *types):
    table = C.cast(C.cast(interface, PointerOut)[0], PointerOut)
    return C.WINFUNCTYPE(result, Pointer, *types)(table[index])


def _call(interface, index, types=(), *values):
    return _method(interface, index, C.c_long, *types)(interface, *values)


def _release(*interfaces):
    for interface in interfaces:
        if interface:
            _method(interface, 2, C.c_ulong)(interface)


def _query(interface, wanted):
    out = Pointer()
    return out if _call(interface, 0, (GuidIn, PointerOut), C.byref(wanted), C.byref(out)) == 0 else None


def _sessions_of(device, pids):
    manager, listing, count = Pointer(), Pointer(), C.c_int()
    if _call(device, 3, (GuidIn, C.c_uint, Pointer, PointerOut), C.byref(IAudioSessionManager2), ANY_CONTEXT, None, C.byref(manager)):
        return
    if _call(manager, 5, (PointerOut,), C.byref(listing)) == 0:
        _call(listing, 3, (C.POINTER(C.c_int),), C.byref(count))
        for index in range(count.value):
            control = Pointer()
            if _call(listing, 4, (C.c_int, PointerOut), index, C.byref(control)):
                continue
            more, pid, name = _query(control, IAudioSessionControl2), C.c_uint(), C.c_wchar_p()
            if more:
                _call(more, 14, (C.POINTER(C.c_uint),), C.byref(pid))
                volume = _query(control, ISimpleAudioVolume) if pid.value in pids else None
                if volume:
                    _call(more, 13, (C.POINTER(C.c_wchar_p),), C.byref(name))
                    text = name.value
                    ole32.CoTaskMemFree(C.cast(name, Pointer))
                    yield text, volume
            _release(more, control)
    _release(listing, manager)


def sessions(pids):
    """(name, volume control) for each sound session of these processes on every output. The controls are the caller's."""
    enumerator, devices, count, found = Pointer(), Pointer(), C.c_uint(), []
    ole32.CoCreateInstance(C.byref(MMDeviceEnumerator), None, ANY_CONTEXT, C.byref(IMMDeviceEnumerator), C.byref(enumerator))
    if _call(enumerator, 3, (C.c_int, C.c_int, PointerOut), RENDER, ACTIVE, C.byref(devices)) == 0:
        _call(devices, 3, (C.POINTER(C.c_uint),), C.byref(count))
        for index in range(count.value):
            device = Pointer()
            if _call(devices, 4, (C.c_uint, PointerOut), index, C.byref(device)) == 0:
                found += _sessions_of(device, pids)
                _release(device)
    _release(devices, enumerator)
    return found


def muted(volume):
    value = C.c_int()
    _call(volume, 6, (C.POINTER(C.c_int),), C.byref(value))
    return bool(value.value)


def set_muted(volume, on):
    return _call(volume, 5, (C.c_int, Pointer), int(on), None) == 0


class Mute:
    def __init__(self):
        try:
            ole32.CoInitializeEx(None, 0)
        except OSError:
            pass  # another kind of COM thread already, which does as well
        self.held = {}

    def silence(self, pids, before=lambda: None):
        """Mutes what these processes have opened since the last call, and calls `before` ahead of each. How many
        sessions that were."""
        new = 0
        for name, volume in sessions(set(pids)):
            if name in self.held:
                _release(volume)
                continue
            self.held[name] = volume
            before()
            new += set_muted(volume, True)
        return new

    def give_back(self):
        """Unmutes all of them. Whether every one took it. A session that was muted before we came is unmuted too: a
        guard that was killed may have left it so, and the two can't be told apart."""
        return all([set_muted(volume, False) and not muted(volume) for volume in self.held.values()])
