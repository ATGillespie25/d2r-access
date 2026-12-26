# Status

A dashboard, kept under 4 KB. Upstream's full log up to the fork is in
[history](docs/history/status-upstream.md).

## Identity

- Plugin: `d2rl-d2r-access.dll`, C++20, D2RLoader plugin ABI 5. Forked from upstream 1.0.43 on 2026-12-25.
- Game: Diablo II: Resurrected 3.4.95041 on Steam (app 2536520).
- Speech: PRISM, vendored in `third_party/prism/`.

## Where things stand

"Inherited" means upstream reports it working. We have not verified it in a live game ourselves.

- Build and test scripts: done. They find the compiler and game on their own.
- Menus, dialogue, inventory, quests, vitals: inherited.
- Jump keys on the right hand (H, J, K, L, semicolon, apostrophe): built, unit tested, never run in the game.
- One [shared target](docs/current-target.md) for scanning, attacking, quick cast and D: built, unit tested, never
  run in the game.
- Directions: spoken as the arrow keys, on the game's grid ([how](docs/radar-readings.md)). Unit tested, never heard.
- Speech: danger now always cuts in and waiting news survives an interrupt ([how](docs/speech-priority.md)), unit
  tested, never heard. The [speech design](docs/speech-design.md) is not applied yet.
- Controller: inherited. It can scan, but cannot act on what it scanned.
- One-ear audio: not started. Left and right are still carried by pan alone.
- Multiplayer over TCP/IP: inherited for menus and trade. Walking and attacking have no recorded test there.

## Next

1. The [key layout](docs/target-design.md#building-the-keys), in steps that each stay playable. Done: the file
   split, commands apart from bindings with a chat guard, and the jumps. To do: F and the Alt keys; skill keys and
   the death watch; assigning by ear; W and S; act outcomes; tutorial and manuals. Don't release between the jumps
   and the tutorial, which would teach the wrong keys.
2. Known-ground walking with friends' trails.
3. The speech design's phrases and defaults.
4. When someone can listen: the [live checks](docs/live-checks.md), and one-ear cues from samples.

## Known issues

- Files just over 1,000 lines: `native_entities`, `beacon_service`, `vitals_service`, `movement_service`,
  `tutorial_service`. Split each when work reaches it; the tutorial gains least.
- The tutorial still teaches the old keys, and one lesson waits for an L that now jumps to exits. Until its rewrite,
  don't start a new character with a build of this branch. GUIDE.md and the packaged manual are behind too.
- The chat guard rests on three signs read from the game's panels. Whether they all appear is a live check.
- Every native call depends on fingerprints of the current game build. A game patch can switch off walking and
  combat until they are updated.
- `docs/engine-facts.md` was distilled from upstream's notes; addresses marked unchecked are unproven on 3.4.
- We can't make a release yet: the script needs a local D2RLoader copy and upstream's private installer. Before
  the first one, decide whether to have an installer at all, and check that we may redistribute D2RLoader.

Reported in upstream's notes or found by reading, not reproduced here:

- The fallback character list accepts only save version 105 (`src/character_saves.cpp`), so it may be empty on 3.4.
- A quick cast that finds nobody to aim at still casts at the parked pointer, and a kill by quick cast is only
  spoken at the next press. Both matter once skills have direct keys.
- With voiced dialogue left unread, a single line that has no recording is silent too; backslash reads it.
- `NativeQuestFlags` may lag the real quest flags for some readers.
- "Placed in ..." can be cut off when an item is put down.
- An occupied inventory cell whose tooltip never draws is silent.

Worth trying: the SDK's own text and focus calls could replace some fingerprinted reads. First check in game
whether its focus follows the controller.
