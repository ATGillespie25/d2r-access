"""Plays check scripts in the game in the background: gets the game to where each one starts, sends its commands and
judges what the mod said. docs/background/check-scripts.md."""
from dataclasses import dataclass
import itertools
from pathlib import Path
import re
import shutil
import time

import client
from front import STOLEN
import guard
from log_tail import LogTail
from pace import PUMP
import run as runner
import script as scripts
import session as run
from warm import ROWS

NAMED = {'title': 'at the title', 'main menu': 'at the main menu', 'play': 'in play', 'window': 'in a level with a window open', 'other': 'elsewhere'}
# (where the game is, where a script starts): the key that leads towards it. Anything else can not be got to.
TOWARDS = {('title', 'main menu'): 'space', ('title', 'play'): 'space', ('main menu', 'play'): 'enter', ('window', 'play'): 'escape',
           ('other', 'main menu'): 'escape', ('other', 'play'): 'escape'}
# More keys than any way out of a game takes: the menu, two steps to "Save and Exit", a dead body and a window over it.
MOST_KEYS_OUT = 12
# How often to go round the list for a character just put into the save folder. The game takes about half a second to read
# the folder again (seen 2026-12-31, with seven games), and nothing says when it has.
MOST_TURNS = 10
# Between two turns, so that all of them together leave the game time to read the folder.
FOLDER_READ_SECONDS = 0.6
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
        for turn in range(MOST_TURNS):
            if turn:
                time.sleep(FOLDER_READ_SECONDS)
            for _ in range(of):
                earlier, lines, _ = self.do('press up')
                if turn or not any(line.startswith('[speech] ') for line in lines):
                    more, later, _ = self.do('settle')
                    earlier, lines = earlier + more, lines + later
                said = [line for line in earlier + lines if line.startswith('[speech] ')]
                # The last one said: a list that is read again meanwhile names another row than the key did.
                if said and f': {name}, ' in said[-1]:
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
        step, window, holding = None, [], False  # holding: a key is down, and what comes meanwhile is a later step's
        try:
            # Once, after all of them: what a set-up leaves being said would pass for the answer to the first command.
            if script.givens:
                self.do('settle')
            for step in script.steps:
                verb, _, rest = step.command.partition(' ')
                earlier, lines, answer = self.do(step.sent)
                if last:
                    last[1].extend(earlier)
                    if failed := judged(*last):
                        return failed
                if holding:
                    window += earlier + lines
                else:
                    window = lines
                last, holding = None, False
                if not answer.startswith(scripts.REFUSED):
                    if step.held:
                        if failed := judged(step, [], answer):
                            return failed
                        holding = True
                        continue
                    if verb == 'until':
                        failed, answer = self.until(script, step, rest, window)
                        if failed:
                            return failed
                    elif not self.held:
                        for command in step.quick[1:]:
                            if not answer.startswith(scripts.REFUSED):
                                answer = self.take(command, window)
                        if step.repeat:
                            failed, answer = self.repeat(script, step, window, answer)
                            if failed:
                                return failed
                        start = 0
                        if verb != 'settle' and not step.repeat:
                            self.take('settle', window)
                        # Lines still expected are waited for as long as the mod goes on saying or opening things, or the
                        # game is on its way somewhere.
                        while scripts.judge(script, step, window, answer, kept).may_yet_pass and self.goes_on(window, start):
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
            out = [f'FAILED {script.name}: line {step.number}, "{scripts.shown(step.command)}": {gone}']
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

    def goes_on(self, window, start):
        """Whether the mod has said or opened something since `start`, or the game is on its way. Looked at again after the
        status, for what came between the settle before it and it: the menu's list of characters did, and the line that was
        waited for came 34 ms later."""
        return news(window[start:]) or on_its_way(status_fields(self.take('status', window))) or news(window[start:])

    def until(self, script, step, words, window):
        """(failure, status): settles until the status has all these words. Given up once a round brings nothing new:
        nothing said, no window opened or shut, and the same status. Under a held key a round without news is a fight that
        goes on, so there it is given up with the character dead or after MOST_ROUNDS; what was waited for is then heard out."""
        before, rounds, fighting = None, 0, step.rest == 'quiet'
        while True:
            rounds += 1
            start = len(window)
            if before is not None:
                self.take(step.rest, window)
            status = self.take('status', window)
            if all(word in status.split() for word in words.split()):
                if fighting:
                    self.take('quiet', window)
                return None, status
            stable = re.sub(r'(updates|longest-gap|left-out)=\S+ ?', '', status)
            if 'dead=1' in status.split() or rounds == scripts.MOST_ROUNDS if fighting else stable == before and not news(window[start:]):
                said = [f'  came: {kind} {text}' for kind, text in scripts.speech(window)]
                return [f'FAILED {script.name}: line {step.number}, "{step.command}": the status never said it',
                        f'  expected: {words}', f'  came: {status}'] + said, status
            before = stable


