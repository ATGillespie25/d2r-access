# Architecture review

Planned, not begun. It comes after the redesign works in real play ([status](../STATUS.md)), so that it judges what we
know the game does and not what we suppose.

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

A list of parts to keep, hand to the game, merge or delete, agreed with the owner before any rework. Then the rework in
steps that each leave the mod playable, and `architecture.md` rewritten to match.
