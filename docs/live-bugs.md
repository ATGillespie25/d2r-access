# Bugs found by live play

Open bugs from the fifth session, 2026-12-27, build 550bb767, worst first. An assistant played alone and judged from the log; nobody listened.
Times are 02:MM:SS in that session's log. A bug that is fixed leaves this list. What has been fixed but never tried in the game is in
[live checks](live-checks.md).

## To fix

1. **F straight after stairs or a portal is sometimes lost without a word,** about 4 times in 26 (43:38.316, 45:20.317, 46:38.370). The first F was let
   go within about 35 ms before "Loading". `src/missed_press.h` suspects only a key still down as the level changes; likely fix (INFERRED): suspect
   keys let go of in the last 100 ms too. The line `left alone` comes at most once in 10 s, so it can hide a loss.
2. **A shop's "You do not have enough gold for that" is not read,** twice out of twice (39:24.845, 39:41.763), nor is its closing.
3. **A short Ctrl+A,** 80 ms, clicks and takes the item in hand instead of dropping or selling it (15:01.697, 40:06.462). 120 ms and longer work.
4. **Dropping and selling have no true outcome.** Thrown with the mouse: "Hand empty" though the item lay there with the same id (14:23.186,
   14:52.199). Dropped with Ctrl+A: only the empty cell (28:56.938). Sold: only the empty cell, no gold (40:03.530).
5. **"0 Stat Points Remaining" with 5 left,** once in four openings (22:55.558), read 1 ms after the sheet opened. The points are said sooner since
   then, so check that it isn't more frequent now.
6. **"You have died. Press ESC to continue." is cut after 29 ms** by "Continue" (22:09.377); right at two later deaths.
7. **The townsfolk tap still sounds.** `npcs = true` in the installed `d2rloader/config/d2r-access.toml` and in our own `radar.toml`, line 74, overrides
   the new default.
8. **A skill tap that first needs a step is dropped silently** when F follows 250 ms later (34:58.856, one try).
9. **Things named twice,** the second time as an interruption: a scroll put down (14:20.051), Chronicle (41:08.530).
10. **The place of death** is last in K's list in the Den (25:18.444), and elsewhere reads "way to where you died, Den of Evil: To The Den of Evil"
    (24:19.735).
11. **Changing the skill tree's tab** can read a tooltip from the bottom up (23:35.893).
12. **A skill key pressed right after a kill** names the new enemy before the death (20:13.737, 20:29.538).
13. **Enter while the mod's Ctrl+S list is open over a menu** still goes to the game (found by reading the code). In the session Ctrl+S did nothing at
    the main menu and said nothing (52:39).
14. Smaller: a waypoint reads its whole panel in one breath (38:07.088); broken gear is named by its slot (49:50.491); H while an area loads gets no word
    (43:49.606).

## To decide

- Should other players keep a sound of their own? They shared the townsfolk tap, which is now meant to be off.
- Should the place of death be kept after leaving the game? It isn't since 2026-12-27; the game moves the body to town.
- When the chosen enemy is out of reach, a skill key says so and doesn't strike another that is hitting the player. Tab chooses that one first.
- Is half a second the right line between two skills in a row and a change of mind (`SkillPress::QueueMs`)?