class NoGame(Exception):
    """No game could be started, which says nothing of the script; the message says why."""


@dataclass
class Shared:
    """What a game is started with that many scripts are played in: a folder with a copy of its character for each of them,
    and (the copy's name, the prepared character's) in the order in which the game's list gives them best (roster.py)."""
    folder: Path
    names: list


class Checker:
    """Plays one script after another. With `characters` it starts and ends games itself; without, it uses the run there
    is. `halted` says why no other game may be started, if so, and `halt` tells it to the others."""
    def __init__(self, home, characters=None, make_session=None, out=print, note=lambda line: None, now=None, shared=None, logs=None,
                 halt=lambda why: None, halted=lambda: '', kept=None):
        self.home, self.characters, self.make_session = Path(home), characters, make_session
        self.out, self.note = out, note
        self.now = now or note  # for what can't wait until the script is over
        self.shared, self.free = shared, []  # `free`: the names not yet played in this game
        self.kept = kept  # the warm copy (warm.Kept) that scripts share here, instead of a game started for this check
        self.since = {'offset': 0}  # where in the mod's log this check's part begins
        self.logs, self.halt, self.halted = Path(logs or self.home / 'logs'), halt, halted
        self.game, self.character, self.ours, self.clean = None, None, False, True
        self.used = False    # the game of ours has had set-ups done to it
        self.left = 0.0      # seconds this script has spent getting out of the game before
        self.played = 0.0    # seconds that the last script's own steps took
        self.updates, self.milliseconds, self.slowest = 0, 0, None  # of all games so far, by the mod's own count

    @property
    def shares(self):
        """Whether the game is ours and one that scripts share. A warm copy that waits for us is."""
        return self.character is None if self.ours else bool(self.kept and self.kept.up())

    @property
    def holds_kept(self):
        return self.ours and self.kept is not None and self.character is None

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
        """A game with the folder of `character`, or with the shared one for None. Whether it is a new one."""
        self.since = {'offset': 0}
        if self.kept:
            if not character:
                return self.take_kept()
            if self.kept.up():  # one copy has room for one game
                runner.stop(self.home, out=lambda text: None)
        folder = self.characters(character) if character else self.shared.folder
        if character and not (folder / f'{character}.d2s').is_file():
            raise run.Refused(f'there is no {character}.d2s in {folder}')
        try:
            runner.start(self.make_session(), self.home, folder, self.now)
        except run.GameRunning:
            raise
        except run.Refused as problem:
            self.look_for_theft(runner.said_by_guard(self.home))
            raise NoGame(str(problem)) from problem
        self.ours, self.character, self.free = True, character, list(self.shared.names) if self.shared else []
        self.connect()
        return True

    def take_kept(self):
        try:
            new = self.kept.attach(self.now)
        except run.GameRunning:
            raise
        except run.Refused as problem:
            raise NoGame(str(problem)) from problem
        self.ours, self.character = True, None
        self.connect()
        self.kept.taken()
        self.since = {'offset': 0} if new else self.game.connection.log.place()
        return new

    def look_for_theft(self, said):
        if any(STOLEN in line for line in said):
            self.halt('a game before it took the front from whoever is at the computer, so no other is started')

    def count_updates(self):
        for line in LogTail(self.game.session.log, **self.since).lines():
            if (pump := PUMP.match(line)) and int(pump[2]):
                self.updates, self.milliseconds = self.updates + int(pump[1]), self.milliseconds + int(pump[2])
                rate = int(pump[1]) * 1000 / int(pump[2])
                self.slowest = rate if self.slowest is None else min(rate, self.slowest)

    def end(self):
        """Ends a game of our own, and tells what the guard could not put back."""
        if self.game:
            if self.ours:
                self.count_updates()
            self.game.connection.close()
            self.game = None
        if not self.ours:
            return
        self.ours = False
        if guard.alive(self.home):
            runner.stop(self.home, out=lambda text: None)
        said = runner.said_by_guard(self.home)
        self.look_for_theft(said)
        trouble = [line for line in said if 'CHANGED' in line or 'PROBLEM' in line or 'ERROR' in line]
        if run.load(self.home):
            trouble.append('not everything is put back; "run.py restore" goes on')
        for line in trouble:
            self.out(f'FAILED putting back: {line}')
        self.clean = self.clean and not trouble

    def hand_back(self):
        """Done with the game there is: a warm copy stays, and its guard brings it to the main menu."""
        if not self.holds_kept or not self.kept.up() or (self.home / 'stop').exists():
            self.end()
            return
        self.count_updates()
        self.game.connection.close()
        self.game, self.ours = None, False
        self.kept.hand_back()

    def keep_log(self, name):
        """The mod's log as this script leaves it, in logs/<name>.log: the next game writes a new one. Of a warm copy only
        what came in this check."""
        if not self.game:
            return
        try:
            self.logs.mkdir(exist_ok=True)
            with open(self.game.session.log, 'rb') as log, open(self.logs / f'{name}.log', 'wb') as copy:
                log.seek(self.since['offset'])
                shutil.copyfileobj(log, copy)
        except OSError as problem:
            self.note(f'{name}: its log could not be kept: {problem}')

    def why_gone(self):
        over = [line.split(' over: ', 1)[1] for line in runner.said_by_guard(self.home) if ' over: ' in line]
        return f'the game has gone ({over[-1]})' if over else 'the game has gone'

    def ready(self, script, shares):
        """A game with the script's character, at the script's start."""
        holds = None if shares else script.character  # what the game must have been started with
        if self.characters:
            if self.ours and (self.character != holds or not shares and (self.used or script.own_game or script.fresh)):
                self.end()
            if self.ours and shares:
                self.leave()
            fresh = not self.ours
            if fresh and not self.begin(holds):
                fresh = False
                self.leave()  # a check that was killed may have left a character in play
                if not self.ours:
                    fresh = self.begin(holds)
        else:
            fresh = True
            if not self.game:
                self.connect()
            if script.own_game or script.fresh:
                self.note(f'{script.name}: it goes on top of what is in your run')
        self.game.alias = None
        try:
            name = self.next_name(script.character) if shares else script.character
            if not self.game.has_character(name):
                raise CannotGet(f'the run has no character {name}')
            if shares:
                self.game.choose(name, ROWS if self.kept else len(self.shared.names))
                self.game.alias = name, script.character
            self.game.reach(script.start, self.note)
        except CannotGet as problem:
            self.keep_log(f'{script.name}-not-reached')
            if fresh or not self.ours:
                raise
            self.note(f'{script.name}: {problem}. It gets a new game.')
            self.end()  # a game of our own that a script left somewhere there is no way back from
            self.ready(script, shares)

    def next_name(self, character):
        """The first copy of it that this game has not played: all are alike, and the list is one step from this one. A warm
        copy is given one now."""
        if self.kept:
            try:
                self.game.reach('main menu')
                return self.kept.bring_in(character)
            except ConnectionError:  # the game has gone, and whoever asked finds out why
                raise
            except (OSError, ValueError) as problem:
                raise CannotGet(f'no copy of {character} could be brought into the game: {problem}') from problem
        name = next(name for name, known in self.free if known == character)
        self.free.remove((name, character))
        return name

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

    def one(self, path, name, shares=False):
        """'passed', 'failed' or 'not run'. What was wrong has been told. NoGame and GameRunning are for the caller, for
        another may still play it."""
        try:
            script = scripts.parse(path.read_text(encoding='utf-8-sig'), name)
        except (OSError, UnicodeError, scripts.Mistake) as problem:
            self.out(f'FAILED {name}: {problem}')
            return 'failed'
        began, self.left = time.monotonic(), 0.0
        try:
            self.ready(script, shares)
            self.used = script.own_game
            waited, ready = self.game.waited, time.monotonic()
            self.game.arrange(script)
            arranged = time.monotonic()
            failed = self.game.play(script)
            self.keep_log(name)
            if failed:
                runner.owners_end(self.home)
            ended, waited = time.monotonic(), self.game.waited - waited
            self.played = ended - ready
            timing = (f'time {name}: {ended - began:.0f} s: leaving the game before {self.left:.0f}, '
                      f'start {ready - began - self.left:.0f}, set-ups {arranged - ready:.0f}, '
                      f'waiting for speech {waited:.0f}, the rest {max(0.0, ended - arranged - waited):.0f}')
        except NotArranged as problem:
            self.keep_log(name)
            return self.not_run(name, f'the situation did not come about: {problem}')
        except run.GameRunning:
            raise
        except (CannotGet, run.Refused) as problem:
            if self.ours:  # else there is no game of this script's, and the guard's words are of an earlier one
                runner.owners_end(self.home)
            return self.not_run(name, problem)
        except (ConnectionError, client.NotThere):
            self.keep_log(name)
            runner.owners_end(self.home)
            return self.not_run(name, self.why_gone())
        if not failed:
            self.out(f'passed {name}')
            for text in itertools.chain(*self.game.besides.values()):
                self.note(f'  also told: {text}')
            self.note(timing)
            return 'passed'
        if (why := self.halted()) and (self.home / 'stop').exists():  # the game was ended under it
            return self.not_run(name, why)
        for line in failed:
            self.out(line)
        self.note(timing)
        if self.ours:
            self.end()  # the next script gets a game that this one has not touched
        return 'failed'

    def not_run(self, name, why):
        self.out(f'not run {name}: {self.halted() or why}')
        if self.ours:
            self.end()
        return 'not run'
