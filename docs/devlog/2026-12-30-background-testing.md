# Testing behind the owner's windows

2026-12-30. How to use it is in [testing](../testing.md#in-the-background); what the game does there is in [engine facts](../engine-facts.md#running-behind-other-windows).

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

## The first try

It reached the main menu, and a click on a button landed, but not a level. Two of its lessons cost us most:

- **The game runs at about 7 updates a second while the display is off,** which it was, since the owner was away. That is when tests are most likely to run, so nothing in
  test mode may count on 60. Entering a level takes a double click, and ours was too slow for it.
- **The runner lost lines,** and we took one for a silence of the mod. A test tool that drops speech invents bugs, so each line is now printed exactly once.

The second try, the same evening and still with the display off, entered a level, opened the stash and moved through its lists, and put everything back. The owner
then said not to worry about asking for such runs.

## The front window

With the owner at the computer, two things took their focus: console windows of our tests, and once the game itself as it started. The owner suggested a second desktop.
Task View's desktops share one front window, but a desktop object of the runner's own doesn't, and the game ran there at the first try. So that is the default now. The
cost is that the owner can't look in with Alt+Tab. The other way, behind the owner's windows, stays as an option with its own guards.

## What we turned down

- **A second Windows session:** only one can be active at a time.
- **A virtual machine:** much setup, and the game may refuse to run there. A desktop of its own turned out to be enough.
- **Hiding the game's window:** the owner doesn't mind it.

## What would change our minds

- The owner's typing elsewhere reaching the game.
- The game ignoring its own mouse events while it is behind, which would leave menus untested.
