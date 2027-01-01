"""One run of the game in the background: what it is given, what is made for it, and how that is taken away again.

Everything a run makes is written down in run.json before it is made, so that it can be undone by whoever comes later.
"""
import contextlib
from dataclasses import asdict, dataclass, field
import filecmp
import json
import os
from pathlib import Path
import re
import secrets
import shutil
import time

import copies
from lock import Lock, patiently
import own_desktop

MOD = 'd2ra-test'  # and d2ra-test-1 and so on in the test copies
OURS = re.compile(re.escape(MOD) + r'(-\d+)?', re.I)
VARIABLE = 'D2R_ACCESS_TEST'  # src/test_mode.h
PIPE = 'd2r-access-test-'     # src/test_driver.cpp
GAME = Path(r'D:\SteamLibrary\steamapps\common\Diablo II Resurrected')
COPIES = Path(GAME.anchor) / 'd2r-test'  # the test copies, on the game's own drive, for a hard link can't leave it
HOME = Path(os.environ.get('LOCALAPPDATA', '.')) / 'd2r-access-test'
CHARACTERS = HOME / 'characters'  # a folder for each prepared character; only read
SAVES = Path.home() / 'Saved Games' / 'Diablo II Resurrected'
NAMES = ['d2r.exe', 'd2rloader.exe']
# Never opened: dumps of the game's code, which are large, and state.json, which is private to the loader.
NOT_OURS_TO_READ = {'d2r.text.bin', 'd2r.text.json', 'state.json'}
MARK = 'made-by-d2r-access-background-run.txt'
# Written into the test's copy of the game's Settings.json, under the game's own names. With the display off, a
# synchronised frame waits up to 266 ms (docs/engine-facts.md, "Running behind other windows"). The rest makes a game cheap,
# for several run at once: what it costs is in docs/background/pool.md, "One pool of games". Nothing under 1280x720: at 800x600 Enter on
# a character started no game (seen), probably because the game lays its widgets out for 1280x720 at least.
GAME_SETTINGS = {'VSync': 0, 'Framerate Cap': 60, 'Window Mode': 0, 'Screen Resolution (Windowed)': '1280x720', 'NVIDIA DLSS': 0, 'Resolution Scale': 50} | dict.fromkeys(
    ('Texture Quality', 'Texture Anisotropy', 'Character Detail', 'Environment Detail', 'Shadow Quality', 'Ambient Occlusion Quality',
     'Transparency Quality', 'Vfx Lighting Quality'), 0)


class Refused(Exception):
    """The run does not start, or can't be undone; the message says why."""


class GameRunning(Refused):
    """Somebody plays."""


