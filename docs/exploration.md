# Exploration: the unexplored mark, the two memories and their disk form

The mod's exploration history: which way out has not been
taken, where the ground the game has never streamed begins, how much has streamed.
This is not a verified reading of native automap discovery; see the
[2026-09-23 investigation](history/automap-discovery-research.md).

## Crossing and entrance sounds

Unexplored rooms have no sound of their own: the room loop and its arrival cue were removed on 2026-12-29.

Outdoor transition sounds (`sounds/item loop sounds/exploration/zone transition`) use `ZoneTransitions::Find`: openings with
loaded walkable collision on both sides of a native room border, mapped to the actual neighbouring level. Rectangle
midpoints used for distant bearings do not qualify as sound locations. Unloaded crossings remain silent until collision is
available. Interactive entrances come from the loaded entity reader and use `portal`, even when their category is the
generic `Exit`. The native reader skips `NoInteract` warp units and only includes selectable exit objects. If an
interactive warp coincides with a detected crossing, it keeps one portal cue without a zone duplicate. The exit loop
toggle, Ctrl+P, controls both.

## The two memories

`ExploredRooms::Memory` (`src/explored_rooms.*`) keeps two rings per level, keyed by the logical
room's tile-rect origin (`RoomEx+0x60/0x64`):

| Ring | Meaning | Written | Read by |
|---|---|---|---|
| seen | the game streamed the room at least once (`RoomEx+0x58` set) | every 250 ms, `TerrainService::Track` | terrain overview, percent |
| visited | the player stood in the room | same poll, the rect under the player's tile | exit review tags, room entry line |

Seen means streamed, not verified automap revelation. The earlier claim that
activation exactly matches what the automap draws was not established. The native
near-room test compares room rectangles with a six-tile gap threshold; it is not
a verified reveal radius around the player. Visited records physical entry.
Both histories only grow inside a game.

## Rooms without floor

Some rooms at a level's edge are nothing but cliff: the column at the right edge of the Blood Moor, for one. The automap never draws them, so they stay unexplored for good. Which ground can be walked is learnt anew in
each game, so H offered them again each time, till a walk had come near enough to end in "No known way" (2026-12-30). Since 2026-12-31 they are remembered.

- `RoomFloor::Of` judges a room when the game has all of it loaded: no floor means that no cell of it can ever be stood on. A shut door, a chest or a barrel can give way, so such a cell counts as floor. **So does ground that is
  only cut off from here,** such as a river's far bank: there may be a way from elsewhere.
- `TerrainService::Track` asks this of the loaded rooms at each poll. A room that turns out to have floor after all is taken back, on disk too, and one the player stood in always has some.
- H, the scanner and the hint after "No known way" leave these rooms out, and Ctrl+O's share doesn't count them. They are not explored ground, and no route is planned by them.
- They are kept with the seen rooms, of which each is one, since the game has to have loaded it. Shift+O forgets them too.
- Played 2026-12-31 in test games, the Blood Moor explored in one game and entered again in the next. Before: Ctrl+O "57 percent explored", and H and F three times ended in "No known way, Unexplored".
  After: "100 percent explored" and "No unexplored ground", with the eleven rooms at the right edge kept as without floor.
- Logged as `[terrain] level=2 rooms with no ground to stand on, kept as such: ...`, by their tiles.

## Known ground

Since 2026-12-26 a walk crosses only ground the player could know. The rule is in `known_ground`, the state in
`known_ground_service`. Tested without the game; not yet heard live.

Known, always as whole rooms:

