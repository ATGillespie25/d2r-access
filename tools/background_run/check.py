"""Plays check scripts in the game in the background: gets the game to where each one starts, sends its commands and
judges what the mod said. docs/testing.md, "Check scripts"."""
import os
from pathlib import Path
import re
import shutil
import time

import client
from front import STOLEN
import guard
from log_tail import LogTail
import run as runner
import script as scripts
import session as run

NAMED = {'title': 'at the title', 'main menu': 'at the main menu', 'play': 'in play', 'window': 'in a level with a window open', 'other': 'elsewhere'}
# (where the game is, where a script starts): the key that leads towards it. Anything else can not be got to.
TOWARDS = {('title', 'main menu'): 'space', ('title', 'play'): 'space', ('main menu', 'play'): 'enter', ('window', 'play'): 'escape',
           ('other', 'main menu'): 'escape', ('other', 'play'): 'escape'}
# The game's own "Press Any Key to Begin", before which it takes no key, and the line with which each session of the log starts.
TITLE_READY, SESSION = '[modal] TitleScreenPanel/InputPrompt', 'd2r-access loaded.'
NEWS = ('[speech] interrupts: ', '[speech] queued: ', '[ui] target="PanelManager"')


class CannotGet(Exception):
    """The game can't be brought to where a script starts; the message says why."""


class NotArranged(Exception):
    """A "given" did not come about, which says nothing of the mod; the message says which and the answer."""


def news(lines):
    return any(line.startswith(NEWS) for line in lines)


class Game:
    """The connection of one run, with what of it has to be remembered from one script to the next."""
    def __init__(self, connection, session):
        self.connection, self.session, self.held = connection, session, []
        self.waited = 0.0  # seconds spent waiting for the mod to settle, for the times that are told

    def do(self, command):
        """(earlier, lines, answer), as Client.do; these lines are printed for good."""
        began = time.monotonic()
        result = self.connection.do(command)
        if command == 'settle':
            self.waited += time.monotonic() - began
        self.connection.printed()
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
            fields = dict(re.findall(r'([a-z-]+)=(\S*)', self.do('status')[2]))
            panels = fields.get('panels', '').split(',')
            # BlockingPanel is the game's own wait box, "Connecting to Battle.net" on the title, and takes no key.
            if fields.get('loading') == '1' or 'LoadScreenPanel' in panels or 'BlockingPanel' in panels:
                continue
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
            return None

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
                        # Lines still expected are waited for as long as the mod goes on saying or opening things.
                        while news(window[start:]) and scripts.judge(script, step, window, answer, kept).may_yet_pass:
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
    def __init__(self, home, characters=None, make_session=None, out=print, note=lambda line: None):
        self.home, self.characters, self.make_session = Path(home), characters, make_session
        self.out, self.note = out, note
        self.game, self.character, self.ours, self.clean = None, None, False, True
        self.stolen = False  # a game of ours took the front: no other is started
        self.used = False    # the game of ours has had set-ups done to it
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

    def begin(self, character):
        folder = self.characters(character)
        if not (folder / f'{character}.d2s').is_file():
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
        if self.characters:
            if self.ours and (self.used or script.own_game or self.character != script.character):
                self.end()
            fresh = not self.ours
            if fresh:
                self.begin(script.character)
        else:
            fresh = True
            if not self.game:
                self.connect()
            if script.own_game:
                self.note(f'{script.name}: its set-ups go on top of what is in your run')
        if not self.game.has_character(script.character):
            raise CannotGet(f'the run has no character {script.character}')
        try:
            self.game.reach(script.start, self.note)
        except CannotGet:
            if fresh or not self.ours:
                raise
            self.end()  # a game of our own that a script left somewhere there is no way back from
            self.ready(script)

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
        began, times = time.monotonic(), None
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
            self.note(f'time {script.name}: {ended - began:.0f} s: start {ready - began:.0f}, set-ups {arranged - ready:.0f}, '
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
            return True
        for line in failed:
            self.out(line)
        if self.ours:
            self.end()  # the next script gets a game that this one has not touched
        return False

    def all(self, paths):
        """Whether all passed and everything was put back."""
        try:
            good = [self.one(path) for path in paths]
        finally:
            self.end()
        return all(good) and self.clean


def found(path):
    """The scripts of a file or a folder, in the order of their names."""
    path = Path(path)
    paths = sorted(path.glob('*.txt')) if path.is_dir() else [path]
    if not paths or not paths[0].is_file():
        raise run.Refused(f'there is no script in {path}')
    return paths


def check(path, home, saves=None, characters=None, game=None, out=print, note=lambda line: None, desktop='shared'):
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
    return Checker(home, folder, make, out, note).all(paths)

