# Status

What works, how far it is proven, and what is installed. Under 4 KB. What comes next is in [jobs](docs/jobs.md), what is
broken in [bugs](docs/live-bugs.md). Upstream's log up to the fork is in [history](docs/history/status-upstream.md).

## Identity

- Plugin: `d2rl-d2r-access.dll`, C++20, D2RLoader plugin ABI 5. Forked from upstream 1.0.43 on 2026-12-25.
- Game: Diablo II: Resurrected 3.4.95041 on Steam (app 2536520).
- Speech: PRISM, vendored in `third_party/prism/`.

## Where things stand

- **Run live, not yet heard by a player (2026-12-27 and 29):** an assistant played alone, to level 4, and judged from the log. Jump
  keys, walking and exploring as far as the Cold Plains, skill keys tapped and held, the hand given back, assigning, F on everything it acts on,
  levels, death and the corpse, character creation, chat, dropping, selling, a shop's refusal, Enter in menus.
- **Played by hand for five minutes, 2026-12-30:** camp, Blood Moor, level 3. No crash, two small bugs since fixed. Their view
  isn't written down yet.
- **Unit tested only:** worn and broken gear named by the item, the controller's tabs, and whatever [live checks](docs/live-checks.md) still lists. The
  [speech design](docs/speech-design.md) says at its top what isn't built.
- **Speech and menus rebuilt, 2026-12-30:** only keys and low life cut in, the rest is kept as facts; all menus on one layer.
  Run live by an assistant, not yet heard. Why: [speech](docs/devlog/2026-12-30-speech.md), [menus](docs/devlog/2026-12-30-menus.md).
- **Testing behind the owner's windows, 2026-12-31:** 19 scripts play in up to seven copies of the game, which all worktrees share by
  turns, in about a minute. All pass but one that [often fails](docs/live-bugs.md). They read the log: nobody has heard them. [How](docs/testing.md#in-the-background).
- **Play felt sluggish** to the owner (2026-12-31). [Measured](docs/answer-times.md): our own waits. They are out of the menus, the bag, the
  weapon swap and the blow; long walks go on without stopping. Played by scripts, not yet heard.
- **Tried and parked:** the game's own quick cast and click, on the branch `native-click`. [Why ours stay](docs/native-click-trial.md).
- **Inherited, not verified by us:** doing quests, trading with a player, and everything over TCP/IP. The controller can scan, but cannot act on
  what it scanned.
- **One ear:** the sounds don't serve it yet. Left and right are carried by pan alone.
- **After a game patch** walking and combat can be off until their fingerprints are renewed; the title screen says what is.
- **Installed in the owner's game (2026-12-31):** 637dd8df. Backups: `d2r-access-backup` in their user folder.
