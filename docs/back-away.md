# W and S: toward and away

What the two held walking keys do and how S chooses its way. The rules are the owner's, in
[the target design](target-design.md#building-the-keys); this file holds what that leaves open. The code is
`steer_service.*` (the game), `back_away.*` (S's choice, pure), `away_course.*` (which enemies count and what is said, from
look to look, pure), `steer_hold.*` (what is kept from one update to the next, pure) and `steer_keys.*` (the order the keys
were pressed in, pure). Proved by simulated chases in `tests/back_away_tests.cpp` and `tests/away_ring_tests.cpp`, and by
sequences of keys in `tests/steer_hold_tests.cpp`. The checks `51-ringed`, `52-gap` and `53-ringed-by-fallen` play being
ringed in the game. The owner has played none of it.

## Holding

- Of W, S and the arrows **the last pressed wins**; when it comes up, the one pressed before it that is still held
  resumes, without being announced again. An arrow added to one already held counts as pressed. Two opposite arrows
  ask for nothing.
- F, Shift+Home, a held attack or Ctrl+R pressed meanwhile has the character until it is done; then a W, S or arrow still
  held resumes. For F, done means that what came of it was said. S and an arrow wait a second for that at most, because a
  portal may take five to be refused; W waits. Pressed afresh, each takes over at once, and nothing is said of the other's
  order. Only a held attack outlasts an arrow: W and S cut it short, an arrow waits for it.
- An attack that was cut short by W or S goes on once neither of them nor an arrow is held and nothing else is under way,
  if its key is still held.
- End, a menu, a line of chat or another window ends the hold and stops the character: the key does nothing more until it
  is pressed again. So does another area for W, whose target stayed behind: only the area's name is heard. S goes on. An
  arrow goes on after a menu too, if it was held before; one first pressed there does nothing until it is pressed again.
- Death ends the hold too, and nothing more is said: the death screen is read instead.
- **A cast is waited for** ([skill keys](skill-hotkeys.md#where-a-cast-goes)): W and S go on when it is over. Pressed during a held fight, they end it, and the character goes when the cast under way is over.
- Shift with either key is the same key. It is down whenever a skill is cast in place.
- A device without keys holds them with `KeyboardService::Hold(Play::Command::Away, true)` and lets go with `false`.
  `access-actions toward` and `away` hold them for 2 seconds. The log's lines begin with `[steer]`.

## When the character can't act

The game drops an order to walk given in the middle of a blow or a cast, in hit recovery, while blocking or when knocked
back (`GroundItemLayout::Busy`; for the last three this is inferred). The mode is read every update. While it lasts, no
order is given and no time counts against the ground; in the update that ends it the way is looked for and the order
given. Where the character is seen to stand though it has a way, the order is given again as soon as orders may be, which
at a look every 200 ms is 0.4 seconds. Only ground refused to a character free to act is shut to later walks.
The same holds for every other walk the mod gives orders for: Shift+Home, F's, a retreat and the walk up to an enemy
(`SteerService::Take` tells them the mode).

## W

It walks by the same walk as Shift+Home and F (`MovementService::Leg`), over the remembered map too, but takes, opens and crosses nothing.

- **Where it stops:** 3 subtiles from a thing plus half its footprint, an enemy included; at an area border short of the
  crossing; inside the room for unexplored ground. A place reached is done with, as after a walk.
- **After arriving**, an enemy or friend that gets more than 2 subtiles farther away is followed, silently.
- **Another target chosen while W is held** is walked to from then on.
- Past a teleport pad it walks to the pad and says so. F uses it.
- It says the name, unless a key has just said it, then one outcome: "Arrived", "Blocked", "No known way", "Dead",
  "Gone" or "Out of reach", each with the name, or "No target" alone.

## S

**What it gets away from.** The enemies on screen within 20 subtiles that can reach or see the player; if there is none,
all on screen that can. One that counted goes on counting to 24, so none flickers in and out at the edge. Off the screen
it counts for 3 more seconds, so the run doesn't end at the edge of the screen. An enemy that neither moves nor shoots, such
as a barricade, doesn't count. With no enemy on screen it backs away from the target. When it has shaken off
its enemies it says "No enemies" and stops, unless the target is an enemy left behind: then it goes on away from that.
A look at which the game's units can't be read says nothing about enemies: the character runs on, and after 2 seconds of
that it stops and says "Mod: can't read the world".

**What it does** is the first of these that gives an answer, looked at anew every time:

1. **An ordinary way out:** one that comes nearer to no enemy. It says the direction.
2. **A gap** between the enemies: it runs through and says nothing.
3. **Whom to cut through,** when there is no gap: it stops and says "Surrounded, Fallen", or "Blocked, Fallen" when the
   enemies are on one side and walls on the others. The next Tab picks that one.
4. **"Blocked"**, when there is no way out even without the enemies.

**Where an ordinary way may go.** Cells on screen, read, of this area, that the body fits on and that can be walked to
without coming nearer to any of those enemies. Nearer means by the straight line, and also on foot unless the enemy would
see the player there. So a corridor that turns back beside itself can be followed. A way may pass an enemy 1 subtile
nearer than now, because cells are whole; it never ends nearer. A dead end still wins over a gap while it is such a way:
it is run to its end.

**A gap** is a way that keeps 2 subtiles from each enemy, plus a quarter of the way run to get there, since the flanks
close in meanwhile. Once running through, only the body's fit counts. Nothing is ruled out for an enemy that is no nearer
than it already is, or one at arm's length would pin the search, and one with no way on foot to the player, across a river,
shuts nothing. It ends farther from all of them or outside them all. It is not run into a pocket: if any floor leads off
the screen, the place has to lead on off it too. A wide gap beats a narrow one. If it shuts on the way, the character stops
and it is looked at again.

**Whom to cut through** is the first enemy on the cheapest way out. Each enemy on that way costs as much as 12 subtiles of
walking, three times that for a champion, unique or boss, and less the more it is hurt. The one named stays until it is
dead, gone, no longer in the way, or another is better by half a plain enemy. As enemies close in on each other, one steps
in front of another, and then the one in front is the one in the way. A way through counts the ground an enemy stands on as passable, and a cell beside it,
for the game's stamp of it can sit a cell off; without that, Fallen all round were told "Blocked" (played by scripts, 2026-12-31). In 7 of 60 simulated rings that closed at speed this
changed the choice more than twice.

**Which place it takes** (for an ordinary way and a gap). Up to 24 subtiles away, the one that scores best:

- How much farther off the enemies are from there. The nearer an enemy the more it weighs. An enemy that is the current
  target has two thirds of the whole weight, however many others there are.
- Less for a longer way, and for a place near a wall, and for a narrow gap.
- Much less for a place from which one would have to come back toward the enemies: a dead end, a corner. It is
  still better than standing still, so a dead end with no other way is run to its end.
- Less for a place whose way on leads to ground not seen yet (below).
- Less for a turn away from the way being taken. That, and keeping the chosen place until another is clearly
  better, is what keeps it from wavering between two that are alike.

**Ground seen** is what has been on the player's screen this game, rooms friends had on theirs, and rooms stood in during
earlier games ([seen ground](exploration.md#ground-seen)). It is a preference and never a limit: S goes over unseen ground
like any other, and if nothing seen leads on, nothing changes. In open ground it moves the choice little, since ground seen
can usually be reached from anywhere without coming nearer to anyone; it tells most between two ways that split, as at a
junction of passages.

**What it says.**

- The direction of the first 8 subtiles of an ordinary way. Again only when it has turned well past the half way to the
  next word, for two looks in a row and at least a second after the last.
- Nothing for a gap, nor for its turns: the character is heard running, and there is nothing to do about it. Beyond it, an
  ordinary way says the next change.
- "Surrounded, Fallen" or "Blocked, Fallen", with an elite's rank: "Surrounded, Unique, Bishibosh". Said at once when the
  key is pressed so; later at the first further look that still finds no way with the character come to a halt, so that a
  gap which opens and shuts is not announced. Again for an enemy of another name, or when the one named is dead and S is
  still shut in. When another Fallen steps into the way nothing is said, and the offer to Tab passes to it.
- These two, and "Blocked", are said again only after getting 5 subtiles away from where it was said. After
  "Surrounded" or "Blocked" the next way is said, whichever it is.

It goes on looking while S is held. A blow or a held attack has the character until it is done; if a way is open then, S
goes on by itself.

**Tab.** "Surrounded, Fallen" and "Blocked, Fallen" offer that enemy to the next plain Tab, which names it in full; the
Tab after it goes to the nearest not yet heard. The offer lapses when that enemy is gone, another target is chosen,
Shift+Tab or Ctrl+Tab is pressed, the player is 5 subtiles away, S finds a way or the area changes. Letting go of S does
not end it. `JumpService` holds it.

Ground the game refuses is shut to later walks for a minute, but not where somebody who walks stood in the way: S looks
again.

It looks every 200 ms. In the tests, with 30 enemies, a look takes about 1 ms on open ground and under 2 ms ringed, and it
gives orders no faster than a walk does.

`SteerService::AwayWay` gives the way S would go, for a Teleport while S is held. Where S has no ordinary way, through a
gap or to an enemy in the way included, it is the clearest direction straight over the enemies and walls.

The setting `keep-distance` is older and separate: a held ranged attack that falls back by itself
([current target](current-target.md#which-enemy-an-attack-means)). It keeps a view of its enemy and stays in range, which S
does not, so it does not use this.

## To tune by ear

All in `BackAway::Settings`, `Watch` and `Course`; none is measured.

- `fit` and `closing`: how much room a gap needs. Raise `closing` if S runs into gaps that shut on it.
- `roomy` and `narrowCost`: how it weighs a narrow gap against a wide one.
- `cutPrice` and `cutChange`: which enemy is named, and how readily another takes its place.
- `unseenCost`: how much it shuns ground not seen.

- `change` and `turnCost`: raise them if it turns too readily, lower them if it holds on to a poor way.
- `targetShare`: how far a targeted boss outweighs its minions.
- `pocketCost`: how much it shuns dead ends.
- `leg`: how far ahead it looks for a place.
- `CorneredAgain`, `SayAgainMs` and `Turned`: how often it speaks.
- `RememberMs`: how long it runs on from what left the screen.
