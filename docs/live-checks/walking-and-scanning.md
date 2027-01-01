# Live checks: walking and scanning

The jump keys, F at things, W and S, the arrows, and ground not yet walked. Keep the `[known]` and `[steer]` lines of the log.

## First

1. F on an enemy behind something the game won't walk round: within a few seconds "Blocked, going round", or "Out of reach" and its name. Never to and fro in silence.
2. A crowd, a doorway with somebody in it, an enemy that runs off: no "Blocked, going round" or "Out of reach" where there was a way.
3. F on a way out. Across an area border only the new area's name; a teleport pad "Teleported". Stairs and back at once, F as soon as the area is named: "Waiting" and the name, and within 3 seconds you go without another press; try an arrow, End or a portal closing meanwhile. Hold F until the new area is named, let go, press again: it must work. A press that does nothing and leaves no log line is a bug. Log: `[way-out] ...: kept for N ms`, `the wait is over`, `[keys] act went down and the loader reported nothing for 50 ms`; is there ever such a line for a key you only typed? F at something behind a barrel or a moving animal: about two seconds after you stop, "Blocked, going round" or "Blocked" and the name.
4. Die while holding S, and while holding a skill key and then an arrow: nothing is said after the death but the death screen, and back in town nothing moves or strikes until a key is pressed again; an arrow still held may walk.
5. A new level, choose a waypoint or exit past unexplored ground and press F: nobody moves, "No known way" and its name, then an unexplored place with direction and number. H names that same place, F walks there. Go on until F on the exit works.
6. Scan to someone 10 or more away and hold the arrows it says: the distance falls and the direction holds till you are close. Try a one-word and a two-word direction.

## Getting there

1. A long walk to an enemy or chest round corners: no halting on the way.
2. A walk past a barricade goes round it; one the game refuses ends in "Blocked" and the name, without circling.
3. Rogue Encampment, F at the waypoint or the way to the Blood Moor with Kashya, Charsi or a scout in line: you arrive without "Blocked, going round". Log: `[keyboard] walk: round who stands at X,Y`.
4. Den of Evil, F at something past a Fallen standing still in a passage: the same, or in the log `up to who stands at X,Y ... no way round` and then the words of a stall.
5. An arrow held into a wall: "Blocked" and the direction, once.
6. Scan to a chest across the level, F, then Tab on the way: the walk does not turn aside.
7. F on an exit behind a shut door: "Blocked", then the door and where it is. K then F opens it.
8. Swing or cast in place, and Shift+Home or F on something far while still at it: you set off when the blow is over, with no "Blocked" on open ground. The same while being hit.
9. From far off in the Blood Moor, L until Cold Plains, Shift+Home once: through the corridor into the Cold Plains, no "Blocked". The same with W, and at the Monastery Gate. Log: one `cross into Cold Plains: on to`.
10. Hold an arrow, F at something far, let go of the arrow: the walk goes on. Hold and let go of an arrow, W and S in turn: each stops you.
11. Ctrl+R some way into a level: log `[keyboard] retreat to`. A border crossed on foot leaves no `[keyboard] stuck` line.

## The jump keys

- Turn the loot filter off unless a check says otherwise. Log at load: `[keyboard] 73 of 73 keys registered`, nothing about a key bound elsewhere.
1. Apostrophe several times in camp: each townsperson once, nearest first, as "Akara, up, 12"; past the last the nearest again. Shift+apostrophe goes back, past the first to the farthest. No "Start" or "End", and you never move.
2. Blood Moor, L: each way out is called after where it leads, "Den of Evil", not "To The Den of Evil". A direction never sounds like part of a name.
3. K near a chest, use it with F, K again: the opened chest is not named.
4. Tab again and again with monsters moving: each once before the first again. While running, each press goes on to another; a screen away, the nearest again unless it is your target. The same with Page Down and the companions' key. Kill the one just named, Tab: the nearest. Attack without Tab, then Tab at once: another monster.
5. H, then F: "Unexplored, up right, 30", then "Arrived". H alone must not move you. Is it the ground the automap or a sighted friend would go to first?
6. Arcane Sanctuary: H and F until nothing is left on foot. H then names ground past a teleport pad, F goes to the pad, F there uses it. F on a pad from its walkway takes you across.
7. Chaos Sanctuary, K: shut seals are "Seal 1" to "Seal 5". Open one, K again: "Opened, Seal 3" where it stood, with the number left. Again with a seal a friend opens.
8. J in the inventory still reads the description. Alt+K, Alt+L and Alt+J go through the tutorial's messages.
9. Step a few monsters out with Tab, then Ctrl+Tab: the nearest, at each press; Tab then goes on to the second nearest. Held, it is said once. The same with Ctrl and H, J, K, L, semicolon, apostrophe. In a menu or chat none does anything.
10. K, L or H in a large level such as the Flayer Jungle: is there a pause before the voice? Keep the log if so.
11. Arcane Sanctuary, a pad: "Teleport Pad, left, 12. Leads somewhere new".
12. Blood Moor with the Den found, Ctrl+O: "Den of Evil, down, 206", without "To The".
13. The scanner lists enemies, townsfolk, players, chests, doors, exits, portals and items, each once and by its right name.
14. Home on an unexplored target the list no longer has: its direction and distance. After you die, K elsewhere: "where you died, Blood Moor". With the loot filter hiding all that lies there, J: "No loot. Filtered: 3". The full report: life, mana, effects first.

