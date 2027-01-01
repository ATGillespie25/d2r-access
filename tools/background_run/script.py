"""A check script and what it makes of the log: the format, the matching and the verdict. Nothing here talks to a game.
docs/background/check-scripts.md."""
from dataclasses import dataclass, field
import re

PLACES = {'title': 'title', 'main menu': 'main menu', 'play': 'play', 'in play': 'play'}
COMMANDS = ('do', 'hold', 'release', 'press', 'type', 'walked', 'quiet', 'settle', 'status', 'names', 'until', 'make', 'repeat', 'quick', 'console')
BARE = ('settle', 'status', 'names', 'quiet')
# While a key is held nothing settles, so these wait for what comes of it, and the others don't go then.
HELD_WAITS = ('walked', 'quiet')
NOT_HELD = ('type', 'settle', 'make', 'repeat', 'quick', 'console')
# The mod's own probes that a script may ask through the console. The loader's commands are for set-ups alone.
PROBES = ('access-skill-text',)
SPOKEN = ('says', 'interrupts', 'queued')
# The first word of each set-up, src/situation_command.cpp; the mod reads the rest.
SETUPS = ('place', 'clear', 'monster', 'item', 'bag', 'life', 'skill-points', 'gold', 'character-level', 'dead')
REPEATABLE = ('do', 'press', 'make')
# Of "repeat ... until": given up after this many, for a blow can miss for ever. Policy: several times the blows that a
# monster of the first act takes from a character without its weapon.
MOST_ROUNDS = 100
EXPECTATIONS = SPOKEN + ('each', 'log', 'never', 'allow', 'answer')
SPEECH = re.compile(r'\[speech\] (interrupts|queued): (.*)', re.S)
TOLD_UNASKED = re.compile(r'\[news\] .+ after \d+ ms$')  # just before the line it is of, src/news.cpp
CONTINUED = '    '  # log_tail.CONTINUED
OWN_MARKS = re.compile(r'\[test\] (begins )?\d+ ')  # around each command, src/test_driver.cpp
DIRECTIONS = ('up right', 'up left', 'down right', 'down left', 'up', 'down', 'left', 'right')  # arrowWords, src/strings/enUS.h
VARYING = {'n': r'-?\d+(?:[.,]\d+)*', 'direction': '(?:' + '|'.join(DIRECTIONS) + ')', 'any': '.+?'}
REFUSED = ('error', 'refused', 'not taken')


def shown(command):
    """A command as it may be printed and kept: of a typed text only how long it is, for it may be a password."""
    verb, _, text = command.partition(' ')
    return f'type {len(text)} characters' if verb == 'type' else command


class Mistake(Exception):
    """The script can't be read; the message says where and why."""


def alternatives(text):
    return '|'.join(re.escape(each.strip()) for each in text.split('|'))


def pattern(text, kept=None):
    """The expression for a text in which <n>, <direction>, <any> and <this|or that> stand for what varies.
    <name:this|that> keeps what came, <name:*> whatever came, and <=name> stands for it later: `kept`, or anything
    while there is none."""
    parts = []
    for place, part in enumerate(re.split(r'<([^<>]*)>', text)):
        name, colon, choice = part.partition(':')
        if not place % 2:
            parts.append(re.escape(part))
        elif part in VARYING:
            parts.append(VARYING[part])
        elif colon and re.fullmatch('[a-z]+', name) and choice:
            parts.append(f"(?P<{name}>{'.+?' if choice == '*' else alternatives(choice)})")
        elif part.startswith('=') and re.fullmatch('[a-z]+', part[1:]):
            parts.append(re.escape(kept[part[1:]]) if kept and part[1:] in kept else '.+?')
        elif '|' in part:
            parts.append(f'(?:{alternatives(part)})')
        else:
            raise ValueError(f'<{part}> is none of <n>, <direction>, <any>, <this|that>, <name:this|that>, <name:*> and <=name>')
    return re.compile(''.join(parts), re.S)


@dataclass
class Expect:
    word: str
    text: str
    expression: re.Pattern

    def __str__(self):
        return f'{self.word} {self.text}'

    def filled(self, kept):
        """The expression with what earlier steps kept put in."""
        return pattern(self.text, kept) if '<=' in self.text else self.expression

    def is_said(self, kind, text, kept=None):
        return self.said(kind, text, kept) is not None

    def said(self, kind, text, kept=None):
        return self.filled(kept).fullmatch(text) if self.word in ('says', 'allow', 'each', kind) else None


@dataclass
class Repeat:
    command: str
    times: int = 0   # that often,
    until: str = ''  # or until the status has these words


@dataclass
class Step:
    number: int  # of its line in the script
    command: str
    expects: list = field(default_factory=list)
    repeat: Repeat = None
    quick: list = field(default_factory=list)  # commands sent one right after the other, with no settling between them
    held: bool = False  # a key is down once it is done, and what is said belongs to a later step
    rest: str = 'settle'  # how "until" waits for the mod between two looks: "quiet" under a held key

    @property
    def sent(self):
        """What goes to the mod first."""
        return self.quick[0] if self.quick else self.repeat.command if self.repeat else self.rest if self.command.startswith('until ') else self.command

    def of(self, *words):
        return [each for each in self.expects if each.word in words]


