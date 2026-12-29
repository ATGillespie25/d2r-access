# Bugs found by live play

Open bugs, worst first. An assistant plays alone and judges from the log; nobody has listened. A bug that is fixed leaves this list, and what has
been fixed but never tried in the game is in [live checks](live-checks.md).

## To fix

- **Enter at the main menu sometimes does nothing** (17:05:45.9 on 2026-12-29, one start in four). When the links arrive before the character list, the
  cursor stays on "Learn More" though the character was named last. Being fixed on `rework-speech`.
- INFERRED from the code: changing a waypoint's tab with the arrows may say "II" before "Act 2".

## Decided by the owner, 2026-12-29

- Other players get no sound of their own; semicolon finds them.
- The place of death is forgotten on leaving the game, since the game moves the body to town.
- When the chosen enemy is out of reach, a skill key says so and never switches to another that is hitting the player. Tab does that.

## Still open

- Is half a second the right line between two skills in a row and a change of mind (`SkillPress::QueueMs`)? Only the owner's hands can tell.
