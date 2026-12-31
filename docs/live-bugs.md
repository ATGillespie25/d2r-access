# Bugs

What is broken, worst first in each part, and nowhere else. A bug that is fixed leaves this page, for [live checks](live-checks.md) if somebody still has to hear it. When a fix is planned is in [jobs](jobs.md).

## To fix

Found on 2026-12-30 by an assistant's run of b7128940, in its log. The timers of speech and the scanner were replaced after that build.

### In play

- **The character stops on the way** on a long walk up to something: 148 ms in the middle, several times. What is left of the sluggishness the owner reported on 2026-12-31, with the time the voice takes to
  start, which isn't measured. [The rest](answer-times.md) is mended.
- H then F ended in "No known way, Unexplored" six times in the first Blood Moor stretch, and never in 51 later walks elsewhere. The cause: 73 of
  that map's 84 rooms were explored in an earlier game, which is kept on disk, and the other 11 are the column at its right edge (x 5380) with no way
  in. Which ground can be walked is learnt anew in each game, so H offers such a room till a walk comes near enough to see it is shut. The walk is
  right to end so. A fix has to keep shut rooms with the explored ones, in a new version of that file, and only those no way can ever lead to: a river's
  far bank is shut too, seen from this side. Now the line `no way on foot` counts the room's cells seen and open. All seen and none open: safe to keep.
- **"Found, Den of Evil" is said before "No enemies"** when the last enemy of a fight dies (2026-12-31, at 60 updates a second, `03-kill-one-of-three`): news that waits for calm
  went out 131 ms before the kill was noted. `News::Calm` sees no living enemy at once, the kill is found later. The fight's outcome is to come first ([speech design](speech-design.md), 2.9). Low: the owner wouldn't mind it.

### In menus and windows

- A on a potion in the belt says "In hand" and then "Key 1, Empty", which the player knows. Every time, 2026-12-31 (`checks/09-off-and-in-hand` allows it). Not after an item one has laid there oneself. Low.
- **Going to a character's row, away and back within half a second may start that character's game,** without Enter. The mod clicks each row the cursor comes to, and two clicks on a row start the game. Seen once in a log on
  2026-12-31, with the test runner at the keys; that the two clicks are the cause is inferred. Needs two characters and quick fingers. The runner now goes slower, so the checks no longer show it.
- Enter on a resistance row of the character sheet opened the game's text chat. Seen once, 2026-12-31.
- J on Extensions, in a game's details, says "Extension. Version / Role" twice. Not in the logs we have. `ReadDetails` (`multiplayer_reader.cpp`) joins every text
  under `PluginsContainer`, so the heading may be drawn in the list and in its row template too. A `[text-tree]` of that panel would show it.
- The right click with an item in hand on a cell with another item: nothing says what came of it. Found while fixing the others, read in the code.

### Circling before an enemy out of reach, 2026-12-31

F on an enemy that stands behind something, in the Blood Moor from 5226,6145 to 5234,6132. The character goes to the same cell again and again, and the player hears nothing for 2.5 to 3.5 s, until "Blocked, going round" or
"Out of reach". On the build after the looks changed it walked a circle of one second, with 14 to 32 walk orders; the one before gave the same goal again too, and its circle wasn't followed. One play there ended in a bare
"Out of reach", without the name. Shown by `measure/16-step-off`.

### Checks that sometimes fail, 2026-12-31

The first is explained, the others aren't looked into. Counted over 12 plays of all 18 scripts.

- `08-death-words`, 3 of 12, and 21 of 34 later that day on the build with the speed-ups. The cause, read in four logs: the game takes Escape only once the character has finished falling (mode 0, then 17), 1.07 s after the
  death. The failed play pressed 19 ms before that, the three good ones at that moment or after. The script grew too fast for it; the mod loses nothing. But a player who presses that early hears nothing either, though the
  words have just told them to press: Escape has to be pressed again.
- `03-leave-game`, 1 of 12: "Main menu" came where the character's line was expected.
- `make monster ... still` never shows where the ground is taken, near 5229,6145 and 5234,6145 in the Blood Moor. The place is at fault, not the count of updates: the same place fails each time.

### Found in the background, 2026-12-30

By an assistant's two runs, of e1cffd4f and a8fd7428, read in the log. "Cut" means that a later line interrupts it. The game made about 7 updates a second instead
of 60, so the ones marked "slow" may be rarer in play. How often is given as seen out of tried.

In play:

- "Refused, Bed", though the next F worked. Once, 22:57:13 in the first run. The order was given in the update in which the walk to it ended, and the bed gave no sign within
  the second that is allowed. The next F, given standing still, used it at once; a shrine used the same way at the end of a walk worked. So the game may have dropped an
  order that came as the character was still moving, but nothing in the log shows it, and nothing was changed. The log now has a line for each refusal, `[act] refused id=`: what the body was
  doing as the order was given and at the end, and how far off both times.

The rest of "In play" was mended on 2026-12-31 and waits to be [heard](live-checks.md).

In menus and windows:

- An item in the bag was called by its bare name, "Javelin", without the rest of its tooltip. In the first run, for Javelin, Bolts, Arrows and Katar: the log shows
  that the game drew no tooltip for them at all, so there was nothing to read. In the second run it drew one for all 107. Why it didn't isn't known.

Right, but tiresome: seven words in 11 s from S in a pack.

## Reported or read, not reproduced here

From upstream's notes, or found by reading.

- The fallback character list accepts only save version 105 (`src/character_saves.cpp`), so it may be empty on 3.4.
- With voiced dialogue left unread, a single line that has no recording is silent too; backslash reads it.
- `NativeQuestFlags` may lag the real quest flags for some readers.
- "Placed in ..." can be cut off when an item is put down.
- An occupied inventory cell whose tooltip never draws is silent.
