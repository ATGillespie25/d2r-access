# Situations for the check scripts

2026-12-31. The owner asked what the testing was for and whether situations could be built, "a savestate" for tests,
with a debug menu for fun later. This is the first stage: a script states its situation with `given` and starts in it.
The menu is not built; the set-ups know nothing of scripts, so that it can use them.

What was turned down, and why.

- A savestate. The game has none, and copying a running game's memory is not a thing we will do. A prepared character
  copied in anew, the same map, and set-ups made on top come near it.
- `createItem` for items on the ground, which would have put them where we like. It ended the game.
- Toggles of the loader (`freeze`, `god`) to hold a fight still. The loader saves them in a folder the owner's games
  share. A monster with the AI name `Idle` stands still instead.
- `revealmap` for explored ground: it switches the game's discovery off, so that a check would prove nothing.
- Waiting a number of seconds for a set-up, or for speech. A set-up is judged by what the mod reads, counted in turns
  of the game and updates of the mod.
- A set-up that does the act under test. It makes the world before it: an item on the ground, never one in the bag for
  a check of picking up.

A set-up that doesn't come about is told as "not run", not as FAILED, so that a broken set-up doesn't pass for a fault
of the mod.

Nobody has heard any of this. The scripts read the mod's log, which shows what was given to speech, not what was heard.
