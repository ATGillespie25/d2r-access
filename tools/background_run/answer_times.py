"""How long each key of a check waited for its words, from the logs that test mode writes.

    answer_times.py LOG ...            for each key what came of it, in milliseconds, updates and turns since the key
    answer_times.py --table LOG ...    each kind of key once, with the middle and the worst of its first word and of its last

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


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("logs", nargs="+", type=Path)
    parser.add_argument("--table", action="store_true")
    parser.add_argument("--wide", type=int, default=150)
    args = parser.parse_args()
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    everything = [key for log in args.logs for key in keys(log)]
    if args.table:
        table(everything)
    else:
        for key in everything:
            tell(key, args.wide)
    return 0


if __name__ == "__main__":
    sys.exit(main())
