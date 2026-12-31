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

- A failed join is never told: "Loading", then "Main menu", while the screen shows "Failed to join game". The log gets a FatalErrorPanel line every frame.
- Drop Gold: Home shuts it and opens the character screen, and Tab is silent. Deposit: Up and Down change the amount as well as the place.
- Enter in the bag opens the game's chat, and the letters typed into it are obeyed by the mod as well.
- The outcome of a bag key is sometimes cut off by the next item's name: "Equipped: Boots", "Placed in Row 3, column 8".
- D on a potion in the bag says only the next item's name, not that it was drunk.
- The list of games says "unavailable" once PLAYERS or Extensions was opened. Inferred: the wrong one of two lists with the same row names is measured.
- Enter held 1.5 s on the second press for a skill point says "unavailable", then succeeds.
- Silent keys: A on two items with one in hand, A and Ctrl+A on an empty equipment slot, Ctrl+Down in the multiplayer window, Tab in character
  creation, Left, Home, End and an empty Backspace while typing, Up and Down while a townsperson's text runs.
- "Browse Games" is cut by the character behind the window. Coming back from character creation, the character is named before "Create New".
- Wording: "Unlisted,, checkbox"; "Max Player Count, 8, unavailable" at the maximum; "Normal, Vanilla" without saying what it is; "Skill Tree closed" and
  others after a key that closes; "Unequipped: Club, low quality" for "Crude Club"; hints of J run together; a stray 0 in skill texts.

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
