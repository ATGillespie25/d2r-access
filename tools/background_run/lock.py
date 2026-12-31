"""A file that one process has to itself. Windows lets go of it when that process ends, however it ends."""
import msvcrt
from pathlib import Path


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
    """Whether anybody has it."""
    if not Path(folder).is_dir():
        return False
    lock = Lock(folder, name)
    try:
        return not lock.take()
    finally:
        lock.close()