@dataclass
class Session:
    game: str = str(GAME)
    saves: str = str(SAVES)
    command: list = field(default_factory=list)
    names: list = field(default_factory=lambda: list(NAMES))
    token: str = field(default_factory=lambda: secrets.token_hex(16))
    desktop: str = ''                          # of its own (own_desktop.py); '' for the owner's
    copy: int = 0                              # which test copy it plays in; 0 for the owner's installation
    copies: str = str(COPIES)                  # the folder of all test copies
    until: int = 0                             # a process whose end ends the run; 0 for none
    warm: bool = False                         # kept loaded between checks (warm.py)
    build: str = ''                            # the folder that a warm one's build of the mod came from
    built: float = 0                           # and when that was built
    made: list = field(default_factory=list)   # keys of folders()
    there: list = field(default_factory=list)  # the loader's backups, if they were there before and stay
    pids: list = field(default_factory=list)
    muted: bool = False
    ended: str = ''                            # why, once it is over

    def __post_init__(self):
        self.command = self.command or [str(Path(self.game) / 'D2RLoader.exe'), '-mod', self.mod]

    @property
    def mod(self): return f'{MOD}-{self.copy}' if self.copy else MOD
    @property
    def program_folder(self): return Path(self.command[0]).parent
    @property
    def plugins(self): return Path(self.game) / 'd2rloader' / 'plugins'
    @property
    def data(self): return self.plugins / 'd2r-access'
    @property
    def log(self): return Path(self.game) / 'd2rloader' / 'logs' / 'd2r-access.log'
    @property
    def loader_log(self): return self.log.with_name('d2rloader.log')
    @property
    def pipe(self): return '\\\\.\\pipe\\' + PIPE + self.token
    @property
    def backups(self): return Path(self.saves) / 'D2RLoader Backups' / self.mod  # the loader makes it, in the owner's folder

    def environment(self):
        return os.environ | {VARIABLE: f'{self.mod}/{self.token}'}

    def folders(self):
        """The only folders a run makes, and the only ones it removes beside the loader's backups of the test's saves."""
        return {'mod': Path(self.game) / 'mods' / self.mod, 'saves': Path(self.saves) / 'mods' / self.mod, 'data': self.data / 'test'}

    def parents(self):
        """Folders that a run may be the first to need; removed again if they were not there and are empty. Several runs
        at once may need the same: `_shared_folders`."""
        return [Path(self.game) / 'mods', Path(self.saves) / 'mods', self.backups.parent]

    def must_stay(self):
        """What a run must leave as it was: name, folder, and what tells the parts of it that are a run's own. In the
        save folder those are of every run, for others may come and go meanwhile."""
        shared = [Path(self.saves) / 'mods', self.backups.parent]
        return [('saves', Path(self.saves), lambda folder: folder.parent in shared and OURS.fullmatch(folder.name)),
                ('mod data', self.data, lambda folder: folder in (self.folders()['data'], self.data / 'prism')),
                ('loader settings', Path(self.game) / 'd2rloader' / 'config', lambda folder: False)]

    def of_its_folder(self, running):
        return {pid for pid, path in running.items() if path and Path(path).is_relative_to(self.program_folder)}

    def owners(self, running):
        """Those of `running`, {pid: path of the program or None}, that are the owner's: every game that isn't in a test
        copy, and one whose path Windows won't tell."""
        return {pid for pid, path in running.items() if path is None or not Path(path).is_relative_to(self.copies)}

    def describe(self, pids, running, everything):
        """Which processes these are and why they are in the way, for whoever has to explain it afterwards. `everything` is
        the desktop.processes() that `running` was found in."""
        listed = {pid: (parent, name) for pid, parent, name in everything}

        def about(pid):
            parent, name = listed.get(pid, (0, 'not listed'))
            starter = listed.get(parent, (0, 'which has ended'))[1]
            path = running[pid]
            why = ('whose path Windows does not tell' if path is None else
                   f'{path}, which is in the folder this run plays in' if pid not in self.owners(running) else
                   f'{path}, which is outside the test copies in {self.copies}')
            return f'process {pid}, {name}, started by process {parent}, {starter}, {why}'
        return '; '.join(about(pid) for pid in sorted(pids))

    def in_the_way(self, running):
        """Those of `running` beside which this run may not start: another in its own folder, and the owner's."""
        return self.owners(running) | self.of_its_folder(running)


def desktop_name(asked):
    """For what --desktop was given: a new one's, or none."""
    return own_desktop.PREFIX + 'run-' + secrets.token_hex(8) if asked == 'own' else ''


def character_folder(named, characters=None):
    """A folder as given, or the prepared character of that name."""
    given = Path(named)
    if len(given.parts) > 1 or given.is_absolute() or given.is_dir():
        return given
    return Path(characters or CHARACTERS) / named


def save(session, home):
    """All of it or nothing: a reader never meets half a file."""
    new = Path(home) / 'run.json.new'
    new.write_text(json.dumps(asdict(session), indent=1), encoding='utf-8')
    patiently(lambda: os.replace(new, Path(home) / 'run.json'))


