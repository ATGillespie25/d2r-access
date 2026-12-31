"""Copies of prepared characters under names of their own, so that one game can play many scripts: each gets a character
that nothing has been done to. A name and the checksum over it: docs/engine-facts.md."""
import itertools
import os
from pathlib import Path
import shutil
import string
import struct

NAME_AT, NAME_BYTES, CHECKSUM_AT, PLAYED_AT, LONGEST = 0x12B, 16, 0x0C, 0x20, 15


def checksum(data):
    total = 0
    for place, byte in enumerate(data):
        if CHECKSUM_AT <= place < CHECKSUM_AT + 4:
            byte = 0
        total = (((total << 1) | (total >> 31)) + byte) & 0xFFFFFFFF
    return total


def renamed(data, name, later=0):
    """The .d2s `data` as the character `name`. ValueError for a file that is not one, so that nothing is written from a
    wrong idea of it. `later` is added to the time it was last played, by which the game orders its list."""
    if data[:4] != b'\x55\xAA\x55\xAA' or len(data) < NAME_AT + NAME_BYTES or struct.unpack_from('<I', data, CHECKSUM_AT)[0] != checksum(data):
        raise ValueError('not a character file as we know it')
    out = bytearray(data)
    out[NAME_AT:NAME_AT + NAME_BYTES] = name.encode('ascii').ljust(NAME_BYTES, b'\0')
    struct.pack_into('<I', out, PLAYED_AT, struct.unpack_from('<I', data, PLAYED_AT)[0] + later)
    struct.pack_into('<I', out, CHECKSUM_AT, checksum(out))
    return bytes(out)


def names(wanted, had=()):
    """A name for each of `wanted`, a list of prepared characters: the character's own with letters after it, which is all
    the game takes. None is one of another's, or of `had`. ValueError once all are used, which is after 676."""
    taken, out = {one.lower() for one in (*wanted, *had)}, []
    suffixes = (''.join(letters) for letters in itertools.product(string.ascii_lowercase, repeat=2))
    for base in wanted:
        name = next((base[:LONGEST - 2] + suffix for suffix in suffixes if (base[:LONGEST - 2] + suffix).lower() not in taken), None)
        if not name:
            raise ValueError(f'no name is left for another copy of {base}')
        taken.add(name.lower())
        out.append(name)
    return out


def build(folder, sources):
    """Fills `folder`, emptied first, with a copy of each source (character, the folder it is prepared in) and says the
    names, in the same order.

    The last is made the last played, so that the list has them in reverse. A game played puts its character first, and
    then the next one to be played is always at the end, one step up from the first."""
    folder = Path(folder)
    shutil.rmtree(folder, ignore_errors=True)
    folder.mkdir(parents=True)
    out = names([character for character, _ in sources])
    for order, ((character, source), name) in enumerate(zip(sources, out)):
        for path in Path(source).iterdir():
            if path.stem.lower() != character.lower():
                # What all characters have together, such as the shared stash, comes along once.
                shutil.copy2(path, folder / path.name)
            elif path.suffix.lower() == '.d2s':
                (folder / f'{name}.d2s').write_bytes(renamed(path.read_bytes(), name, order))
            else:
                shutil.copy2(path, folder / f'{name}{path.suffix}')
    return out


def add(folder, character, source, had):
    """Puts a copy of `character`, prepared in `source`, into the save folder of a game that is loaded, under a name that is
    none of `had`. Its name. The game reads the folder whenever something in it changes, so the character's own file comes
    last and whole."""
    folder, source = Path(folder), Path(source)
    [name] = names([character], had)
    data = renamed((source / f'{character}.d2s').read_bytes(), name)
    for path in source.iterdir():
        if path.stem.lower() == character.lower() and path.suffix.lower() != '.d2s':
            shutil.copy2(path, folder / f'{name}{path.suffix}')
    new = folder / f'{name}.new'
    new.write_bytes(data)
    os.replace(new, folder / f'{name}.d2s')
    return name
