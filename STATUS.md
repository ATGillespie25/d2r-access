# Status

What works, how far it is proven, and what is installed. Under 4 KB. What comes next is in [jobs](docs/jobs.md), what is
broken in [bugs](docs/live-bugs.md). Upstream's log up to the fork is in [history](docs/history/status-upstream.md).

## Identity

- Plugin: `d2rl-d2r-access.dll`, C++20, D2RLoader plugin ABI 5. Forked from upstream 1.0.43 on 2026-12-25.
- Game: Diablo II: Resurrected 3.4.95041 on Steam (app 2536520).
- Speech: PRISM, vendored in `third_party/prism/`.

## Where things stand

- **Heard by a player:** only five minutes, by hand, on 2026-12-30: camp, Blood Moor, level 3, no crash. All else here is known from tests and logs.
- **Run live (2026-12-27 and 29):** an assistant played alone, to level 4, and judged from the log. Jump
  keys, walking and exploring as far as the Cold Plains, skill keys tapped and held, the hand given back, assigning, F on everything it acts on,
  levels, death and the corpse, character creation, chat, dropping, selling, a shop's refusal, Enter in menus.
- **Unit tested only:** worn and broken gear named by the item, the controller's tabs, most of the multiplayer window, and what stands in the
  [checks to write](docs/background/checks-to-write.md). The [speech design](docs/speech-design.md) says at its top what isn't built.
- **Speech and menus rebuilt, 2026-12-30:** only keys and low life cut in, the rest is kept as facts; all menus on one layer.
  Run live by an assistant. Why: [speech](docs/devlog/2026-12-30-speech.md), [menus](docs/devlog/2026-12-30-menus.md).
- **Testing behind the owner's windows, 2026-12-31:** 89 scripts play in up to seven copies of the game, which all worktrees share by
  turns, in five to nine minutes. They read the log. [How](docs/testing.md#in-the-background).
- **S when ringed, 2026-12-31:** a gap, or whom to cut through, and ground seen before preferred. Played by scripts, not by the
  owner; [what was found](docs/devlog/2026-12-31-s-when-ringed.md).
- **Packs on B, 2027-01-01:** a group of enemies chosen and gone through as one. Played by scripts, with the attack held and with Blood Raven
  leading, not by the owner; no skill over an area and no unique-led pack was tried. [Why](docs/devlog/2026-12-31-packs.md).
- **Comma describes, 2027-01-01:** with a skill key, an item, a target or a menu line, from one key, and a skill's numbers with no window open.
  Played by scripts, not with the real keyboard, nor as a guest or in another language. [Why](docs/devlog/2027-01-01-describe-key.md).
- **Using objects, 2027-01-01:** F goes to a spot the game takes the object from, and says "Locked, Chest" without a key. Measured over 310
  uses and played by scripts, not as a guest. [Why](docs/devlog/2027-01-01-object-reach.md).
- **Walks that the game dropped, 2027-01-01:** orders now start from where the game has the character. Stalls went from 6 in 922 test walks to
  none in 1970. Not tried as a guest, nor by the owner. [Why](docs/devlog/2027-01-01-orders-the-host-drops.md).
- **Play felt sluggish** to the owner (2026-12-31). [Measured](docs/answer-times.md): our own waits. They are out of the menus, the bag, the
  weapon swap and the blow; long walks go on without stopping. Played by scripts.
- **Tried and parked:** the game's own quick cast and click, on the branch `native-click`. [Why ours stay](docs/native-click-trial.md).
- **Inherited, not verified by us:** doing quests, trading with a player, and everything over TCP/IP. The controller can scan, but cannot act on
  what it scanned.
- **One ear:** the sounds don't serve it yet. Left and right are carried by pan alone.
- **After a game patch** walking and combat can be off until their fingerprints are renewed; the title screen says what is.
- **Installed in the owner's game (2027-01-01):** cfa6ac30. Backups: `d2r-access-backup` in their user folder.
