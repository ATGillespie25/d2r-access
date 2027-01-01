# Death place: the way back to where the player died

After a death the way back to the corpse is offered from any level of the map. The place is worth
offering only while a corpse of the player's lies there, so it goes when the corpse does.

Until 2026-12-27 it was kept on disk and until walked back to, corpse or not: the previous
maintainer wanted to find a boss room again after *Save and exit*, which moves the corpse to town.
In play that led the player to a place with nothing in it, after the corpse had been picked up.
A `deaths.txt` beside the exploration archive is a leftover of that and is no longer read.

## Behaviour

- **Recorded on death.** The death screen (`YouDiedModal`, a game UI layout name) marks the death. The
  place is where the scanner last read the player standing, at most one observe interval (500 ms)
  earlier.
- **Tied to its corpse.** The roster lists the ids of the player's corpses from anywhere
  ([evidence](player-corpse-re.md#roster-corpse-evidence-2026-09-24)). The first new id after the death is that place's, or one
  that came while the player lay dead before the death screen. Until it comes, nothing is offered: a death with
  nothing worn is thought to leave no corpse (not checked in the game), and its place gives way to the next death's.
  A corpse that appears while the player lives and no death waits for one is no death's: on joining, the one in town is listed a moment late.
- **Forgotten with its corpse:** when the id leaves the roster, wherever it was taken, and in another
  game, as every corpse then lies in town.
- **Several corpses:** each keeps its place. The latest is offered, then the one before it.
- **Without the roster reader** (its fingerprint failed) no place is offered.
- **On the death level** the scanner's corpse category lists "where you died" from anywhere,
  as a fixed place. Your corpse, once seen, is listed beside it by the scanner; the jump keys
  list one of the two where they are at one spot (below).
- **On any other level of the map** the corpse category lists one step: the known exit starting the
  fewest level changes toward the death level, the nearest among equals. It is named "where
  you died, *way*", the way being the level the exit leads to (`DeathPlace::StepName`); by a waypoint,
  "where you died, *waypoint*, *level to pick*". The route uses only places the exploration memory has kept: exits and
  waypoints found on this map (`TerrainService::MapPlaces`), plus the current level's catalogue.
- **K offers it first,** before the nearer objects: your corpse, then where you died or the way there, then the
  rest (`Jump::OwnDeathFirst`). Where your corpse lies within 5 subtiles of the place (`DeathPlace::SameSpot`), only the corpse is listed.
- **Waypoint fallback.** With no walking route known, the step is this level's waypoint. It names the
  known waypoint level nearest the death level. The mod cannot read which
  waypoints are activated, so a walking route always wins.

Log: `[death] recorded level=L at=x,y`, `[death] N forgotten: its corpse is taken`.

## Code

- `src/death_place.{h,cpp}`: the places and their corpses, and `NextStep` (a breadth-first search
  over known exits by level). Pure, tested by `tests/death_place_tests.cpp`.
- `src/death_place_service.{h,cpp}`: the death signal and the scanner entries. UI thread only, but
  for the signal.
- Wiring: `ui_message_monitor.cpp` (death screen), `map_survey_catalogue.cpp` (`Track` on every
  observe, with the roster's corpses; `Landmarks` in the catalogue).
