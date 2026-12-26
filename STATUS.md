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
- Keyboard play (scan, walk, fight): inherited, being redesigned around [one target](docs/target-design.md).
- Controller: inherited. It can scan, but cannot act on what it scanned.
- One-ear audio: not started. Left and right are still carried by pan alone.
- Multiplayer over TCP/IP: inherited for menus and trade. Walking and attacking have no recorded test there.

## Next

1. Agree the plan for one shared target, then build it.
2. Live check of the fork's build: the game starts, speaks, scans, and walks to a target.
3. Choose a one-ear encoding for left and right by listening to samples.

## Known issues

- `keyboard_service.cpp` is over 3,000 lines and holds several unrelated jobs.
- Every native call depends on fingerprints of the current game build. A game patch can switch off walking and
  combat until they are updated.
- `docs/engine-facts.md` was distilled from upstream's notes; addresses marked unchecked are unproven on 3.4.
- We can't make a release yet: the script needs a local D2RLoader copy and upstream's private installer. Before
  the first one, decide whether to have an installer at all, and check that we may redistribute D2RLoader.

Reported in upstream's notes or found by reading, not reproduced here:

- The fallback character list accepts only save version 105 (`src/character_saves.cpp`), so it may be empty on 3.4.
- `NativeQuestFlags` may lag the real quest flags for some readers.
- "Placed in ..." can be cut off when an item is put down.
- An occupied inventory cell whose tooltip never draws is silent.

Worth trying: the SDK's own text and focus calls could replace some fingerprinted reads. First check in game
whether its focus follows the controller.
