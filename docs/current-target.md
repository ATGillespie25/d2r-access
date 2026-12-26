# The current target

There is one thing chosen at a time, whatever key chose it: an enemy, an item, an object, a
townsperson, a way out, a friend, a place. The logic is `src/current_target.*` (pure,
`tests/current_target_tests.cpp`); `src/target_service.*` holds the instance, speaks the losses and
writes the `[target]` log lines. UI thread only. Not tried in the game yet.

## Who sets it, who reads it

- **Set by** the scanner, Tab, full stop and comma, the brackets, a level's onward way of a detour,
  and, for lack of a target, by A, W, a quick cast and D, which then name the nearest thing they took.
- **Read by** Shift+Home, D, A and W, a quick cast, Teleport's own key, Home, and the scanner and
  Tab, which page on from it. The beacon is offered what the player pointed at, not what a key took
  by itself, and keeps its own lock ([beacon](beacon.md)).
- **A walk, a use and a retreat** copy it as they set out: choosing something else on the way does
  not turn them. A held attack does follow the target from enemy to enemy; an item looked at
  meanwhile leaves the attack alone.

## How long it lasts

There is no time limit. Out of sight it stays at its last known place.

- **Dead**: the game's own dead units, by id. "Fallen is dead."
- **Missing**: not there on three looks in a row from within 15 subtiles, or for an enemy from where
  it would be on screen; a key that acts on it settles it with one look. "Target lost: Small Charm."
  Places and ways out never go missing. A friend is never gone, only "out of reach" until found again.
- **Never replaced in silence**: the next key that acts on it, or Home, says what became of it and
  lets it go. Tab, the scanner and the lists just go on to the next choice.
- An object, item or townsperson read again under a new unit id is the same one; an enemy is not,
  and neither is a look-alike that was read beside it. Whether an enemy keeps its id when its room is
  loaded again is not measured: the log says `an enemy of that name is there under a new id`.
- **Another level** clears it, except a friend. **Another game** clears it.
- **Done with it**: used, picked up, taken, crossed or reached. Walking up to an enemy, a friend or
  a thing not used does not clear it.
- **End** with nothing under way lets go of it: "Target cleared".

## What D does with it

D acts on the target and on nothing else, however far it is on the level. Items, objects,
townspeople, corpses and ways out that are units are walked up to and used. An area border is
crossed. An enemy, a friend, an unexplored area or a place on the map is walked up to: "Walking to
Fallen". The game is never told to use an enemy or a living player (`CurrentTarget::Usable`). Only with no
target does D take the nearest usable thing on screen, within 20 steps, and name it.

Past a [teleport pad](keyboard-play.md) D walks to the pad; D there uses the pad, and D again goes
on. A pad reached by H, and the way out reached by Ctrl+R, take the place of an older target, so D
takes them and does not go back to it.

## Which enemy an attack means

`CurrentTarget::Attack`, the same for A, W, a skill that needs an enemy, and a
[quick cast](skill-hotkeys.md#quick-cast):

- Going down, the key takes the enemy chosen when it is on screen, without a word. Else it takes the
  nearest on screen, makes it the target and names it. With only the chosen one left, off the
  screen: "Fallen is out of reach".
- Held, it stays on its enemy. One that leaves the screen is not swapped for a nearer one: it is said
  once to be out of reach and struck again when it returns.
- When it dies the death is said, and Ctrl+S `after-kill-nearest` decides the rest. On (as it
  starts): "Fallen is dead. Zombie", and on to the nearest on screen. Off: the attack stops until the
  key goes down again. A press that finds its target already dead follows the same setting.

A held ranged attack stands its ground. Ctrl+S `keep-distance` (off as it starts) makes it back away
from enemies within 9 subtiles and shoot from there, which was always so before 2026-12-25. Both are
in the group Enemies and NPCs and saved in `settings.txt` under these keys.

A kill quest's boss is listed by the scanner as a place ([quest bosses](quest-bosses.md)); an attack
or D takes its live unit once that is loaded.
