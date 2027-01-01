"""Folders beside the owner's installation from which tests play the game, several at once: hard links to its large data
files, copies of all else, and in them a build of the mod of our choice. docs/background/pool.md, "Test copies".

The owner's files are only read. A link can't be told from the file it leads to, so nothing here opens one for writing or
changes its attributes; `touched` finds out whether the game did.
"""
import hashlib
import json
import os
from pathlib import Path
import shutil
import stat
import time

from lock import patiently

STAGES = Path(r'C:\temp')  # where our worktrees stage their builds, docs/testing.md
INSTALLED = 'installed'
# Under data\ only. What the game was seen to rewrite there is smaller, and all that is smaller comes to 218 MB.
LINKED_FROM = 8 << 20
# Of the owner's play, or private, or dumps of the game's code. Under data\ no name is left out.
LEFT_OUT = {'mods', 'logs', 'crashes', 'explored', 'test', 'state.json', 'd2r.text.bin', 'd2r.text.json', 'blz-log.txt', 'dxdiag.txt'}
PLUGINS = Path('d2rloader/plugins')
BUILDING = 'd2r-access-building.lock'  # build.ps1 has this file to itself, in the folder it stages into, until it is through
MARK, STAMP = 'made-by-d2r-access-test-copy.txt', 'd2r-access-test-copy.json'


def of_the_mod(relative):
    """Whether this path in a game folder is of what a build of the mod puts there."""
    return (relative.parent == PLUGINS and relative.match('*d2r-access*.dll')) or relative.is_relative_to(PLUGINS / 'd2r-access/prism')


def built(folder):
    """When the mod in this game folder or staging folder was built, or None for a folder without one."""
    return max((dll.stat().st_mtime for dll in (Path(folder) / PLUGINS).glob('*d2r-access*.dll')), default=None)


def being_built(folder):
    """Whether build.ps1 is at work on this staging folder. Windows lets go of the file however the build ends."""
    try:
        with open(Path(folder) / BUILDING, 'rb'):
            return False
    except FileNotFoundError:
        return False
    except PermissionError:
        return True


def choose_build(asked, game, stages=STAGES):
    """The folder whose build of the mod is played: the one named, the owner's installation for "installed", else the
    newest staged one. Never one that is still being built."""
    if asked:
        folder = Path(game) if str(asked) == INSTALLED else Path(asked).resolve()
        if not built(folder):
            raise RuntimeError(f'there is no build of the mod in {folder / PLUGINS}')
        if being_built(folder):
            raise RuntimeError(f'the build in {folder} is still under way')
        return folder
    staged = [folder for folder in Path(stages).glob('*') if built(folder) and not being_built(folder)]
    return max(staged, key=built) if staged else choose_build(INSTALLED, game)


def about(build, game):
    """For the listener: which build is played, and whether it is older than the one the owner plays."""
    when, installed = built(build), built(game)
    which = f'the one installed in {build}' if Path(build) == Path(game) else str(build)
    older = '; the one installed in the owner\'s game is newer' if installed and installed > when else ''
    return f'Mod build played: {which}, of {time.strftime("%Y-%m-%d %H:%M", time.localtime(when))}{older}.'


def _files(root):
    """(path in it, the file, whether it is of the game's data), without what is left out."""
    for folder, names, found in os.walk(root):
        relative = Path(folder).relative_to(root)
        in_data = relative.parts[:1] and relative.parts[0].lower() == 'data'
        if not in_data:
            names[:] = [name for name in names if name.lower() not in LEFT_OUT]
            found = [name for name in found if name.lower() not in LEFT_OUT]
        for name in found:
            yield relative / name, Path(folder) / name, in_data


def _of_the_build(build):
    """What wanted_from() gives of the mod."""
    out = {}
    for relative, source, _ in _files(Path(build) / PLUGINS):
        if of_the_mod(PLUGINS / relative):
            about_it = source.stat()
            out[str(PLUGINS / relative)] = [about_it.st_size, about_it.st_mtime_ns, False, str(source)]
    return out


def wanted_from(game, build):
    """{path in the copy: [size, time, whether it is a link, the file it is made from]}"""
    out = {}
    for relative, source, in_data in _files(game):
        if not of_the_mod(relative):
            about_it = source.stat()  # of the file itself; what a folder's list says of a linked one can be old
            out[str(relative)] = [about_it.st_size, about_it.st_mtime_ns, bool(in_data and about_it.st_size >= LINKED_FROM), str(source)]
    return out | _of_the_build(build)