@dataclass
class Script:
    name: str
    start: str = ''
    character: str = ''
    everywhere: list = field(default_factory=list)  # allow and never, of every step
    steps: list = field(default_factory=list)
    givens: list = field(default_factory=list)  # Step, each a "make" done before the first step
    fresh: bool = False  # it needs a game that no script has played in

    @property
    def own_game(self):
        """Whether it changes the game by set-ups, so that it can be shared with no other script."""
        return bool(self.givens) or any(step.sent.startswith('make ') for step in self.steps)


def setup(text, wrong):
    if text.split(' ')[0] not in SETUPS:
        wrong(f'there is no set-up "{text}": it begins with one of {", ".join(SETUPS)}')


def repeated(rest, wrong):
    counted = re.fullmatch(r'([1-9][0-9]?) (.+)', rest)
    until = re.fullmatch(r'(.+?) until (.+)', rest)
    if not counted and not until:
        wrong('"repeat" takes a number and a command, or a command, "until" and words of the status')
    found = Repeat(counted[2], times=int(counted[1])) if counted else Repeat(until[1], until=until[2])
    if found.until and not all('=' in one for one in found.until.split()):
        wrong('"until" takes words of the status, such as enemies=2')
    verb, _, name = found.command.partition(' ')
    if verb not in REPEATABLE or not name:
        wrong(f'only {", ".join(REPEATABLE)} can be repeated')
    if verb == 'make':
        setup(name, wrong)
    return found


def quickly(rest, wrong):
    commands = [each.strip() for each in rest.split(',')]
    if len(commands) < 2 or not all(re.fullmatch('(do|press) .+', each) for each in commands):
        wrong('"quick" takes two or more of "do" and "press", with commas between them')
    return commands


def parse(text, name):
    script, held, kept = Script(name), [], set()
    for number, line in enumerate(text.splitlines(), 1):
        line = line.strip()
        if not line or line.startswith('#'):
            continue

        def wrong(why):
            raise Mistake(f'line {number}: {why}')
        word, _, rest = line.partition(' ')
        rest = rest.strip()
        if word == 'given':
            if script.steps:
                wrong('"given" belongs before the first command; "make" does it as a step')
            setup(rest, wrong)
            script.givens.append(Step(number, f'make {rest}'))
        elif word in ('start', 'character'):
            if script.steps:
                wrong(f'"{word}" belongs before the first command')
            if word == 'character':
                if not re.fullmatch(r'[A-Za-z0-9_-]+', rest):
                    wrong('a character is named by letters, digits, - and _')
                script.character = rest
            elif rest in PLACES:
                script.start = PLACES[rest]
            else:
                wrong('a script starts at "title", "main menu" or "play"')
        elif word == 'fresh':
            if script.steps or rest:
                wrong('"fresh" stands alone, before the first command')
            script.fresh = True
        elif word in COMMANDS and (word != 'console' or rest.split(' ')[0] in PROBES):
            if (word in BARE) == bool(rest):
                wrong(f'"{word}" takes {"nothing" if word in BARE else "a name"}')
            if word in HELD_WAITS and not held:
                wrong(f'"{word}" is for while a key is held')
            if word in NOT_HELD and held:
                wrong(f'"{word}" does not go while {held[0]} is held')
            if word == 'hold':
                held.append(rest)
            elif word == 'release' and rest in held:
                held.remove(rest)
            if word == 'make':
                setup(rest, wrong)
            script.steps.append(Step(number, line, repeat=repeated(rest, wrong) if word == 'repeat' else None,
                                     quick=quickly(rest, wrong) if word == 'quick' else [],
                                     held=bool(held) and word not in HELD_WAITS + ('until',), rest='quiet' if held else 'settle'))
        elif word in EXPECTATIONS:
            if not rest:
                wrong(f'"{word}" needs a text')
            try:
                expect = Expect(word, rest, pattern(rest))
            except (ValueError, re.error) as problem:
                wrong(str(problem))
            for named in re.findall(r'<=([a-z]+)>', rest):
                if named not in kept:
                    wrong(f'<={named}> before any <{named}:...>')
            kept.update(re.findall(r'<([a-z]+):', rest))
            if not script.steps:
                if word not in ('allow', 'never'):
                    wrong(f'"{word}" belongs after a command')
                script.everywhere.append(expect)
            elif script.steps[-1].held and word != 'answer':
                wrong('what is said while a key is held is expected after its "release", or after "walked", "quiet" or "until"')
            else:
                script.steps[-1].expects.append(expect)
        else:
            wrong(f'"{word}" is neither a command nor an expectation')
    if not script.start:
        raise Mistake('it does not say where it starts: "start title", "start main menu" or "start play"')
    if not script.character:
        raise Mistake('it does not name its character: "character <name>"')
    if not script.steps:
        raise Mistake('it has no command')
    if script.givens and script.start != 'play':
        raise Mistake('only "start play" allows "given"')
    if held:
        raise Mistake(f'it never releases {held[0]}')
    return script