- what H and the scanner call explored: stood in, or drawn on the automap;
- rooms any part of which was on the player's own screen this session, by the screen that fights use;
- [friends' ground](#friends-ground);
- the target's own room, or the rooms at every opening seen of the border it is crossed by, because the player was told of it. An unexplored room
  that is the target itself is not: it counts as not seen yet until it is on screen, so the walk goes to its edge and only
  there meets what closes it;
- the room a known teleport pad leads to, one hop. Without it nothing past a pad could be explored;
- every room of a town, and of a level only passed through ([the Monastery Gate](level-exits.md#pass-through-levels)).

That the game has loaded a room does not count. It loads well past the screen.

How a walk is held to it:

- `Play::Look` takes an errand, which says what the look is for. With one, `KnownGroundService::Limit` blanks the unknown
  rooms in that copy of the world and stamps it (`CollisionWorld::World::view`). `LevelMemory` answers a stamped world from a
  copy of the map with those rooms as `Ground::Hidden` (`level_view`), renewed at most once a second.
- **A stamped world is never learnt into the level's map.** `Memory::LearnRooms` and `LevelMemory` both refuse it. Learnt
  once, hidden ground would stay a wall for the rest of the game.
- A border with several openings seen is crossed by the nearest one that isn't cut off (`BorderCrossing::Place`).
- F, Shift+Home, W, the spoken route and the walk up to an enemy off screen are limited alike.
- A Teleport or a leap toward the target lands on known ground, unless the target is a player. The way of an arrow or of S
  it goes anywhere, as walking that way does (`CastService`).
- Not limited: a retreat, S, a town, everything with **walk over unexplored ground** on (`walk-unseen`, off by default),
  and looks without an errand: fights on screen with F or a skill key, the arrows.
- A walk to a player crosses unknown ground, in the party or not. There that ground counts as not seen yet, so the route
  is a guess and doesn't bend round walls nobody has seen.
- The limit is for fairness and must not strand anyone. If the rooms, the automap or the level's map can't be read, the
  walk goes as it does without the limit, and the log says why. That is so for about half a second after a level change. A
  walk begun then stays free until it ends, so it isn't stopped halfway when the reading comes in.

When the target is cut off, "No known way" is said and nobody moves. If exploring may help, the same utterance names an
unexplored place, and the next H begins there. Whether it may help is judged with unknown ground as not seen yet, never on
the raw map, or the answer would tell of walls nobody has seen. The place is the one nearest the target among those that H
lists and that can be entered now. H lists the places to be entered now before the others and leaves none out. A room a
walk was refused is neither the hint nor among H's first places until another room becomes known.

A target behind a shut door, a barrel or a refused cell is not cut off: exploring elsewhere wouldn't help. The walk goes as
near as it gets and says "Blocked", then what is in the way and where, if the unit there can be read. K and F open it.
Rooms hidden from the walk are left out of the room graph too, so it is never led to the edge of unknown ground.

### Who stands in the way

Since 2026-12-29 a walk goes round whoever stands still before it runs into them, and not only after a stall. Tested without
the game, on the four stuck walks of the log of 2026-12-27 among others; not yet heard live.

- Who stands is read from the presence markers on the collision map (`standing_units`), at every look and twice a second in
  play. A marker seen at one cell for 0.4 s stands. One that shifts about counts as standing for a second longer, so that it
  doesn't turn a walk back and forth. Pets put up no marker that blocks. A marker left behind by nobody counts, since the game
  refuses it all the same.
- Those who move are not planned round, and who is walked to is never in the way.
- The way round is taken when it is no more than 60 steps longer. When there is none, or only a longer one, the walk goes up
  to them. The stall then says "Blocked, going round", as [before](keyboard-play.md#barricades-refused-steps-and-circling-walks).
  A much longer way at once would lead off so far that the game frees the floor there, and the short way would look open again.
- A fight goes round standing monsters alone, and at most 10 steps. The long walk to an enemy not in sight goes
  round nobody until it stalls. A retreat goes round everyone, moving or not, as it did.

Log: `[keyboard] walk: round who stands at x,y (flags, for N ms): N steps, N through them`, or
`walk: up to who stands at x,y (...), no way round within 60 steps more`. Each once a walk for each of them.

Timed on 2026-12-29 in a release build, one look of a walk in the middle of 140, on levels of walls with a gap at alternate ends. The
takeaway is that a look costs at most 0.4 ms more than it did.

| Level, cells | Before | Now, nobody there | Now, 40 standing |
|---|---|---|---|
| 200 x 200 | 1.0 to 2.1 ms | 1.1 to 2.3 ms | 0.8 to 1.9 ms |
| 320 x 320 | 2.0 to 2.8 ms | 2.1 ms | 2.3 ms |

### What it costs

Costs, timed on 2026-12-26 on synthetic open levels in a release build, best of seven. The two that matter are the
copy, at most once a second, and the search, which takes the place of the one a walk made before.

| Level, cells | Copy with rooms hidden | Search | Plan |
|---|---|---|---|
| 200 x 200 | 0.01 ms | 0.3 ms | 0.2 ms |
| 400 x 400 | 0.04 ms | 0.9 ms | 0.7 ms |
| 1000 x 1000 | 0.11 ms | 6 ms | 4.6 ms |

Blanking the loaded world takes about 0.04 ms a look. A refused walk adds up to two searches and H adds one, each once
per press. The readers of rooms, automap and roster are not in these numbers: the log's `ms=` has them.

## Ground seen

S prefers ground that has been seen ([W and S](back-away.md)), and rooms are too coarse for that: a room counts as known
once any part of it was on screen. `seen_ground.*` keeps, for one game, the blocks of 4 by 4 subtiles whose middle has been
on the player's own screen, marked at each poll (every 250 ms). `KnownGroundService::SeenBefore` adds the rooms friends had
on their screens, and the rooms stood in during earlier games: as first read in this game, without the room the player is
then in, since a room counts as stood in from the first step into it. It is not saved, closes nothing to any walk, and
Shift+O forgets it with the rest.

## Friends' ground

`party_trail` keeps where party members have stood and counts the rooms their screens touched as explored. It is read four
times a second: the member's unit when it is loaded here, else the party roster.

- Two places at most 80 subtiles apart are joined by a line if a runner could have covered it in the time (25 subtiles a
  second). Further or faster was a teleport or a portal, and nothing between is filled in.
- 12 to 14 subtiles a second was measured without faster-run items. The room above that is inferred.
- A place on an 8-cell grid is kept once, up to 4,096 a level. When a level is full the log says so and the rest is dropped.
- Points outside every room of a level are passed over: a member's level and position reach the client apart.
- Kept for the session, on every level, and never saved. Places found only in friends' rooms are not saved or announced
  as discoveries either. Shift+O forgets friends' ground on the level too.
- It joins `TerrainService::ExploredRooms`, so H, the scanner and the walks follow it. Ctrl+O's share stays the player's own.

Not known: how often the roster's position reaches a guest ([engine facts](engine-facts.md#multiplayer)). If it comes too
seldom, the trail is a row of separate screens and H still names ground between them.

`[known]` log lines: the counts of rooms explored, by friends and on screen, at most every 5 s and only on change, with
the slowest poll in `ms=`; each walk begun, with the reason when it isn't limited; each refusal, as spoken; and roster moves.

## Speech

- **Room entry line** (maze levels): each way out never taken gets the tag: `Salidas: izquierda,
  sin explorar, derecha`. Level exits inside the room: `Den of Evil, sin explorar adelante`.
- **Terrain overview** (Ctrl+O): the place is followed by the share of the level's rooms
  seen: `Blood Moor, centro, explorado 22 por ciento. adelante: …`. For maze and outdoor levels every
  logical room exists once the level is generated, so the denominator is the whole level.
- `Strings::Table::wayUnexplored`, `terrainPercent`. Thirteen languages.
- **New place** (2026-09-25): the first time the scanner lists an exit on a map it says
  "Found, Graveyard", as it does for a waypoint; a quest object is "Found, quest, ...". Queued, not interrupting. The gate is `TerrainService::RememberPlaces`: a place whose
  identity is already on the map's list (restored from `explored.dat` or seen before) is known, and
  the exit back to the level the player came from (`ExploredStore::Classify`, `Novelty::WayBack`) is
  where they came in, not a find. Both are still remembered and logged (`(way back)`).
  In a town the stash, the waypoint and what is listed on arrival are remembered and logged but not said
  (`PlaceNews::Worth`, [speech design](speech-design.md) section 9, 29). A way out goes by its area's own name,
  "Den of Evil", not the sign's "To The Den of Evil" (`TargetReadout::Name`).
  `[discoveries] enabled` in the settings file turns the speech off. `placeFoundExit`, `placeFound`.
- **Dungeon entrances** are exits to the scanner: the stairs or cave mouth is a warp unit, an
  OpenWarp object or a level preset, all `Kind::Exit`/`Category::Exit` with a place identity
  (`MapSurvey::Fixed`). Live log 2026-09-25, Dark Wood: `place remembered level=5 … to=10
  name=Al nivel 1 del Pasadizo Subterráneo`.
- **Quest objects** (2026-09-26, user request): an unused quest object (`EntityModel::QuestSource`:
  the sources of the quest and tome loops -- Tree of Inifuss, Malus, the quest chests, neutral Cairn
  Stones, the Moldy Tome, Horazon's journal) says `Nuevo objeto de misión, Árbol de Inifuss`. It has no place identity of its own, so it is kept with the map's places under
  `NativeLevelExits::Identity` of its position. Since 2026-10-14 (a tester: the Cairn Stones were
  gone from the scanner after a restart while the automap still showed them) `KnownPlaces` offers
  them again, as quest objects; a loaded object standing on the same spot replaces it. A Cairn
  Stone goes by its plain name, and a second place of the same kind, category and name is silent
  (`ExploredStore::Namesake`), so the five stones are one find. `placeFoundQuest`.
- **Discovery sound** (2026-09-26): each scan that announces anything plays
  `sounds/one shot sounds/exploration/discovered.ogg` once, centered, on its own one-shot voice
  (`ItemAudio::PlayDiscovery`), so it never cuts the room arrival cue. Same `[discoveries]` switch.

## On disk

The mod keeps both histories in one compact binary archive,
`<plugin dir>\d2r-access\explored\explored.dat`, limited to 4 MiB and 400 level-layout entries.
Each entry retains its map seed, level and room-layout digest; different maps
never inherit each other's progress. The digest is FNV-1a over the sorted room
rectangles. The bounded archive replaces the former file per level.
If either limit is reached, the least recently updated map entries are evicted.

Since 2026-09-24 (format `D2REXP02`) each entry also keeps the fixed places
found on that map (`MapSurvey::Fixed`: exits, waypoints, the stash): id, place
identity (`NativeLevelExits::Identity` of its position), position, destination
level, kind, category and the name the game gave it (and, from `D2REXP03`, its
string key), at most 64 per entry. The
scanner lists them in a later game on the same map, before the game streams
their rooms again; a regenerated map has another key and starts with none
(`docs/entity-scan.md`). One position is one place: a known place only takes a
newer name, destination or kind, so the loaded warp and its preset (different
id, fraction of a subtile) never rewrite the archive. A stored place whose kind
and category are not a fixed place is skipped on use.

The game language is not part of the map key. Rooms are tile positions, so an
archive explored in Spanish serves an English game. Since 2026-09-25 (format
`D2REXP03`) a place also keeps the game string key of its name
(`Entity::nameKey`: the Levels.txt name or warp key, or the objects.txt name
key). On load, the name is read again in the language being played. A place
stored by `D2REXP02` has no key and keeps its old text until it is found again.
Earlier formats still load.

The versions, newest last. Each reads all the ones before it, nothing in them is lost, and the next save writes the newest. An older plugin can't read a newer file: it leaves it alone, and neither loads nor saves exploration until it
is updated.

| Version | What came with it |
|---|---|
| `D2REXP01` | rooms, seen or stood in |
| `D2REXP02` | a map's fixed places |
| `D2REXP03` | the string key of a place's name |
| `D2REXP04` | the tiles the automap can draw in a room |
| `D2REXP05` | a room's third state beside seen and stood in: seen, and [without floor](#rooms-without-floor) |

A background worker handles disk reads, migration and atomic replacement.
The game callbacks merge cached records and enqueue progress snapshots on the
existing lifecycle and 30-second save cadence. Old `explored-<seed>-<level>-<digest>.txt`
files are imported and removed only after the replacement archive is verified.
Files with malformed rows remain intact; valid matching-level rows can still be
imported. Unreadable files are retained for a later retry.

The native automap is not a verified replacement: its persistent reveal structures
remain unknown. A later [read-only investigation](history/automap-discovery-research.md)
identified the container structure of two `.ma0` files, but not a real-time room
discovery mask or a verified native parser.
The known room-active pointer clears when a room unloads. Automap visibility also
does not establish that the player physically entered a room, which this feature
needs independently. The mod never modifies the game's automap or character save.

## What the game does not offer (RE, 2026-09-21)

- `Levels.txt WarpDist` is **not** the distance at which a neighbour level is generated: it is the
  squared-subtile radius for monster pack placement around a room's warps (`LevelsTxt+0x14`, reader
  `0x509CC0`; D2MOO `MonsterRegion.cpp`). The "~40 m" observation comes from level-rect adjacency
  and the six-tile near-room gap, nothing else.
- Outdoor level rects are fixed at act creation, before any room exists (`0x3F1C60` writes
  `Level+0x24..0x30` from the act's placement tables; D2MOO `DRLGOUTPLACE_CreateLevelConnections`).
  `LevelAreas::Neighbours` already reads them; it may name a bearing towards a level with no rooms.
- `CompletionTotalRoomsOverride` is not in the `LevelDef`; it lives in the `0x18C` LevelsTxt row,
  set for one level only (Halls of Vaught, 70), most likely a denominator for the terror-zone
  completion ratio. No per-level explored-rooms counter exists in the game; no achievement either.
- `.ma0` format: initial container structure inspected on 2026-09-23; semantics
  remain unverified, and the plugin does not read it.
- Correction recorded in `docs/act-levels-re.md`: `LevelDef+0x08` is `Layer`, `+0x40/+0x44` are
  `SubWaypoint`/`SubShrine`.

## Verification

The 2026-09-23 portal restoration passed all four affected suites: ground items,
ground-item service, native entities and zone transitions. The installed DLL hash
matches the build. Tests distinguish interactive stairs from walking crossings,
cover coincident-exit deduplication and verify the shared exit toggle. Listening
at a dungeon entrance and a walking area boundary is pending.

- `exploration` suite: both histories, rooms without floor, a version 4 archive read whole and written again, snapshots, layout isolation, queued updates,
  legacy migration including malformed rows, failed writes and retry, archive
  bounds/corruption.
- `exit-review`: ordering and tags. `terrain-overview`:
  percent.

On 2026-09-22, all 61 CTest suites passed and the installed DLL hash matched the
build. A game-closed migration replaced nine installed text files (3,855 bytes)
with one 2,846-byte archive. Independent readback against a temporary backup
matched every room and visited flag across all nine keys: 286 seen, 176 visited.
No legacy text files remain in that installation. Listening in game is pending.
- Live: `[terrain] visited room=`, `[terrain] level=…
  seen=… visited=…` on load, the grid-origin warning must never appear.

## Discoveries after the banner, by their full name (2026-10-20)

A tester: arriving in the Canyon of the Magi, the waypoint beside the arrival was never said. A place
found on arrival was said at once and cut by
the area's banner, which interrupted; the area's name is now a fact that goes first, and the find follows it. In a town what is found
before the player has left the spot they came in at is no news (`PlaceNews::Arriving`). A find
is said by the scanner's own name, so a tomb carries its symbol ("Tomb of Tal Rasha: Double
Chevron"); it is still stored by its plain name. Unverified live. *Superseded 2026-11-01: testers finished the whole game, Acts I to V, with this in place.*

## Forgetting an area (2026-11-21)

A tester farms maps and wants every re-entry to start unexplored, to be sure no nook was
missed. **Shift+O** (input action `forget-exploration`, rebindable) forgets the current level's seen and
visited rooms. It cannot be undone, so the first press only asks ("Forget the exploration of Blood Moor? Press again")
and the second forgets.

The question (`ForgetQuestion`, tested) has no time limit: it stands until something else happens. Any other key, a mouse button or a
press on a pad ends it, and so do another area or game, death, a window opening or closing, a loading screen and another program
in front. The next press then asks again. Keys that ask the game for nothing leave it standing: the key's own modifier,
Ctrl, which hushes the screen reader, and Insert, Caps Lock and Num Lock. A key held down answers nothing, and a second press within 0.25 s is taken for
a switch that bounced. The mouse wheel is not seen.

- In memory: `ExploredRooms::Memory::Forget(level)` and the level's measured drawable tiles, so
  they are measured again.
- On disk: `ExploredStore::Store::Forget(key)` clears the map entry's rooms. `Submit` only ever
  unions with the record, so an empty snapshot could not clear it. The entry's places (exits,
  waypoints, the stash) are kept, so the scanner still lists them.
- The rooms loaded round the player are seen again on the next poll, as they would be on entry.

Tested: `exploration-tests` `ForgetLevel` (the other levels kept; after a forget the archive holds
only rooms seen since and all its places). Live 2026-11-21, the Blood Moor: the first press asked,
the second forgot, and Ctrl+O then said 1% explored.

**The automap's rooms too (2026-12-02, PR #12).** A tester (2026-11-30) found the scanner kept its
explored list and `h` found nothing unexplored after a forget: rooms the game's automap had drawn
still counted as charted, and the automap cannot be undrawn. The forget now records the level's
drawn rooms (`g_unchartedByForget` in `exploration_store_service.cpp`); `HideForgotten` drops them from the
charted list until the player stands in them again, so the scanner, `h`, the walk planner and
Ctrl+O's percentage follow. The record clears with a new game, when the automap starts blank. Not
run live yet.
