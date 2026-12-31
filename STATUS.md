# Status

A dashboard, kept under 4 KB. Upstream's full log up to the fork is in
[history](docs/history/status-upstream.md).

## Identity

- Plugin: `d2rl-d2r-access.dll`, C++20, D2RLoader plugin ABI 5. Forked from upstream 1.0.43 on 2026-12-25.
- Game: Diablo II: Resurrected 3.4.95041 on Steam (app 2536520).
- Speech: PRISM, vendored in `third_party/prism/`.

## Where things stand

- **Run live, not yet heard by a player (2026-12-27 and 29):** an assistant played alone, to level 4, and judged from the log. Jump
  keys, walking and exploring as far as the Cold Plains, skill keys tapped and held, the hand given back, assigning, F on everything it acts on,
  levels, death and the corpse, character creation, chat, dropping, selling, a shop's refusal, Enter in menus.
- **Played by hand for five minutes, 2026-12-30:** camp, Blood Moor, level 3. The log shows no crash and two
  small bugs, since fixed. Their view of it isn't written down yet.
- **Unit tested only:** worn and broken gear named by the item, the controller's tabs, and whatever [live checks](docs/live-checks.md) still lists. The
  [speech design](docs/speech-design.md) says at its top what isn't built.
- **Speech fixes of 2026-12-30:** only keys and low life cut in, the rest is kept as facts and worded when there is
  time, and F takes enemies first. Built, not yet heard. [Why](docs/devlog/2026-12-30-speech.md). [Other timers](docs/time-limits.md) go next.
- **Menus on one layer (2026-12-30):** the main menu and dialogs were run live by an assistant, not yet heard by the owner. The bag,
  stash, belt, skill tree and multiplayer window (text boxes too) are unit tested only.
  [Why](docs/devlog/2026-12-30-menus.md).
- **Decided:** our own skill keys, walk and portal lockout stay; the game's own quick cast and click
  [were tried](docs/native-click-trial.md). That code is parked on `native-click`, not merged.
- **Inherited, not verified by us:** doing quests, trading with a player, and everything over TCP/IP. The controller can scan, but cannot act on
  what it scanned.
- **Not started:** one-ear audio. Left and right are still carried by pan alone.
- **Installed in the owner's game (2026-12-30):** 31339aa1, the new main menu. Backups: `d2r-access-backup` in their user folder.

## Next, in order

1. **[Architecture rework](docs/architecture-review.md#the-order-of-work)**, built 2026-12-29: the radar, the beacon, the footstep filter and the room loops are
   out, and the game session has one owner. F, W and the skill keys share one walk. The large
   files are split. What menus say has one owner. Routes go round whoever stands still.
2. **[Bugs from live play](docs/live-bugs.md):** none open, and four questions for the owner. The newest fixes are first in the live checks.
3. **[Live checks](docs/live-checks.md)** by ear: alone first, then as a guest in a friend's game. One-ear cues from
   samples in the same sessions.
4. [Testing in the background](docs/testing.md), asked for by the owner.

Waiting for the owner's yes: merging `fork-foundation` into `main`.

## Known issues

- The chat guard rests on three signs read from the game's panels. Whether they all appear is a live check.
- Every native call depends on fingerprints of the current game build. A game patch can switch off walking and
  combat until they are updated; the title screen then says what is off.
- We can't make a release yet: upstream's packaging script and its installer are gone, and we have none of our own. Before
  the first one, decide whether to have an installer at all, and check that we may redistribute D2RLoader.

Reported in upstream's notes or found by reading, not reproduced here:

- The fallback character list accepts only save version 105 (`src/character_saves.cpp`), so it may be empty on 3.4.
- With voiced dialogue left unread, a single line that has no recording is silent too; backslash reads it.
- `NativeQuestFlags` may lag the real quest flags for some readers.
- "Placed in ..." can be cut off when an item is put down.
- An occupied inventory cell whose tooltip never draws is silent.
