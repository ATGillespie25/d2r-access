# Collision semantics (D2Common ground truth)

What the game's own collision rules are, and how our layers map onto them. Source: D2MOO, the
open-source D2Common reimplementation; D2R keeps these layouts byte for byte (our `Room1+0x38` grid
struct and `Path+0x5C/0x60/0x64` match it).

- `source/D2Common/include/D2Collision.h` — the bit values.
- `source/D2Common/src/Path/Path.cpp` — path types, step loop, unit footprint stamp/remove.
- `source/D2Common/src/Path/PathMisc.cpp` — pattern dispatch, wall following, invalid-room mask.
- `source/D2Common/src/Path/AStar.cpp` — node budget and 8-neighbour expansion.

## The collision word (uint16 per subtile)

| Bit | Name | Meaning |
|---|---|---|
| 0x0001 | WALL | impassable terrain |
| 0x0002 | VISIBLE | blocks line of sight only |
| 0x0004 | MISSILE_BARRIER | blocks missiles |
| 0x0008 | NOPLAYER | players may not walk here |
| 0x0010 | PRESET | preset/alternate floor marker |
| 0x0020 | BLANK | invalid subtile: no data |
| 0x0040 | MISSILE | missile present |
| 0x0080 | PLAYER | player footprint present |
| 0x0100 | MONSTER | monster footprint present |
| 0x0200 | ITEM | item present |
| 0x0400 | OBJECT | object collision |
| 0x0800 | DOOR | closed door |
| 0x1000 | NO_PATH | a unit's own centre marker |
| 0x2000 | PET | pet footprint present |
| 0x8000 | CORPSE | corpse present |

WATER is `0x00C0` (MISSILE|PLAYER), not a bit of its own. An out-of-room query returns `0x0027`
(COLLIDE_MASK_INVALID), never 0.

## The walking player

- Move-test mask = WALL|NOPLAYER|OBJECT|DOOR|NO_PATH = `0x1C09`. We read it live from `Path+0x64`.
- MONSTER and PLAYER are **not** in it. Units block the player only through NO_PATH, which the game
  stamps on the centre of every present unit's footprint (small units: centre; big units: 5-cell
  cross). Pets stamp PET, which never blocks.
- Player stamp = PLAYER on the 5-cell cross plus NO_PATH on the centre. Player size is hardcoded 2,
  so the player's pattern is always 1 (the cross); a point body is a misread, not a smaller player.
- The game removes a unit's whole footprint before pathing and re-adds it after.
- Body test at (x,y) uses the pattern **at that cell**: 0 = the single cell; 1/3/5 = the 5-cell cross;
  2/4 = the 3x3 box. A* expands 8 neighbours testing only the destination cell. The cross implicitly
  covers both corner cells, so a cross body cannot cut a diagonal corner; a point body can.
- Doors: a closed door's cells carry DOOR and block; opening one clears its bits. The live grid
  already encodes door state, so we never model doors separately. **Except** the Jail's (MEASURED
  2026-10-22, a tester's log, Jail Level 2 at 17875,6644-6646): a three-cell shut door whose cells
  carry OBJECT alone, cleared when opened. The kept map tells it from a chest by the shut door
  units nearby (`LevelRoute::Memory::NoteDoor`, docs/route-description.md).

## Player path type: STRAIGHT

- Ray-trace toward the target, testing the pattern at every subtile.
- On a failed test, wall-follow for up to 73 steps, trying 3 candidate directions (preferred +/-45).
- A* only if the target is within 18 subtiles, and at most 200 nodes.
- Nothing is computed beyond +/-100 subtiles.

## How our layers map to it

- **Movement layer** (`World::Cell`, `Layer::Movement`): raw cell AND the live mask. Keeps NO_PATH, so
  monsters and other players block exactly as they do in game. Used by
  the navigation grid when it is handed a physical world.