def speech(lines):
    """(kind, text) of what the player would have heard. A phrase of several lines is one, joined by spaces."""
    found, going = [], False
    for line in lines:
        if going and line.startswith(CONTINUED):
            found[-1] = (found[-1][0], f'{found[-1][1]} {line.strip()}')
            continue
        said = SPEECH.match(line)
        going = said is not None
        if said:
            found.append((said[1], said[2]))
    return found


def unasked(lines):
    """Places in speech() of what the mod told as news: nobody asked, so it comes when the game has it, at any step."""
    found, place, news = set(), -1, False
    for line in lines:
        if SPEECH.match(line):
            place += 1
            if news:
                found.add(place)
            news = False
        elif TOLD_UNASKED.match(line):
            news = True
    return found


@dataclass
class Verdict:
    refused: str = ''
    missing: list = field(default_factory=list)
    misplaced: list = field(default_factory=list)  # came, but before one that is expected ahead of it
    extra: list = field(default_factory=list)      # places in speech()
    besides: list = field(default_factory=list)    # the same, of news no line expects: told, and no fault
    forbidden: list = field(default_factory=list)  # "never" expectations that came
    kept: dict = field(default_factory=dict)       # what <name:...> matched

    @property
    def passed(self):
        return not (self.refused or self.missing or self.misplaced or self.extra or self.forbidden)

    @property
    def may_yet_pass(self):
        return bool(self.missing) and not (self.refused or self.misplaced or self.extra or self.forbidden)

    def why(self):
        return next(why for found, why in ((self.refused, 'the command was not done'), (self.forbidden, 'something came that must not'),
                    (self.misplaced, 'the order is wrong'), (self.missing, 'something expected did not come'),
                    (self.extra, 'more was said than expected')) if found)


def judge(script, step, lines, answer, kept=None):
    """What is wrong with the lines of one step and the answer to its command. `kept`: what earlier steps have."""
    verdict = Verdict()
    kept = dict(kept or {})
    answers = step.of('answer')
    if answer.startswith(REFUSED) and not any(each.expression.search(answer) for each in answers):
        verdict.refused = answer
    verdict.missing += [each for each in answers if not each.expression.search(answer)]
    lines = [line for line in lines if not OWN_MARKS.match(line)]
    said = speech(lines)
    used, place = set(), 0
    for expect in step.of(*SPOKEN):
        found = next((index for index in range(place, len(said)) if expect.is_said(*said[index], kept)), None)
        if found is None:
            early = next((index for index in range(place) if index not in used and expect.is_said(*said[index], kept)), None)
            if early is None:
                verdict.missing.append(expect)
            else:
                used.add(early)
                verdict.misplaced.append(expect)
            continue
        used.add(found)
        place = found + 1
        verdict.kept |= expect.said(*said[found], kept).groupdict()
    # In any order, and each as often as it is written.
    for expect in step.of('each'):
        found = next((index for index in range(len(said)) if index not in used and expect.is_said(*said[index], kept)), None)
        if found is None:
            verdict.missing.append(expect)
        else:
            used.add(found)
            verdict.kept |= expect.said(*said[found], kept).groupdict()
    allowed = step.of('allow') + [each for each in script.everywhere if each.word == 'allow']
    more = [index for index, phrase in enumerate(said) if index not in used and not any(each.is_said(*phrase, kept) for each in allowed)]
    news = unasked(lines)
    verdict.extra = [index for index in more if index not in news]
    verdict.besides = [index for index in more if index in news]
    for expect in step.of('log'):
        if not any(expect.expression.search(line) for line in lines):
            verdict.missing.append(expect)
    never = step.of('never') + [each for each in script.everywhere if each.word == 'never']
    texts = [text for _, text in said]  # not the log: it names what was left unsaid too
    verdict.forbidden = [expect for expect in never if any(expect.filled(kept).search(text) for text in texts)]
    return verdict


def report(script, step, verdict, lines, answer):
    """The lines that tell of a failed step: where, what was expected and what came."""
    out = [f'FAILED {script.name}: line {step.number}, "{shown(step.command)}": {verdict.why()}']
    if verdict.refused:
        return out + ['  expected: done', f'  came: {answer}']
    unmet = verdict.missing + verdict.misplaced
    wanted = verdict.forbidden + unmet or step.of(*SPOKEN, 'each')
    out += [f'  expected: {each}' for each in wanted] or ['  expected: nothing said']
    said = speech(lines)
    out += [f'  came{", not expected" if index in verdict.extra else ""}: {kind} {text}' for index, (kind, text) in enumerate(said)]
    if not said:
        out.append('  came: nothing said')
    if any(each.word == 'answer' for each in unmet):
        out.append(f'  came: answer {answer}')
    if any(each.word == 'log' for each in unmet):
        out += [f'  came: {line}' for line in lines if line.startswith(('[ui] target="PanelManager"', '[modal] '))]
    out += [f'  note: {line}' for line in lines if line.startswith('[test] ') and not OWN_MARKS.match(line)]
    return out
