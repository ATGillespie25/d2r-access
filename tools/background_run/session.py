"""One run of the game in the background: what it is given, what is made for it, and how that is taken away again.

Everything a run makes is written down in run.json before it is made, so that it can be undone by whoever comes later.
"""
from dataclasses import asdict, dataclass, field
import filecmp
import json
import os
from pathlib import Path
import secrets
import shutil
import time

import own_desktop

MOD = 'd2ra-test'
VARIABLE = 'D2R_ACCESS_TEST'  # src/test_mode.h
PIPE = 'd2r-access-test-'     # src/test_driver.cpp
GAME = Path(r'D:\SteamLibrary\steamapps\common\Diablo II Resurrected')
HOME = Path(os.environ.get('LOCALAPPDATA', '.')) / 'd2r-access-test'
CHARACTERS = HOME / 'characters'  # a folder for each prepared character; only read
SAVES = Path.home() / 'Saved Games' / 'Diablo II Resurrected'
NAMES = ['d2r.exe', 'd2rloader.exe']
# Never opened: dumps of the game's code, which are large, and state.json, which is private to the loader.
NOT_OURS_TO_READ = {'d2r.text.bin', 'd2r.text.json', 'state.json'}
MARK = 'made-by-d2r-access-background-run.txt'
# Written into the test's copy of the game's Settings.json, under the game's own names. With the display off, a
# synchronised frame waits up to 266 ms (docs/engine-facts.md, "Running behind other windows").
GAME_SETTINGS = {'VSync': 0, 'Framerate Cap': 60}


class Refused(Exception):
    """The run does not start, or can't be undone; the message says why."""


@dataclass
class Session:
    game: str = str(GAME)
    saves: str = str(SAVES)
    command: list = field(default_factory=list)
    names: list = field(default_factory=lambda: list(NAMES))
    token: str = field(default_factory=lambda: secrets.token_hex(16))
    desktop: str = ''                          # of its own (own_desktop.py); '' for the owner's
    until: int = 0                             # a process whose end ends the run; 0 for none
    made: list = field(default_factory=list)   # keys of folders()
    there: list = field(default_factory=list)  # folders that were there before and stay
    pids: list = field(default_factory=list)
    muted: bool = False
    ended: str = ''                            # why, once it is over

    def __post_init__(self):
        self.command = self.command or [str(Path(self.game) / 'D2RLoader.exe'), '-mod', MOD]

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
    def backups(self): return Path(self.saves) / 'D2RLoader Backups' / MOD  # the loader makes it, in the owner's folder

    def environment(self):
        return os.environ | {VARIABLE: f'{MOD}/{self.token}'}

    def folders(self):
        """The only folders a run makes, and the only ones it removes beside the loader's backups of the test's saves."""
        return {'mod': Path(self.game) / 'mods' / MOD, 'saves': Path(self.saves) / 'mods' / MOD, 'data': self.data / 'test'}

    def parents(self):
        """Folders that a run may be the first to need; removed again if they were not there and are empty."""
        return [Path(self.game) / 'mods', Path(self.saves) / 'mods', self.backups.parent]

    def owners(self):
        """What a run must leave as it was: name, folder, and the parts of it that are the run's own."""
        return [('saves', Path(self.saves), [self.folders()['saves'], self.backups]),
                ('mod data', self.data, [self.folders()['data'], self.data / 'prism']),
                ('loader settings', Path(self.game) / 'd2rloader' / 'config', [])]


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
    _shared(lambda: os.replace(new, Path(home) / 'run.json'))


def load(home):
    try:
        return Session(**json.loads(_shared(lambda: (Path(home) / 'run.json').read_text(encoding='utf-8'))))
    except FileNotFoundError:
        return None


def forget(home):
    _shared(lambda: (Path(home) / 'run.json').unlink(missing_ok=True))


def _shared(use):
    """The guard and the runner both use run.json, and Windows refuses the one while the other has it open, which is for
    a moment. Refused this often, it is something else."""
    for _ in range(200):
        try:
            return use()
        except PermissionError:
            time.sleep(0.01)
    return use()


