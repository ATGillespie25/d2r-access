# Bugs

What is broken, worst first in each part, and nowhere else. A bug that is fixed leaves this page, for [live checks](live-checks.md) if somebody still has to hear it. When a fix is planned is in [jobs](jobs.md).

## To fix

Found on 2026-12-30 by an assistant's run of b7128940, in its log. The timers of speech and the scanner were replaced after that build.

### In play

- What shuts the way to the enemies near 5234,6146 in the Blood Moor isn't known: the cells on the line read as open. The walk now gives up its circle there after one lap, so the player hears of it, but a way that is there may be missed.
- **A drop the mod never saw falling is not said.** A fall takes about 0.65 s, so the game would have to stand still that long, or a friend's game show no fall to a guest, which is untried. Not seen so far (2026-12-31); the log then has
  `[items] not said, for it was never seen to fall`. The jump keys still find the item.

### In menus and windows

- Going down the character sheet, "Spend stat points to increase attributes." came four times in a row, once cutting off "Rogue Encampment". Seen in one log, 2026-12-31.
- **Filling the belt with Alt+F says nothing,** neither when potions went in nor when there was none to put there. Seen each time, in four scripts on 2026-12-31: the log has `[belt-fill] sent, 3 planned`, the items move,
  and no speech follows. `MenuActions::FillBelt` has no words for it, and a second Alt+F within `FillGapMs` is dropped as silently (READ).
- **The last chat line is said again each time the chat is closed.** Write "hello", send it: "claudetest: hello". Open the chat and press Escape while the line is still on the screen: "claudetest: hello" once more, as often as you do it
  (every try, 2026-12-31). The list of messages is hidden while the chat is open, and `UiNotifications::Reader` forgets what it no longer sees (READ). A friend's line should do the same.
- **What came of Shift+A or Ctrl+A on a worn item comes second:** "Left weapon slot. Empty", then "Unequipped: Damaged Buckler, Inventory" or "To the personal stash, Damaged Buckler". From the bag the outcome leads, as it should. Every try, 2026-12-31;
  `14-equip-with-shift` and `26-stash-moves` take either order until it is mended.
- **A second Ctrl+A within a fifth of a second of the first is dropped, and nothing is said:** "Dropped, Cracked Javelin", "Bolts", and the bolts stay. Seen in both tries on 2026-12-31, with the presses 50 ms apart. `ClickGapMs` (`menu_actions.cpp`) takes it for
  the repeat of a held key. The same must hold for A, Shift+A and D.
- **The box for dropping gold is named again after the first digit:** "2", and at once over it "Drop Gold, text field, 2". The digits after the first are said alone. Every try, 2026-12-31.
- **Ctrl+Tab in a shop is silent** and the cursor stays. It goes for the skill tree, `[cursor] menus: open 1, to 2 (MiniMenuSkillTree), button found`, which doesn't open beside a shop. Every try, 2026-12-31.
- In a shop the gold in the bag is "0", a bare number, where the bag alone says "0 gold". Seen once, 2026-12-31.
- In character creation Enter on "Create a 'Reign of the Warlock' version of your character. button" is silent. Seen once, 2026-12-31.
- The question before buying is read "Buy. Tome of Town Portal. Gold:. 350", with a full stop after the colon. Every try, 2026-12-31.
- Taking a potion from the belt when another falls into its place: the new potion's line comes before "In hand", which could sound as if the new one were in hand. Shown by a unit test, not tried in a game.

### Checks that sometimes fail, 2026-12-31

- **Escape on the death screen didn't take the player to town,** once, in `situations/06-dead-keys`, 19:29:12. The character had lain dead for seconds (mode 17). The game shut `YouDiedModal` and opened it again 10 ms later, and the log has no
  `command 0x3F`, which follows in every try that worked. The player hears "You have died. Press ESC to continue. Continue" again and has to press again. The script presses 1 and I before the Escape since that day: with them 1 of 18 tries failed,
  without them 0 of 12, which doesn't tell whether they matter.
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
