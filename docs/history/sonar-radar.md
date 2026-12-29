# Sonar radar: first prototype and native map evidence

> **2026-09-16 redesign:** the geometry/reaction classifier described below
> has been replaced by one confirm-by-travel state machine per direction
> over the connected-passage scan. Directions are still the four fixed
> screen cardinals and the sound design is unchanged (120 ms tin/tock,
> ±0.9 pan, 1100/260 Hz) — an eight-direction/new-sound-design attempt was
> tried and reverted after the user listened to it. See
> [radar-redesign.md](radar-redesign.md) for the current model. The
> parameter and behavior sections below describe the **pre-redesign**
> classifier and are retained as history/native-map evidence.

Implemented 2026-09-15 for installed D2R 3.3.93787 / D2RCore 1.2.1-beta.
**Current revision (2026-09-16):** live room reads remain confirmed; geometry
changes now include finite wall recesses/returns, current exits are no longer
vetoed by a continued-motion forecast, and Ctrl+T reports actual recent movement.
See [native map fidelity](radar-map-fidelity.md). New-version listening validation
is pending; earlier reaction-model findings below are historical where noted.
The user's `docs/history/sonar-radar-implementation-spec.md` v2 is the design source.
Its referenced `RADAR_ANTISPAM_STABILITY_SPEC.md` was not present in this workspace;
the initial state/movement rules came from v2. **The user explicitly replaced
movement-relative directions with fixed screen/left-stick directions on
2026-09-15**, and requested separation between simultaneous cues.

## Can we read the game's map?

**The active rooms already contain a collision grid we can read.** The native
point collision routine reads a 16-bit cell from the room's own grid. Its room
lookup searches the current room and active neighbors. The prototype copies
these loaded client grids and queries those snapshots; it does not generate a
second procedural map, reveal the automap, load extra rooms or alter collision.

This establishes a local radar source, not proof that an entire act's detailed
collision is resident. An absent room or unreadable cell stays **unknown**. A ray
stops there; a short unknown boundary does not announce either a wall or open
space. A known clear run can establish local passability even if the far end of
the 150-subtile scan is not loaded. Detailed coverage depends on room streaming.
Full-act maps, exits, seed derivation and destination beacons remain separate work.

