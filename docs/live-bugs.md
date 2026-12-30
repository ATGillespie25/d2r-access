# Bugs found by live play

Open bugs, worst first. They are found in the log, of an assistant's play or of play by hand. A bug that is fixed leaves this list, and what has
been fixed but never tried in the game is in [live checks](live-checks.md).

## To fix

Both are from the log of 2026-12-30, played by hand. The causes are read from the code, not yet proven by a test.

1. **F at gold says "Gone, Gold" when you got it.** Five times out of eight. The game picks gold up by itself as the character comes near, so the
   walk finds its target gone (`Walk` in `movement_service.cpp`) before our own order is sent, and the amount follows about 2.5 seconds later.
   It should count as picked up.
2. **"Dead, Fallen" said twice at once.** Three times, 2 to 16 ms apart, each cutting off the one before. A key pressed as the enemy dies says it
   (`SayAbsent` in `play_scene.cpp`), and the blow under way then says it again (`combat_service.cpp`) without asking `KillNotice::Told`.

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
