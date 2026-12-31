"""Plays check scripts in the game in the background: gets the game to where each one starts, sends its commands and
judges what the mod said. docs/testing.md, "Check scripts"."""
import itertools
import os
from pathlib import Path
import re
import shutil
import time

import client
from front import STOLEN
import guard
from log_tail import LogTail
import roster
import run as runner
import script as scripts
import session as run

NAMED = {'title': 'at the title', 'main menu': 'at the main menu', 'play': 'in play', 'window': 'in a level with a window open', 'other': 'elsewhere'}
# (where the game is, where a script starts): the key that leads towards it. Anything else can not be got to.
TOWARDS = {('title', 'main menu'): 'space', ('title', 'play'): 'space', ('main menu', 'play'): 'enter', ('window', 'play'): 'escape',
           ('other', 'main menu'): 'escape', ('other', 'play'): 'escape'}
# More keys than any way out of a game takes: the menu, two steps to "Save and Exit", a dead body and a window over it.
MOST_KEYS_OUT = 12
# The game's own "Press Any Key to Begin", before which it takes no key, and the line with which each session of the log starts.
TITLE_READY, SESSION = '[modal] TitleScreenPanel/InputPrompt', 'd2r-access loaded.'
NEWS = ('[speech] interrupts: ', '[speech] queued: ', '[ui] target="PanelManager"')


class CannotGet(Exception):
    """The game can't be brought to where a script starts; the message says why."""


class NotArranged(Exception):
    """A "given" did not come about, which says nothing of the mod; the message says which and the answer."""


def still_waited(window):
    """The line naming what the mod's settle still waits for, if the last settle that said so never ended."""
    found = []
    for line in window:
        if line.startswith('[test] settle still waits for '):
            found = [f'  {line.removeprefix("[test] ")}']
        elif re.match(r'\[test\] \d+ settle: ', line):
            found = []
    return found


def on_its_way(fields):
    """Whether the game is between two places, where the mod can be silent for as long as that takes."""
    panels = fields.get('panels', '').split(',')
    # BlockingPanel is the game's own wait box, "Connecting to Battle.net" on the title, and takes no key. Back from a
    # game, the menu stands before its list of characters does.
    return (fields.get('loading') == '1' or 'LoadScreenPanel' in panels or 'BlockingPanel' in panels
            or 'MainMenuLoadingPanel' in panels and 'CharacterSelectPanel' not in panels)


def status_fields(answer):
    return dict(re.findall(r'([a-z-]+)=(\S*)', answer))


def news(lines):
    return any(line.startswith(NEWS) for line in lines)


