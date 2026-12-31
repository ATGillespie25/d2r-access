# The death's words come in two parts, 2026-12-31

The assistant that coordinated the day's work proposed this, and the one that built it kept it. The owner has not seen it. Scripts have played it, nobody has heard it. The rule is in the
[speech design](../speech-design.md), 2.9 and decision 84; what the game does is in [engine facts](../engine-facts.md#dying).

## What was wrong

"You have died. Press ESC to continue." was said as the character began to fall. The game takes Escape only once it lies dead, about a second later. Whoever pressed at once heard nothing and had to
press again: the words had asked for a key that did nothing. The same goes for "Continue", which was named during the fall. A click on it is lost as well, tried 3 times.

## What we did

The death is told at once, for that is the news. What asks for a key waits until the character lies dead, and the cursor comes to the button only then. The game's own mode of the character
decides, not a second counted by us. Where that mode can't be read, all is said at once as before: words that come too early are better than words that never come.

## Turned down

- **Keeping an early Escape and pressing it for the player** as the fall ends. The player would hear nothing for up to a second, and a key we press later than the player did can land in something else.
- **Saying nothing until the fall is over.** One line instead of two, but the player would hear of their death a second late.

## What would change our minds

A gap between the two parts that sounds like a stall. Then the wording could change, but not the order.
