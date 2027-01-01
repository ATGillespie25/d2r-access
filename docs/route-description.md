# Route description

The way to the current target, said once, leg by leg, when the player asks for it. A sighted player glances at the
minimap and plans a way; this is that glance (a tester, 2026-10-13). Nothing walks and nothing follows: asking again on
the way gives the rest of it from where the player stands. Turn prompts and "Off the route" went with the beacon on
2026-12-29 ([the beacon](history/beacon.md)).

## Controls

**Ctrl+E**, **BACK + right stick down**, or `access-route` in the console. The key can be bound anew. With BACK held, a
right-stick push never reaches the scanner or a menu; up says the area's description.

## What is said

"Route to Akara, 85 units: up, 20; then door; then right, 30": the whole length, then each leg as the arrows that walk it
and its length, in the unit the player chose. After six legs the rest is counted ("then 3 more legs"). A way over ground
not seen yet ends with "Part of it crosses ground not seen yet". Directions are the mod's own
([spoken directions](speech-design.md#spoken-directions)); in the clock style the legs are hours.

Every press gets one answer. This table gives the others; each is the walk's own wording for the same fact.

| When | Said |
|---|---|
| no target is chosen | the walk key's words for a missing target |
| the target is lost, dead or taken | what became of it, as Home says |
| the player is there already | "Akara, here" |
| no way over known ground | "No known way", and a place worth exploring if there is one |
| only teleport pads get to it | the way to the first pad |
| the world or the level's map cannot be read | the terrain can't be read |

A press while a menu, dialogue or pause is up is left to the menu.

## How

`RouteDescription` (`src/route_description.cpp`) plans on the ground a walk there would have
([the way over known ground](room-routing.md#the-way-over-known-ground)), so what it says is what F walks: known rooms only,
all of them with **walk over unexplored ground** on, and none a walk was refused. It prefers a way without shut doors, else
plans past them. An [area border](level-exits.md#area-borders) is led to at its crossing, a room to the first step inside it
(its middle can be wall), a stair to cells within the 4 subtiles it is taken from
([stairs](level-exits.md#a-stair-is-taken-within-4-subtiles-of-it-routes-end-there-2026-10-25b)).

`RouteLegs` (pure, `tests/route_legs_tests.cpp`) turns the cells into legs the player walks with the stick or the arrows,
which go eight ways only:

1. **Legs of the eight ways.** A search over (cell, heading) finds them, a turn costing 3 units of walking (`TurnUnits`). It
   keeps within 8 cells of the planner's own way (`CorridorCells`), over ground the whole body fits on. A diagonal step
   also needs the body to fit on both cells beside it, so a doorway is crossed along the world axis it runs on. Only where
   no such way exists may it cut a corner as the planner's steps do, and failing that the planner's steps are the legs. A
   way longer than 96 cells (`StretchCells`) is laid out a stretch at a time.
2. **Doors** split the way: a shut door is opened from any cell next to it (`DoorReach`), said as "door", and the leg after
   it walks through.
3. **The end** is anywhere the way counts as there, not the planner's last cell, on a cell walked to from the place within
   it (`LevelRoute::Arrival`), and for an object on the cells the [game uses it from](keyboard-actions.md#interaction-reach). When any cell of the square counted, a route to the Den of Evil "arrived" 7 units from its
   mouth, which rocks close on three sides.
4. **Merge** neighbouring legs said in the same direction.
5. **Turns at least 5 units apart** (`MinLegUnits`; a tester, 2026-10-22: the stick does not walk exactly 1 to 3 units). A
   shorter leg is folded into the neighbour heading most its way, never across a door, and only where the straight line
   crosses ground alone: in Asheara's hut two 3-unit legs round a pillar had folded into one through it (2026-10-25). The
   body may brush a door frame. Rejected: a minimum inside the search, which detoured instead: "up left, 1; then up, 6"
   became "up right, 6; then left, 5; then up, 3".

A leg was once any straight line clear of walls, said as its nearest direction: 22 units walked that way ran past the Den of
Evil's mouth (a tester, 2026-10-19, [decisions](history/decisions.md)). A leg walked with two arrows covers 1.41 units a cell.

## Doors that read as objects (2026-10-22)

In Jail Level 2 no way was found to the stairs until the tester opened a door by hand. The log's collision shows that door,
three cells at 17875,6644-6646, carrying OBJECT (0x0400) and no DOOR (0x0800) while shut, and nothing once open. The kept map
(`LevelRoute::Memory::Learn`) took OBJECT alone for a chest or a barrel.

Now the survey hands the kept map every shut door unit it reads (`LevelMemory::NoteDoors`, logged `[route] shut doors noted
on level L: N`), and a cell shut by OBJECT alone within the door's length of one is learnt as a door's. OBJECT alone anywhere
else stays shut.

## Log

- `[route] from=x,y to=x,y cells=N doors=0|1 legs=N guess=0|1 -> <text>`: a way told.
- `[route] at=x,y -> <text>`: the player is there already.
- `[route] world unreadable`, `[route] no map kept of level L`.
- `[route] command|BACK+down ignored: not in play`, `[route] BACK+LB|A: nothing bound`.

## Limits

- One level only: a quest in another area is reached exit by exit.
- `tests/route_description_tests.cpp` covers the answers. The new source of the target and the ground a walk plans on have
  not been tried in the game.