What exists beyond an active room, and the evidence for every field read, moved to
[collision semantics](../collision-semantics.md#the-player-and-the-rooms).

The engine automap is a rendering layer (see [map landmarks](map-landmarks.md)),
not a menu tree of traversable cells. The collision grid is the useful source
for this first radar. No generated-map runtime or extra shipped native dependency
was added. Audio uses the Windows system waveform API.

## Evidence from this installation

Moved to [collision semantics](../collision-semantics.md#the-player-and-the-rooms).

The installed code therefore offers both a native collision query and readable
room grids. The grid path was selected because bounded guarded copies preserve
the distinction between an unloaded region and a real obstruction, and scanning
does not require thousands of native calls. The only invoked native function is
the loader's already resolved client-player lookup, with its code checked first.
Queries and copies run on the UI thread, matching Core's client-player access.
No authoritative/server game state is modified.

`native_world.cpp` verifies complete-code FNV-1a fingerprints for nineteen recovered
accessors/readers before enabling the adapter. It validates the loader-resolved
functions, local identity, level, footprint, dimensions and pointers. All copies
use `NativeMemory`'s memory checks and fault containment. Neighbors are deduplicated
and traversal/copy budgets are bounded; missing neighbors stay unknown.
Pointers are reacquired each poll and are not retained in the radar engine.

Public research was a lead, not build verification:

- [diablo2utils pointer chains](https://github.com/ChrisTitusTech/diablo2utils/blob/master/docs/pointer-chains.md)
  and [offsets](https://github.com/ChrisTitusTech/diablo2utils/blob/master/docs/d2r-memory-offsets.md).
- [D2MOO collision definitions](https://github.com/ThePhrozenKeep/D2MOO/blob/master/source/D2Common/include/D2Collision.h)
  explain the classic mask/footprint concepts; this implementation was derived
  from the installed D2R instructions, not copied from that project's code.
- [PluginSDK](https://github.com/D2RLoader/PluginSDK) supplies lifecycle, input,
  config and the UI-thread scheduling contract.
- [libd2](https://github.com/jaenster/libd2), [D2RMH](https://github.com/soarqin/D2RMH),
  [d2mapapi_mod](https://github.com/soarqin/d2mapapi_mod) and
  [MapAssist](https://github.com/D2RLegit/MapAssist) were reviewed as alternative
  research paths; none is linked, bundled or needed by this prototype.

## Behavior and module responsibilities

### Responsibilities

- `native_world`: acquire the local player and copy loaded collision grids.
  Read the runtime movement-test mask and footprint. Remove only the local
  footprint and its derived extra marker from the copied native shapes, where
  its footprint bits are present. Preserve other walls, doors, objects and
  unrelated occupancy. No game memory is changed. Occupancy bitfields do not
  encode separate owners; coincident actor contributions cannot be distinguished.
- `radar_grid`: sweep the **complete body footprint throughout the scanned
  passage**, not only in the first two subtiles. Keep the three point lanes as
  context, but they cannot override an earlier body collision. Sample every
  half subtile, up to 150 subtiles (30 D2 map tiles), stopping at an obstruction
  or unknown coverage. Cell-centred sampling and exact direction components
  preserve symmetry; destination tests skip the starting cell as native movement
  does. Report the body-clear distance, not a thin ray through an unusable gap.
- `radar`: fixed **up/left/right/down** screen directions, available immediately
  on entering gameplay. Walking, turning or reversing never remaps the cues.
  Confirm changes on two consecutive observations, normally 50 ms apart, even
  while stationary. Returning to the same wall announces each open/blocked
  transition again. Unchanged states and one-poll flicker stay silent. Cancelled
  cues can retry when valid; only these retries have a 250 ms rate limit.
  Session/level changes, teleports and polling gaps silently rebase and invalidate
  pending audio and measured velocity.
- `radar_geometry`: compare projected world body-hit centres within a local
  20-subtile range. A change greater than +/-1.5 query units detects widening or
  narrowing even between two otherwise open distances. These reference constants
  use an explicitly chosen one-subtile adapter scale. No cue for unchanged walls,
  one-poll gaps or lost local coverage. See the fidelity document for the exact
  Kirandur call flow and the differences retained for D2R.
- `radar_guidance`: measured closing speed, a 600 ms allowance and remaining
  playback budget advance wall warnings. Openings require current full-body
  clearance of eight subtiles, without a future-straight-line veto. Creatures
  remain separate from terrain; an opening always passes original movement
  collision. Native 16.16 movement supplies speed/direction while collision uses
  native integer cells. Motion inside a cell is not mistaken for being stationary.
- `radar_synth` / `radar_audio`: synthesize 120 ms PCM cues on a separate worker.
  Opening is a high `tin`; blocking is a low `tock`. Left/right use stereo pan;
  down is centred at 0.86 pitch, distinct from up. **Cues play one at a time,
  with at least 50 ms of silence after each**, including cues from adjacent
  scans. A four-slot round-robin queue retains the latest change per direction.
  Already scheduled cues use remaining playback and actual queue order in their
  wall-warning timing; cancellation feeds the original event ID back for safe retry.
  Each scan cancels queued cues that no longer satisfy guidance. A started tin
  finishes its short tail while physical clearance remains open, but cancels on
  a current obstruction. There is no long backlog of stale openings. A fresh simultaneous set plays
  up, left, right, down; later sets resume the queue's fair direction order.
  No PRISM call or audio-device wait occurs on the game UI thread. See the
  [Windows waveform API](https://learn.microsoft.com/en-us/windows/win32/api/mmeapi/nf-mmeapi-waveoutopen).
- `radar_service`: gameplay lifecycle, 20 Hz polling, commands and diagnostics.
  `radar_ui` combines the existing `PanelState` open-panel record with native
  visibility. Open NPC dialogue/narrative, offline pause/settings panels and
  losing application focus silence cues. Merely preloaded panels, inventory and
  automap do not suspend them. Screen-reader wording stays in `speech_strings.h`.

Initialization and unchanged terrain remain silent. Ctrl+T works without first
walking. It describes the current observation, never substituting an old open
state for uncertain clearance. The intermediate distance band is **limited
space**; unavailable coverage is **unknown**, without an invented zero distance.
A near-body obstruction is described as nearby; recognized actor obstruction can
be **paso ocupado**. Other known distances use the complete movement body sweep
and round down for speech. Ctrl+T prefixes actual recent movement in eight screen
sectors, or no recent movement; the four passage readings are explicitly straight
lines. Initial single-sample motion remains unmeasured, not stationary.

The minimum tuning values are a two-subtile near-body warning, eight subtiles of
open passage and three subtiles of blocked depth. Guidance advances wall warnings
according to measured speed; a tock can warn before the manual status says
blocked. These and the reaction allowance are named design parameters in
`Radar::Settings`, not recovered engine constants. A cue describes a local
passage or approaching obstruction, not a guaranteed route to a destination.
Continuous proximity tones and full-map guidance remain outside this prototype.

## Controls

| Control | Action |
|---|---|
| Ctrl+T | Read up/left/right/down states and body-clear depths |
| `access-radar on` / `off` | Console equivalent of the toggle |
| `access-radar status` | Speak states, or explain that terrain/audio is unavailable |
| `access-radar dump` | Same diagnostics as Ctrl+T: status, local 25x25 grid and sensor details |
| `access-radar test` | Audition opening cues up/left/right/down, then blocking cues in that order |

Shortcuts use the SDK input service and are rebindable in its controls UI. They
do not fire in text-editing or key-binding contexts. The controller remains the
movement input; no controller buttons have been reassigned by the radar.

The DLL embeds `radar.toml`; the loader creates `d2rloader/config/d2r-access.toml`
only when absent. `[radar] enabled = false` disables radar on the next launch.
Existing user configuration is preserved. Ctrl+R does not rewrite the file.

## Current in-game test (controller)

1. Launch D2RLoader with NVDA and stereo headphones. Press **A** to enter the
   existing offline character's camp. Press **Ctrl+T** before walking: it should
   report **Arriba, Izquierda, Derecha, Abajo**, without waiting for a heading.
2. Choose a reported open direction and hold the **left stick in that exact
   direction** briefly, release, then press **Ctrl+T**. Reverse and turn; the
   directions must continue matching the stick, independently of the last move.
3. Approach an obstacle, listen for its tock before contact, release the stick
   and wait briefly. Repeat at your usual faster movement speed; its warning
   should occur farther away. If a direction says open but the matching
   stick push fails, **press Ctrl+T while still at that spot before moving
   elsewhere**: the log now saves the nearby grid and full-body sensor depths.
4. Pass an opening with more than one changing direction. Turn the left stick
   toward a tin; verify that there is time to enter it. Brief niches passed
   quickly should stay quiet. Stop at a small passage: it can now announce once.
   Repeat in Blood Moor near creatures; their movement should not sound like
   repeated new walls and exits. Cues should be
   successive with a short silent gap, not mixed; down has the lower pitch.
   Verify ordinary left/right panning and that unchanged terrain stays silent.
5. Press **A** at an NPC, then **B** to leave; test **Menu/Start**, then **B**.
   Dialogue/offline pause must silence the radar with no burst on return.
6. Once the camp checks pass, test a narrow door, an outdoor boundary and a
   waypoint/portal transition. Those remain unverified live. *Superseded 2026-11-01: testers finished the whole game, Acts I to V, with this in place.*

Optional console audition: Ctrl+backquote, `access-radar test`, then close the
console. This tests cue identity independently of terrain availability.

Inspect the latest session in `d2rloader/logs/d2r-access.log`:

- `[radar] Verified live room collision reader` establishes code-check success.
- `[radar] Live terrain ready` records actual level, position, room count and
  player footprint. Its absence is a failure to acquire terrain, not an open map.
- `[radar-audio]` records output readiness/failure.
- `[radar] lifecycle=...` records event kind, session, player and level.
- `[radar] status=...` identifies the first blocking condition and reports
  expected/observed player and level, path coordinates, footprint mask, raw
  player-cell flags, native movement mask, the number of copied presence cells
  cleared and their inferred `presenceOffset`. It logs
  only on reason changes or explicit `status`/`dump` requests.
- `[radar] direction=...` records emitted changes (0 up, 1 left, 2 right, 3 down; `axes=screen`), speed, terrain and physical depths, raw blocking flags and warning depth. Emission does not prove completion of audio playback.
- `[radar-state]` reports body and lane probes on Ctrl+T or an explicit dump.
  `[radar-guidance]` adds velocity, required opening/warning distances and current-passage
  eligibility, geometry-cue state and world hit points. `[radar-map]` saves the local grid with `A` for recognized actor
  obstruction and `#` for other blocks on either Ctrl+T or a console dump;
  neither logs every frame.

## Validation and remaining limits

The latest shared-workspace build passes 21 CTest suites / **1038 checks**,
including concurrent menu work. Radar/footsteps cover **655 checks**: 300
radar/audio, 141 current-passage/occupancy guidance, 65 native-world/config, 12 radar UI,
14 playback-timing, 40 [state/delivery](radar-state-delivery.md), 46 geometry/readout and 37
[stalled-footstep](../footsteps.md) checks.
Coverage includes all four fixed stick axes at rest and after turns, symmetric
body and point depths in eight directions, crossroads, narrow shoulder gaps
beyond the old near sweep, leaving an overlapping obstacle, stationary door
changes, unknown terrain, lifecycle rebasing, native mask changes and self
footprint removal. Audio tests verify isolated stereo cues, the 50 ms silent
interval and replacement/cancellation of stale queued changes.
Eighteen displaced-presence checks include the failing live regression, all four
cross offsets, a large footprint, ambiguous/incomplete shapes and preservation
of real obstacles. Live checks activated offsets (0,1) and (-1,0), followed an
announced opening and preserved the actual camp wall. See the computer-use log.
Guidance tests cover actor oscillation, preserved walls/water, acceleration,
turns, early warnings, currently usable running openings, stopping, occupied doors,
actual turn collisions and unknown terrain. A limited corridor can
reveal an exit without first touching its wall. The Kirandur comparison records
the earlier query timing exercise; the fidelity document records the current limits.

The narrow-gap and dynamic-mask regressions failed before their corrections
and pass afterward. Normal build/deployment succeeded; installed and built DLL
SHA-256 values match. Tests establish these modeled cases, not complete live
navigation accuracy or perceptual suitability.

### First live attempt and follow-up

The 2026-09-15 17:08 session passed the native-code checks and initialized stereo
audio. The player entered Rogue Encampment and reported the combined "waiting for
terrain, or paused" message. No `Live terrain ready` line was recorded. The old
logging did not identify the blocking condition, so it cannot establish whether
UI gating or a native read failed in that session.

The follow-up rejects preloaded-but-unopened panels as pause evidence, allows the
initial level to come from the verified player's room, and adds specific spoken
suspension reasons plus native read-stage diagnostics. Regression fixtures cover
preloaded pause/dialogue roots, opening/closing actual menus, unpaused inventory,
initial level discovery and invalid native levels. These fixes and diagnostics
were installed. The next session isolated the remaining failure below.

### Confirmed position failure and correction

The 17:32 session delivered player ID 1 and level ID 1 correctly. The read failed
at `status=position`, with values such as `-2480,72816`: the adapter was reading
the projected coordinate fields at `Path+8/+0xC`. It had not reached the footprint
or collision-grid reads. This establishes a position-source bug, not missing
terrain or a pause in that attempt.

Following native collision callers established the unsigned word getters
`0x341A20/30` above. The adapter now reads `Path+2/+6` and verifies the complete
five-byte bodies of these getters. The native fixture stores the failed session's
projected values alongside valid collision coordinates; it failed before the fix
and passes afterward. Additional checks cover nonzero fractional words and
coordinates above 32767 to prevent accidental sign extension. Successful live
grid acquisition and audio navigation still require the next in-game test.

### First successful terrain read and self-collision correction

The 17:38 session acquired level 1, position `4473,4628`, 35 loaded rooms and
body pattern 1. Terrain remained available while the player moved. The user
heard some cues, then inconsistent silence and zero-distance reports. Several
blocked events had long clear centre rays (for example depths 16/40/37), which
pointed to the near-body probe rather than loss of the map.

Following the native pattern set/reset routines established the extra presence
marker described above. A nearby body probe overlaps the player's own centre,
and the old code treated its `0x1000` as an obstacle. Diagonal point samples can
also revisit that centre and stop at zero depth. The regression reproduces the
false block with `0x1080` at the player cell; it fails before the correction and
passes afterward. It also checks all four body directions, preservation of the
original memory, walls/doors, no-path outside the player's shape, zero masks and
large-unit corner exclusions. In the next session, `rawCell=1080 removedPresence=1` confirmed the
filter running, and the user reported improved consistency.

### 17:58 direction mismatch and accuracy investigation

The final Ctrl+T at 17:58:02 reported position `4467,4700`, old heading 0
(world +X), open front/back and blocked sides. Back meant world -X, which
projects up/left; the user **pushed the stick straight down**. The mismatch
establishes a confusing reference frame, not proof that the specific -X ray
was wrong. The user explicitly chose fixed stick axes, superseding the original
movement-relative v2 design.

Independent investigation found two additional correctness weaknesses: the
body sweep ended after two subtiles, allowing farther shoulder obstructions to
be outvoted by point rays; and `0x1C09` was a constant from a destination query,
not the dynamic movement-test field. Installed-code analysis recovered
`Path+0x64` through `0x3C5610`, `0x3AD660` and setter `0x342740`. Native movement
trace `0x364700` tests destination footprints and excludes its origin. The
adapter/grid now follows those facts without calling movement or mutating game
state. The subsequent 18:19–18:29 session consistently recorded `movement=1C09`.

### 18:19–18:29 excessive cues and reaction timing

The user reports that the fixed-axis/full-body version is better, but too noisy
to navigate reliably in combat. The log contains 538 emitted changes, including
55 opening-to-blocking pairs under one second. Terrain acquisition continued
through entry into Blood Moor. Investigation, Kirandur corrections, native actor
evidence and the implemented response are recorded in
[history/kirandur-radar-comparison.md](kirandur-radar-comparison.md).

The latest reaction/occupancy build needs the controller test above. Future actor
motion, animation locks, room streaming, every act's collision flags and perceived
audio latency remain unverified. Native code checks target this installed build;
a different patch requires revalidation.

### Cue delivery diagnostics

Generated events now retain an ID and origin through queueing, replacement,
submission and completion/cancellation. The 20:18 live session verified four
navigation cue chains, including an opening queued behind a blocking cue.
See [history/radar-event-log.md](radar-event-log.md) for fields, timestamps and limitations.
This adds observability; it does not change navigation thresholds or resolve the
movement discrepancies in [the computer-use check](computer-use-radar-check.md).