class Game:
    """The connection of one run, with what of it has to be remembered from one script to the next."""
    def __init__(self, connection, session):
        self.connection, self.session, self.held = connection, session, []
        self.waited = 0.0  # seconds spent waiting for the mod to settle, for the times that are told
        # (name of the copy that is played, name the script knows), so that scripts read the same whichever copy they get
        self.alias = None
        self.besides = {}  # news no line of the script expects, by the number of its step, which is judged twice

    def do(self, command):
        """(earlier, lines, answer), as Client.do; these lines are printed for good."""
        began = time.monotonic()
        result = self.connection.do(command)
        if command == 'settle':
            self.waited += time.monotonic() - began
        self.connection.printed()
        if self.alias:
            copy, known = self.alias
            earlier, lines = ([line.replace(copy, known) for line in each] for each in result[:2])
            result = earlier, lines, result[2].replace(copy, known)
        verb, _, name = command.partition(' ')
        if result[2] == 'done' and verb == 'hold':
            self.held.append(name)
        elif verb == 'release' and name in self.held:
            self.held.remove(name)
        return result

    def release_all(self):
        for name in list(self.held):
            self.do(f'release {name}')

    def title_ready(self):
        lines = LogTail(self.session.log, offset=0).lines()
        since = max((place for place, line in enumerate(lines) if line == SESSION), default=0)
        return any(line.startswith(TITLE_READY) for line in lines[since:])

    def has_character(self, name):
        return (self.session.folders()['saves'] / f'{name}.d2s').is_file()

    def look(self, out_of_band):
        """(place, status fields), once the game is at rest somewhere. A game that is starting or loading is waited for
        however long it takes: it has no time limit, and "run.py stop" ends the wait."""
        told = False
        while True:
            _, _, settled = self.do('settle')
            if settled != 'settled':
                raise CannotGet(f'the game does not come to rest: {settled}')
            fields = status_fields(self.do('status')[2])
            if on_its_way(fields):
                continue
            panels = fields.get('panels', '').split(',')
            if fields.get('playing') == '1':
                return 'play', fields
            if 'HUDPanel' in panels:
                return 'window', fields
            if 'CharacterSelectPanel' in panels and 'MainMenuPanel' in panels:
                return 'main menu', fields
            if self.title_ready():
                return ('title' if 'TitleScreenPanel' in panels else 'other'), fields
            if not told:
                out_of_band('waiting for the title screen')
                told = True

    def reach(self, target, out_of_band=lambda line: None):
        self.release_all()
        tried = set()
        while True:
            place, fields = self.look(out_of_band)
            if place == target:
                return
            key = TOWARDS.get((place, target))
            state = (place, fields.get('panels'), fields.get('focus'))
            # Enter anywhere but on a character could press anything.
            if not key or state in tried or (key == 'enter' and not fields.get('focus', '').startswith('ListItem')):
                raise CannotGet(f'the game is {NAMED[place]}, and this script starts {NAMED[target]}')
            tried.add(state)
            answer = self.do(f'press {key}')[2]
            if answer != 'done':
                raise CannotGet(f'"press {key}" on the way there: {answer}')

    def leave(self):
        """Back to the main menu from a game, by "Save and Exit" in the game's own menu."""
        self.release_all()
        for _ in range(MOST_KEYS_OUT):
            place, fields = self.look(lambda line: None)
            if place in ('main menu', 'title'):
                return
            paused = 'PauseLayout' in fields.get('panels', '')
            key = 'enter' if paused and fields.get('focus') == 'Exit' else 'up' if paused else 'escape'
            answer = self.do(f'press {key}')[2]
            if answer != 'done':
                raise CannotGet(f'"press {key}" on the way out of the game: {answer}')
        raise CannotGet('there is no way out of the game to the main menu')

    def choose(self, name, of):
        """Puts the main menu's list, which goes round, on the character `name`, one of `of`. Up is where it mostly is
        (roster.py)."""
        self.reach('main menu')
        for _ in range(of + 1):
            earlier, lines, _ = self.do('press up')
            if not any(line.startswith('[speech] ') for line in lines):
                more, later, _ = self.do('settle')
                earlier, lines = earlier + more, later
            if any(line.startswith('[speech] ') and f': {name}, ' in line for line in earlier + lines):
                return
        raise CannotGet(f'the list of characters never says {name}')

    def take(self, command, window):
        """A command whose lines, and what came before it began, all belong to the step at hand."""
        earlier, lines, answer = self.do(command)
        window += earlier + lines
        return answer

    def arrange(self, script):
        """Does the "given"s. A set-up waits for the game to show it and for nothing that is said."""
        for step in script.givens:
            answer = self.do(step.command)[2]
            if not answer.startswith('made '):
                raise NotArranged(f'line {step.number}, "given {step.command.partition(" ")[2]}": {answer}')

    def play(self, script):
        """None if the script passed, else the lines that say where it did not."""
        kept = {}

        def judged(step, lines, answer):
            verdict = scripts.judge(script, step, lines, answer, kept)
            if not verdict.passed:
                return scripts.report(script, step, verdict, lines, answer)
            kept.update(verdict.kept)
            self.besides[step.number] = [scripts.speech(lines)[index][1] for index in verdict.besides]
            return None

        self.besides = {}
        self.release_all()
        last = None  # (step, its lines, its answer): more may still come for it until the next command begins
        step, window, holding = None, [], False
        try:
            # Once, after all of them: what a set-up leaves being said would pass for the answer to the first command.
            if script.givens:
                self.do('settle')
            for step in script.steps:
                verb, _, rest = step.command.partition(' ')
                sent = step.repeat.command if step.repeat else 'settle' if verb == 'until' else step.command
                earlier, lines, answer = self.do(sent)
                if last:
                    last[1].extend(earlier)
                    if failed := judged(*last):
                        return failed
                if holding:  # what came while a key was held is the next step's, its release
                    window += earlier + lines
                else:
                    window = lines
                last, holding = None, False
                if not answer.startswith(scripts.REFUSED):
                    if verb == 'hold':
                        if failed := judged(step, [], answer):
                            return failed
                        holding = True
                        continue
                    if verb == 'until':
                        failed, answer = self.until(script, step, rest, window)
                        if failed:
                            return failed
                    elif not self.held:
                        if step.repeat:
                            failed, answer = self.repeat(script, step, window, answer)
                            if failed:
                                return failed
                        start = 0
                        if verb != 'settle' and not step.repeat:
                            self.take('settle', window)
                        # Lines still expected are waited for as long as the mod goes on saying or opening things, or the
                        # game is on its way somewhere.
                        while scripts.judge(script, step, window, answer, kept).may_yet_pass and (
                                news(window[start:]) or on_its_way(status_fields(self.take('status', window)))):
                            start = len(window)
                            self.take('settle', window)
                if failed := judged(step, window, answer):
                    return failed
                last = (step, window, answer)
            self.release_all()
            self.take('settle', last[1])
            return judged(*last)
        except (ConnectionError, client.NotThere) as gone:
            window = window + getattr(gone, 'lines', []) + self.connection.unread()
            out = [f'FAILED {script.name}: line {step.number}, "{step.command}": {gone}']
            out += [f'  expected: {each}' for each in step.expects] or ['  expected: done']
            out += still_waited(window)
            return out + [f'  came: {kind} {text}' for kind, text in scripts.speech(window)]

    def repeat(self, script, step, window, answer):
        """(failure, answer): after the first round, goes on as often as the step says or until the status has its words."""
        wanted, rounds = step.repeat, 1
        while not answer.startswith(scripts.REFUSED):
            self.take('settle', window)
            if wanted.times:
                if rounds == wanted.times:
                    break
            else:
                status = self.take('status', window)
                words = status.split()
                if all(word in words for word in wanted.until.split()):
                    break
                if rounds == scripts.MOST_ROUNDS or 'dead=1' in words:
                    said = [f'  came: {kind} {text}' for kind, text in scripts.speech(window)]
                    return [f'FAILED {script.name}: line {step.number}, "{step.command}": the status never said it, in {rounds} rounds',
                            f'  expected: {wanted.until}', f'  came: {status}'] + said, answer
            answer = self.take(wanted.command, window)
            rounds += 1
        return None, answer

    def until(self, script, step, words, window):
        """(failure, status): settles until the status has all these words. Given up once a round brings nothing new:
        nothing said, no window opened or shut, and the same status."""
        before = None
        while True:
            start = len(window)
            if before is not None:
                self.take('settle', window)
            status = self.take('status', window)
            if all(word in status.split() for word in words.split()):
                return None, status
            stable = re.sub(r'(updates|longest-gap|left-out)=\S+ ?', '', status)
            if stable == before and not news(window[start:]):
                said = [f'  came: {kind} {text}' for kind, text in scripts.speech(window)]
                return [f'FAILED {script.name}: line {step.number}, "{step.command}": the status never said it',
                        f'  expected: {words}', f'  came: {status}'] + said, status
            before = stable


