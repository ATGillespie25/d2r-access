# The current target

There is one thing chosen at a time, whatever key chose it: an enemy, an item, an object, a
townsperson, a way out, a friend, a place. The logic is `src/current_target.*` (pure,
`tests/current_target_tests.cpp`); `src/target_service.*` holds the instance, speaks the losses and
writes the `[target]` log lines. UI thread only. Not tried in the game yet.

## Who sets it, who reads it

- **Set by** the scanner, the jump keys, a level's onward way of a detour, and, for lack of a target,
  by A, W, a quick cast and F, which then name the nearest thing they took.
- **Read by** Shift+Home, F, A and W, a quick cast, Teleport's own key, Home, and the scanner and
  the jump keys, which go on from it. The beacon is offered what the player pointed at, not what a key took
  by itself, and keeps its own lock ([beacon](beacon.md)).
- **A walk, a use and a retreat** copy it as they set out: choosing something else on the way does
  not turn them. A held attack does follow the target from enemy to enemy; an item looked at
  meanwhile leaves the attack alone.

## The jump keys

Tab names enemies, H unexplored ground, J loot, K objects, L ways out, semicolon players and apostrophe
townspeople ([keys](keyboard-keys.md)). A press makes the next one the target and says it, or says that there is none
and leaves the target as it was. The character never moves for it. `src/jump.*` is the pure part
(`tests/jump_tests.cpp`), `src/jump_service.*` gathers the things and speaks.

- **The order** is made afresh at each press, nearest first. A press goes on to the nearest thing not heard yet, so two that
  change places are each heard once. Shift goes back over what was heard. What is gone is passed over, both ways.
- **The ends** are said: past the last "Start" and the nearest, back past the first "End" and the farthest. A thing that is
  alone says "Start" at every press after the first.
- **After 10 seconds**, on another kind or in another level, the next press starts at the nearest, whichever way it goes. What
  another key chose less than 10 seconds ago counts as heard: Tab after an attack names the next enemy.
- **Enemies** are those on screen, as the attack keys have them. **All others** are what the scanner knows of the whole
  level, plus what is on screen and can be walked to. Something near the player that is no longer there is left out at once;
  the scanner waits out three looks. Doorways are the scanner's alone.
- **Loot** leaves out what the audible loot filter keeps quiet, while that is on.
- **Objects** include bodies, and the Chaos Sanctuary's seals: "Seal 3" while shut, "Opened, Seal 3" after
  ([seals](quest-objects.md#chaos-sanctuary-seals)).
- **Unexplored ground** goes by rooms away, not by distance, as a sighted player reads the automap; then come rooms past
  teleport pads, then those through a neighbouring area ([detours](detours.md)). A room a walk gave up on is left out until
  the level is entered again. Walking to one ends inside it, "Unexplored ground reached".

## How long it lasts

There is no time limit. Out of sight it stays at its last known place.

- **Dead**: the game's own dead units, by id. "Fallen is dead."
- **Missing**: not there on three looks in a row from within 15 subtiles, or for an enemy from where
  it would be on screen; a key that acts on it settles it with one look. "Target lost: Small Charm."
  Places and ways out never go missing. A friend is never gone, only "out of reach" until found again.
- **Never replaced in silence**: the next key that acts on it, or Home, says what became of it and
  lets it go. The jump keys and the scanner just go on to the next choice.
- An object, item or townsperson read again under a new unit id is the same one; an enemy is not,
  and neither is a look-alike that was read beside it. Whether an enemy keeps its id when its room is
  loaded again is not measured: the log says `an enemy of that name is there under a new id`.
- **Another level** clears it, except a friend. **Another game** clears it.
- **Done with it**: used, picked up, taken, crossed or reached. Walking up to an enemy, a friend or
  a thing not used does not clear it.
- **End** with nothing under way lets go of it: "Target cleared".

## What F does with it

F acts on the target and on nothing else, however far it is on the level (`CurrentTarget::ForUse`, `src/act_service.*`).
Items, objects, townspeople, corpses and ways out that are units are walked up to and used. An area border is
crossed. A friend or a place on the map is walked up to. Unexplored ground is walked into. The game is never told
to use an enemy or a living player (`CurrentTarget::Usable`). Only with no target does F take the nearest usable
thing on screen, within 20 steps, and name it.

**An enemy is struck once** with the left-hand skill (`CombatService::Strike`). Off the screen it is walked to first, then
walked up to as the held key does. The order is given when the character is free, since one given in the middle of a
blow is lost, and it is given up after 8 seconds. It never backs away first, whatever `keep-distance` says. A skill that
is no attack is cast once, as the held key casts it. Shift+F gives the game's stand-still order instead: no walking, and an
enemy off the screen is out of reach. For anything but an enemy Shift+F is F.

Past a [teleport pad](keyboard-play.md) F walks to the pad; F there uses the pad, and F again goes
on. A pad reached on the way, and the way out reached by Ctrl+R, take the place of an older target, so F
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
or F takes its live unit once that is loaded.
