# Bugs found by live play

Open bugs, worst first. An assistant plays alone and judges from the log; nobody has listened. A bug that is fixed leaves this list, and what has
been fixed but never tried in the game is in [live checks](live-checks.md).

## To fix

- **Changing tabs says only "unavailable"** in the waypoint window and the quest log (17:54:41 and 17:52:50 on 2026-12-29), and the quest log opens with
  its buttons' names and calls its tabs "I" or "Tabs". Being fixed on `fix-tabs`.
- **Enter at the main menu sometimes does nothing** (17:05:45.9 on 2026-12-29, one start in four). When the links arrive before the character list, the
  cursor stays on "Learn More" though the character was named last. Fixed in 7eb8a8dc; stays here until several live starts have passed.
- INFERRED from the code: changing a waypoint's tab with the arrows may say "II" before "Act 2". Fixed on 2026-12-29, not seen live.

## Decided by the owner, 2026-12-29

- Other players get no sound of their own; semicolon finds them.
- The place of death is forgotten on leaving the game, since the game moves the body to town.
- When the chosen enemy is out of reach, a skill key says so and never switches to another that is hitting the player. Tab does that.

## Still open

- Is half a second the right line between two skills in a row and a change of mind (`SkillPress::QueueMs`)? Only the owner's hands can tell.
