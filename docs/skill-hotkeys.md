# Skill keys

The eight skills the game binds to F1 to F8 are cast from the keys Q, E, R, A, D, G, C and V. The rules are the owner's, in
[the target design](target-design.md#building-the-keys); this file holds what they leave open, and the game's own keys further down.
Decisions are proved by `skill-*`, `hand-restore`, `kill-watch` and `hold-stack` tests; `skill-press` plays them against a server that answers
late or never, also at random. **Played once in the game,** alone, by an agent on 2026-12-27 (3.4.95041): what that showed is marked MEASURED.
Nobody has listened to it or tried it as a guest. `SkillPress` holds the rules, `SkillKeyService` is its hands in the game.

## A press

1. **The slot's skill goes into a hand.** `SkillKeyService` asks the game with its own `Select(slot, false)` (`0x118D50`,
   `NativeSkillHotkeys::SelectSlot`), once, unless a hand holds the skill already. Which hand is the game's to say: the one whose list the
   skill was assigned in. MEASURED alone: a hand holds it 15 or 16 ms after the press, the next update, and the cast is out 24 to 28 ms after it.
2. **It waits until a hand holds it**, 500 ms at most (`SkillCastPlan::HandMs`). Else "Refused, Blizzard", and nothing is cast. The game's cast commands
   carry no skill, so a cast given early would be the old skill. If the hand changes before or during the casts, it is asked for
   once more and nothing goes out meanwhile. An empty slot says "Empty".
   **While an earlier `Select` of ours is unanswered no hand is believed** (`HandRestore::Unanswered`): the skill is asked for even if a hand shows
   it, and nothing is cast before both answers are there or the older is overdue. That is three times as long as the last answers took, at least
   200 ms and 1500 at most, so a request the game drops costs a fast connection 200 ms. With nothing outstanding there is no wait.