## Areas, places and unexplored ground

1. Walk into areas, a terror zone and a language other than English too: the area's name alone, without "Entering", and never the area you just left.
2. Walk up to an unseen way out: "Found, Crypt". Kill in the Den of Evil with few left: only the count, without the quest's name.
3. Walk past townsfolk, items and named places: nothing is said, the area's name still is. If items are named as the controller's own target passes, does that help?
4. A detour to an unexplored area: across the border the area's name, then the way on, in the direction it has by then.
5. Arrive in a town and stand still: its exits are not said as found.
6. Explore till H says "No unexplored ground", then Ctrl+O: "100 percent explored".
7. Enter an area explored in an earlier game, H and F to what is left. An edge of nothing but cliff may be offered once more, in the first game with this build, never later. After each "No known way" send the log's `no way on foot` line.
8. Leave a level and come back: known places are not announced again. Log: `[terrain] level=N ... loaded:` with counts above zero.
9. Walk to an exit already heard, over explored ground only: as before.
10. "Walk over unexplored ground" on in Ctrl+S, Navigation, new level: it walks at once.
11. Walk about the Flayer Jungle, H and F: any stutter or pause? Compare the `ms=` of the `[known]` lines with `[survey] slow pass`.
12. F within a second of entering a level: the walk is not refused for want of reading the map.
13. Hold W toward a target past unexplored ground: the same words as with F, once. Hold S among enemies at the edge of explored ground: you still back away over it.
14. Teleport at that target until "No open ground toward" it, then hold an arrow and cast: you go on.

## W and S

1. Choose a townsperson, hold W: the name only if not just said, then "Arrived". Nobody is talked to. Let go halfway another time: you stop within a step or two. Numbers to change are in [toward and away](../back-away.md#to-tune-by-ear).
2. J to a townsperson, hold W: "Arrived", without the name.
3. Hold W to a way out: you stop beside it, in the same area.
4. Hold W at a walking monster without attacking: after "Arrived" you stay with it and hear no more.
5. No target, W then S: "No target", then "No enemies". The game's skill list must not open with S or Shift+S in play.
6. Hold S with a few monsters close: one direction at once, the distance grows (Tab after). No turning back and forth, no stop and start. Over ten seconds, count how often it speaks.
7. Den of Evil, monsters behind you in a passage: S follows the passage. In a dead end it runs to the end and says "Blocked" once.
8. Surrounded, hold S: "Blocked" once. When one dies and a gap opens, you leave by it.
9. Choose a champion or boss among followers with Tab, hold S: it is the boss you get away from most.
10. Run from monsters till they are gone, still holding S: "No enemies" about three seconds after the last left the screen.
11. Hold S, press and release an arrow: S goes on. The same with W, and with a skill key. Hold a skill key, then S, then an arrow, let go of S and then the arrow: the attack goes on.
12. Hold S then Shift, let go of Shift: no stop, no second announcement. Let go of S: it stops. Open the inventory or switch window while holding S: you stand at once, and nothing moves until S is pressed again.
13. Hold W to a way out, press F beside it: only the new area's name, and you stand. With S held it goes on. Hold W past a few monsters and tap a skill at them: each is named and struck, and you go on.
14. Hold W beside a chest, F: "Used" to its end, nothing after. Hold S near enemies, F at a portal that is slow or refuses: about a second later you are backing away again.
15. Hold a skill key, then S mid blow, and hold S under hits: the direction at once, you run as the blow ends, never standing a second. Log: no `[steer] away: refused` from it.
16. Do you ever run into a monster not yet on screen? Are 24 subtiles ahead enough, or too much?

## Directions and arrows

1. Den of Evil or another maze, Ctrl+Y: every passage is one word. Hold its arrow: you walk toward that wall, not sliding along another.
2. Ctrl+E for a route, walk it holding each leg's arrows: doorways are crossed on one arrow.
3. Hold up: a sighted friend sees you walk toward the screen's top right corner. Up and left: straight up the screen.
4. Walk round something that sounds: it is still lower toward the bottom of the screen, which is called right, down or down right.
5. Ctrl+S, Navigation, step "Directions": the same thing goes from "up" to "north" to "12 o'clock". The choice is kept after a restart.
