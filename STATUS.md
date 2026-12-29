# Status

A dashboard, kept under 4 KB. Upstream's full log up to the fork is in
[history](docs/history/status-upstream.md).

## Identity

- Plugin: `d2rl-d2r-access.dll`, C++20, D2RLoader plugin ABI 5. Forked from upstream 1.0.43 on 2026-12-25.
- Game: Diablo II: Resurrected 3.4.95041 on Steam (app 2536520).
- Speech: PRISM, vendored in `third_party/prism/`.

## Where things stand

- **Run in the live game, not yet heard by a player (2026-12-27):** an assistant played five sessions alone, up to level 4,
  and judged from the log. Jump keys, walking and exploring as far as the Cold Plains, tapped skill keys, assigning skills,
  F on everything it acts on, levels and skill points, death and the corpse, character creation, chat typing.
- **Unit tested only:** the newest fixes (step 1), and whatever [live checks](docs/live-checks.md) still lists. The
  [speech design](docs/speech-design.md) says at its top what isn't built.
- **Decided:** our own skill keys, walk and portal lockout stay; the game's own quick cast and click
  [were tried](docs/native-click-trial.md). That code is parked on `native-click`, not merged.
- **Inherited, not verified by us:** quests, trade, and everything over TCP/IP. The controller can scan, but cannot act on
  what it scanned.
- **Not started:** one-ear audio. Left and right are still carried by pan alone.
- **Installed in the owner's game (2026-12-27):** bdcebb34 of `fork-foundation`. Upstream's two files are kept in
  `d2r-access-backup` in the owner's user folder.

## Next, in order

1. **Try the newest fixes in the game:** Enter in menus, No on the exit box first; held skill keys; the right hand given back.
2. **[Bugs from live play](docs/live-bugs.md):** 14 open, F lost after stairs first, and one question for the owner.
3. **[Live checks](docs/live-checks.md)** by ear: alone first, then as a guest in a friend's game. One-ear cues from
   samples in the same sessions.
4. **[Architecture review](docs/architecture-review.md)** and rework, begun 2026-12-29. The owner gave it a free hand and did not want it to wait for 3.

## Known issues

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