def load(home):
    try:
        return Session(**json.loads(patiently(lambda: (Path(home) / 'run.json').read_text(encoding='utf-8'))))
    except FileNotFoundError:
        return None


def forget(home):
    patiently(lambda: (Path(home) / 'run.json').unlink(missing_ok=True))


def knows_test_mode(plugins):
    """Whether an installed build of the mod listens to the variable. An older one would start as in normal play: it
    would speak, and move the pointer."""
    word = VARIABLE.encode('utf-16-le')
    return any(word in dll.read_bytes() for dll in Path(plugins).glob('*d2r-access*.dll'))


def check(session, running, everything=()):
    """Why this run may not start, if so. `running` are the game's processes there are now, {pid: path of the program},
    found in `everything`, as desktop.processes() gave it."""
    if found := session.in_the_way(running):
        raise GameRunning(f'the game is running already: {session.describe(found, running, everything)}')
    if not Path(session.command[0]).exists():
        raise Refused(f'there is no {session.command[0]}')
    if not knows_test_mode(session.plugins):
        raise Refused(f'the build of the mod in {session.plugins} has no test mode')
    for folder in session.folders().values():
        if folder.exists():
            raise Refused(f'{folder} is there already, and not from a run this tool knows of')
    if not Path(session.saves).is_dir():
        raise Refused(f'there is no {session.saves}')


def _files(root, ours=lambda folder: False):
    """Never looks into a folder of `ours`: that of another run may go while we are at it."""
    for folder, names, files in os.walk(root):
        names[:] = [name for name in names if not ours(Path(folder) / name)]
        for name in files:
            if name.lower() not in NOT_OURS_TO_READ:
                yield (Path(folder) / name).relative_to(root)


@contextlib.contextmanager
def _shared_folders(session, home):
    """What the runs at one time have to know of each other, one at a time: {'new': the folders of parents() that were not
    there before the first of them, 'users': the runs' own homes}. Without it each would take a folder that another made
    for the owner's, and the last would leave it behind."""
    common = Path(home).parent if session.copy else Path(home)
    path, lock = common / 'shared.json', Lock(common, 'shared.lock')
    while not lock.take():  # held for as long as it takes to look at a few folders
        time.sleep(0.01)
    try:
        record = json.loads(path.read_text(encoding='utf-8')) if path.exists() else {'new': [], 'users': []}
        record['users'] = [user for user in record['users'] if (Path(user) / 'run.json').exists()]
        yield record
        new = path.with_suffix('.new')
        new.write_text(json.dumps(record), encoding='utf-8')
        os.replace(new, path)
    finally:
        lock.close()


def _enter(session, home):
    with _shared_folders(session, home) as record:
        record['new'] += [str(folder) for folder in session.parents() if not folder.exists() and str(folder) not in record['new']]
        record['users'] = sorted({*record['users'], os.path.abspath(home)})


def _leave(session, home, say):
    """The last of the runs removes what they were the first to need."""
    with _shared_folders(session, home) as record:
        record['users'] = [user for user in record['users'] if user != os.path.abspath(home)]
        for name in list(record['new']) if not record['users'] else []:
            folder = Path(name)
            if folder.exists() and any(folder.iterdir()):
                continue
            if folder.exists():
                folder.rmdir()
                say(f'removed {folder}, which was empty and new')
            record['new'].remove(name)


def keep_copies(session, home):
    """Copies of the owner's files, to compare with afterwards and to take back from if one has changed."""
    old = Path(home) / 'before'
    if old.exists():  # of a run that found a change: those are the only copies of how it was
        os.replace(old, Path(home) / f'before-{int(old.stat().st_mtime)}')
    half = Path(home) / 'before.half'
    shutil.rmtree(half, ignore_errors=True)
    for name, root, ours in session.must_stay():
        (half / name).mkdir(parents=True)
        for file in list(_files(root, ours)):
            to = half / name / file
            to.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(root / file, to)
    os.replace(half, old)


