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
