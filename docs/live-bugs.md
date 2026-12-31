# Bugs found by live play

Open bugs, worst first. They are found in the log, of an assistant's play or of play by hand. A bug that is fixed leaves this list, and what has
been fixed but never tried in the game is in [live checks](live-checks.md).

## To fix

Found on 2026-12-30 by an assistant's run of b7128940, in its log. The timers of speech and the scanner were replaced after that build.

### In play

- H then F ended in "No known way, Unexplored" six times in the first Blood Moor stretch, and never in 51 later walks elsewhere. The cause: 73 of
  that map's 84 rooms were explored in an earlier game, which is kept on disk, and the other 11 are the column at its right edge (x 5380) with no way
  in. Which ground can be walked is learnt anew in each game, so H offers such a room till a walk comes near enough to see it is shut. The walk is
  right to end so. A fix has to keep shut rooms with the explored ones, in a new version of that file, and only those no way can ever lead to: a river's
  far bank is shut too, seen from this side. Now the line `no way on foot` counts the room's cells seen and open. All seen and none open: safe to keep.

### In menus and windows

- Tab onto an empty belt: "Belt", then 0.3 s later "Key 1, Empty" cuts it off. In the bag "Head. Empty" waits behind "Equipment". Found by the script `03-stash`.
- Typing or deleting in the middle of a text reads the whole text again, not just the letter. Read in the code.
- J on Extensions, in a game's details, says "Extension. Version / Role" twice.

### Found in the background, 2026-12-30

By an assistant's two runs, of e1cffd4f and a8fd7428, read in the log. "Cut" means that a later line interrupts it. The game made about 7 updates a second instead
of 60, so the ones marked "slow" may be rarer in play. How often is given as seen out of tried.

In play:

- The death screen's text is cut by "Continue" if a key goes down as it opens. 1 of 3 deaths, but a key is usually down in a fight.
- The next enemy is named 5 s after the character's death, with a skill key held as they died. Once.
- Z and X on the death screen: "You are dead" is cut by "Life 0, 0 of 93" or "Mana 0, 0 of 21". 3 of 3. Alt+R there really switches between walking and running.
- The first F on the death screen waits behind the long text. Once.
- A shrine is told twice: "Used, Mana Recharge Shrine", cut by the game's own line, which comes after ours and not before. 2 of 2.
- An enemy's details come before its direction: "Fallen, Demon, Minion, down, 2". They are in the "Killed" line too. Every enemy that has details.
- "Refused, Bed", though the next F worked. Once.
- "claudetest says: I can't use this yet." comes before "Cannot equip" and is cut by it. Once.

In menus and windows:

- D, the right click, opens or shuts the automap and leaves the item alone. 3 of 3, in test mode, where the click goes in as the game's own event. Inferred: the 2 in
  `NativePointer::DispatchMouseButton` is the middle button. Whether play by hand ever takes that way is not checked.
- The quest log, 3 of 3 openings: "Empty" before the quest, and Backslash says "Empty" of a quest that isn't; or the quest is cut by "Act 1" and not said again. Slow.
- The main menu after a game: "Learn More, button" before the character, and "CommunityLinkButton" on an arrow, while `MainMenuLoadingPanel` is open. 3 of 3. Slow.
- A title and the first place cut each other: "Video" and "Options"; "Toggle" and "Select Hero Class"; a stat line and "Character", or "Character" twice; the bag and a
  bare "Javelin". For the last and the quest log's "Empty" the cause is `SilenceMs` ([time limits](time-limits.md)).
- An item laid down is named again after "Placed in Row 1, column 3". 7 of 7.
- After gold is dropped, the old "7 gold" comes before "5 gold", and nothing says that it was dropped. The box opened once without its "0".
- The skill tree without points says "0 Skill Choices Remaining" twice. 3 of 3.
- Ctrl+Tab and Home between windows say tooltips of the bar below: "Inventory (I) (B). socketed". 5 times.
- Keys without an answer: A with an item in hand over a belt key it can't go in, and A on a line of the character's stats.
- Escape from the choice of class says "PLAY, button" before "Create New, button". Once.
- `SettingsIdleMs` shut the settings list unasked, with the chat open.

Right, but tiresome: four lines about stamina on one walk, which the design doesn't have; seven words in 11 s from S in a pack; the cell before "In hand" as an item is
lifted; "Javelin, superior" on the ground but "Superior Dagger" in the bag; "To The Den of Evil" from Ctrl+O but "Den of Evil" from L; no comma after "Status effects ending on".

## Decided by the owner, 2026-12-29

- Other players get no sound of their own; semicolon finds them.
- The place of death is forgotten on leaving the game, since the game moves the body to town.
- When the chosen enemy is out of reach, a skill key says so and never switches to another that is hitting the player. Tab does that.

## Questions for the owner

- Is half a second the right line between two skills in a row and a change of mind (`SkillPress::QueueMs`)? Only the owner's hands can tell.
- Should the stash say "Stash" when it opens? It starts with the tab, such as "Personal".
- May Ctrl+Numpad 2, 4, 6 and 8 go? They repeat Page Up and Page Down, with and without Ctrl.
- Should townsfolk be named as you walk past? The settings file we ship says yes, the [speech design](speech-design.md) (10.8) says no.
  Recommended: keep it on, and correct the design.
