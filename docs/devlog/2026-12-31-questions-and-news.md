# Questions without a clock, and news that goes by facts

2026-12-31, by an assistant, under the owner's rule of 2026-12-30: no arbitrary time limits. Tried in test games, not heard by the owner.

## Questions

Shift+O and the tutorial's question gave three seconds for the second press. Now the question stands until something else happens.

Without a clock a second press can come minutes later, when the player has forgotten the first, and forgotten ground can't be brought back. So Shift+O's question ends on
everything that shows the player is doing something else: a key, the mouse, a pad, another area, a window, death, another program. Where it can't be told, it ends, which costs
one more press. Left out are the keys that only speak to the screen reader, for hearing the question again or hushing it must not withdraw it.

- **The end is silent,** and only the log has it. It comes with a key that has its own answer, and a second line would talk over that.
- **A fault found on the way:** the loader repeats the press of a key that is held, so holding Shift+O answered its own question. A repeat counts no more.
- **Turned down: asking the loader's list which keys are the mod's.** The keyboard itself is looked at, so a key of the game ends the question too.
- **Leaving the game's window takes back the tutorial's first press,** since Alt+Tab never reaches the question as a key.

## News

The [list](../time-limits.md) named a wait for each kind of news. Each was there to tell two things apart, and the game shows the difference in all but one case.

- **Loot** against what lay there already: two seconds after arriving nothing counted, and a pile waited 0.3 to 1 s for its rest. The game has a mode for an item that falls. What fell is loot, and a pile is whole once what fell with
  it has landed. In a test game a rune fell for 0.65 s, a dozen looks or more, and was named in the look that found it landed. The exception is a menu: nothing is looked at behind it, so what is new on the floor afterwards counts as well.
- **The place of death** and its corpse: five seconds between them. Now the next new corpse is the death's. A corpse that turns up while the player lives and no death waits is the one in town.
- **The eclipse** against the server's repeat of it: ten seconds after an act loaded. Now a rise counts once the act was seen light in play
  with the quest not begun, and once a game, since the sun goes out only once. In a test game the repeat came within the loading screen, and a real fall about 10 s
  after the Lost City was reached: the old wait was as long, and could have missed one had Act II been entered there.
- **A level gained** against the level joined with: three seconds. Now the level counts from when the loading screen is gone and level and experience agree.
- **Buildings and stairs** were named again after 15 s. Now it takes having been off their screen. Who stands at the door for a minute hears nothing, since nothing changed.
- **Rooms and places on a threshold** had to hold for 0.4 s in the first second. Now the spot decides: near the last change only standing counts.

Kept: `PointsMs`, for no message tells that a level's points are all there.
