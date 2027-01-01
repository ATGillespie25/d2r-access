# The current target

There is one thing chosen at a time, whatever key chose it: an enemy, an item, an object, a
townsperson, a way out, a friend, a place. The logic is `src/current_target.*` (pure,
`tests/current_target_tests.cpp`); `src/target_service.*` holds the instance, speaks the losses and
writes the `[target]` log lines. UI thread only.

## Who sets it, who reads it

- **Set by** the scanner, the jump keys, a level's onward way of a detour, and, for lack of a target,
  by B for [a pack](#packs), by the skill keys, a quick cast and F, which then name the nearest thing they took. An attack that picks its own
  enemy takes the place of an enemy or of none; an item, a way out or a friend stays the target, so a held W walks on
  to it.
- **Read by** Shift+Home, F, the skill keys, W, S, a quick cast, Home, [the spoken route](route-description.md), and
  the scanner and the jump keys, which go on from it.
- **A walk, a use and a retreat** copy it as they set out: choosing something else on the way does
  not turn them. A walk to a pack's aim goes on to the next aim if that one dies. A held attack does follow the target from enemy to enemy; an item looked at
  meanwhile leaves the attack alone.

## Packs

B chooses enemies that stand together: the next pack, Shift+B the one before, Ctrl+B the nearest by its nearest member. One of them is the target, as with any
choice, but **a pack is the one exception to keeping the target**: when that one dies, is lost or goes out of reach, the next of the pack takes its place, and so
do Shift+Home, F, W, S and the skill keys. Any other choice ends the pack. `src/pack.*` is the pure part (`tests/pack_tests.cpp`), `src/pack_service.*` holds the
chosen pack; log lines `[pack]`.

- **Who stands together:** within 8 subtiles of one another with a clear line, from one to the next. Who can be neither reached nor seen is left out, as is an
  immobile one that does not shoot, but never a boss. Packs of two or more come before lone monsters, each by its nearest member.
- **Who joins later:** one that comes into sight and stands that near a living member. One seen standing apart at the press joins only once it has come over, 3 subtiles or more from where it stood, so a pack that stands still stays another. A member off the screen
  stays one, and one raised again is one again.
- **The aim of B** is the boss: a true boss or superunique, then a unique, then a champion. Else it is the one with the most of the others within 6 subtiles. It
  is kept while it lives and can be reached, unless a boss of a higher rank joins. The order is `Pack::BossRank`, where a rule for one kind of enemy would go.
- **The aim of Ctrl+B** is the nearest by way. It turns to another only between orders, for a gain of 3 subtiles, and never from one a blow reaches.
- **A skill over an area**, Blizzard say ([skill keys](skill-hotkeys.md#where-a-cast-goes)), is cast where it covers the most of them.
- **A held attack** goes on through the pack and stops at its end. Which monster follows is not said, nor does F or a walk name the one it sets out for, nor are members' deaths, but a boss's is. A pack of one is
  told as any monster.

## The jump keys

Tab names enemies, H unexplored ground, J loot, K objects, L ways out, semicolon players and apostrophe
townspeople ([keys](keyboard-keys.md)). A press makes the next one the target and says it, or says that there is none
and leaves the target as it was. A key held down steps once. The character never moves for it. `src/jump.*` is the pure part
(`tests/jump_tests.cpp`), `src/jump_service.*` gathers the things and speaks.

After S has said whom to cut through, the next plain Tab names that enemy first, once ([W and S](back-away.md)).

- **The order** is made afresh at each press, nearest first. A press goes on to the nearest thing not heard yet, so two that
  change places are each heard once. Shift goes back over what was heard. What is gone is passed over, both ways.
- **Ctrl with a jump key** starts at the nearest at once, wherever the pass was, and says it again even when it is the target
  already. The next plain press goes on outward from it. For H the nearest is the first by its own order, below.
- **The ends** go round: past the last comes the nearest, back past the first the farthest, and neither is announced. A thing
  that is alone is said at every press.
- **Once the spot of the last press is off the screen** (`list_pass.h`), on another kind or in another level, or when what was said last is dead, taken or gone, the next press starts at the nearest, whichever way
  it goes. The current target counts as heard, whichever key chose it: Tab after an attack names the next enemy.
- **Enemies** are those on screen, as the attack keys have them. **All others** are what the scanner knows of the whole
  level, plus what is on screen and can be walked to. Something near the player that is no longer there is left out at once;
  the scanner waits out three looks. Doorways are the scanner's alone.
- **Loot** leaves out what the audible loot filter keeps quiet, while that is on.
- **Objects** include bodies, and the Chaos Sanctuary's seals: "Seal 3" while shut, "Opened, Seal 3" after
  ([seals](quest-objects.md#chaos-sanctuary-seals)).
- **Unexplored ground** goes by rooms away, not by distance, as a sighted player reads the automap; then come rooms past
  teleport pads, then those through a neighbouring area ([detours](detours.md)). A room a walk gave up on is left out until
  the level is entered again. Walking to one ends inside it, "Arrived" and its name.

## How long it lasts

There is no time limit. Out of sight it stays at its last known place.

- A member of [a pack](#packs) is replaced without a word while the pack lasts; what follows is of any other target.
- **Dead**: the game's own dead units, by id. "Killed Fallen" as it happens, "Dead, Fallen" to a key that asks.
- **Missing**: not there on three looks in a row, 0.2 s apart at least, from within 15 subtiles, or for an enemy from where
  it would be on screen; a key that acts on it settles it with one look. "Gone, Small Charm."
  Places and ways out never go missing. A friend is never gone, only "out of reach" until found again.
- **Never replaced in silence**: the next key that acts on it, or Home, says what became of it and
  lets it go. The jump keys and the scanner just go on to the next choice.
- An object, item or townsperson read again under a new unit id is the same one; an enemy is not,
  and neither is a look-alike that was read beside it. Whether an enemy keeps its id when its room is
  loaded again is not measured: the log says `an enemy of that name is there under a new id`.
- **A pack's end** is said once: "No enemies" with none on screen, else "Pack dead"; "Gone" when the last was lost without being seen dead.
- **Another level** clears it, except a friend. **Another game** clears it.
- **Done with it**: used, picked up, taken, crossed or reached. Stairs that only fold open stay, for the next press to
  take. Walking up to an enemy, a friend or
  a thing not used does not clear it.
- **End** with nothing under way lets go of it: "Target cleared".

## What F does with it

F acts on the target and on nothing else, however far it is on the level (`CurrentTarget::ForUse`, `src/act_service.*`).
Items, objects, townspeople, corpses and ways out that are units are walked up to and used. An area border is
crossed. A friend or a place on the map is walked up to. Unexplored ground is walked into. The game is never told
to use an enemy or a living player (`CurrentTarget::Usable`).

**With no target** F takes the nearest enemy on screen, says "Fallen, left" and strikes it (`act_service.cpp`). Without one it takes the
nearest loot or chest on screen, within 20 steps, and names it (`CurrentTarget::TakenUnasked`); with none it says "Nothing near". Ways out,
townspeople, shrines, doors and the rest wait to be chosen (the owner, 2026-12-30). So does what the player dropped: `OwnDrops` remembers each item that
was in their bag, equipment, stash or hand during this game, and a pile of as much gold as their purse lost. A target it finds dead counts as none. After
an enemy's death a press with no enemy on screen was likely meant for the one that died: until the player has been told "No enemies" once, by the key
or unasked, it says that and nothing else happens (`KillNotice::OwesNone`).

**An enemy is struck once** with the left-hand skill (`CombatService::Strike`). Off the screen it is walked to first, as
anything else is and however long that takes, then walked up to as the held key does. The order is given when the character is free, since one given in the middle of a
blow, or while being hit, is lost. It is given up 8 seconds after the enemy was in view, or at once when an arrow is pressed. It never backs away first, whatever `keep-distance` says. A skill that
is no attack is cast once, as its key would cast it: at this target or not at all. Shift+F gives the game's stand-still order instead: no walking, and an
enemy off the screen is out of reach. For anything but an enemy Shift+F is F.

Past a [teleport pad](keyboard-play.md) F walks to the pad; F there uses the pad, and F again goes
on. A pad reached on the way, and the way out reached by Ctrl+R, take the place of an older target, so F
takes them and does not go back to it.

## What came of it

The game answers no order, so `ActWatch` watches the world for a sign that the last one was carried out, and
`ActOutcome` decides, by kind of thing, what that sign is. The time starts when the order to use it is given; before
that a walk has its own ends: "Blocked", "No known way", "Out of reach", "Gone", "Dead". This table says, for each
kind, what is read as success and what is then said; "nothing" means that the thing or another reader is heard.

| Target | Sign that it happened | Said |
|---|---|---|
| Item | off the ground, and among the player's items or in hand; gold: the player's sum rose; scrolls, keys and quivers that merge: the player's stack or tome grew; alone in the game, but for gold: off the ground for 1 s and not falling back to it | "Picked up, Ring"; for gold "Picked up" or its sum; "Arrived" where a merge can't be counted |
| Item another took | off the ground, and not the player's within 1 s | "Gone, Ring" |
| Chest, shrine, door, seal, cairn stone, book | the game offers it no more, or it stands open | "Used, Chest" |
| Shrine whose own line, "You feel healthy.", came first | the same | nothing more (`WorldLabelReader::GameSaid`) |
| Shrine whose own line comes later | the same | "Used, Health Shrine", then the line, behind it |
| Townsperson, stash | a panel opens | nothing |
| Stairs, portal | the level changes; stairs that first fold open: they changed | nothing; "Used" |
| Area border | the level changes | nothing |
| Teleport pad | the character jumps | "Teleported" |
| Player's corpse | it goes | "Picked up, ..." |
| Enemy, by F or the first strike of a skill key | [any sign of the blow or cast](skill-hotkeys.md#how-a-cast-is-known), or the enemy is dead | nothing |
| A Teleport or a leap | the character is 3 subtiles or more from where it was cast, or in another level | nothing; else, after 1.5 s, "Refused, Teleport" or "Refused, Leap" |
| A skill cast at nobody, a buff say | any sign of the cast | nothing; else "Refused" and the skill |

With no room for it the game lifts an item and throws it down again, 0.65 s in the air (MEASURED 2026-12-30). An item in its falling mode that isn't the
player's is "Refused, Short Bow" at once. "Refused" always has the name, since the word alone doesn't say what was refused.

Without a sign in time it is "Refused, Chest", and for a border "Blocked, Cold Plains". A chest that is still locked then is "Locked, Chest": a key carried would have opened it. A bed or a
casket may be refused though nothing is wrong: the game rolled no treasure for it, and it stays shut ([why](keyboard-actions.md#interaction-reach)). The time is 1 second with the
character not walking, 5 for stairs or a portal, 3 for a border and 2 for a pad; however long the character walks, 6
seconds end it. A thing counts as gone only when two looks in a row miss it, 0.1 s apart at least. The target is kept, so that F tries again. A sign up to 2 seconds later is still said, since a slow
connection may only have been late.

"Refused" is never said where no sign can be read:

- **Levers, wells, waypoints, the Compelling Orb, the Hellforge and any object of no known kind** may answer with
  nothing. A panel, a change or its going is taken as success; else "Arrived, Waypoint" says what is sure.
- **A scroll, key or quiver** taken with others in the game may have gone into the player's own stack or have been
  taken by another. Nothing is said, and the log says so.
- **When the reading itself fails**, an item or an object is "Arrived", and a blow is silent. A blow is silent too when
  the game's count of skill orders can't be read, since the other signs miss casts.
- **Telekinesis at such a thing** never says "Arrived", since nobody went there: silent once the cast is out, else "Refused".
- **With an item in hand** the game takes no click on the world: that hint is said, and nothing else.

One thing can't be told apart: a chest or door another player opens within the same second counts as used.

A hop is judged by where the character is and by nothing else, since the client counts an order
as it sends it, before the server refuses the landing (INFERRED for hops).
Hops from one spot, a held key's too, are judged together. A held key that is told of one hops no more.

Another order, an arrow pressed after it, the stop key or a menu ends the watch without a word. A hop's goes on under an arrow, W or S:
the player who walks off has moved, and one who runs at a wall is told. So does the player's death, which also
ends a walk or a fight: the death screen is read instead. That the walk or the fight which gave the order is over does not end
the watch: whoever gives the next order does, not `MovementService::End`. The log's `[act]` lines give each
answer, and `[speech] silent` lines with kind `outcome` each one held back.

## Which enemy an attack means

`CurrentTarget::Attack`, the same for every [skill key](skill-hotkeys.md) that fights and a
[quick cast](skill-hotkeys.md#quick-cast). With [a pack](#packs) chosen the pack says which of its members, and the following is of any other target:

- Going down, the key takes the enemy chosen when it is on screen, without a word. One the player pointed at is never
  swapped for another while it lives: off the screen it is "Out of reach, Fallen", whoever else is near.
- With none chosen, or only one that an attack took by itself and that has left the screen, the key takes the nearest on
  screen and says its name and direction, "Fallen, left". That one becomes the target unless something that is no enemy is: then the target
  stays, and further presses at the same enemy don't name it again.
- Held, it stays on its enemy. One that leaves the screen is not swapped for a nearer one: it is said
  once to be out of reach and struck again when it returns.
- When it dies, Ctrl+S `after-kill-nearest` decides. On (as it starts): on to the nearest on screen, whose name and
  direction tell of the death, "Zombie, left", or "Next, left" when it has the same name. Off: "Killed Fallen", and the
  attack stops until the key goes down again. A press that finds its target already dead follows the same setting.

A held ranged attack stands its ground. Ctrl+S `keep-distance` (off as it starts) makes it back away
from enemies within 9 subtiles and shoot from there, which was always so before 2026-12-25. Both are
in the group Enemies and NPCs and saved in `settings.txt` under these keys.

A kill quest's boss is listed by the scanner as a place ([quest bosses](quest-bosses.md)); an attack
or F takes its live unit once that is loaded.
