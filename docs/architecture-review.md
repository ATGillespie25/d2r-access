# Architecture review

Begun 2026-12-29. It was to wait for real play, but the owner can't play for a while, so it judges from the logs of the
assistant's sessions instead.

## Why

On 2026-12-26 the owner saw that long waits in our code came from rebuilding what the game already does. The notes bore it
out: F and the skill keys send the command below the game's own click, and `skill_press` with `hand_restore` copies its
quick cast, which had already been seen working. Fixes were being made to the copy without asking why there was one.

## The question for each part

**Does the game do this already, and can we hand it over?** We keep what a sighted player gets from the screen and we must
say, and what the game has no form of. Everything else needs a reason, written next to it.

## What to look at

- **Acting:** walking up, repeating blows, swapping hands, the lockout at portals. The
  [trial](native-click-trial.md) kept ours for now. Open: our walk, then the game's click once in reach.
- **Walking:** the game finds its own way over short stretches. Our routes may only be needed beyond that.
- **Outcomes:** `act_watch` infers from the world what became of an order. Does the game tell anywhere, by a message, a
  sound or a refusal spoken by the character?
- **Waits:** every named time in the code. Each is measured, or marked as a guess, or gone.
- **Reading the game:** the SDK's own text and focus calls could replace some fingerprinted reads. First check whether its
  focus follows the controller.
- **Inherited claims:** facts in `engine-facts.md` and CLAUDE.md that rest on one log line or an inference. The speech
  timing was one.
- **Upstream's features we don't play by:** the radar, wall sounds and beacon. Keep, shrink or remove.
- **Size and ownership:** files over 1,000 lines (`native_entities`, `beacon_service`, `vitals_service`,
  `tutorial_service`), and state with more than one owner.

## What comes out of it

A list of parts to keep, hand to the game, merge or delete, which the owner has left to us (2026-12-29). Then the rework in
steps that each leave the mod playable, and `architecture.md` rewritten to match.

## Verdicts, 2026-12-29

From three reviews of the code and the logs of the assistant's sessions. Nothing here was heard by a player.

**Handed to the game:** melee reach, by its own rule (`AttackReach`), and which panels are open, with messages as the fallback.

**Kept, with the reason:**

- Our walk and our order at its end. In reach the game's click sends the same command, and none of the 257 outcomes in the log was a failure it would cure.
- Repeating blows: the game repeats only for its own mouse and pad. The lockout at ways out: 3 s matches the server's own 75 frames for portals.
- Our focus and widget reading: the SDK can't say which widget is focused or list children.
- The speech thread, queue and priorities, the keyboard cursor, Ctrl+R and S, and the automatic keeping of distance, a setting the owner wanted, off by default.
- The cues for enemies, corpses and loot, as the base for one-ear cues. The spoken route, on request only.
- The hook for sliding along walls with the stick, until a session with a controller can judge it.

**Merged, so that each has one owner:**

- Four walkers into one, for walks, fights and W. S keeps its own, since it follows a line and not a thing.
- Two clocks for "the cast is over", two waiting orders, two readings of the character's body, and what became of a Teleport into `act_watch`.
- Thirteen guards against saying a thing twice into one that knows panel, widget and row. Four describers of a control into one. Titles and questions into one.
- The fingerprint checks into `LayoutCheck`, over whole functions. The game session into one owner, and the plugin's lists of services into one table.

**Deleted:** the radar with wall sounds and frontier, the beacon's sound and turn prompts, the footstep filter, the room loops for exploring, dead code
and probes, the launcher's self-update and upstream's release scripts. `radar_grid` and the collision types stay for the routes.

**New:** what a game patch has switched off is said once at the title, and a key for it answers. An arrow held into a wall says "Blocked" once.

## The order of work

Each step leaves the mod playable and passes every test.

1. The bugs from live play, then a live session. Done 2026-12-29.
2. Untangle, then delete the radar, the beacon, the footsteps and the room loops. Done 2026-12-29.
3. One owner of the game session, then the table of services. Done 2026-12-29.
4. Done 2026-12-29. Acting: one body reading, outcomes that outlive a walk, one owner of walking, one walk, reach, one cast clock, one waiting order.
5. Reading: "off" said aloud, fingerprints, one owner of titles, of places and of describing a control, the game's open panels.
6. Splitting the large files, dead code, the launcher, and the docs, with `architecture.md` last.

A live session follows 2, 4 and 5. Two things wait for a controller: deleting the reading of focus by geometry, and the stick on stairs.
