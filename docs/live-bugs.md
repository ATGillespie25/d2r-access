# Bugs found by live play

Open bugs, worst first. They are found in the log, of an assistant's play or of play by hand. A bug that is fixed leaves this list, and what has
been fixed but never tried in the game is in [live checks](live-checks.md).

## To fix

Found on 2026-12-30 by an assistant's run of b7128940, in its log. The timers of speech and the scanner were replaced after that build.

### In play

- **It feels more sluggish than it should** (the owner, 2026-12-31, of play in general; no key named). [Measured the same day](answer-times.md): in menus and on refusals the longest
  delays are ours. What the voice takes to start comes on top and isn't measured.
- H then F ended in "No known way, Unexplored" six times in the first Blood Moor stretch, and never in 51 later walks elsewhere. The cause: 73 of
  that map's 84 rooms were explored in an earlier game, which is kept on disk, and the other 11 are the column at its right edge (x 5380) with no way
  in. Which ground can be walked is learnt anew in each game, so H offers such a room till a walk comes near enough to see it is shut. The walk is
  right to end so. A fix has to keep shut rooms with the explored ones, in a new version of that file, and only those no way can ever lead to: a river's
  far bank is shut too, seen from this side. Now the line `no way on foot` counts the room's cells seen and open. All seen and none open: safe to keep.
- **"Found, Den of Evil" is said before "No enemies"** when the last enemy of a fight dies (2026-12-31, at 60 updates a second, `03-kill-one-of-three`): news that waits for calm
  went out 131 ms before the kill was noted. `News::Calm` sees no living enemy at once, the kill is found later. The fight's outcome is to come first ([speech design](speech-design.md), 2.9). Low: the owner wouldn't mind it.

### In menus and windows

- A on a potion in the belt says "In hand" and then "Key 1, Empty", which the player knows. Every time, 2026-12-31 (`checks/09-off-and-in-hand` allows it). Not after an item one has laid there oneself. Low.
- Enter on a resistance row of the character sheet opened the game's text chat. Seen once, 2026-12-31.
- J on Extensions, in a game's details, says "Extension. Version / Role" twice. Not in the logs we have. `ReadDetails` (`multiplayer_reader.cpp`) joins every text
  under `PluginsContainer`, so the heading may be drawn in the list and in its row template too. A `[text-tree]` of that panel would show it.
- The right click with an item in hand on a cell with another item: nothing says what came of it. Found while fixing the others, read in the code.

### Circling before an enemy out of reach, 2026-12-31

F on an enemy that stands behind something, in the Blood Moor from 5226,6145 to 5234,6132. The character goes to the same cell again and again, and the player hears nothing for 2.5 to 3.5 s, until "Blocked, going round" or
"Out of reach". On the build after the looks changed it walked a circle of one second, with 14 to 32 walk orders; the one before gave the same goal again too, and its circle wasn't followed. One play there ended in a bare
"Out of reach", without the name. Shown by `measure/16-step-off`.

### Checks that sometimes fail, 2026-12-31

Not looked into: the script or the mod may be at fault. Counted over 12 plays of all 18 scripts.

- `08-death-words`, 3 of 12, and 21 of 34 later that day on the build with the speed-ups: `until dead=0 level=1` never comes after Escape on the death screen.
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

## Decided by the owner, 2026-12-29

- Other players get no sound of their own; semicolon finds them.
- The place of death is forgotten on leaving the game, since the game moves the body to town.
- When the chosen enemy is out of reach, a skill key says so and never switches to another that is hitting the player. Tab does that.

## Decided by the owner, 2026-12-31

- Half a second between two skill keys is far too slow for a game at 60 frames a second. It is a quarter now, only between two keys in a row and a change of mind, and
  [elsewhere the game decides](skill-hotkeys.md#a-press).
- The stash doesn't need to say "Stash" when it opens: the player knows they opened it.
- The scanner's second keys on the number pad are gone. Page Up and Page Down, with and without Ctrl, do the same.
- Townsfolk are not named as the player walks past or arrives ([speech design](speech-design.md), 10.8).
