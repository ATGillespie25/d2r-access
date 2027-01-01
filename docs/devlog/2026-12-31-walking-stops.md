# The stops on the way, and the circle

2026-12-31. The character halted several times on a long walk, and before an enemy behind something it walked round a lap of one second till a time ran out. An assistant planned and built the cures from logs; the owner approved the plan. Nobody has heard either.

## Measured first

Test mode now logs each walk order with its reason and where the game's own path ends. It showed that the game often ends its path a cell from the one asked for, that a walk stood whenever an order was over before the next was allowed, and that in every play that circled the same order came to the same short end again and again.

## The stops

A character that went and then stands is ordered at once. Having gone means standing on another cell than the one ordered from: in the camp the game took a first step back, and counting that as gone gave two orders in 35 ms and read as a loop. The interval stays for one that is running, and the longer wait for one that never set out, so a pinned character gets no order at every update. S keeps its old interval: nobody measured it, and its own test holds it to that.

## The circle

The same order ending short on the same cell twice in one walk, with the way no shorter, counts as blocked, and the walk then does what it did before: plans again or says out of reach.

## Turned down

- A shorter interval: still a time.
- A whole look in every update: looking was not the cause.
- Giving up at the first short end: a corner does that and goes on.

## Left

What shuts the way in the Blood Moor is not known: the cells on the line read as open. A circle whose orders are all reached is still ended by time.

A new plan after "Blocked, going round" got its first order about 200 ms later, since a standing character gives no reason to look. Now the plan itself is one,
and the order comes in the next update. Measured with `measure/16-step-off`, not played by the owner.