def _bare(wanted):
    """Without where each file comes from: the same build may be handed in from another folder."""
    return {name: each[:3] for name, each in wanted.items()}


def fingerprint(wanted):
    """A name for a copy made from `wanted`, as wanted_from() gives it: two that are alike have the same."""
    return hashlib.sha256(json.dumps(_bare(wanted), sort_keys=True).encode()).hexdigest()[:16]


def hand_in(build, to):
    """Copies the mod in the folder `build` to the folder `to`, which may be there already, for a check that waits or goes on
    while the next build is made in `build`."""
    to, before = Path(to), _of_the_build(build)
    if not to.exists():
        half = to.with_suffix('.half')
        shutil.rmtree(half, ignore_errors=True)
        for relative, (_, _, _, source) in before.items():
            (half / relative).parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(source, half / relative)
        patiently(lambda: os.replace(half, to))
    if being_built(build) or _of_the_build(build) != before:
        shutil.rmtree(to, ignore_errors=True)
        raise RuntimeError(f'{build} has changed meanwhile, so its build is not finished')


def _stamp(copy):
    try:
        return json.loads((Path(copy) / STAMP).read_text(encoding='utf-8'))
    except (OSError, ValueError):
        return None


def _unlock(remove_it, path, problem):
    """Some of the loader's files are read-only, and so are their copies. A file with a second name may be the owner's, and
    its attributes are the file's and not the name's, so that one is left as it is."""
    if not isinstance(problem, PermissionError) or os.stat(path).st_nlink != 1:
        raise problem
    os.chmod(path, stat.S_IWRITE)
    remove_it(path)


def _clear(copy):
    """Removes all in the folder but the mark, and with it the names of the linked files; the files themselves stay the
    owner's. Refused for a folder that isn't one of ours; an empty one may be taken for ours."""
    if not copy.is_symlink() and not copy.is_junction() and not any(copy.iterdir()):
        return
    if copy.is_symlink() or copy.is_junction() or not (copy / MARK).is_file():
        raise RuntimeError(f'{copy} is not a test copy made by this tool, so it was left')
    (copy / STAMP).unlink(missing_ok=True)
    for path in copy.iterdir():  # the mark last, so that what is left of a removal cut short is still known as ours
        if path.is_dir():
            shutil.rmtree(path, onexc=_unlock)  # which refuses a link to a folder
        elif path.name != MARK:
            try:
                path.unlink()
            except PermissionError as problem:
                if path.name.lower() not in LEFT_OUT:  # dxdiag.txt, which a program that outlives the game may still write
                    _unlock(os.unlink, path, problem)


def remove(copy):
    """Removes the folder, as _clear() says."""
    copy = Path(copy)
    if copy.exists():
        _clear(copy)
        (copy / MARK).unlink(missing_ok=True)
        copy.rmdir()


def current(copy, wanted):
    """Whether the copy is made from `wanted`, as wanted_from() gives it now."""
    stamp = _stamp(copy)
    return stamp is not None and _bare(stamp) == _bare(wanted)


def make(copy, game, build):
    """Makes the copy, or makes it anew if the owner's files or the build are others than those it was made from. Whether
    it had to."""
    copy, wanted = Path(copy), wanted_from(game, build)
    if current(copy, wanted):
        return False
    # The folder itself stays: the dxdiag.exe that the game starts outlives it and stands in it, and then Windows refuses.
    copy.mkdir(parents=True, exist_ok=True)
    _clear(copy)
    (copy / MARK).write_text('A copy of the game for tests. The large files under data are the owner\'s own, under a second name: never write to them.\n', encoding='utf-8')
    for relative, (_, _, linked, source) in wanted.items():
        to = copy / relative
        to.parent.mkdir(parents=True, exist_ok=True)
        if linked:
            os.link(source, to)  # never copied instead: they are some 40 GB
        else:
            shutil.copy2(source, to)
    if being_built(build) or wanted_from(game, build) != wanted:
        raise OSError(f'{build} has changed meanwhile, so its build is not finished')
    (copy / STAMP).write_text(json.dumps(wanted), encoding='utf-8')  # last: without it the copy isn't finished
    return True


def touched(copy):
    """The owner's files that this copy has links to and that are no longer what they were when it was made. Nothing for
    a folder that is no copy."""
    def same(size, when, source):
        try:
            now = os.stat(source)
        except OSError:
            return False
        return (now.st_size, now.st_mtime_ns) == (size, when)
    return [f'game files: {source}' for size, when, linked, source in (_stamp(copy) or {}).values() if linked and not same(size, when, source)]