def knows_test_mode(plugins):
    """Whether an installed build of the mod listens to the variable. An older one would start as in normal play: it
    would speak, and move the pointer."""
    word = VARIABLE.encode('utf-16-le')
    return any(word in dll.read_bytes() for dll in Path(plugins).glob('*d2r-access*.dll'))


def check(session, running):
    """Why this run may not start, if so. `running` are the game's processes there are now."""
    if running:
        raise Refused('the game is running already')
    if not Path(session.command[0]).exists():
        raise Refused(f'there is no {session.command[0]}')
    if not knows_test_mode(session.plugins):
        raise Refused(f'the build of the mod in {session.plugins} has no test mode')
    for folder in session.folders().values():
        if folder.exists():
            raise Refused(f'{folder} is there already, and not from a run this tool knows of')
    if not Path(session.saves).is_dir():
        raise Refused(f'there is no {session.saves}')


def _files(root, without):
    if not root.is_dir():
        return
    for path in root.rglob('*'):
        if path.is_file() and path.name.lower() not in NOT_OURS_TO_READ and not any(path.is_relative_to(part) for part in without):
            yield path.relative_to(root)


def keep_copies(session, home):
    """Copies of the owner's files, to compare with afterwards and to take back from if one has changed."""
    old = Path(home) / 'before'
    if old.exists():  # of a run that found a change: those are the only copies of how it was
        os.replace(old, Path(home) / f'before-{int(old.stat().st_mtime)}')
    half = Path(home) / 'before.half'
    shutil.rmtree(half, ignore_errors=True)
    for name, root, without in session.owners():
        (half / name).mkdir(parents=True)
        for file in list(_files(root, without)):
            to = half / name / file
            to.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(root / file, to)
    os.replace(half, old)


def changed(session, home):
    """The owner's files that are not what they were, as 'name: file'. None are put back by themselves: something else
    may have had a reason to write them."""
    different = []
    for name, root, without in session.owners():
        kept = Path(home) / 'before' / name
        before, after = set(_files(kept, [])), set(_files(root, without))
        different += [f'{name}: {file}' for file in sorted(before | after)
                      if file not in before or file not in after or not filecmp.cmp(kept / file, root / file, shallow=False)]
    return different


def keep_pace(settings):
    """GAME_SETTINGS in this copy of the game's settings; all else in it stays."""
    if settings.exists():
        settings.write_text(json.dumps(json.loads(settings.read_text(encoding='utf-8-sig')) | GAME_SETTINGS, indent=4), encoding='utf-8')


def prepare(session, home, characters=None):
    session.there = [str(folder) for folder in [*session.parents(), session.backups] if folder.exists()]
    save(session, home)
    keep_copies(session, home)
    for key, folder in session.folders().items():
        session.made.append(key)
        save(session, home)
        folder.mkdir(parents=True)
        (folder / MARK).write_text('Made for one run by tools/background_run, and removed at its end.\n', encoding='utf-8')
    folders = session.folders()
    info = folders['mod'] / f'{MOD}.mpq' / 'modinfo.json'
    info.parent.mkdir()
    info.write_text(json.dumps({'name': MOD, 'savepath': MOD + '/'}), encoding='utf-8')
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


def undo(session, home, say):
    """Takes away what prepare made and what the game added to it. The game must be over. Safe to repeat."""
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
    for folder in session.parents():
        if folder.exists() and str(folder) not in session.there and not any(folder.iterdir()):
            folder.rmdir()
            say(f'removed {folder}, which was empty and new')
    if not (Path(home) / 'before').exists():
        return []  # it never came to changing anything, or this is the second time
    different = changed(session, home)
    for file in different:
        say(f'CHANGED during the run, {file}. As it was: {Path(home) / "before"}')
    if not different:
        shutil.rmtree(Path(home) / 'before', ignore_errors=True)
        say("the owner's saves, the mod's data and the loader's settings are byte for byte what they were")
    return different
