# Bugs found by live play

Open bugs, worst first. An assistant plays alone and judges from the log; nobody has listened. A bug that is fixed leaves this list, and what has
been fixed but never tried in the game is in [live checks](live-checks.md).

## To fix

None open. The quest log and the tab keys at an act not reached were fixed and heard right in the log on 2026-12-29.

## Decided by the owner, 2026-12-29

- Other players get no sound of their own; semicolon finds them.
- The place of death is forgotten on leaving the game, since the game moves the body to town.
- When the chosen enemy is out of reach, a skill key says so and never switches to another that is hitting the player. Tab does that.

## Still open

- Is half a second the right line between two skills in a row and a change of mind (`SkillPress::QueueMs`)? Only the owner's hands can tell.
