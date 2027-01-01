# Bugs

What is broken, worst first in each part, and nowhere else. A bug that is fixed and shown to be, by a test or a script, leaves this page for good. Only if the mend may not be enough and the owner alone can tell does it go to the [live checks](live-checks.md). When a fix is planned is in [jobs](jobs.md).

## To fix

Found on 2026-12-30 by an assistant's run of b7128940, in its log. The timers of speech and the scanner were replaced after that build.

### In play

- What shuts the way to the enemies near 5234,6146 in the Blood Moor isn't known: the cells on the line read as open. The walk now gives up its circle there after one lap, so the player hears of it, but a way that is there may be missed.
- **A drop the mod never saw falling is not said.** A fall takes about 0.65 s, so the game would have to stand still that long, or a friend's game show no fall to a guest, which is untried. Not seen so far (2026-12-31); the log then has
  `[items] not said, for it was never seen to fall`. The jump keys still find the item.

### In menus and windows

- **Hiring says nothing of itself.** Enter on a mercenary hires at once, and all that is heard is "Kashya. talk", also when one in service is replaced. In test games on 2026-12-31 the gold went from 9000 to 8780, and from 8670 to 8340. There is no
  word for it yet, and whether hiring should ask first, as buying does, is open too: one Enter spends the gold.
- **T with the character sheet open leaves the cursor on the sheet.** "Skill Tree" is said and the points left, but Enter there is then "Not on a button", and Ctrl+Tab goes on to the quest log and shuts both. The skills are reached by Right, Right and Down,
  and a skill is then "Prayer. Row 1, column 1", without its level. Spending a point works there. With the bag open instead, T goes to the skills. Seen in three test games, 2026-12-31. Either the sheet gets a part of the [menu](menus.md), or the
  cursor goes to what was just opened.
- Tab while the box before buying is open goes to the goods behind it, and the box stays. The place is then its bare name after half a second, "Ring", without "Unidentified" and the price, and the next A only shuts the box. Nothing is bought or sold. Seen twice, 2026-12-31.
- A or Enter tapped on Yes in the question before a character is deleted says nothing. Nothing is deleted, and the question has said that the key is to be held. Seen in test games, 2026-12-31.
- The first point in a skill that worn things raise: "Level 1? Press again", and then "Cleansing, level 2". Both are so, one without the amulet and one with it. Later points are asked with it both times. Seen once, 2026-12-31.
- With one skill point left it is now and then "1 Skill Choices Remaining", when the tree has not counted down yet and the mod words the line with the game's plural. Seen once, 2026-12-31.
- O in play says nothing when there is no mercenary, since the game then opens nothing. Seen in one exploratory run, 2026-12-31. In a menu the same key is answered since that day (`screen_keys`).
- Backslash on the help screen says "Rogue Encampment", the last area named, instead of the help. Seen in the same run.
- Going down the character sheet, "Spend stat points to increase attributes." came four times in a row, once cutting off "Rogue Encampment". Seen in one log, 2026-12-31. It is the last stop of the sheet, and Down past an end says
  the stop again, as the design has it: nothing was changed.
- Taking a potion from the belt when another falls into its place: the new potion's line comes before "In hand", which could sound as if the new one were in hand. Shown by a unit test, not tried in a game.

### Checks that sometimes fail, 2026-12-31

- `make monster ... still` never shows where the ground is taken, near 5229,6145 and 5234,6145 in the Blood Moor. The place is at fault, not the count of updates: the same place fails each time.

### Found in the background, 2026-12-30

By an assistant's two runs, of e1cffd4f and a8fd7428, read in the log. "Cut" means that a later line interrupts it. The game made about 7 updates a second instead
of 60, so the ones marked "slow" may be rarer in play. How often is given as seen out of tried.

In play:

- "Refused, Bed", though the next F worked. Once, 22:57:13 in the first run. The order was given in the update in which the walk to it ended, and the bed gave no sign within
  the second that is allowed. The next F, given standing still, used it at once; a shrine used the same way at the end of a walk worked. So the game may have dropped an
  order that came as the character was still moving, but nothing in the log shows it, and nothing was changed. The log now has a line for each refusal, `[act] refused id=`: what the body was
  doing as the order was given and at the end, and how far off both times.
  Looked at again on 2026-12-31, without finding the cause. Ruled out, from the logs of the test games: that the game drops whatever is ordered in the update in which a walk ends. Doors ordered so opened
  every time. Two of them the host first put off (result 4, "try again") and did in its next turn, 16 and 33 ms later. Also that our own stop cut the order short: the walk gives up its hold before the order goes out and stops nothing
  afterwards (READ). The log of that night is gone, and no bed was used in any that is kept. In a test game the log now has the host's answer to each command, `[measure] command 0x41`.

In menus and windows:

- An item in the bag was called by its bare name, "Javelin", without the rest of its tooltip. In the first run, for Javelin, Bolts, Arrows and Katar: the log shows
  that the game drew no tooltip for them at all, so there was nothing to read. In the second run it drew one for all 107. Why it didn't isn't known.

Right, but tiresome: seven words in 11 s from S in a pack.

## Reported or read, not reproduced here

From upstream's notes, or found by reading.

- A test run in the owner's own installation (`run.py start`, `check --game`) doesn't end when the owner starts Diablo beside it. Read in `guard.py`, 2026-12-31. Their game could start muted, for Windows keeps a mute by the program's path, and both would write one log. Check scripts play in test copies, which do end, so use those.
- The fallback character list accepts only save version 105 (`src/character_saves.cpp`), so it may be empty on 3.4.
- With voiced dialogue left unread, a single line that has no recording is silent too; backslash reads it.
- `NativeQuestFlags` may lag the real quest flags for some readers.
- "Placed in ..." can be cut off when an item is put down.
- An occupied inventory cell whose tooltip never draws is silent.