class Checker:
    """Runs scripts in the order given. With `characters` it starts and ends games itself; without, it uses the run
    there is."""
    def __init__(self, home, characters=None, make_session=None, out=print, note=lambda line: None, fresh=False):
        self.home, self.characters, self.make_session = Path(home), characters, make_session
        self.out, self.note = out, note
        self.fresh = fresh  # a game of its own for every script
        self.game, self.character, self.ours, self.clean = None, None, False, True
        self.stolen = False  # a game of ours took the front: no other is started
        self.used = False    # the game of ours has had set-ups done to it
        self.copies = {}     # script's name: the character made for it alone, in the one game that they share
        self.left = 0.0      # seconds this script has spent getting out of the game before
        self.started = 0.0   # seconds this script has spent starting games and getting to its start

    def connect(self):
        session = run.load(self.home)
        if not session or not guard.alive(self.home):
            raise run.Refused('no run is under way; "run.py start" begins one, or give --saves')
        while True:  # the pipe takes one client, and the last one may only just have left it
            try:
                self.game = Game(client.Client(session, self.home), session)
                return
            except client.NotThere:
                if not guard.alive(self.home):
                    raise
                time.sleep(runner.LOOK_SECONDS)

    def prepare(self, paths):
        """A copy of its character for every script that can share a game. None can if a file is not understood."""
        sharing = []
        for path in paths:
            try:
                script = scripts.parse(path.read_text(encoding='utf-8-sig'), path.stem)
            except (OSError, UnicodeError, scripts.Mistake):
                continue  # told when its turn comes
            if not script.fresh and script.start != 'title' and (self.characters(script.character) / f'{script.character}.d2s').is_file():
                sharing.append(script)
        if len(sharing) < 2:
            return
        try:
            names = roster.build(self.home / 'copies', [(each.character, self.characters(each.character)) for each in sharing])
        except (OSError, ValueError) as problem:
            self.note(f'each script gets a game of its own: {problem}')
            return
        self.copies = {script.name: name for script, name in zip(sharing, names)}

    def begin(self, character):
        """A game with the folder of `character`, or with the copies for None."""
        folder = self.characters(character) if character else self.home / 'copies'
        if character and not (folder / f'{character}.d2s').is_file():
            raise run.Refused(f'there is no {character}.d2s in {folder}')
        try:
            runner.start(self.make_session(), self.home, folder, self.note)
        except run.Refused:
            self.stolen = STOLEN in '\n'.join(runner.said_by_guard(self.home))
            raise
        self.ours, self.character = True, character
        self.connect()

    def end(self):
        """Ends a game of our own, and tells what the guard could not put back."""
        if self.game:
            self.game.connection.close()
            self.game = None
        if not self.ours:
            return
        self.ours = False
        if guard.alive(self.home):
            runner.stop(self.home, out=lambda text: None)
        said = runner.said_by_guard(self.home)
        self.stolen = self.stolen or any(STOLEN in line for line in said)
        trouble = [line for line in said if 'CHANGED' in line or 'PROBLEM' in line or 'ERROR' in line]
        if run.load(self.home):
            trouble.append('not everything is put back; "run.py restore" goes on')
        for line in trouble:
            self.out(f'FAILED putting back: {line}')
        self.clean = self.clean and not trouble

    def keep_log(self, name):
        """The mod's log as this script leaves it, in logs/<name>.log: the next game writes a new one."""
        if not self.game:
            return
        try:
            (self.home / 'logs').mkdir(exist_ok=True)
            shutil.copyfile(self.game.session.log, self.home / 'logs' / f'{name}.log')
        except OSError as problem:
            self.note(f'{name}: its log could not be kept: {problem}')

    def why_gone(self):
        over = [line.split(' over: ', 1)[1] for line in runner.said_by_guard(self.home) if ' over: ' in line]
        return f'the game has gone ({over[-1]})' if over else 'the game has gone'

    def ready(self, script):
        """A game with the script's character, at the script's start."""
        copy = self.copies.get(script.name)
        holds = None if copy else script.character  # what the game must have been started with
        if self.characters:
            if self.ours and (self.character != holds or not copy and (self.used or script.own_game or script.fresh)):
                self.end()
            if self.ours and copy:
                self.leave()
            fresh = not self.ours
            if fresh:
                self.begin(holds)
        else:
            fresh = True
            if not self.game:
                self.connect()
            if script.own_game or script.fresh:
                self.note(f'{script.name}: it goes on top of what is in your run')
        self.game.alias = None
        name = copy or script.character
        if not self.game.has_character(name):
            raise CannotGet(f'the run has no character {name}')
        try:
            if copy:
                self.game.choose(copy, len(self.copies))
                self.game.alias = copy, script.character
            self.game.reach(script.start, self.note)
        except CannotGet:
            if fresh or not self.ours:
                raise
            self.end()  # a game of our own that a script left somewhere there is no way back from
            self.ready(script)

    def leave(self):
        """Saves and leaves the game that the last script played in. A game with no way out is ended."""
        began = time.monotonic()
        try:
            self.game.alias = None
            self.game.leave()
        except CannotGet as problem:
            self.note(str(problem))
            self.end()
        self.left = time.monotonic() - began

    def one(self, path):
        """Whether the script passed. What was wrong has been told."""
        if self.stolen:
            self.out(f'not run {path.stem}: a game before it took the front from whoever is at the computer, so no other is started')
            return False
        try:
            script = scripts.parse(path.read_text(encoding='utf-8-sig'), path.stem)
        except (OSError, UnicodeError, scripts.Mistake) as problem:
            self.out(f'FAILED {path.stem}: {problem}')
            return False
        began, times, self.left = time.monotonic(), None, 0.0
        try:
            self.ready(script)
            self.used = script.own_game
            times = self.game, self.game.waited, time.monotonic()
            self.game.arrange(script)
            arranged = time.monotonic()
            failed = self.game.play(script)
            self.keep_log(script.name)
            game, waited, ready = times
            ended = time.monotonic()
            waited = game.waited - waited
            self.note(f'time {script.name}: {ended - began:.0f} s: leaving the game before {self.left:.0f}, '
                      f'start {ready - began - self.left:.0f}, set-ups {arranged - ready:.0f}, '
                      f'waiting for speech {waited:.0f}, the rest {max(0.0, ended - arranged - waited):.0f}')
        except NotArranged as problem:
            self.keep_log(script.name)
            self.out(f'not run {script.name}: the situation did not come about: {problem}')
            if self.ours:
                self.end()
            return False
        except (CannotGet, run.Refused) as problem:
            self.out(f'not run {script.name}: {problem}')
            if self.ours:
                self.end()
            return False
        except (ConnectionError, client.NotThere):
            self.keep_log(script.name)
            self.out(f'not run {script.name}: {self.why_gone()}')
            self.end()
            return False
        if not failed:
            self.out(f'passed {script.name}')
            for text in itertools.chain(*self.game.besides.values()):
                self.note(f'  also told: {text}')
            return True
        for line in failed:
            self.out(line)
        if self.ours:
            self.end()  # the next script gets a game that this one has not touched
        return False

    def all(self, paths):
        """Whether all passed and everything was put back."""
        began = time.monotonic()
        try:
            if self.characters and not self.fresh:
                self.prepare(paths)
            good = [self.one(path) for path in paths]
        finally:
            self.end()
        self.note(f'time all: {time.monotonic() - began:.0f} s for {len(paths)} scripts')
        return all(good) and self.clean


def found(path):
    """The scripts of a file or a folder, in the order of their names."""
    path = Path(path)
    paths = sorted(path.glob('*.txt')) if path.is_dir() else [path]
    if not paths or not paths[0].is_file():
        raise run.Refused(f'there is no script in {path}')
    return paths


def check(path, home, saves=None, characters=None, game=None, out=print, note=lambda line: None, desktop='shared', fresh=False):
    """`saves` None: in the run there is. Else in runs of its own, with each script's prepared character for '', else
    with the folder or the prepared character named."""
    paths = found(path)
    if saves is None:
        return Checker(home, out=out, note=note).all(paths)
    if guard.alive(home):
        raise run.Refused('a run is under way; "run.py stop" ends it, or leave --saves away to check in it')

    def folder(name):
        return run.character_folder(saves or name, characters)
    # The run ends with this process, however this one ends.
    make = lambda: run.Session(game=str(game or run.GAME), until=os.getpid(), desktop=run.desktop_name(desktop))
    return Checker(home, folder, make, out, note, fresh).all(paths)

