# Level exit loops (portal sound)

Tal Rasha tomb entrance names now include the fixed symbol on each entrance
(2026-10-03); loaded warp units, existing distant presets and restored places
share the label. The quest log names its visible matching graphic. No loop or
interaction behavior changes. See [symbol evidence](tal-rasha-symbols.md).

Implemented 2026-09-16 for the installed D2R 3.3.93787 executable. Every unit that
takes the player to another area plays the user's `exploration/portal.ogg` loop at its world
position, through the same spatial mixer as the ground item loops: fixed screen
axes, distance attenuation to silence at 30 subtiles, rear pitch 0.94.

Restored on 2026-09-23: all entrances requiring interaction, including dungeon
stairs and cave entrances, use `portal`. Only actual crossings between loaded
areas that the player walks across use `zone transition`; see
[crossing and entrance sounds](exploration.md#crossing-and-entrance-sounds). The generic `Exit` category does not imply
that a transition is walkable.

## What counts as an exit

| Unit | Game rule used | Spoken name in the entity scan |
|---|---|---|
| Level exits, cave / dungeon entrances and exits, stairs (unit type 5, "warp") | The warp's node in its room, found by LvlWarp `Id`, must be one the game would label (`node+0x10`); walk-through warps marked `NoInteract` are skipped because their click proxy is an object | Levels `LevelWarp` caption of the destination ("A las Llanuras Frías"), like the game's hover label; `Salida` when unavailable |
| Town portals, permanent red portals | objects.txt `SubClass` bit 2, only while `Selectable[mode]` (mode 2, open) | Destination level name from `ObjectData+8` |
| Arcane Sanctuary portal, hell gate | `SubClass` bit 4 | objects.txt key |
| Waypoints | `SubClass` bit 6 (16 rows, including the sewer / temple / Travincal variants) | objects.txt key |
| Trapdoors, unfolding stairs, Mephisto's door | objects.txt `OpenWarp` | objects.txt key |
| Duriel's portal, the Ancients' gateway, summit door, final portals | The object's name key equals a Levels `LevelName` / `LevelWarp` key | objects.txt key |

Ordinary objects (chests, shrines, doors) keep `Kind::Object`; exits are
`EntityModel::Kind::Exit`, so the right-stick scan names them with distance and
the NPC announcer ignores them.

## Behavior and controls

Exit loops start enabled. **Ctrl+P** toggles them; console
`access-items status`. They are independent of the item loops
(Ctrl+S `item-sounds`) and item speech (**Ctrl+I**); with item loops off the exits still
sound. Exits are never spoken by the proximity reader.

The exit list is refreshed every 500 ms (`GroundItems::ExitRefreshMs`) from the
verified entity reader over the player's room and its neighbours; the listener
position is polled every 50 ms with the items, so the loop pans continuously.
Exits always get a voice before items, so a pile of loot never silences the way
out. The same pause / dialogue / focus rules as the item loops apply. The log
prints `[items] exits nearby: N` only when the count changes.

## Native evidence

Recovered offline from the analyzed `re/ghidra` program `D2R_live.exe` and the
extracted tables (`objects.bin`, `Levels.bin`, `LvlWarp.bin` correlated column by
column against the `.txt` files). Fingerprints in `src/entity_layout.h`.

| Fact | Evidence |
|---|---|
| Type-5 units sit in the room unit list and use the static path (room at +0, X/Y at +0x10/+0x14) | `0x2EFEE0` walks `Room+0xA8` filtering type 5; `0x34B440` and `0x324FC0` treat types 2, 4 and 5 alike |
| `Unit+4` of a warp is the LvlWarp `Id`, compared as a byte | `0x2EFEE0`, `0x3DA910` (`& 0xFF`) |
| `Room+0x18` → RoomEx; `RoomEx+0x78` warp nodes: destination RoomEx +0, next +8, gate +0x10, LvlWarp row +0x20 | `0x192B20`, `0x3DA9A0`, `0x3DA910` |
| Destination level id = `RoomEx+0x90` → `Level+0x1F8` | `0x361070`, `0x360FC0` |
| Levels rows at `bank+0x1460` (count `+0x1468`), stride 0x18C; `LevelName` key at +0xFD, `LevelWarp` key at +0x125 (bin offsets 0x105 / 0x12D minus 8) | `0x32C4A0`, `0xC17E0`, `0x9F2A0` |
| objects.txt `SubClass` is the whole byte at `+0x127`: bit0 shrine, bit2 portal, bit4 gate, bit6 waypoint, bit7 no label | byte-exact over 587 rows; `0xC17E0` branches on bits 2, 6 and 7 |
| `OpenWarp` at `+0x163` is exactly Trapdoor, UnfoldingStairLeft/Right, MephistoDoor | byte-exact over 587 rows |
| `ObjectData+8` is a portal's destination level id | `0x34AD40`, `0xC17E0` portal branch |
| LvlWarp rows are the `LvlWarp.bin` layout (stride 0x60): `Id` +0x2C, `NoInteract` +0x58 | byte-exact over 88 rows |

The game's own warp-name path (`0x9F2A0` → `0x3DA9A0`) may generate the
destination room, so the plugin never calls it; every read above is a guarded
`Peek`.

## Foreign-level leakage (fixed 2026-09-16)

Live-session evidence: inside the Den of Evil the scan offered "To The Den of Evil" at two points
thousands of subtiles from the player, and the beacon of the time locked one, clamped the unreachable goal to the
nearest reachable cell in its search box, and walked the player into a wall, pinging forever. The
offending unit ids changed between visits (4, 11, 2) — only a live `ReadWarp` unit does that, a
preset-derived exit keeps a stable id — which places the bug in the ordinary native walk below, not the
distant/preset feature (that walk is already level-safe; see [distant dungeon transitions](#distant-dungeon-transitions)).

Cause: a room's neighbour list can include the far side of a level passage, which belongs to a
*different* level. That neighbour room's units — including that other level's own warp units — were
read with no level check, and exits are exempt from both the range gate and the line-of-sight check, so
distance never filtered them either. Fix: `src/native_entities.cpp` now resolves each room's owning
`Level` (`Room1 -> RoomEx +0x18 -> Level +0x90`) and keeps a neighbour room only when it belongs to the
player's level, leaving the walk unchanged when the level can't be read. This also stops foreign
monsters/objects leaking into the proximity reader and the exit loop above. No store needed clearing:
the entity list is rebuilt per read. Covered
by two new `tests/native_entities_tests.cpp` checks (a neighbour room in another level contributes no
entity; one in the same level is still walked).

## Pending live checks

- `WarpNode+0x10` as the "labelled" gate is inferred from `0x3DA910`; if no exit
  ever sounds, log it for a normal exit and compare.
- `Unit+0x10` and `Unit+0xC` of a type-5 unit were never read by decompiled code;
  the plugin does not use them.
- Confirm the `+0x125` string is the "To The ..." caption on a real exit.

## Objects named after a level are exits; the stairs' rows logged (2026-10-25)

**Tal Rasha's Chamber.** After the Horadric Staff goes in the orifice, the way to Duriel's Lair is
an object, `DurielPortal` (objects.txt 100, key "Duriel's Lair", SubClass 0, OperateFn 43). It was
already an exit by its key but filed as "object", so the scanner listed it only in sight and never
said "new exit". An object whose key is a Levels key is now `Category::Exit` too, with the level
whose LevelName (else LevelWarp) key it is as its destination, and a place id like the stairs'. The
same rule covers the Ancients' gateway, the Worldstone Chamber portal, Tyrael's portal to
Harrogath, the summit door and the Throne's portal (objects 547, 563, 564, 566, 569).

**Where a stair is taken from.** A tester: routes end beside a stair but not where A takes it
(Flayer Dungeon, the Harem and Palace Cellar, Act I's Jail and Catacombs). In the four logs every
stair taken was used with the game's interact command (`[actions] game command 0x40 a=5 b=<unit>`)
from within about 3 subtiles of the unit, from several sides; no fixed offset fits (unit + Offset,
unit ± ExitWalk, the select box), and the failed tries at the Flayer stair were as close. ExitWalk
is the walk the game makes after arriving by a stair. The LvlWarp row's columns are now proven over
all 88 rows of `LvlWarp.bin` (`game-data/global/excel/`): Name +0x00 (char[32]), UniqueId +0x28,
Id +0x2C, SelectX/Y/DX/DY +0x30..+0x3C (pixels), ExitWalkX/Y +0x40/+0x44, OffsetX/Y +0x48/+0x4C,
LitVersion +0x50, Tiles +0x54, NoInteract +0x58, Direction +0x5C. Each stair now logs its row once,
`[exit] unit=U warp=W row=<name> to=L at=x,y walk=… offset=… select=… dir=…`, to be joined with the
`0x40` line of the stair taken. No routing change until a log shows the rule.

## A stair is taken within 4 subtiles of it; routes end there (2026-10-25b)

**The rule (data + log).** The pad's auto-target files a warp tile under the room-tile category,
`controllersettings.json` `primaryTargetingData.RoomTile`: 360°, distance 4.0, distance only
([controller targeting](controller-targeting.md)). A stair becomes the game's target, and A takes it,
whenever the player stands within 4 subtiles of the warp unit's position, from any side. The tester's
`flay_me_2` log, Flayer Dungeon stair `warp=54` at 5376,3169 (`offset=-4,-6 select=-130,-10,170,100`):
targeted at 5379,3167 (3.61), 5378,3167 (2.83), 5374,3167 (2.83), 5372.5,3169.5 (3.54); not at
5380,3169 (4.0), 5380,3168 (4.12), 5382,3168 (6.08). In the `flay me_` log the player never came nearer
than 5.1 and was never offered it. The walls on three sides matter only because they keep the body
outside the 4 units there; the unit stands near the stairs' open top.

**What was wrong.** A route ended in a square of ±3 round the stair (`ArrivalMargin`), whose corners
are 4.24 away, and "Arrived" came within 3 units of the way's last cell,
so up to about 6 from the stair: every failed try in the log heard "Arrived" at 4 or more.

**Now.** For an exit taken with the game's own command (`Stair` in `route_description.cpp`:
Kind::Exit, no area border, no object footprint, not a pad or doorway), the way ends on cells whose
centre is within 4 − √2/2 of the stair (`LevelRoute::Area::reach`), so any point of the cell is within
reach. With no known floor within reach the way falls back to the square. A walk's arrival (3 units) is
inside the reach.

**The name that was not said.** At 5372,3170 the game targeted the stair and the mod logged
`behind a wall, not spoken -> "To The Flayer Dungeon Level 1"`: a Flayer behind a wall bore the
word "Flayer", and exits are skipped by the sight gate, so the monster stood for the label.
`TargetSight::Find` now gives a label carrying an exit's whole name to the exit
([target sight](target-sight.md)).

## The Kurast sewer stairs say "new exit" when the lever opens them (2026-10-25b)

`BeneathTheCityStairs` (objects.txt 366, OperateFn 44) is listed only once open (Selectable in mode
2) and has no place id on purpose: a new game shuts it until the lever is pulled again, so it is not
stored for later games. It never reached the "new exit" line, which only stored places get. Now an
object exit with no place id is told once a game when it first appears
(`[terrain] exit revealed level=L name=N (this game only)`, `TerrainService::RememberPlaces`).

## Unfolded stairs are named after their temple (2026-10-26)

A tester: Kurast's temples (Bazaar, Upper Kurast, Causeway) were all "Stairs" in the scanner. Their
entrances are the OpenWarp objects `UnfoldingStairLeft`/`Right` (objects.txt 194, 195, key
"stair", OperateFn 47; Selectable in modes 0 and 2): unfolded in the first use, then taken through
their room's walk-through warp, LvlWarp row 61 "Act 3 Kurast to Temple" (NoInteract 1, skipped as a
warp since 2026-09-16). An OpenWarp object in mode 2 (`ObjectOpened`) is now named like a warp after
the level that warp leads to (`WalkThroughDestination`: the room's active NoInteract node whose
destination room is in another level; LevelWarp text, "To The Disused Fane"), with that level as its
destination. Every OpenWarp object follows the rule: Lut Gholein's trapdoor (row 74) reads "To The
Sewers Level 1" once open. Folded, they stay "Stairs": the game names the temple only then. The
remembered exit takes each name as the object shows it, so a new game, which folds them again, says
"Stairs" once the object loads. Log, once per object: `[exit] unit=U object=C opened: to=L "name"
at=x,y`, `to=0` when the object's room holds no linked warp (then the name stays "Stairs": the warp
may sit in a neighbouring room, unconfirmed).

## Travincal's door to the Durance of Hate (2026-10-27)

A tester: smashing the Compelling Orb revealed an exit called "an evil force". It is the OpenWarp
object `MephistoDoor` (objects.txt 386, Selectable in mode 2 only, name key "Dummy", whose text is
that placeholder), taken through the walk-through warp "Act 3 Travincal to Mephisto" (LvlWarp row
64, NoInteract 1), as the Kurast temples' stairs. No log of it came with the report. An opened
OpenWarp object now looks for that warp in the rooms beside its own when its room holds none
(`OpenedWarpDestination`), which the 2026-10-26 note left open; then it reads "To The Durance of
Hate Level 1". Log: `[exit] unit=U object=386 opened: to=100 ...`; `to=0` still means no linked warp
in reach.

## Area borders

A way into a neighbouring outdoor area is named by the middle of the edge the
two levels share (`LevelAreas::Neighbours`), which is often inside the trees or
cliffs lining the border. While the real crossing is in loaded collision, it is
used instead: `ZoneTransitions::Find` (the zone-transition sound's
source), within `Navigation::MaxRadius`, nearest the player
(`ZoneTransitions::MoveToCrossing`). The walk, the spoken route and the scanner's
distance and direction use that point, placed by `BorderCrossing::Place`. The identity keeps
the midpoint, so it stays one place. The rooms at the crossing may be walked though
unexplored ([known ground](exploration.md#known-ground)).

What follows was first seen with the beacon, which is gone; the rules are the walk's and the route's now.

Live log, 2026-09-25, Dark Wood → Black Marsh: the midpoint was 15640,5169 and
the player crossed near 15623,5160. Entering the midpoint's room released the
lock (`known-route-unavailable`) and later locks were refused (`no-route`).

**Found at the crossing (2026-09-28).** Exploration lists a border once it is
discovered, and that used to be judged at the midpoint only: in Tamoe Highland
the Monastery Gate's midpoint (15160,5090) lay in a room the automap had not
drawn while the player stood at the eastern entrance near 15265,5089, the
zone-transition loop already playing, so the scanner did not list the gate until
after the player had walked through and back. `ZoneTransitions::FoundAtCrossings`
now also judges a border at its walkable crossing; the listed entry keeps the
midpoint as its position.

**A corridor's mouth, not its inner end (2026-10-18).** A tester: the Outer Cloister notice and entry sat at
the inner door of the gate corridor. The shared edge of the two areas ends that corridor, so the crossing was
its far end. `ZoneTransitions::Find` now reads the corridor there (`Passages`) and moves the crossing to the
mouth facing this area (`CorridorMouth`); inside the corridor it stays the way on. The place is also
remembered at that point. Unverified live at the Gate, whose corridor must read as one; the Blood Moor's border with
the Cold Plains does (2026-12-27: mouth at 5344,5688, border at x 5320).

**From the mouth the way goes on to the border (2026-12-27).** There a walk "arrived" at the mouth, was sent the 5 cells
past it that take one across a border, and stopped 20 short of it: "Blocked, Cold Plains". A second order, given inside the
corridor, crossed. So the crossing itself is the place again from 6 subtiles before the mouth (`AtMouth`), twice as far as a walk counts as
there, and the same walk goes through. The mouth still comes first, because the corridor's room may not be known yet. Not run live.

**A shut door at the crossing stays the crossing (2026-10-20).** A tester: the Inner Cloister's
Cathedral exit sat at an arch of the colonnade, halfway to the Cathedral's double doors. The two
areas share a border with no warp (Levels.txt: the Inner Cloister's Vis1 is 33, its only warp leads
to the Jail), and the colonnade walk to the doors reads as a corridor, so `CorridorMouth` moved the
crossing to the walk's mouth, the arch. A crossing with a DOOR collision bit within 2 cells
(`ZoneTransitions::DoorAt`) is no longer moved: the door is the way in. Risk: if the Monastery
Gate's inner door is a door object, its entry goes back there. Unverified live.

**A mouth across the border is not taken (2026-11-10).** A tester's log, Upper Kurast (81) to the
Kurast Causeway (82): 14 `[route] none name=Kurast Causeway here=0 map=1 restricted=1` in four
minutes, the area fully explored. The areas meet at y=2440 (`[areas]`: 81 at tile 864,488, 82 at
880,472 48x16) and the place was remembered at 4512,2420, 20 subtiles inside 82: the Causeway
itself reads as a corridor running on from the crossing, so `CorridorMouth` gave its far mouth.
A route ends in this level's rooms only, so none was found; the Bazaar's crossing, on the
player's own side, routed. `ZoneTransitions::Find` now keeps the crossing unless the mouth lies
in one of the level's own rooms. INFERRED from the positions; the log dumps no end area.
Test: `zone_transitions_tests` (the Kurast case). Unverified live.

**Crossings seen are kept for the game (2026-10-14).** A tester crossed from
the Cold Plains into the Stony Field at 5400,5222, came back by waypoint, and
the beacon refused the Stony Field eight times from 129 to 334 units away
(`refused reason=no-route`): with the crossing not loaded, the way was planned
to the edge's middle, 5400,5240, inside the border's trees. It locked at 97
units, once the crossing loaded. Every crossing `ZoneTransitions::Find` gives
(scanner passes, walks, routes) is now kept per area for the game
(`CrossingMemory`), and the walk, the route and the scanner's distance use
the one seen nearest the player when none is loaded. A border never seen
loaded is led to anywhere along the edge the two areas share, within the
arrival margin of it (`LevelAreas::Crossing::first`/`last`);
the crossing loads before the player gets there. Until 2026-10-21 it was
anywhere within 20 units of the edge's middle, which missed Lut Gholein's gate
(below).

A route can run along an area border: Monastery Gate's eastern entrance opens into an alcove, and the only way on is a
strip at y 5080-5089 along the Tamoe border (y 5090) back to the central gate
([pass-through levels](#pass-through-levels)).

## Pass-through levels

2026-11-28, tester bfbeast: in Tamoe Highland the "Monastery Gate" exit led to the border of the two areas, and
guidance ended on stepping into it, wherever that was (the east entrance opens into an alcove), not
at the gate into the Outer Cloister. The Gate (26) is 64x18 tiles round the monastery's walls, with
no warp; its only way on is that gate. "For all intents and purposes it's the outer edge of Tamoe
Highland."

**The rule.** A *pass-through* level is one only crossed to reach the next (`PassThrough`,
`src/pass_through.*`). A way into one from beside it (Tamoe; not from the Cloister) leads to its
gate, the way on:

- **Which crossing.** Of the crossings into the Gate, loaded (`ZoneTransitions::Find`) or seen this
  game (`CrossingMemory::Find`), the one nearest the gate (`PassThrough::FromGate`), wherever the
  player stands: the entrance before the gate. Until 1.0.27 it was the one on the shortest straight
  way from the player to the gate, and walking along the border away from the gate that was the
  crossing beside the player, so guidance led to the border there (a tester, 2026-11-29). A step off
  the strip onto Tamoe is led to that entrance too, not back where it was taken. With none known, the edge's cell before
  the gate (`OnEdge`); the way may still end anywhere along the edge until a crossing loads. The gate
  is the Gate's crossing into the Cloister seen this game, else the middle of the edge those two share
  (Levels.txt: the Cloister lies 40 tiles north of the Gate's origin, OffsetY -40).
- **Shift+Home.** A walk across into the Gate says no "arrived" and goes on to the gate once its exit
  is read (`[keyboard] walk on to`, "Outer Cloister"); a walk stepping out onto Tamoe goes
  on to the way back in. Stopping, the arrows, a menu, another order or a border not got across ends it: a crossing
  made later by hand sets nothing out (`CarriedWalk`, `src/carried_walk.*`).
- **The scanner** measures the entry to the crossing before the gate, a few steps short of the gate
  itself: a place outside the level would fall to the reach filter.
- From the Cloister the Gate is an ordinary area: its exit ends there, and the Gate's Tamoe exit
  leads anywhere across.

**Why a table.** No Levels.txt column tells a pass-through apart: outdoor borders are in no Vis list
(Tamoe's Vis0-7 name only the Pit) and the Gate's Vis1 names the Cloister as every walked join does.
So the levels are named, Id and Levels.txt Name, in `pass_through.cpp`.

Tests: `pass-through-tests`, `carried-walk-tests`, `zone-transitions-tests`, `border-crossing-tests`. **Unverified live:** the two placements of the monastery in Tamoe, which
crossing loads first coming from either side, whether the Gate's strip and Tamoe's ground meet along
the border, and the gate's inner door (if it is a door object, the Cloister exit stays at the door,
see [area borders](#area-borders)).

## Distant dungeon transitions

The directional scan includes fixed stairs and level passages regardless of its
ordinary 15-subtile range or intervening walls. Enemies, NPCs, loot and temporary
portals retain their existing local scan rules. Pick one in the
right-stick scanner's exit category (`docs/entity-scan.md`), or with L, then walk there with F.

The adapter walks the current level's existing logical rooms, including inactive
rooms. Type-5 presets are matched to room warp nodes for their actual destination
and position. No room generation, automap reveal, memory write or new dependency
is involved. Same-level rooms are outside the requested scope. Noninteractive
proxy tiles are skipped; loaded OpenWarp stairs/trapdoor objects remain targets.

Coordinate identity survives unloading and recreation of a native warp unit.
Loaded and preset representations merge into one target. The target is read again by
this identity, so another entity with the same numeric unit ID cannot take its
place. A walk still routes through available local collision; a distant
destination does not provide a complete route through unexplored collision.

Outdoor and town levels are also left by walking across a shared border with no
warp on it. There (`Levels.txt DrlgType` other than 1) each logical room's near
rooms contribute one exit per bordering level, named with that level's own name
in the middle of the shared tile edge, on this level's last subtile facing the
neighbour. Room bounds are half-open, so a point on the neighbour's edge stood
in no room of this level: a border to the east or south was never charted and
was listed only from within sight of it (fixed 2026-09-24).

### Evidence for D2R 3.3.93787

Recovered from local `re/ghidra/D2R` / `D2R_live.exe` using `D2RDecomp.java`.
Full-function fingerprints are in `entity_layout.h`; no historical third-party
offset is used as a current-build authority.

| Native function | Fact |
|---|---|
| `0x3614C0`, 653 bytes | RoomEx `+0x90` -> Level; Level `+0x10` -> first RoomEx; next `+0x48`; tile rectangle `+0x60/+0x64/+0x68/+0x6C` |
| `0x361040`, 33 bytes; wrapper `0x2EFD20` | RoomEx `+0x98` -> presets. The getter changes flags; our reader copies the pointer without calling it. |
| `0x99650`, 486 bytes; `0x48F190`, 837 bytes | Preset next `+0x10`, class `+4`, X `+8`, type `+0x20`, Y `+0x24` |
| `0x4926B0`, 211 bytes | Spawns preset type/class at active-room subtile origin plus preset X/Y |
| `0x3614C0` (writer); readers `0x360610`, 287 bytes / `0x360770`, 45 bytes | RoomEx near rooms: array `+0x10`, count `+0x18`, a `size_t` the getter narrows to 32 bits |
| `0x326480`, 254 bytes; `0x334ED0`, 17 bytes | Converts RoomEx tile coordinates/dimensions to subtiles by multiplying by five |
| `0x361750`, 473 bytes; existing `0x3DA9A0` / `0x3DA910` guards | Warp node: destination RoomEx `+0`, next `+8`, enabled `+0x10`, LvlWarp row `+0x20`, row Id `+0x2C` |

Existing destination-Level and Levels-table guards supply localized captions.
Walks have shared budgets, cycle detection, owner checks and coordinate bounds.
Malformed traversal discards distant results while nearby targets remain usable.
Permission caching is scoped to one synchronous read. No pointers survive a scan.
Only the directional scan and the current target request this broader snapshot;
NPC proximity and ambient exit loops continue reading nearby native units.

A 2026-09-16 session logged the scan offering a Den of Evil exit thousands of subtiles from the
player; traced to the ordinary native walk reading a neighbour room owned by a different level, not to
this preset walk (already level-safe by construction, per the guards above). See
[foreign-level leakage](#foreign-level-leakage-fixed-2026-09-16).

### Distant exits: coverage

A never-generated room may have no preset data and remains unknown (its presets
wait on its map, read so far for town NPCs only: `docs/entity-scan.md#town-npcs`). This is not
full-map generation or full-map pathfinding. Unloaded OpenWarp objects without
a verified preset destination have no inferred location; whether a border is
walkable is unknown, so the reach verdict answers around / no route / nothing.

`native-level-exits-tests` covers inactive distant rooms, destination matching,
coordinates, missing data, foreign levels and corrupt or cyclic lists.

A live start on 2026-09-16 confirmed all six new function guards against the running game.

### Areas that are not joined by a warp at all

Evidence: the game's own `global/excel/Levels.txt`, extracted from the installed
CASC storage with `tools/casc-extract` (D2R 3.3), read alongside the catalogue's
own `[survey]` lines from 2026-09-20.

The exits category was empty in the Rogue Encampment. The reason is in the table,
not in the reader:

| level | `Vis0..7` | `Warp0..7` |
|---|---|---|
| 1 Rogue Encampment | all 0 | all -1 |
| 2 Blood Moor | 8, 8, 8, 8 (Den of Evil) | 0, 1, 2, 3 |
| 8 Den of Evil | 2 (Blood Moor) | 4 |

**The encampment has no warp of any kind**, and the Blood Moor's four warps all
lead to the Den of Evil — never back to town. Kurast Docktown, the Pandemonium
Fortress and Harrogath list none either; Lut Gholein is the only town that does
(to the sewers). Twenty-four named levels in the game have no warp link at all.

So a warp in D2 is the way into or out of an **enclosed** level: a cave, a crypt,
a tower, a sewer. Two outdoor areas that run into each other — a town and the
wilderness beside it, or one wilderness and the next — are joined by nothing but
the map: they sit next to each other on the act's grid and the player walks
across the boundary. There is no record for `native_level_exits.cpp` to find, and
no amount of relaxing its gates will produce one.

`native_level_areas.cpp` answers that half instead. `DrlgGetOrAddLevel`
(RVA `0x3267C0`, already fingerprinted in `drlg_layout.h`) looks a level up by
walking `drlg+0x868` and then `level+0x1B8`, so those two are the act's list of
the levels it has built; each level's rooms carry tile rectangles in the same
world grid as the player's own, so a level's footprint is the union of them.
`LevelAreas::Neighbours` keeps the areas within the game's own six-tile "near"
gap and reports where two of them meet.

**That crossing is a bearing, not a doorway.** The shared edge of two areas is
mostly solid — a town's palisade, a cliff — and the gap through it is somewhere
along that edge rather than at its middle. It says which way the Blood Moor lies
and roughly how far; the collision grid still does the real routing once the way
through is inside its window.

#### The town's rooms are map squares, not buildings

`Levels.txt` gives the Rogue Encampment as 56 x 40 tiles, and the catalogue
counted 35 rooms there on 2026-09-20. 56/8 x 40/8 = 7 x 5 = 35: the town is one
preset (`Act1/Town/TownN1.ds1`) divided into a grid of 8x8-tile rooms. A room is
a ~40-yard square of ground, not a tent or a hut.