3. **It casts**, where the next section says.
4. **The hand gets back what it held** ([below](#the-hand-gets-its-skill-back)) once the cast [is over](#how-a-cast-is-known), about half a second after it began. A skill of the left hand never touches the right one, so an aura there stays on.

A tap casts once, walking up first if it must, for 8 seconds at most; it casts though the key was down and up between two updates. Held,
fighting skills strike again, and Teleport, Leap and corpse skills are cast again, as soon as the cast before [is over](#how-a-cast-is-known), until one can't be. A
buff or a summon is cast once a press.

**An aura's key** switches to it, says its name, also when it was on already, and leaves it on.

**A key pressed before the last one has cast** (`SkillPress::Pressed`; MEASURED 100 ms apart, the rest by tests):

- **While the first walks up to its enemy, within 250 ms of the press before** (`PairMs`) the two are meant one after the other, and both cast in that order. The second waits, one deep,
  8 seconds at most, and goes out as the first's cast is over.
- **The same key at the same enemy** is the same wish again, whenever it comes: the walk goes on as it was, and the second cast follows the first.
- **Later than that, while the first still walks, another key is a change of mind**, and so is the same key once another enemy was chosen: the newest goes at once, and
  the first is not cast. The player hears the new skill's name, "Ice Bolt", so that they don't wait for the first. The same when a third key takes the place of one that waits.
- **Behind a first that isn't walking** no time of ours decides. The second goes once the first
  - **has cast,** in the update that finds the character free, and that cast is over. While the character is hit or in a blow neither could go out, so dropping the first would win nothing;
  - **can't cast as things stand** (`Presses::CantCast`): its fight found no enemy, none in reach, or no world to read (`CombatService::Stuck`); or its hand is overdue, which is
    three times as long as the last answers took, 200 ms at least (`HandRestore::Unanswered`), and never more than `HandMs`. The game says nothing of a hand it refuses, so that wait has to be;
  - **was refused** for another reason. A character that is never free is given up after 2 seconds (`FreeMs`), as for a single press.

  A first whose hand didn't come or that was never free is "Refused"; a fight has said by itself what it lacks.
- A key still held has its turn later, so nothing is said of it. Nothing is begun for a press 2 seconds after its turn came.
- **With S or an arrow held a press is an escape** and takes over at once; only the same key mashed waits its turn.

Why time decides between a pair and a change of mind: a pair comes within a tenth of a second or two. The first's walk begins in the update of its press and its name
comes a look or two later, before or about when a pair's second key does, so neither tells the two apart. 250 ms is a policy, and the first thing to change if pairs come apart. A press is known to lie between two
updates, and what a slow update hides counts for a pair: at 60 updates a second 16 ms, at 7 a seventh of a second ([why](devlog/2026-12-31-in-play.md#the-skill-keys-half-second)).

**A press with nothing before it** goes out in the update that takes it when a hand holds its skill, and in the next when the hand has to change, alone in the game.

<a id="an-order-after-a-tap"></a>**F, Shift+F or Shift+Home right after a tap** wait the same way (`WaitingOrder`): until it has cast, was refused or can't cast as things stand. A tap whose hand didn't come is then "Refused".
While the tap walks up to its enemy the order follows the rule of a second skill key: within 250 ms of the last press it waits for the blow, 8 seconds at most, and then both
are done. Later it is a change of mind: it goes at once, the tap is not cast, and the order names what it goes to even if that was just named. Should the walk
up end without a blow, "Out of reach, Fallen" is said whole before the order's own words. A cast ends whatever is under way, so without this the tap would cancel the order pressed after it. Ctrl+R and End wait for nothing.
Whatever is replaced has a line, `[speech] silent, replaced, skill key: Fire Bolt` or `..., order: act`. Until a cast is over a walk gives no order, since the
game would lose it.

**While the character is dead** a skill key, F, Shift+Home and Ctrl+R are "You are dead", and on the death screen every other key but [those that work it](keyboard-keys.md) is too.

**Several keys held:** once a key has cast the last pressed wins, and the one before goes on when it comes up (`HoldStack`, `SkillTurns`). A key held through a
menu, a death, another area or End does nothing more until it is pressed again.

## Where a cast goes

This table gives the choice for each kind of skill (`SkillAim::Choose`); the first case that applies is taken.

| Skill | Goes to |
|---|---|
| Teleport, Leap | the way of the arrow held; with S held, [away from the enemies](teleport.md#away-from-the-enemies); the target, whatever it is; else "No target" |
| Whirlwind, Leap Attack | the way of the arrow or S; else as any attack |
| An attack, a curse, Blood Oath | the enemy of [the attack rules](current-target.md#which-enemy-an-attack-means), walked up to |
| A ground skill, such as Blizzard | the same enemy's place, from up to 24 subtiles; with [a pack](current-target.md#packs) chosen, a skill over an area goes where it covers the most of them, the aimed one among them |
| Taunt, Death Mark | an enemy, as an attack |
| Telekinesis | the current target itself: an enemy, an object, an item, a waypoint; "Refused" for a portal, stairs or another way out; else "No target" |
| Iron Golem | the item on the ground that is the target; else "No target" |
| Enchant | the player who is the target, else yourself |
| Unsummon, Consume | "No target": a creature of your own can't be chosen yet |
| A corpse skill | the nearest usable corpse on screen, else its count, 0 |
| Anything else | cast where the player stands |

- **The direction belongs to the press.** It is noted as the key goes down, followed while one is held, and kept when it is let go, since the cast may
  go out half a second later. A press made with a direction never turns to the target. A hop held on ends when its direction comes up.
- **A way out is F's to take, not Telekinesis's:** a second one used while the first is still being taken can close the game, and only F and
  Shift+Home keep watch for that (`WarpGuard`).
- With S held and no enemy, Teleport, Leap, Whirlwind and Leap Attack are "No enemies" and nothing is cast.
- **What Telekinesis, Taunt and the rest of that part of the table need** is a list of ours too (`NeedsRows`). The generated tables know attacks and skills that need an
  enemy; the list has the other class skills whose skills.txt row (3.3: TargetItem, TargetPet, TargetAlly, SearchEnemyNear) or description
  names a thing to act on. All class skills were gone through, 2026-12-26. READ, not tried.
- **A skill over an area** is the part of the ground skills listed as `SkillFacts::AreaSkills`. Its spot is worked out again at every cast, from 6 subtiles taken as the blast's size (a GUESS). A quick cast goes at the monster, since the game aims at the pointer.
- **Shift with the key** casts from where the player stands, however far the enemy. With no enemy about, a skill that needs none, a trap say, is
  then cast at the player's feet; without Shift it is "No enemies" and no mana is spent. Shift counts as the key goes down, so that a
  pad can say the same.
- **With S or an arrow held** a cast doesn't walk up either: the player is moving themselves. The walk waits until the cast is over, since an order given in the
  middle of one is lost ([how long that is](#how-a-cast-is-known); `CastGate`).
- **Which skills are ground skills** is a list of ours in `src/skill_facts.h`, INFERRED: the generated tables don't tell them apart. One missing
  from it is sent at the enemy itself.
- **The first cast of a press waits** while an earlier cast is not over, and while the character is in a blow, blocking or being hit: the game loses an order
  given then (MEASURED 2026-12-27: a cast given 231 to 267 ms after a Fire Bolt was lost, one given 501 or 516 ms after it was not; for being hit one
  press was lost).

## How a cast is known

The character's mode is a poor witness. MEASURED 2026-12-27: of a cast that lasts half a second the game shows the casting mode for 15 to 185 ms, then
the standing one, and of five in a row it showed nothing for three, though the mana fell by four. So (`CastSign`, `NativeActions::Skills`):

- **That a cast is out** the game's own count tells. Its command function raises the player's stat `0x148` by one, at `0xFAFF9`, for a skill order it has begun and
  is about to send, and for none it refuses for want of mana or by another rule. READ, 3.4.95041; MEASURED 2026-12-27: it goes up by one for each order sent,
  so **it counts orders, not casts**.
  The mode, and mana that falls, are further signs, and any one is enough: "Refused" is said only when none shows for a second and the count could be read.
- **One the server drops is not told.** The client counts an order the server then ignores, as it does in the middle of a cast, and takes its mana off until the
  server sets it right. MEASURED 2026-12-27: Fire Bolt held 1.9 seconds, an order every 400 ms, was five orders, five counted, and mana for three casts. Nothing is said of it,
  since a wrong "Refused" is worse. That is why an order must not go out before its time, a held key's included.
- **How long it lasts** is worked out from the animation right after the order: frames at unit+`0x64` less those gone by at `+0x5C`, by the speed at `+0x68`, all with 8 bits
  of fraction, at 25 steps a second. The game calls an animation over one step before its last frame is passed (`0x34D650` raises bit 27 of `+0x128`), so 14 frames are
  13 steps, 520 ms. READ, 3.4.95041. MEASURED 2026-12-27: the game's own held quick cast gives that skill again after 500 to 517 ms, and the mana falls for each.
  The speed is the character's own at the time, faster cast rate and slowing effects in it (READ, not tried with such gear).
  A sequence has `+0x40`, `+0x54` and `+0x64`; how it ends isn't known, so it keeps its last step.
- **The next order goes out** that long after the last did, and 16 ms more, since the clock we read is that coarse (`CastGate`): about 540 ms apart for the cast above. A held
  fight looks again as soon as the time is over. Where the length can't be read, 0.3 seconds have to do, or more while the character shows a cast.
- Each order has a line: `[actions] skill order 0x0E: taken=1 count 7 -> 8 mode 1 -> 10, 520 ms long`.
- **The game has a word of its own on it, and it can't take the gate's place.** `0x14B380`, asked before the game's swap key and before it gives a
  hand back, says free when the mode is no blow, throw or cast, no click's use waits for its walk (`[unit+0x10]+0x1C8`) and no skill slot's key is held (the controller
  manager's `+0x196C`). READ, 3.4.95041. **Don't call it to ask:** when it says free it also carries out the hand change it was keeping (`0x14A1B0`).
  MEASURED 2026-12-29, by reading the three: in every blow of a held Attack 520 ms long it said free from 16 to 234 ms after the order on, in the middle of the swing,
  since the mode it goes by is standing again by then. An order given at its word would be lost, so the mod's own clock stays.

## What is said

- A cast that works says nothing: the game is heard. An enemy the key took by itself is named.
- **The words a press begins with cut in**: the enemy's name, "No enemies" or "Out of reach". What a held key says after that waits its turn. Every quick cast is a press, a held key's repeats included, since the game doesn't tell them apart.
- "Refused", with the enemy's name or for a cast at nobody the skill's, once a press, when [no sign of a cast](#how-a-cast-is-known) shows within a second. **Not why:** where the game
  keeps mana costs and cooldowns isn't recorded, and nothing was guessed. An arrow or S held waits for that second, since a walk would hide the
  sign; pressed after the cast it takes over, and nothing is said.
- **A key held on** that stops casting, out of mana say, is "Refused" once too, when repeats go out for a second, the game takes none and the character only stands there
  (`SkillPress::DryMs`). The hold is then over, and the player can walk.
- **Telekinesis** says what came of the thing, as F does: "Picked up, Ring", "Used, Chest", or "Refused, Ring". Of a lever or a waypoint, which need show nothing,
  it says nothing when the cast went out. A kill by it is told.
- "No enemies", "Out of reach, Fallen", "No target", "Blocked, up right", "No open ground, Akara" and "Refused, Teleport" as elsewhere.
- **A late kill**, by poison, a spell in the air or a quick cast, is said however late it comes, as long as the enemy is not gone: "Killed Fallen" (`KillWatch`). A
  death is said once: whoever says it tells the others (`KillNotice::Said`), and only a key that asks hears it again.

## The hand gets its skill back

`HandRestore` notes what a hand held when a key's skill came into it, and once the cast is over, by the same clock the next order waits for (`CastGate`), asks the game for it again, in the two ways the game's own quick cast
does (`0x14A1B0`):

- **By a slot of that hand.** Each of the game's 16 slots carries the hand its skill was assigned for, the byte at `+8` of its record (stride `0x1C`, the keyboard's from
  `0x2A488D0`; 1 is left), and `Select` always puts the skill there, whatever the other hand holds. `0x117DE0(slot)` reads it (`SlotHand`). READ, 3.4.95041, and it is what was
  seen: MEASURED 2026-12-27, Attack assigned in the left list was selected three times for the right hand, taken each time, and the right hand kept the last spell; assigned in
  the right list it came back.
- **By the skill itself,** when no slot of that hand has it, or the slot didn't work: `0x117B10(skill, left, item)` sends the message `Select` sends, `0x3C`, and changes the hand as it does. The
  item is the one that grants the skill, -1 for the character's own, which goes first (`+0x4C` of the skill's node). So a skill on no key comes back too. READ, not tried.
- It is asked for three times, half a second apart at least, before it is given up and said, once: "Off, Prayer" for an aura, else what the hand holds now, "Right
  skill, Fire Bolt". These two functions have fingerprints of their own (`HandChecks`); without them nothing is given back, and that is said.
- With several keys in a row the first one's note stands: the hand gets back what the player had there, not the key before.
- The player goes first: a skill they choose meanwhile, by a list, an F key or the mouse, stays. Opening a list ends the debt of its hand.
- Notes are kept for each weapon set, and paid when that set is in use. Nothing is asked for in a menu, in a cast or while dead; it is
  paid after. A cast cut short by a hit counts to its end, and one the server never took no longer than that, or 0.3 seconds where its length isn't known. A new game forgets them.
- What was asked for is kept as a list, answered in its order (INFERRED: one connection keeps it). A hand that changes to a skill of the list is
  known to be our doing up to 3 seconds later. The game changes its own hand at once, before the server has heard of it (READ in `Select`, MEASURED alone). **If the server's answer then changes it again**, the hand flickers
  and this is not enough. A guest's log tells: `waited=` in the `[skill-key]` line, for a skill no hand holds, is about 16 ms if the hand changes
  at once, and the round trip if not. Alone it is 15. To be seen when the owner plays [as a guest](live-checks.md#with-a-friend).
- F strikes with the left hand's own skill, so it waits until the hand has it back.

## Choosing with A

A or a click on a skill of the list puts it in the hand the list is for, and the game shuts the list without a word. The mod says what the hand
has once it has it: "Attack, Right Mouse-Button Skill", the hand in the game's words (`SkillListHand`, `SkillChoice`). A hand without it after 1.5 seconds is
"Refused, Attack". Log: `[skill-choice] asked: skill 0 for the right hand, which has 36`, then `[skill-choice] skill 0: in the hand`. Not run live.

## Assigning

In the list of skills (Alt+S, or Alt+A for the left hand) **Shift with a skill key** puts the skill under the cursor on that key.
Every change of the eight slots made there is said, F1 to F8 included: "Fire Bolt, Q. Replaced, Ice Bolt". A slot left empty is "Empty, R".

- **`Select` does not assign.** Called with the list open it gives false and changes nothing (MEASURED 2026-12-27), and the game's own handlers of F1 to
  F8 return at once then (READ, 3.4.95041). Those keys assign in the icon under the pointer: its message handler (`0x238C20`) turns the key into a slot
  and calls `0x237A10(icon, slot)`.
- So that function is what we call, with the cursor's icon (`NativeSkillHotkeys::AssignSlot`). It takes the skill, and the item that grants it, from the
  icon and the hand from the list, writes the slot at once, an empty one too, tells the server, and clears the skill's other slot for that hand. The
  pointer plays no part in it. READ, not tried.
- Nothing is assumed all the same: a slot that has not changed after 500 ms is "Refused, Fire Bolt".
- The skill's own words change with its key 33 to 50 ms later, "Fire Bolt. Assigned to Q", and are not said on top of it (`PlaceSpeech::Book::SpokenFor`).
- **As the list opens** the hand is said first, in the game's words, then the skill under the cursor and its key; what the skill does waits for J or comma
  (`SkillListHand`). The game's "Press F1-F8 to bind a skill" is said only when our own keys can't assign.
- **Escape shuts the list.** The game's own Escape opens the pause menu over it (MEASURED 2026-12-27; READ: the handler, `0x11B490`, opens it when
  nothing it counts was open, and the list isn't counted). So the press is kept from the game until the key comes up (`EscapeKey::Keeper`), and the
  list is shut with the call the game's own S ends in, `0xCDE00(3, 0)`, state 3 being the list. If those functions don't match, Escape is the game's.
- The key held on while the list closes casts nothing until it is pressed again.
- The hand is the one whose list is open. A skill wanted in either needs a slot for each.
- **To learn what a key holds without casting**, walk the list: each skill on a key says so, "Assigned to Q", by the player's own binding
  (`InputActions::SpokenKey`).

## For a pad, the console and the log

A device holds a slot with `KeyboardService::Hold(Play::Command::Skill1, true)` and lets go with `false`; `Assign1` to `Assign8` are posted.
`access-actions cast 3` is one tap of slot 3. The game shows its keyboard slots only while the keyboard is in use: with a pad a slot is
"Unavailable". Log: `[skill-key]`, `[skill-assign]`, and `[keyboard] fight:` or `strike:` for what followed.

If the game's functions don't match their fingerprints, a skill already in a hand is still cast, and any other is "Refused" with the skill's name.
Assigning has fingerprints of its own (`AssignChecks`), so either can be off alone.

# The game's own skill keys

A keyboard skill hotkey (F1 to F8, the game's own binding) says the skill's name when it selects a
different skill than the last one named. A quick cast says it too only with `quick-cast-names` on in
the settings list; it is off by default, since the cast is its own answer. Repeats stay silent; switching back
announces again. Mouse picks, the game restoring a skill after a quick cast, releases and
controller buttons are silent. Settings list (Ctrl+S): `skill-hotkeys`, on by default;
`[skill_hotkey] enabled` in `d2r-access.toml`. Needs `[native]` on.

Credit: bladestorm360, branch `bladestorm`, commits 6ddca2e (announce native hotkeys) and ced5352
(only when the skill changes), with 4c1ce8a's notes. Ported by hand, not merged.

## How

- `src/native_skill_hotkeys.cpp` hooks two game functions and copies the slot and skill id of an
  accepted call into a queue: `Select(slot, defaultAttack)` at `0x118D50`, only when called from the
  keyboard dispatcher (return `0x120373`), so the skill keys' own calls are not announced, and `QuickCast` at `0x149550` on key down (return
  `0x122F6A`). Both return sites come from the whole functions `0x11FF30` and `0x122F30`.
- The skill id is read with the binding getter `0x117D20` that `NativeSkillBar` already uses,
  skipped in controller mode (`0x77E10`).
- `src/skill_hotkey_service.cpp` drops the queue in menus, text entry and the settings list, names
  the skill with `NativeSkillBar::SkillName`, and speaks it. `src/skill_hotkey.h` holds the
  change test (`tests/skill_hotkey_tests.cpp`).

## Evidence and limits

- The four fingerprints of the hooks (`Checks` in the .cpp) match `re/D2R_live.exe` (3.3.93787, code identical
  on 3.3.94995). If one differs at run time, or a hook fails, the feature stays off with one
  `[skill-hotkey]` log line.
- Differences from the branch: the hand (`0x117DE0`) is not read here, as only the name is spoken; the
  last skill is forgotten when the player object changes (a new game).

## Quick cast

The game's option Quick Cast Skills (`KeyboardQuickCastEnabled`, a player's translation "Automatically
cast linked skills"). With it on a skill key casts and leaves the skill as it was: `0x149550` selects
the slot's skill, casts at the pointer, and restores on the key's release. All of it is the game's;
the pointer is the problem, as the mod parks it ([why](keyboard-play.md#the-pointer-at-rest)).

So `ObserveQuick`, as the key goes down:

- **A skill aimed at a monster:** before the game casts, `CombatService` picks the monster by the
  rules of the attack keys ([current target](current-target.md#which-enemy-an-attack-means)): the enemy chosen, else the
  nearest on screen, which is named ahead of the skill. **With nobody to aim at it says "No enemies" or "Out of
  reach", and the game is not told of the press**, nor of the release after it (`QuickAim::Withhold`); it would cast at the parked pointer. `NativeHover::Hold` makes the game take it for what the pointer is on,
  until the key comes up. `0xF1A60`/`0xF15C0` are what the pad and the game's tests use. The game's
  own cast then does the rest, walking up included.
- **A corpse skill:** the game's filter refuses a corpse, silently: `0xF1A60` calls `0x9B840` with no
  skill and clears the entry (MEASURED: `aimed=1` under the first version, no skeleton, the corpse still
  there). `Hold` now checks the entry, so `aimed=` is true. The game's cast at the corner does nothing,
  and once the skill is in hand the mod sends the same `0x0D` the skill's key sends. MEASURED: `Skeleton: 1`
  from the key with the option on, and "No corpses" with none.
- **Anything else** (a buff, Teleport): left to the game, at the pointer. A buff needs no aim;
  **Teleport goes to the corner**; its skill key aims it ([teleport](teleport.md)).

`[skill-hotkey] quick cast slot=.. skill=.. accepted=.. aimed=..` is logged for every press that
arrives. No such line for a key means it did not reach the function.

MEASURED at a Zombie 18 subtiles off, with Attack bound to a key: `aimed=1`, then the game's own
`0x02 a=1 b=15` (walk to it) and, on arrival, `0x0D a=1 b=15`, what a click on it sends. Hook and
tick share a thread (`thread=14132 ui_thread=14132`), so reading the world from the hook is safe.

**Range.** The mod gives the game any enemy on screen, up to about 26 subtiles off, 35 in a corner,
and checks neither the skill's range nor what stands between. The game walks up for a blow (measured
above); what it does with a spell from too far or behind a wall is not measured. The skill keys differ:
they walk up to 3 subtiles for a blow, from farther with a [long weapon](entity-cues.md#the-blow-of-the-fighting-keys), or within 24 with a clear view for a shot or a spell
(`MeleeReach`, `RangedReach`).

**Not run:** a skill that flies, as Miasma Bolt, at a monster. In a log, `aimed=1` means the game took
the target.
