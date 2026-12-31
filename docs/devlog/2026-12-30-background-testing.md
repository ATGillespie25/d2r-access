# Testing behind the owner's windows

2026-12-30. How to use it is in [testing](../testing.md); what the game does there is in [engine facts](../engine-facts.md#running-behind-other-windows).

## The trouble

The second live run of the day held the owner's computer for an hour: the game had to be in front and real keys were sent to it. The owner asked us to do
our best to avoid that. We first answered with a time limit. They turned it down: a tester watching a clock skips things, and testing in the background
removes the need.

## What we chose

- **A test mode inside the mod,** switched on for one run by the runner. In normal play it opens nothing.
- **Commands by name,** not fake keys, wherever a test isn't about the keys. The owner found injecting keys hacky; this leaves it for typing and the game's own menus.
- **No real click or key press at all.** The owner's condition is that nothing clicks outside the game's window.
- **The game may move the pointer.** It does so when the bag opens. We planned a hook to stop it; the owner didn't mind, so there is none.
- **A character and a save folder of its own,** with a guard process that puts everything back even if the runner is killed.

## What we turned down

- **A second Windows session:** only one can be active at a time.
- **A virtual machine:** much setup, and the game may refuse to run there. A hidden desktop is the first thing to try if this way fails.
- **Hiding the game's window:** the owner doesn't mind it.

## What would change our minds

- The owner's typing elsewhere reaching the game.
- The game ignoring its own mouse events while it is behind, which would leave menus untested.
