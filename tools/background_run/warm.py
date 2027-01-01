"""Test copies whose game stays loaded for the next script of whoever's turn it is. docs/background/pool.md, "Warm copies".

A warm copy is a run like any other, on a desktop of its own and with a guard of its own. Its guard also brings the game to
the main menu, at first and after each check, and ends it as soon as the owner starts Diablo. A check plays in it by the pipe
and gives every script a character that the game has not had before: the game follows what is put into its save folder.
"""
import json
import os
from pathlib import Path
import threading
import time

import client
import desktop
import guard
import roster
import run as runner
import session as run

# How many characters the game has at a time, the one to be played and the one before it. Never another number: rows that the
# list has when the menu opens stay until it opens again, so one more would not be listed and one fewer leaves a dead row.
ROWS = 2
REST = 'rest'         # the runner asks the guard for the main menu
AT_REST = 'at-rest'   # the guard says that the game is there
KNOWN = 'warm.json'   # the names this game has had, how many scripts it has played, and whether "run.py warm" asked for it
OWNER_PLAYS = 'the owner has started Diablo'

# Programs that a command of a tool passes through and that end with it. What started them lives longer.
PASSING = {'bash', 'sh', 'zsh', 'pwsh', 'powershell', 'cmd', 'python', 'pythonw', 'py', 'rtk', 'env', 'timeout', 'conhost', 'cmake', 'ctest', 'ninja'}
ASSISTANT = 'CLAUDE_PID'  # Claude Code sets it for the commands it runs (seen in 2.1.358)
WINDOWS_OWN = 'explorer'  # which starts what the user starts, and lives until they log off


def tie(ancestors=None, environment=os.environ):
    """The process that warm copies end with, unless another is named: the assistant, if it says in the environment which one
    it is, else the nearest one above us that is no shell, such as a terminal. For a shell started from Windows itself, that
    shell. None if a process in between has gone, as Git Bash's own do: then nothing says which of the others stays."""
    named = environment.get(ASSISTANT, '')
    if named.isdigit() and desktop.ended(int(named)) is False:
        return int(named)
    outermost = None
    for pid, name in desktop.ancestors(os.getpid()) if ancestors is None else ancestors:
        bare = name.lower().removesuffix('.exe')
        if bare == WINDOWS_OWN and outermost:
            return outermost
        if bare not in PASSING:
            return pid
        outermost = pid
    return None


def standing(home):
    """{copy: its session} of the warm copies that are up."""
    out = {}
    for name, own in runner.homes(home):
        session = run.load(own) if name and guard.alive(own) else None
        if session and session.warm:
            out[session.copy] = session
    return out


def end(homes):
    """Ends the runs in these folders, all at the same time."""
    for own in homes:
        (own / 'stop').write_text('')
    while any(guard.alive(own) for own in homes):
        time.sleep(runner.LOOK_SECONDS)


def someone(characters):
    """A prepared character, for a game to have any at all."""
    found = sorted(folder.name for folder in Path(characters).glob('*') if (folder / f'{folder.name}.d2s').is_file())
    if not found:
        raise run.Refused(f'there is no prepared character in {characters}')
    return found[0]


def asked(own):
    """Whether the game that is up here is one that "run.py warm" asked for."""
    session = run.load(own)
    return bool(session and session.warm and known(own).get('asked'))


def mark_asked(own):
    (Path(own) / KNOWN).write_text(json.dumps(known(own) | {'asked': True}), encoding='utf-8')


def about(name, own, session):
    """One line for the listener."""
    state = ('ending' if (own / 'stop').exists() else 'at the main menu, ready' if (own / AT_REST).exists() else 'in use by a check, or on its way to the main menu')
    when = time.strftime('%Y-%m-%d %H:%M', time.localtime(session.built))
    played = known(own)['played']
    until = Path(desktop.program(session.until) or 'which has ended').name
    return (f'{name} is warm: {state}. It has the build of {when} from {session.build}, has played {played} script{"s" * (played != 1)}, '
            f'and ends with process {session.until}, {until}, unless another uses the pool by then.')


def known(own):
    try:
        return json.loads((Path(own) / KNOWN).read_text(encoding='utf-8'))
    except FileNotFoundError:
        return {'names': [], 'played': 0}


class Kept:
    """A warm copy as a check uses it. `make` gives the session of a new game there, `characters` the folder of a prepared
    character, and `first` is one of them. `wanted` says whether a new game here takes the place of one that was asked for."""
    def __init__(self, own, make, characters, first, wanted=lambda: False):
        self.own, self.make, self.characters, self.first, self.wanted = Path(own), make, characters, first, wanted

    def up(self):
        return guard.alive(self.own)

    def launch(self, out):
        """Starts the game, and doesn't wait for it. The guard brings it to the main menu."""
        folder = self.own / 'copies'
        try:
            names = roster.build(folder, [(self.first, self.characters(self.first))] * ROWS)
        except (OSError, ValueError) as problem:
            raise run.Refused(f'no game can be kept with the character {self.first}: {problem}') from problem
        self.remember({'names': names, 'played': 0, 'asked': self.wanted()})
        runner.start(self.make(), self.own, folder, out, wait=False)

    def attach(self, out):
        """Until the mod answers. Whether the game had to be started for it."""
        new = not self.up()
        if new:
            self.launch(out)
        runner.wait_for_mod(self.own, self.up)
        return new

    def taken(self):
        """We have the pipe, and with it the game."""
        (self.own / AT_REST).unlink(missing_ok=True)

    def hand_back(self):
        (self.own / REST).write_text('')

    def remember(self, what):
        (self.own / KNOWN).write_text(json.dumps(what), encoding='utf-8')

    def bring_in(self, character):
        """With the game at the main menu, a character it has not had takes the place of the one before the last. Its
        name."""
        saves, state = run.load(self.own).folders()['saves'], known(self.own)
        name = roster.add(saves, character, self.characters(character), state['names'])
        for old in {path.stem for path in saves.glob('*.d2s')} - {state['names'][-1], name}:
            for path in saves.glob(f'{old}.*'):
                run.patiently(path.unlink)
        self.remember(state | {'names': [*state['names'], name], 'played': state['played'] + 1})
        return name


class Rest:
    """The guard's part: gets the game to the main menu when it is asked to, in a thread, for the guard has to go on
    looking."""
    def __init__(self, session, home, say):
        self.session, self.home, self.say = session, Path(home), say
        self.wanted, self.thread, self.trouble = True, None, None

    def look(self):
        """Why the game can't be kept, or None."""
        if (self.home / REST).exists():
            run.patiently((self.home / REST).unlink)
            self.wanted = True
        if self.wanted and (self.home / 'seen.json').exists() and not (self.thread and self.thread.is_alive()):
            self.wanted = False
            self.thread = threading.Thread(target=self.go, daemon=True)
            self.thread.start()
        return self.trouble

    def connect(self):
        while True:
            try:
                return client.Client(self.session, self.home)
            except client.NotThere:  # not yet, or a check has it and will want this after itself too
                time.sleep(runner.LOOK_SECONDS)

    def go(self):
        import check  # here, for it imports the guard
        try:
            with self.connect() as connection:
                game = check.Game(connection, self.session)
                game.leave()
                game.reach('main menu')
                (self.home / AT_REST).write_text('')  # while nobody else can have the game
            self.say('warm: at the main menu')
        except (ConnectionError, OSError):
            pass  # the game has ended, which the guard sees for itself
        except (check.CannotGet, RuntimeError) as problem:
            self.trouble = f'the game can not be kept: {problem}'
