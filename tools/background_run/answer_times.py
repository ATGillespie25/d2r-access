"""How long each key of a check waited for its words, from the logs that test mode writes.

    answer_times.py LOG ...            for each key what came of it, in milliseconds, updates and turns since the key
    answer_times.py --table LOG ...    each kind of key once, with the middle and the worst of its first word and of its last
    answer_times.py --walks LOG ...    each act key's walk: its stops before the blow, its orders, its words

The lines read are src/stopwatch.h's. docs/answer-times.md says what they mean and what was found.
"""
import argparse
import re
import statistics
import sys
from dataclasses import dataclass, field
from pathlib import Path

LINE = re.compile(r"^\ufeff?\[(?P<time>[^\]]+)\] \[\w+\] \[Plugin:d2r-access\] (?P<text>.*)$")
MARK = re.compile(r"^\[measure\] (?P<what>.*) at=(?P<at>[\d.]+) update=(?P<update>\d+) turn=(?P<turn>\d+)$")
SPEECH = re.compile(r"^\[speech\] (interrupts|queued): (?P<text>.*)$")
BLOW = re.compile(r"^\[keyboard\] strike: id=\d+ in_place=")
MODE = re.compile(r"^saw mode: (?P<was>\d+) -> (?P<now>\d+)$")
STANDS = re.compile(r"^walk stands at=(?P<at>\S+) order=(?P<order>\S+) short$")
MOVING, STANDING, ATTACKING = {"2", "3", "6"}, {"1", "5"}, "7" # walk, run, town walk; neutral, in town too; the blow


@dataclass
class Event:
    what: str
    ms: float
    updates: int
    turns: int


@dataclass
class Key:
    name: str
    at: float
    update: int
    turn: int
    events: list[Event] = field(default_factory=list)

    def spoken(self) -> list[Event]:
        return [event for event in self.events if event.what.startswith("said ")]


def keys(path: Path) -> list[Key]:
    """Every key of a log with what came before the next one. What is said while nothing was pressed belongs to the last."""
    found: list[Key] = []
    said = ""
    for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
        whole = LINE.match(line)
        if not whole:
            continue
        text = whole["text"]
        if speech := SPEECH.match(text):
            said = speech["text"]
            continue
        if found and BLOW.match(text) and not any(event.what == "blow" for event in found[-1].events):
            found[-1].events.append(Event("blow", 0, 0, 0))
            continue
        mark = MARK.match(text)
        if not mark:
            continue
        what, at, update, turn = mark["what"], float(mark["at"]), int(mark["update"]), int(mark["turn"])
        if what.startswith("key "):
            found.append(Key(what[4:], at, update, turn))
            continue
        if not found:
            continue
        key = found[-1]
        what = "said " + said if what == "speech" else what
        key.events.append(Event(what, at - key.at, update - key.update, turn - key.turn))
    return found


def tell(key: Key, wide: int) -> None:
    print(key.name)
    for event in key.events:
        if event.what == "blow":
            continue
        print(f"  {event.ms:7.1f} ms {event.updates:4} u {event.turns:4} t  {event.what[:wide]}")


def table(all_keys: list[Key]) -> None:
    kinds: dict[str, list[Key]] = {}
    for key in all_keys:
        kinds.setdefault(key.name, []).append(key)
    for name, pressed in kinds.items():
        answered = [key.spoken() for key in pressed if key.spoken()]
        if not answered:
            print(f"{name}: {len(pressed)} times, nothing said")
            continue
        first, last = [each[0].ms for each in answered], [each[-1].ms for each in answered]
        print(f"{name}: {len(answered)} of {len(pressed)} answered; first word {statistics.median(first):.0f} middle, {max(first):.0f} worst; "
              f"last {statistics.median(last):.0f} middle, {max(last):.0f} worst")


@dataclass
class Walk:
    stops: list[float]  # how long it stood each time it went on again, in milliseconds
    orders: int
    second: float | None  # the first word after the name, since the key
    last: float | None
    again: dict[str, int]  # an order and the cell it ended short on, seen more than once
    words: list[str]
    struck: float | None  # the character is seen to begin the blow, since the key



def walk(key: Key) -> Walk:
    """What came of one act key, up to the blow: nothing after it is the walk's."""
    stops, stood, moved, orders = [], None, False, 0
    stands: dict[str, int] = {}
    spoken: list[Event] = []
    blown, struck = False, None
    for event in key.events:
        if blown:
            if (mode := MODE.match(event.what)) and mode["now"] == ATTACKING:
                struck = event.ms
                break
        elif event.what == "blow":
            blown = True
        elif event.what.startswith("said "):
            spoken.append(event)
        elif event.what.startswith("walk order "):
            orders += 1
        elif short := STANDS.match(event.what):
            pair = f"order {short['order']} on {short['at']}"
            stands[pair] = stands.get(pair, 0) + 1
        elif mode := MODE.match(event.what):
            if mode["now"] in MOVING:
                if stood is not None:
                    stops.append(event.ms - stood)
                stood, moved = None, True
            elif mode["was"] in MOVING and mode["now"] in STANDING and moved:
                stood = event.ms
            else:
                stood = None
    return Walk(stops, orders, spoken[1].ms if len(spoken) > 1 else None, spoken[-1].ms if len(spoken) > 1 else None,
                {pair: times for pair, times in stands.items() if times > 1}, [event.what[5:] for event in spoken], struck)


def walks(logs: list[Path]) -> None:
    every: list[Walk] = []
    for log in logs:
        print(log)
        for key in keys(log):
            if key.name != "act":
                continue
            one = walk(key)
            every.append(one)
            stops = " ".join(f"{each:.0f}" for each in one.stops) or "none"
            words = "no word after the name" if one.second is None else f"next word {one.second:.0f}, last {one.last:.0f}"
            blow = "" if one.struck is None else f"; blow {one.struck:.0f}"
            print(f"  orders {one.orders:3}; stops {stops}; {words}{blow}; {' | '.join(one.words)}")
            for pair, times in one.again.items():
                print(f"    came back {times} times: {pair}")
    stops = [each for one in every for each in one.stops]
    if stops:
        print(f"{len(stops)} stops in {len(every)} keys: {statistics.median(stops):.0f} middle, {max(stops):.0f} worst")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("logs", nargs="+", type=Path)
    parser.add_argument("--table", action="store_true")
    parser.add_argument("--walks", action="store_true")
    parser.add_argument("--wide", type=int, default=150)
    args = parser.parse_args()
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    if args.walks:
        walks(args.logs)
        return 0
    everything = [key for log in args.logs for key in keys(log)]
    if args.table:
        table(everything)
    else:
        for key in everything:
            tell(key, args.wide)
    return 0


if __name__ == "__main__":
    sys.exit(main())