def changed(session, home):
    """The owner's files that are not what they were, as 'name: file'. None are put back by themselves: something else
    may have had a reason to write them."""
    different = []
    for name, root, ours in session.must_stay():
        kept = Path(home) / 'before' / name
        before, after = set(_files(kept)), set(_files(root, ours))
        different += [f'{name}: {file}' for file in sorted(before | after)
                      if file not in before or file not in after or not filecmp.cmp(kept / file, root / file, shallow=False)]
    return different


def keep_pace(settings):
    """GAME_SETTINGS in this copy of the game's settings; all else in it stays."""
    if settings.exists():
        settings.write_text(json.dumps(json.loads(settings.read_text(encoding='utf-8-sig')) | GAME_SETTINGS, indent=4), encoding='utf-8')


def prepare(session, home, characters=None):
    session.there = [str(session.backups)] if session.backups.exists() else []
    save(session, home)
    _enter(session, home)
    keep_copies(session, home)
    for key, folder in session.folders().items():
        session.made.append(key)
        save(session, home)
        folder.mkdir(parents=True)
        (folder / MARK).write_text('Made for one run by tools/background_run, and removed at its end.\n', encoding='utf-8')
    folders = session.folders()
    info = folders['mod'] / f'{session.mod}.mpq' / 'modinfo.json'
    info.parent.mkdir()
    info.write_text(json.dumps({'name': session.mod, 'savepath': session.mod + '/'}), encoding='utf-8')
    # The game's settings and the mod's, as the owner has them. From here on only the copies are written.
    for source, to in ((Path(session.saves) / 'Settings.json', folders['saves']), (session.data / 'settings.txt', folders['data'])):
        if source.exists():
            shutil.copy2(source, to)
    keep_pace(folders['saves'] / 'Settings.json')
    for file in sorted(Path(characters).iterdir()) if characters else []:
        if file.is_file() and file.name.lower() not in NOT_OURS_TO_READ:
            shutil.copy2(file, folders['saves'])


def _remove(folder):
    if folder.is_symlink() or folder.is_junction():
        raise Refused(f'{folder} leads somewhere else, so it was left')
    shutil.rmtree(folder)


def _remove_made(folder):
    """Only what bears our mark: a folder that somebody else made in the same moment is theirs."""
    if (folder / MARK).exists():
        _remove(folder)
    elif not any(folder.iterdir()):
        folder.rmdir()
    else:
        raise Refused(f'{folder} does not bear the mark of a run, so it was left')


def undo(session, home, say, owner_plays=False):
    """Takes away what prepare made and what the game added to it. The game must be over. Safe to repeat. Gives back which
    of the owner's files have changed. With `owner_plays` their own game runs, and what that may have written is only said."""
    for key in list(session.made):
        folder = session.folders()[key]
        if folder.exists():
            _remove_made(folder)
            say(f'removed {folder}')
        session.made.remove(key)
        save(session, home)
    if session.backups.exists() and str(session.backups) not in session.there:
        _remove(session.backups)
        say(f'removed {session.backups}')
    _leave(session, home, say)
    if not (Path(home) / 'before').exists():
        return []  # it never came to changing anything, or this is the second time
    different, linked = changed(session, home), copies.touched(session.game)
    unsure = different if owner_plays else []
    if unsure:
        say(f'the owner\'s own game has started and may have written these: {", ".join(unsure)}. As they were: {Path(home) / "before"}')
    different = linked if unsure else different + linked
    for file in different:
        say(f'CHANGED during the run, {file}. As it was: {Path(home) / "before"}')
    if not different and not unsure:
        shutil.rmtree(Path(home) / 'before', ignore_errors=True)
        say("the owner's saves, the mod's data and the loader's settings are byte for byte what they were"
            + ("; the owner's game files that the copy has links to have their size and time" if session.copy else ''))
    return different
