# Room-level routing: the game's own nearness rule

How a way is found over known ground, why a coarse map of rooms was needed before that, where its adjacency rule came
from, and what is still unmeasured.

## The way over known ground

A walk and the spoken route plan alike:

1. **The loaded floor.** When it reaches the target (`BeaconNavigation::Prepare`), a walk follows the route
   `RouteFinder::FindRoute` proves on it.
2. **The remembered map.** Otherwise the way is planned over the level's floor as the game has shown it this game
   (`LevelRoute::Memory`, shared through `LevelMemory` and learnt from each look). It crosses ground seen open first,
   then ground not seen yet, never ground seen shut. A walk heads for the last cell of that way still on the loaded
   floor (`LevelRoute::Ahead`). The spoken route always plans here. Both see only
   [known ground](exploration.md#known-ground).
3. **Nothing.** "No known way" is said. The room graph's sub-goal below is used only when no map is kept, since rooms
   that touch are not proof of a way.

A walk never passes a shut door, as the game will not walk through one. The spoken route takes a way without doors when
there is one, else plans past them (`Plan::From(..., doors)`) and says "door" where one has to be opened. The planner's
cost is in [keyboard play](keyboard-play.md#a-far-walk-the-remembered-map).

`RouteFinder::FindRoute` (`src/route_finder.cpp`, named for the beacon it was written for) reads the terrain layer unless told
otherwise, so a monster in a doorway bends no route, unless the walk names it as one that
[stands there](exploration.md#who-stands-in-the-way). It fits the player's native footprint: patterns 1, 3 and 5 are a
five-cell cross, 2 and 4 a 3x3 square, 0 a point. When the target cannot be reached it ends at the reachable cell nearest
to it, and `RouteFinder::Reaches` says whether that is near enough. This table gives its settings; none of them is a game constant.

| Name | Value | Meaning |
|---|---|---|
| `searchRadius` | 158 | half-side of the widest box: the 152-subtile collision window plus the look-ahead |
| `lookAhead` | 8 | cells ahead on the route that choose the heading |
| `arrivalDistance` | 3 | distance from the target that counts as there |
| `held` | nobody | the cells of those the route goes round |
| `throughSteps` | 0 | how much longer than through them the way round may be; the walks give 60, a fight 10 |

## A room built after the map began

2026-10-20, with the beacon, which is gone. The player: the first unexplored rooms are led to, and then every further one
answers *"no route through explored areas"*. The live log named the fault once
the refusal was made to say what the guidance held:

```
[survey] niezbadany pokój 5, jednostek: 110, wschód      (110 units, inside the window)
[beacon] refused reason=no-route lead=no-way waypoint=0 guess=0 way_cells=0 rooms=25 to=7680,5020
```

An empty way, not even a guess, for a room 110 units away — and `Prepare`
leads across a synthetic level of the same shape correctly
(a test of the beacon's, gone with it), so the geometry was
not it.

`LevelMemory::Remember` bounds a level's map **once**, from the room list as
it stands when the player first arrives, and afterwards only `Learn`s into it.
The game builds a level's rooms as the player goes, so every room built later
fell outside the map, where the ground is `Ground::Outside` — no part of the
level, and no way crosses it, not even as a guess. Hence an empty way, the
destination falling back to the room's centre, and a refusal that reads like a
failure of routing rather than a map that had never heard of the room.

`Memory::Extend` grows the map with the list, keeping every cell already learnt
and turning ground the bounds now cover from `Outside` into `Unseen`, which a
way may guess across; `Remember` calls it on every visit and logs
`[route] the map grew with the level`. Pinned by `tests/level_route_tests.cpp`,
which asserts the room cannot be planned to before the map grows and can after.

**Unproven, and first wired wrong (same day).** That the list grows mid-level is
the PR's inference; `native_rooms.h` holds that `Read` returns every room of the
level, active or not. As merged, `Extend` was fed the room graph cached once per
level (`Rooms()`), the very list `Begin` used, so it could not grow on a first
visit. It now gets a fresh `NativeRooms::Read` each time, so a
`[route] the map grew with the level` line in a log is the proof the list grows.
If it shows, the other two caches (`LevelMemory::Rooms`, survey `CurrentRooms()`)
are stale as well, and unifying them needs room numbers keyed on the room `id`:
`RoomCatalogue` numbers rooms by list position and keys explored flags on the
layout, so a grown list would renumber "room 5" and reset them. A second
candidate cause is closed meanwhile: `Read` takes the expected level and fails
on another level's rooms, so no cache keeps the previous level's list under the
new level's number, and the survey's cache retries a failed read instead of
staying empty for the level.

**Refuted live the same day** (the user, build `e280447`, log kept as
`../logs/d2r-access-2026-10-20-user.log`): no `[route] the map grew` in 45
minutes over Lut Gholein, Rocky Waste, Dry Hills, Stony Tomb 1–2 and Halls of
the Dead 1, and the empty way came back three times:

```
[beacon] route stopped short: lead=no-way waypoint=0 guess=0 way_cells=0 rooms=34 to=5000,5140   (Lut Gholein, exit to Rocky Waste; relocked at 5000,5100 it arrived)
[beacon] refused reason=no-route lead=no-way waypoint=0 guess=0 way_cells=0 rooms=13 to=15205,5047   (Stony Tomb 1, stairs down; locked 21 s later)
[beacon] refused reason=no-route lead=no-way waypoint=0 guess=0 way_cells=0 rooms=13 to=15117,5005   (Stony Tomb 1, stairs up, from the stairs down, along a path walked this game)
```

With no room added, every room was inside the map's bounds, so the cause is
elsewhere. All three targets are exits: one at a level's edge, two stairs.

**The cause: ways that had to end where no body fits (2026-10-21).** The
log's collision, decoded, puts both stairs inside the wall: 15117,5005 in the
wall's last row, 15205,5047 with wall at x ≤ 15205. `Guidance` planned the
remembered way to within **1** cell of an exit (`1 + ceil(HalfFootprint)`), and
no cell that near fits the body (`Standing`, the five-cell cross), so the way
had no cell to end on. Everything else already counted arrival at 3: the
beacon's own test and the route description. The way now ends anywhere within that distance
(`LevelRoute::Arrival`), on cells walked to from
the target, so never on the far side of a wall. The loaded floor's own check
(`ReachableNow`) keeps one cell: at three, a target behind a thin wall would
count as reached from the wrong side. At the end of the way a corner of its box
can lie further than the arrival distance (3,3 is 4.2 away), and there the
loaded floor's route takes the last steps (`lead=direct`) instead of leaving
the beacon silent. The lock 21 s later came from the fallback search on the
loaded floor, once the stairs' room had loaded. Pinned for the
spoken route by `tests/route_description_tests.cpp`, `StairInAWall`.

Lut Gholein failed in a different way. With its gate not yet seen, the border
was led to a 41×41 box round the middle of the shared edge (5000,5140). That
part of the town holds no floor, and the gate is 40 subtiles off, at 5000,5100.
A border whose crossing is unknown is now led to its whole shared edge, widened
by the arrival margin, with `walked` off. In a seen town only the gate reaches
the edge; on ground not seen yet the way guesses toward the nearest stretch,
and the target moves to the crossing once it loads. Pinned by
`tests/border_crossing_tests.cpp`, `tests/route_description_tests.cpp` and
`tests/native_level_areas_tests.cpp` for the span. Unverified live. *Superseded 2026-11-01: testers finished the whole game, Acts I to V, with this in place.*

## The problem

`native_world.cpp` sets `SnapshotRadius = 152`. That is not a tuning choice:
the game allocates collision (`Room1`) near the player and frees it again, so
there is nothing further out to read. `Navigation::Build` therefore cannot see
past ~150 subtiles however it is asked, every catalogued object beyond that
has `steps == -1`, and `RouteFinder::FindRoute` falls back to the reachable cell
nearest the target — a straight line with local avoidance. In a winding
dungeon that heading can point confidently through a wall into the back of the
right room.

Raising `searchRadius` cannot fix this. There is no collision out there to
search.

## What is available instead

The level's **logical** rooms all exist from the moment the level does, with
their tile rectangles, active or not. `native_level_exits.cpp` already walks
every one of them (`Level → LevelFirstRoom → RoomNext`) and reads each
rectangle, then keeps only `WarpType` presets. `native_rooms.cpp` does the
same walk and keeps the rectangles.

## The adjacency rule is the game's, not ours

**Read from `0x3614C0` (653 bytes), the function that rebuilds a room's near
list.** It walks every room in the level and keeps those whose gap, measured
between facing edges and negative where the rectangles overlap, is under six
**tiles** on both axes:

```c
void BuildNearList(Room2* self) {
  self[+0x18] = 0;                                  // near count
  other = self[+0x90]->[+0x10];                     // room->Level->FirstRoom
  do {
    gapX = (self.x < other.x) ? other.x - (self.x + self.w)
                              : self.x - (other.x + other.w);
    gapY = ... same on Y ...
    if (gapX < 6 && gapY < 6) push_back(other);     // vector at +0x10/+0x18/+0x20
    other = other[+0x48];                           // ->next
  } while (other);
  // then bubble-sorts by (x + w <= other.x) || (y + h <= other.y)
}
```

`RoomGraph::Near` is that predicate, reimplemented on rectangles we read
ourselves. Two independent reasons it cannot silently drift:

- **Every offset it uses is already in `level_exit_layout.h`** and was derived
  from this same function: `LevelFirstRoom 0x10`, `RoomNext 0x48`,
  `RoomTileX/Y/Width/Height 0x60/0x64/0x68/0x6C`, `ExtendedLevel 0x90`. The
  decompiled body confirms each of them, and `Level+0x1F8` compared against a
  level id confirms `LevelId` too.
- **`0x3614C0` is entry one of `entity_layout.h`'s `Checks` table**
  (hash `0xA85E778CC89FCD70`), so `LayoutCheck::Verify` already refuses an
  image whose bytes differ. Re-hashed offline against the whole-image dump on
  2026-09-19: all four entries match byte-exact, so the bytes read here are
  the bytes the live check verifies.

### Why we compute it instead of reading it

The game caches the list in the room itself, and **both call sites build it
lazily**:

```c
if (room[+0x18] == 0) BuildNearList(room);   // 0x328da0 and 0x328fd0
```

A room nothing has touched has an empty list. Distant rooms — exactly the ones
routing needs — are the ones that have not been touched. So the list is not
readable for them, and the predicate has to be applied to the rectangles we
read ourselves.

(Distinct from `ground_item_layout.h`'s `RoomNeighbors = 0` /
`RoomNeighborCount = 0x40`: that is **Room1**, the collision room, reached
through `RoomExtended 0x18`. Only active rooms have one, which is why
`native_entities.cpp` only ever sees nearby units.)

### It is proximity, NOT passability

The game uses the near list to decide which rooms to *consider*. Two rooms can
satisfy `gap < 6` across solid rock, or meet only at a corner. **Routing does
not use it** (see the next section); `RoomGraph::Near` remains for the level
areas (`level_areas.cpp`).

## Routing links: touching rooms, minus proven walls (2026-09-24)

Walking from one room into another means stepping across an edge they share,
so the route graph links only **touching** rooms (`RoomGraph::Touching`: one
axis gap zero, the other overlapping). Rooms meeting at a corner, or near
across rock, are not linked.

Where collision is loaded, `RoomGraph::Border` judges the shared edge:

- **Open**: an open cell on one side steps (diagonals included) onto an open
  cell on the other.
- **Closed**: one side is fully loaded with no open cell, or both sides are
  fully loaded and no open cells meet.
- **Unknown**: otherwise, and the link is kept.

`RoomGraph::Distances` counts room hops to the target over links that are
not Closed. The unexplored-room scanner uses the same rule: a frontier room
must touch explored ground through an edge the survey grid does not prove
closed (`RoomCatalogue::Exploration`).

### Why (live log, 2026-09-24, Cave level 1)

The earlier breadth-first route over the near list chose chains such as
room 1516,1316 → 1524,1324, which meet only at a corner. With no reachable
cell in the next room, the fallback led the player to the boundary nearest it,
a dead end: `hop=7595,6604 in_next_room=0` repeated for 30 s before
`released reason=known-route-unavailable`. Standing where three rooms meet also
flipped the current room each second, and with it the plan.

## How the doorway is found

`RoomGraph::ChooseSubGoal(graph, grid, from, to)` never picks a point by
geometry. Every candidate is a cell `Navigation::Grid` has proved reachable:

1. **the reachable cell in the room fewest hops from the target, strictly
   nearer than the player's room**; within that room, the fewest steps, i.e.
   its doorway. The whole collision window counts, not just the next room,
   so the choice does not depend on which of two rooms the player straddles;
2. **failing that**, only toward a nearer neighbour **with no collision
   loaded**: the reachable cell of the current room closest to it, since
   walking there is what makes the game load it. A loaded neighbour with no
   reachable cell is a known wall and is never approached;
3. **failing that, nothing**.

The grid is built on the **terrain layer**, the route's own (2026-09-25).
On the movement layer a monster's NO_PATH stamp blocks its cell, so a fight in
a doorway cut the player's region off. The sub-goal then vanished and the
beacon of the time released (`known-route-unavailable`) mid-combat. This happened twice in
Dark Wood, 06:54:44 and 06:57:37.

`BeaconNavigation::Prepare` gives the sub-goal as a `waypoint`. Only the
route follows it; distance and arrival stay measured against the
real target. It gives one only when the target is in a
different room *and* the grid cannot already reach it. For an unexplored room
the target is the room's centre, which may be rock; step 1 then leads to the
room's doorway, and arrival is stepping inside.

`RouteFinder::FindRoute` first searches a box sized by the straight-line distance.
A winding route leaves that box, so when it finds no complete route it
searches again in the widest box (`searchRadius`).

## Unmeasured

**How often the next room is outside the loaded collision.** Case 1 needs
collision; case 2 is the fallback. Nothing logs which was taken since the beacon went.
