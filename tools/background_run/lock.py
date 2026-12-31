"""A file that one process has to itself. Windows lets go of it when that process ends, however it ends."""
import msvcrt
from pathlib import Path
import time


class Lock:
    def __init__(self, folder, name):
        self.file = open(Path(folder) / name, 'a+b')

    def take(self):
        """Whether we have it now."""
        self.file.seek(0)
        try:
            msvcrt.locking(self.file.fileno(), msvcrt.LK_NBLCK, 1)
            return True
        except OSError:
            return False

    def close(self):
        self.file.close()


def held(folder, name):
    """Whether anybody has it. Never takes it to find out, or a guard that begins in that moment would find it taken: Windows
    lets nobody read what another has locked, not even from a file with nothing in it (tried, 2026-12-31)."""
    try:
        with open(Path(folder) / name, 'rb', buffering=0) as file:
            file.read(1)
        return False
    except FileNotFoundError:
        return False
    except PermissionError:
        return True


def patiently(use):
    """For a file that two programs use, such as run.json by the guard and the runner: Windows refuses the one while the other
    has it open, which is for a moment. Refused this often, it is something else."""
    for _ in range(200):
        try:
            return use()
        except PermissionError:
            time.sleep(0.01)
    return use()