- **Terrain layer** (`Layer::Terrain`, `TerrainCollisionFlags` in `src/collision_world.cpp`): drops the
  bits only a live unit ever writes — MONSTER, NO_PATH, PET — from any cell carrying a unit bit. The
  PLAYER bit itself survives wherever MISSILE marks the cell (WATER shares both bits and is terrain).
  MISSILE is never stripped for the same reason. A unit standing in a doorway must not close it.
- **Routes** (`src/route_finder.cpp`) and **rooms** (`src/rooms.cpp`) read the terrain layer too. A walk's route goes round those who
  [stand still](exploration.md#who-stands-in-the-way) all the same.
- **BLANK is Unknown on every layer**, as are cells outside any streamed room: never a wall, never an
  opening. `0x27` contains BLANK, so an invalid room answers Unknown as well.
- Self-stamp: `NativeWorld::RemovePlayerPresence` clears the local player's own footprint and marker
  from our copy. A stamp is removed atomically — never the footprint bit alone — because an orphan
  NO_PATH looks exactly like a bare barrier (the false wall of 2026-09-16).

## The player and the rooms

Read in the installed D2R 3.3.93787 for `NativeWorld` (`src/native_world.cpp`), 2026-09-15 and 16, and confirmed live.
The first table says how a room of the level's layout gets and loses its collision; the takeaway is that detailed
collision exists only while the room is active.

| Data / lifetime | Native evidence |
|---|---|
| Logical room list | `0x3614C0` starts at `Level+0x10`, follows `RoomEx+0x48`, and compares room rectangles at `RoomEx+0x60/+0x64/+0x68/+0x6C` while building neighbor lists. `RoomEx+0x90` is the containing level. |
| Logical → active room | `0x361290` sets `RoomEx+0x58`; active-room creation `0x2EF340` calls it, then constructs collision with `0x363A90`. The reverse reference is `ActiveRoom+0x18`. |
| Collision allocation | `0x363A90` allocates the grid from the active room's bounds and populates it from tile data. `0x2F0540` stores its pointer at `ActiveRoom+0x38`. |
| Room unloading | `0x2F0110` calls `0x361260`, which clears `RoomEx+0x58`, and `0x363A10`, which frees the grid and clears `ActiveRoom+0x38`. |

The second table gives the source of every field the snapshot reads.

RVAs below refer to the decrypted D2R `.text` in `re/D2R.rebuilt.exe`; Ghidra
program `D2R_live.exe` in project `re/ghidra/D2R`. Core RVAs refer to the actual
installed `D2RCore.dll`. No classic Diablo address is used as a D2R address.

| Finding | Source and interpretation |
|---|---|
| Get the local client player | Core SDK `getLocalPlayer` wrapper `0x372AD0`, calls at `0x372C44` and `0x372C4D`: one descriptor resolves the local index getter (D2R `0x8B2D0`), the other player lookup (D2R `0x9A480`, accepting indices 0–7). The SDK handle itself is **not** a unit pointer. Those two descriptors sat at `0x5A8CF8` and `0x5A8D10` in D2RCore 1.2.1-beta and at `0x67DDC0` and `0x67DDF0` in 1.3.0-beta, which is why the reader locates them by the game RVA each one carries rather than by a fixed offset (`src/core_slots.h`). |
| Path and integer collision position | Unit path `+0x38` (`0x34AE80`). **`0x341A20/0x341A30` use `movzx` to read unsigned 16-bit `Path+0x02/+0x06`**. `0x341A60` passes those same fields directly to collision query `0x364D50`, and `0x22EEB0` uses the getters when preparing the walking query. These are the high words of the fixed-point position at `+0/+4`. The original interpretation of `0x341C10/20` and `Path+8/+0xC` as collision coordinates was incorrect. |
| Level identity | Core exported `GetLevelIdFromUnit`, `0x69A620`: dynamic path room `+0x20`, active room extended context `+0x18`, extended level `+0x90`, level ID `+0x1F8`. Compare against SDK `LevelChanged` when known; before its initial event, use the verified player's positive native level. Compare unit ID `+0x08` against `LocalPlayerReady.playerId`. |
| Active room collision grid | D2R `0x2EFB30`: `return *(room + 0x38)`. |
| Grid indexing | `0x366250`: grid starts with signed 32-bit X/Y/width/height at `+0/+4/+8/+0xC`; cell buffer at `+0x20`. Cell is `uint16_t[(y-originY)*width + x-originX]`. Missing room yields `0x27` before masking. |
| Neighbor rooms | `0x2EFDE0`: neighbor-pointer array at `Room+0`, count at `Room+0x40`. `0x38DFB0` checks the current room then this array. `0x2F0680` checks active-room subtile bounds at `+0x80/+0x84/+0x88/+0x8C`. |
| Actual body footprint | `0x341870` reads `Path+0x5C`; `0x364C70` dispatches pattern 0 to one cell, patterns 1/3/5 to `0x366D40`'s centre plus four adjacent cells, patterns 2/4 to a 3x3 box. `NativeWorld` obtains this pattern from the player every snapshot. |
| Native movement-test mask | **Read `Path+0x64` each snapshot.** Wrapper `0x3C5610` passes this field and `Path+0x5C` to movement trace `0x364700`; `0x3AD660` also passes it to `0x364C70`. Setter `0x342740` writes the field. The old fixed `0x1C09` came from a destination query at `0x22F0A3`, not the current player's movement mask. |
| Movement origin | `0x364700` advances to destination cells before checking the body footprint; it does not retest the starting cell. The snapshot scan likewise skips an initial diagonal sample that rounds back to the player cell, so an existing overlap does not prevent leaving an obstacle. |
| Local unit presence | `0x341860` reads the unit's footprint mask from `Path+0x60`. Pattern setter `0x363CF0` additionally stamps `0x1000` at the centre for pattern 1 or on a cross for pattern 2 whenever that mask is nonzero. Patterns 3/4 stamp `0x2000` instead; 0/5 add no such marker. `0x3636D0` removes the same shapes. The added `0x1000` intersects the walking mask and must not make the player block themselves. |
| Isometric orientation | `0x334DB0`, used by active-room projection `0x2EFC60`: `screenX = 80*(tileX-tileY)-80`, `screenY = 40*(tileX+tileY)+80`. Therefore fixed screen up/left/right/down map to world (-X,-Y)/(-X,+Y)/(+X,-Y)/(+X,+Y), normalized for distance. This directly matches the four stick axes; movement never rotates them. |

### Fractional motion

In the installed image, `0x382AA0` converts a subtile coordinate to `(coordinate << 16) + 0x8000`, and `0x3818E0` stores
packed X/Y at `Path+0/+4`. The latter projects the values separately into `Path+8/+C`. Both complete functions are
fingerprinted. Reading the eight position bytes together keeps their unsigned low words for motion
(`World::subtileFraction`); `>> 16` still supplies the same collision cells as `0x341A20/30`. No native setter is invoked.

### Displaced local presence

Controlled movement reproduced a stopped player at (4463,4614) with its complete
native cross centered at (4464,4614). The old removal left the center's NO_PATH
marker behind, giving down/right zero clearance. A 250 ms down input then moved
to (4466,4617), confirming a false obstruction. The raw cross and movement are
recorded in [the computer-use checks](history/computer-use-radar-check.md).

If the reported cell contains player footprint `0x80` but lacks its expected
presence marker, the adapter searches only overlapping native shapes within
one cell. It shifts removal only for exactly one complete, readable shape with
all required footprint and presence bits. Unknown cells, missile/water overlap,
monster overlap, missing cells and multiple matching shapes reject inference.
Other wall, door, object and no-player bits remain intact. This changes copied
collision only; the reported position and game memory remain unchanged.

This is an inference from a unique complete shape, not an authoritative ownership
getter. Bitfields cannot distinguish coincident owners. Path+0x10/+0x12 must not
be used as stamp coordinates: `0x34120B` copies the last path point into those
target fields; `0x380A70` compares the current cell with that target.
