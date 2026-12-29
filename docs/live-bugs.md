# Bugs found by live play

Open bugs, worst first. An assistant plays alone and judges from the log; nobody has listened. A bug that is fixed leaves this list, and what has
been fixed but never tried in the game is in [live checks](live-checks.md). The fourteen of 2026-12-27 are fixed. Times are 16:MM:SS in the
session of 2026-12-29, build f4dcc0c1.

## To fix

1. **A key pressed on the loading screen that opens a game is lost without a word** (Alt+C, 27:06.8). Between two areas it now says "unavailable".
2. **F that waited for a skill talks over the death:** "Unexplored" interrupts "Dead, Fallen", which is then said again (32:48.824, 32:52.892). It should
   line up behind it, as a skill key's words do since today.
3. **A townsperson's first choice is said twice,** "Akara. talk", then "talk" as an interruption half a second later (28:04.650, 28:29.768).
4. **D on an empty cell says nothing** (28:12.2, 28:20.883).
5. Smaller: "Sold, Throwing Knife. Unidentified, 441 gold" has a word too many (29:30.252); a waypoint opens on "I" where changing the tab says "Act 1"
   (29:43.467); K lists "your corpse" and "where you died" at one spot.

## Decided by the owner, 2026-12-29

- Other players get no sound of their own; semicolon finds them.
- The place of death is forgotten on leaving the game, since the game moves the body to town.
- When the chosen enemy is out of reach, a skill key says so and never switches to another that is hitting the player. Tab does that.

## Still open

- Is half a second the right line between two skills in a row and a change of mind (`SkillPress::QueueMs`)? Only the owner's hands can tell.
