"""A check script and what it makes of the log: the format, the matching and the verdict. Nothing here talks to a game.
docs/testing.md, "Check scripts"."""
from dataclasses import dataclass, field
import re

PLACES = {'title': 'title', 'main menu': 'main menu', 'play': 'play', 'in play': 'play'}
COMMANDS = ('do', 'hold', 'release', 'press', 'settle', 'status', 'names', 'until')
BARE = ('settle', 'status', 'names')
SPOKEN = ('says', 'interrupts', 'queued')
EXPECTATIONS = SPOKEN + ('log', 'never', 'allow', 'answer')
SPEECH = re.compile(r'\[speech\] (interrupts|queued): (.*)', re.S)
CONTINUED = '    '  # log_tail.CONTINUED
OWN_MARKS = re.compile(r'\[test\] (begins )?\d+ ')  # around each command, src/test_driver.cpp
DIRECTIONS = ('up right', 'up left', 'down right', 'down left', 'up', 'down', 'left', 'right')  # arrowWords, src/strings/enUS.h
VARYING = {'n': r'-?\d+(?:[.,]\d+)*', 'direction': '(?:' + '|'.join(DIRECTIONS) + ')', 'any': '.+?'}
REFUSED = ('error', 'refused', 'not taken')


class Mistake(Exception):
    """The script can't be read; the message says where and why."""


def pattern(text):
    """The expression for a text in which <n>, <direction>, <any> and <this|or that> stand for what varies."""
    parts = []
    for place, part in enumerate(re.split(r'<([^<>]*)>', text)):
        if not place % 2:
            parts.append(re.escape(part))
        elif part in VARYING:
            parts.append(VARYING[part])
        elif '|' in part:
            parts.append('(?:' + '|'.join(re.escape(each.strip()) for each in part.split('|')) + ')')
        else:
            raise ValueError(f'<{part}> is none of <n>, <direction>, <any> and <this|that>')
    return re.compile(''.join(parts), re.S)


@dataclass
class Expect:
    word: str
    text: str
    expression: re.Pattern

    def __str__(self):
        return f'{self.word} {self.text}'

    def is_said(self, kind, text):
        return self.word in ('says', 'allow', kind) and self.expression.fullmatch(text) is not None


@dataclass
class Step:
    number: int  # of its line in the script
    command: str
    expects: list = field(default_factory=list)

    def of(self, *words):
        return [each for each in self.expects if each.word in words]


@dataclass
class Script:
    name: str
    start: str = ''
    character: str = ''
    everywhere: list = field(default_factory=list)  # allow and never, of every step
    steps: list = field(default_factory=list)


def parse(text, name):
    script, held = Script(name), []
    for number, line in enumerate(text.splitlines(), 1):
        line = line.strip()
        if not line or line.startswith('#'):
            continue

        def wrong(why):
            raise Mistake(f'line {number}: {why}')
        word, _, rest = line.partition(' ')
        rest = rest.strip()
        if word in ('start', 'character'):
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
        elif word in COMMANDS:
            if (word in BARE) == bool(rest):
                wrong(f'"{word}" takes {"nothing" if word in BARE else "a name"}')
            if word == 'hold':
                held.append(rest)
            elif word == 'release' and rest in held:
                held.remove(rest)
            script.steps.append(Step(number, line))
        elif word in EXPECTATIONS:
            if not rest:
                wrong(f'"{word}" needs a text')
            try:
                expect = Expect(word, rest, pattern(rest))
            except ValueError as problem:
                wrong(str(problem))
            if not script.steps:
                if word not in ('allow', 'never'):
                    wrong(f'"{word}" belongs after a command')
                script.everywhere.append(expect)
            elif script.steps[-1].command.startswith('hold ') and word != 'answer':
                wrong('what is said while a key is held is expected after its "release"')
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


@dataclass
class Verdict:
    refused: str = ''
    missing: list = field(default_factory=list)
    misplaced: list = field(default_factory=list)  # came, but before one that is expected ahead of it
    extra: list = field(default_factory=list)      # places in speech()
    forbidden: list = field(default_factory=list)  # "never" expectations that came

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


def judge(script, step, lines, answer):
    """What is wrong with the lines of one step and the answer to its command."""
    verdict = Verdict()
    answers = step.of('answer')
    if answer.startswith(REFUSED) and not any(each.expression.search(answer) for each in answers):
        verdict.refused = answer
    verdict.missing += [each for each in answers if not each.expression.search(answer)]
    lines = [line for line in lines if not OWN_MARKS.match(line)]
    said = speech(lines)
    used, place = set(), 0
    for expect in step.of(*SPOKEN):
        found = next((index for index in range(place, len(said)) if expect.is_said(*said[index])), None)
        if found is None:
            early = next((index for index in range(place) if index not in used and expect.is_said(*said[index])), None)
            if early is None:
                verdict.missing.append(expect)
            else:
                used.add(early)
                verdict.misplaced.append(expect)
            continue
        used.add(found)
        place = found + 1
    allowed = step.of('allow') + [each for each in script.everywhere if each.word == 'allow']
    verdict.extra = [index for index, phrase in enumerate(said) if index not in used and not any(each.is_said(*phrase) for each in allowed)]
    for expect in step.of('log'):
        if not any(expect.expression.search(line) for line in lines):
            verdict.missing.append(expect)
    never = step.of('never') + [each for each in script.everywhere if each.word == 'never']
    texts = lines + [text for _, text in said]  # a phrase of several lines is whole only in the second
    verdict.forbidden = [expect for expect in never if any(expect.expression.search(text) for text in texts)]
    return verdict


def report(script, step, verdict, lines, answer):
    """The lines that tell of a failed step: where, what was expected and what came."""
    out = [f'FAILED {script.name}: line {step.number}, "{step.command}": {verdict.why()}']
    if verdict.refused:
        return out + ['  expected: done', f'  came: {answer}']
    unmet = verdict.missing + verdict.misplaced
    wanted = verdict.forbidden + unmet or step.of(*SPOKEN)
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
