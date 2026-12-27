# Status

A dashboard, kept under 4 KB. Upstream's full log up to the fork is in
[history](docs/history/status-upstream.md).

## Identity

- Plugin: `d2rl-d2r-access.dll`, C++20, D2RLoader plugin ABI 5. Forked from upstream 1.0.43 on 2026-12-25.
- Game: Diablo II: Resurrected 3.4.95041 on Steam (app 2536520).
- Speech: PRISM, vendored in `third_party/prism/`.

## Where things stand

- **Ours, run in the live game by an assistant from the log, not yet heard by a player (2026-12-27):** the jump keys, leaving
  town with L and Shift+Home, the skill keys, F on monsters, items and bodies.
- **Ours, unit tested only:** the rest of the [key layout](docs/target-design.md#building-the-keys), most of walking over
  [known ground](docs/exploration.md), the [speech design](docs/speech-design.md) (its top lists what is missing) and
  [speech priority](docs/speech-priority.md).
- **Inherited, not verified by us:** menus, dialogue, inventory, quests, vitals; menus and trade over TCP/IP. The
  controller can scan, but cannot act on what it scanned. Walking and fighting over TCP/IP have no recorded test.
- **Not started:** one-ear audio. Left and right are still carried by pan alone.
- **Installed in the owner's game (2026-12-26):** the trial build of `native-click`. Upstream's two files are kept in
  `d2r-access-backup` in the owner's user folder.

## Next, in order

1. **First run:** done 2026-12-27. The licence is validated, the game's code is dumped, PRISM takes under 1 ms a call.
2. **The trial of the game's own quick cast and click** (`docs/native-click-trial.md` on `native-click`): under way. It
   decides how much of our casting and walking up goes, and whether the portal lockout can.
3. **Live bugs:** the first six are fixed on this branch, not yet tried again in the game; four more are being fixed on
   `live-fixes`.
4. **Merge what won,** then fix the first two known issues if they are still there.
5. **[Live checks](docs/live-checks.md)** by ear: alone first, then as a guest in a friend's game. One-ear cues from
   samples in the same sessions.
6. **[Architecture review](docs/architecture-review.md)** and rework, once 5 holds up in real play.

## Known issues

- A skill tap still waiting to be cast silently cancels a later Ctrl+R, F or Shift+Home, and Telekinesis on an item or
  enemy never says what came of it. Both wait for step 4.
- The hook on the game's quick cast lets a C++ exception out (`ObserveQuick`, `src/native_skill_hotkeys.cpp`). Unlikely;
  needs a catch.
- The chat guard rests on three signs read from the game's panels. Whether they all appear is a live check.
- Every native call depends on fingerprints of the current game build. A game patch can switch off walking and
  combat until they are updated.
- We can't make a release yet: the script needs a local D2RLoader copy and upstream's private installer. Before
  the first one, decide whether to have an installer at all, and check that we may redistribute D2RLoader.

Reported in upstream's notes or found by reading, not reproduced here:

- The fallback character list accepts only save version 105 (`src/character_saves.cpp`), so it may be empty on 3.4.
- With voiced dialogue left unread, a single line that has no recording is silent too; backslash reads it.
- `NativeQuestFlags` may lag the real quest flags for some readers.
- "Placed in ..." can be cut off when an item is put down.
- An occupied inventory cell whose tooltip never draws is silent.
- The controller's tab reader never runs: `src/tab_highlight.cpp` builds an empty focus instead of asking for the
  current one. Fix it when someone can listen, since it may repeat what another reader says.
