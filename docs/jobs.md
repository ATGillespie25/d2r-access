# Jobs

What we do next, in order, and what waits for the owner. One line or two for each, with the reasons behind the links. A finished job leaves this page. Bugs are described in [bugs](live-bugs.md) and only linked here.

## Being done

Nothing.

## Next

1. **The rest of the timers.** [The list of them](time-limits.md).
   - The voice: how long the queue waits before it takes the screen reader for silent. To be measured with NVDA itself: `BegunMs` 250
     and `SpeakingPollMs` 100. The 300 ms that test mode calls settled could shrink too.
   - What wasn't measured because nothing refused: the skills in the hands, chests, stairs, selling, dropping, gold.
   - Walking, last: "can't read the world", a walk that gets nowhere, who stands in the way.
2. **The [checks worth a script](background/checks-to-write.md),** from the top. Assistants do these, not the owner.

## Later

- **A debug menu** in a separate sandbox game, for fun: the set-ups of the check scripts behind a menu. Never in the owner's own game.
- **One-ear audio.** Left and right still rest on pan alone.
- **The rest of the [architecture rework](architecture-review.md#the-order-of-work).**
- **Our own packaging,** before any release: upstream's script and installer are gone. First decide whether to have an installer at all, and check that we may redistribute D2RLoader.
- **Playing as a guest,** with a friend: everything over TCP/IP is untried by us.

## Waiting for the owner

- Merging `fork-foundation` into `main`.
- After they have fought with S and B: whether being shut in needs [a sound](devlog/2026-12-31-s-when-ringed.md#turned-down), and whether packs need [a priority](devlog/2026-12-31-packs.md#what-the-owner-decided) by what an enemy can do.
- A look at decisions 73 to 101, what 102 says of a shop's question, and the lines for packs (110 to 112), in the [speech design](speech-design.md), which assistants made. They stand until they are turned down.
- When a bed or a casket stays shut because its roll gave nothing ([bug](live-bugs.md)): say so and let them press again, which the assistant recommends, or have F go on until it opens.
- Four small questions, whenever they come up in play:
  - In the stash, do you miss being told that a cube can be used beside the tab?
  - When you can't wear something, does the character's own voice get in the way of "Cannot equip"?
  - With an item in hand, is it clear from "In hand" and the cells after it what you hold and where it will land?
  - With the controller, would it help to hear items named as its target passes them?
