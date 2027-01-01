# Speech design contract: Diablo II: Resurrected

What the mod says from now on, in what order, and when it stays quiet. [Target design](target-design.md)
decides how the game is played; this decides how it sounds.

**Built** 2026-12-26 ([how far it is proven](../STATUS.md)):

- The tier table (2.5), its danger at 25 and 10 percent, and the quiet defaults (10.8).
- Life, mana, mercenary, effects, gear and ammunition (10.4), boss life (10.3), drops (10.5), a party member's
  low life and trades (10.6), quest news (10.7).
- What nobody asked for is kept as facts and worded when there is time to say it (2.9), 2026-12-30.
- Quality before the name in item readouts, and an empty category's own phrase in the scanner.
- Section 11, and the outcomes of walking and acting.

**Not built:** the presets (2.4), the review buffer, repeat last,
re-orient, input help and last error (6),
a champion or boss coming on screen (10.3), a friend's portal (10.6), a skill's state in its first words (2.1):
the level comes only with the game's tooltip, so the skill is named first and its state is the first line of detail.
A changed value alone in the settings list (10.7).

**Written here and built in part,** of the speech fixes of 2026-12-30: the player's own voiced lines (8). Those that refuse
an order are known by the game's text; nothing yet tells the rest apart from a line of chat.

- Designed against game version 3.4.95041 and this fork, from upstream 1.0.43. Draft, 2026-12-25.
- "Decided" means the owner settled it in the target design. "Unratified" means it was chosen here; section 9
  lists those choices.
- To write a phrase, take its form from section 10, its length from 4 and its tier from 2.5. If nothing here has
  its shape, choose, and add the choice to section 9.
- `Names like this` are fields of `src/strings/enUS.h` or code symbols that exist today.

## 1. Game profile

- Real-time action role-playing: dozens of enemies, fights in bursts, loot after each. State changes constantly
  between key presses.
- Fixed camera: it never turns, whichever way the character faces.
- Live multiplayer over TCP/IP with sighted friends. Pause exists only in single player.
- Output: PRISM to NVDA, speech and braille alike.
- One ear is shared by speech, enemies and loot. Every spoken word hides some of the game.

## 2. The eight design calls

**The rule behind all speech** (the owner, 2026-12-30): "we control everything before speech is sent. Don't think of this like a queue of
possible interrupts even though it is, it's information that we need to figure out how to send well. If the user interrupts that's fine, we
just need to give them the info that they care about." 2.9 says what follows from it.

**What adds nothing is cut** (the owner, 2027-01-01), without asking them: a line that tells the player nothing they could act on and
nothing they don't already hear or know. Say in the report what was cut. An action they asked for still has an outcome, but what the
game lets them hear counts as one, such as the steps of a run. A cut that takes away the only way to learn something is a
design change, and is asked.

### 2.1 Navigation grammar, per panel

The data's shape decides, not the drawing. All but the last record inherited behaviour and stand unless play
objects.

- Inventory, stash, cube, equipment, belt: a list of items with an empty hand, cells with an item in hand
  ([target design](target-design.md)). Row and column on request. Built.
- Shop: tabular. Item first, then its cell.
- Skill tree: a list for each tab, row by row ([menus](menus.md#the-skill-tree)); what a skill needs and leads to is in
  its description. Name first, then level. A point takes two presses. Built.
- Character sheet, party panel, trade: one list of label and value.
- Waypoints, quest log, mod settings: sections, an act or group holding rows.
- Dialogue: a list of choices.
- Before a game, and dialogs: lists in an order of ours, not the drawing's ([keyboard play](keyboard-play.md#menus-in-a-set-order)).
  Built for the main menu and dialogs.
- The field: a scanner, no cursor. Decided.

### 2.2 Probes

One question per command, one sentence back.

- The next one of this kind? Jump (10.1). Decided.
- My target now? Read target: its position and state, freshly read, plus details.
- How am I? Life and mana, each alone. The full report adds the rest.
- What is around me? Re-orient (section 6). Missing, unratified.
- My friends, mercenary, summons? Companions, one per press.
- What did I miss? Repeat last and the review buffer (section 6). Missing.

### 2.3 Deepest layer

- In the field: state, because the question is what this is and what it can do to me.
- On items and skills: interaction, because the question is whether it beats what I have. Comparison and
  requirements come before flavour.

### 2.4 Unasked speech while playing

- One line at a time, and only when nothing is being said (2.9). Danger is the exception.
- News is told as long as it is true, however late. Deaths add up until there is a gap or "No enemies" is said, an outcome stands until a newer
  one, and both go with the area they were in.
- What is only new waits for calm: no living enemy on screen, none whose death we still have to notice, and no window open. Where the world can't be read it doesn't wait.
- Presets. Terse: danger, target, outcomes. Standard, the default: also elites, bosses, drops, friends. Verbose:
  also effects ending, and places.
- Unratified.

### 2.5 Tiers and interrupt budget

- **Answer:** the reply to a key press. Cuts in.
- **Danger:** life falling through 25 or 10 percent. Cuts in unasked, on our own speech. Nothing else does. Being frozen or stunned
  waits its turn, since there is nothing to do about it until it ends.
- **News:** waits its turn. Everything else that is spoken, what came of an order and mod trouble included.
- **Digest:** never spoken unasked. Review buffer and log only.
- Budget: 4 unasked interrupts a minute. The usual 6 is too many for a shared ear.

The settings switch each sort of announcement on or off, and none can be made to cut in (70).

How it is carried out: [speech priority](speech-priority.md).

### 2.6 No pause

Defer. Comparison, skill planning and quest text are for town or a cleared room. While a panel or dialogue is
open in a live game, danger still cuts in, and enemy cues and the low-life heartbeat keep sounding.

### 2.7 Reference frame

- **The arrow keys, lined up with the game's grid** (`arrowWords`): up, right, down and left, and up right, down
  right, down left and up left. The word always names the arrow or pair of arrows that walks that way. Up is the
  top right corner of the screen, world Y decreasing; right is the bottom right, world X increasing. The world is
  drawn turned 45 degrees, so this makes rooms square and lets corridors and doorways run up, right, down and
  left. Decided, 2026-12-25.
- The camera never turns, so up never moves.
- For sighted friends the conversion is fixed: their "top right" is our up, their "straight up" our up left.
- The compass (`compassPoints`, north is up) and the clock (`clockHours`, twelve is up) stay as settings on the same
  frame. The clock's number collides with the distance.
- The game's own compass words describe story geography. Never alter them, and tell the player in the guide not to
  steer by them. One clue in Act 1 suggests its east is the top right, so they needn't agree with ours.
- A route is trusted over a bare bearing.
- One frame everywhere, routes included. Never the screen's sides, and never the character's: a bare "left" is
  always the left arrow. Section 3 says how everything else called left or right stays apart from it.
- **Distance is in yards, a bare number after the direction**: "up right, 12". Skill descriptions use yards, so
  12 compares with a skill's range. The screen's edge is about 16. A bare number also avoids plural forms.
  Languages whose skill text uses metres keep metres, as in `distanceYards`.
- Units and steps stay as settings. At 5 units a step the whole screen is 5 steps, too coarse for a fight.
- Walking distance when a way is known, else a straight line. Underfoot: `scanAdjacent` and no direction.
- Yards and the bare number are decided, 2026-12-25.

### Spoken directions

Every direction the mod says goes through `SpokenDirection` (`src/spoken_direction.h`): the
scanner, the NPC announcer, companions, room exits, the terrain overview, the arrows'
"Blocked", the retreat's way out, the keyboard's target lines and the route description.

**The frame** (2026-12-25, the owner) is square to the game's grid, not to the screen, and the
arrow keys walk by it. It is one constant, `DirectionFrame::Up` in `src/direction_frame.h`; the
other ways, the arrow keys and all three vocabularies derive from it. World X is drawn down and
right, Y down and left (projection `0x334DB0`), so the table gives where each arrow lies on the
screen: an eighth of a turn clockwise from where a sighted player would point.

| Arrow | World | Screen corner | Compass | Clock |
|---|---|---|---|---|
| up | -Y | top right | north | 12 |
| right | +X | bottom right | east | 3 |
| down | +Y | bottom left | south | 6 |
| left | -X | top left | west | 9 |

Straight up the screen is therefore up left. Walls, corridors and doorways run along the world
axes, so each is one arrow.

`direction-style` (Ctrl+S, Navigation) picks the words. It is saved by number, so a new style goes
at the end:

- **Arrow keys** (2, default; `arrowWords`): the key, or the pair of keys, that walks that way.
- **Compass points** (0; `compassPoints`).
- **Clock hours** (1; `clockHours`): twelve hours, 30 degrees each. Two arrows walk halfway between
  two hours and are said as the later one: 2, 5, 8 and 11.

A direction is the nearest of the eight ways the arrows walk (`SpokenDirection::Bucket`), measured
on the ground without the screen's 2:1 squash. Until 2026-10-19 they were cut on the projection,
and a route leg through a doorway was said as a way that walked into its frame.

**What keeps the screen:** the pan and pitch of every sound, the controller's
stick, which the game turns itself, and `CollisionWorld::ScreenSector` (log names, and the scanner's order
of unexplored areas). Notes dated before 2026-12-25 quote directions in the old frame, where north
was the top of the screen.

Per language the hours and the arrow words are written out, so each grammar ("a la 1", "на 2 часа")
is right. The code measures in **units** (one collision subtile);
what is said is yards.

### 2.8 Telling same-named things apart

- In the field: position. Two Fallen are "up right, 4" and "down, 9". Never a number or id.
- Players, portals, corpses: owner.
- Quest objects with a visible mark: the mark, as in `cairnStoneSymbol`.
- Menu slots: row and column.

### 2.9 What is said now, and what waits

- **The answer to a key cuts in,** always, whatever is being said. Danger cuts in on our own speech. Nothing else cuts in.
- **Everything else is kept as a fact, not as a line.** When the reader falls silent, one line is worded from what is true at that moment. A
  fact that is no longer true says nothing: life that is well again, a drop somebody took. A new one about the same thing takes the old one's place.
- **A key that has told it takes it away.** After the life key, "Life 48" isn't said again.
- **The first of these questions that has something to say goes first,** with one fact to a line:
  1. Where am I? A new area's name, known as the level changes. The game's banner, seconds later, only adds a word of its own: "Terrorized".
  2. Am I all right? Life and mana, effects, broken gear, ammunition.
  3. Did it work? Deaths, the next enemy, outcomes.
  4. How are the others, and the fight? The boss's life, the mercenary, friends and what they write.
  5. Is there something for me here? Drops, a secret door, the tutorial.
  6. What's new? Quests, a level, places, gold, the way on. This one waits for calm (2.4).
- **Several of a kind make one line:** "Poisoned. Frozen", "Killed 3", "Picked up 2", or the best drop and how many more.
- **Other people's words** are said whole, each as its own line, however late. Chat comes at the next silence, in a fight too.
- **Once sent, a line is done with.** Cut off by the player's key, it is not said again.
- **The player's own death** is told at once, who it was first: "claudetest was slain by Carver. You have died." The rest comes as the character lies dead,
  about a second later: "Press ESC to continue.", then the button. Until then the game takes neither that key nor a click on the button
  ([dying](engine-facts.md#dying)), and we ask for no key that does nothing. Backslash gives what has been said so far, and once all is said, all of it.
  The game's message comes 0.1 s after its screen, so the screen waits for it, half a second at most.
  The button waits behind those words, as the first answer of any question does, whatever key goes down meanwhile: only a key that
  goes to it, or asks for it, has it cut in. What was still to be said of the area goes with the player: no next enemy, no outcome.
- **What the game writes over the world** and is no thing's name, "You feel healthy.", is an outcome nobody asked for: it takes the place of
  one still to be said and follows one being said.
- **A death** is said once, whoever notices it: "Killed Fallen" when nobody asked, or "Dead" when that enemy's name was the last thing said.
  A key that asks about that enemy hears "Dead, Fallen". Of the last enemy about, "No enemies" says it all.
- **F names its target again** unless its name was the very last thing said, however long ago.

## 3. Vocabulary

One word per meaning, everywhere.

- Directions: the eight `arrowWords`.
- Rank, only when above ordinary: champion (the game's word) and `monsterUnique`.
- Quality, only magic, rare, set and unique (`itemQualities`): the colour others see.
- Outcomes: Arrived, Blocked, Surrounded, Pack dead, No known way, Out of reach, Refused, Locked, Waiting, Gone, Dead, Stopped, Used, Picked up, Dropped, Sold.
- An ordinary enemy's life, on request: unhurt, over half, under half, nearly dead. The game draws a bar without
  a number. Bosses keep a percentage.

**Left, right, up and down mean the arrows.** Anything else that uses those words is told apart like this:

- A hand or a side of the body always carries its noun: "left skill", "Right ring", "Right weapon slot". Never a
  bare "left" or "right", and never after a name and comma, which is where a direction goes.
- A stick or D-pad is named first: "right stick up". These are said in menus, hints and the tutorial.
- "Left" as in what remains is "remaining": `ammoLeft`, `sealsLeft`. "Arrows, 20 left" would be a place.
- Underfoot is "here", not "right here" (`scanAdjacent`, `teleportClose`).
- Never the screen: "the top of the screen" in full where a guide needs it, and no ear or speaker.
- No name of ours ends in a direction, since one follows it: "Upward stairs, right, 12", not "Stairs up, right, 12".
  `target-readout-tests` checks `placeFeatures`. Still close, and accepted: `compareHint`, "Left stick: right, the
  equipped item", is heard only while comparing.

Rules that keep thirteen languages and every synthesizer working:

- Never put a name inside a sentence. Token, comma, name. Russian's `walkTo` leaves the name in the wrong case;
  "Blocked, %s" is right everywhere.
- Never build a phrase from a kind word. "No enemies" and "No loot" are whole strings.
- Counts are "Enemies: 7", never "7 enemies", because plurals differ.
- Where a token would have to agree with the name, use a noun or impersonal form, as Russian does in
  `conditionsStarted`.
- Names come from the game, unaltered.
- No symbols, abbreviations, brackets or dashes. Pronunciation fixes go in the user's NVDA dictionary.

## 4. Word budgets

This table gives soft limits, not counting names. Shorter is better whenever nothing is lost.

| Phrase | Limit |
|---|---|
| Danger | 2 words |
| Outcome | 3 words |
| Jump or target readout | 4 words, then details |
| Unasked, in a fight | 4 words |
| Unasked, otherwise | 8 words |
| Re-orient, companion | one sentence each |
| Beating a deadline | a sound: the low-life heartbeat |

## 5. Keys

Not applicable here: the [target design](target-design.md) holds the agreed layout, and
[keyboard keys](keyboard-keys.md) the current map. Repeat last, review back and forward, re-orient, input help
and last error still need a key. No phrase names a key, except confirmations and answers to a request for help.

## 6. Learning and hearing again

Exists: a repeat key that reads the scanner's object afresh in play, and the focused text in menus. That is read
target. It cannot repeat an alert or an outcome. Missing, in order of value:

- **Repeat last:** the last phrase spoken, word for word.
- **Review buffer:** the last 100 phrases, stepped back and forward, in play and in menus. It holds what was
  spoken, cut off or digest, and mod errors.
- **Re-orient:** target, enemies, area. "Fallen Shaman, up, 8. Enemies: 7, mostly up. Blood Moor." The
  target leads because it goes stale fastest. An empty clause is left out.
- **Input help:** while on, a key says what it does and does nothing, the game's own keys included.
- **Help here:** what can be done in this place.

First run only: `pluginLoaded`, then how to reach input help. Later starts say `pluginLoaded` alone, which proves
the mod is alive, and what is switched off, if anything (7). The tutorial never speaks in a fight.

## 7. Failure and silence

Every change either speaks or logs why it didn't.

- **Mod trouble** is news, unless it answers a key: "Mod:", what failed, then any internal name. "Mod: off,
  walking." "Mod: unmapped, TradeScreen." Never just "error".
- **At startup**, what failed checks switched off is said once, behind the mod's version at the title: "Mod: off,
  walking, fighting" (`featuresOff`). It names features as a player thinks of them (`featureGroups`), not checks:
  walking, fighting, scanner, menus with the keyboard, reading in menus, sounds. Whatever is smaller is "some
  details", once. Which check belongs to what is the table in `src/feature_report.cpp`. With nothing off, nothing is said.
- **Why a key did nothing** is one of these, because each asks for something else of the player. None of them stands in for another.
  - The game can't be read: "Mod: can't read the world" (`worldUnread`). Try again; if it stays, report it. Never "Nothing found", "No enemies"
    or the name of some report.
  - The game took no such order: "Refused, Fallen" (`outcomeRefused`), or "Refused" alone (`refused`) when there is no name.
  - The player is dead: "You are dead" (`playerDead`), and the key does nothing. On the death screen that is every key of the mod, new ones
    too, but the few that work the screen, say something again or belong to the settings list (`KeyBindings::WorksDead`). The switches with keys
    of their own are no exception: the settings list has them.
  - The area is loading: "Loading" (`loading`).
  - The feature is switched off, by a failed check or by the player: "Mod: off, walking", the same words as at the title. For what no group
    covers, "unavailable" (`unavailable`).
- "unavailable" is otherwise for a control the game itself has greyed out (10.7).
- **Last error**, on request, with its internal name. Missing today.
- **A key press is never silent.** If the answer takes over 300 ms, say the target's name at once and the outcome
  when known.
- **Transcript:** `[speech]` lines in the plugin log hold each phrase and whether it interrupted. News also has its
  kind, and a line when it is discarded. A fact dropped unsaid has only its kind and number, since it was never worded. Still to add: the trigger.
- **Silence** is logged as `[speech] silent`, a reason, the kind and the text, once per event. The reasons, a
  closed set: no change, already named, below threshold, merged, no longer true, told by a key, settling in, game voice,
  switched off, player took over, interrupted, stopped, replaced, area left, player died, game left.
- **Settling in:** for 2 seconds after joining or changing area, what is already there isn't news. Places on a new map are
  the exception (section 9, 29). With the townsfolk announcer on (10.8), those already there are named after the area.

## 8. When the game's sound comes first

- **Voiced townsfolk:** don't read the text over the voice. Read it when the game's NPC Speech option is text only
  or can't be read. Choices are read as the player reaches them. Decided, 2026-12-25, with a setting that reads the
  text over the voice. Built ([native UI](native-ui.md)); say it again reads the held text while the dialogue is
  open. Still to add: keeping it in the review buffer, once there is one.
- **The player's own character's voiced lines** ("trialpal says: ..."): not read over the voice, by the same option and setting as townsfolk.
  Built for the ones that refuse an order, "I can't use this yet.": the mod's own answer says why. What the character says on
  entering a place is still read.
- **Cinematics:** only the audio description, if on.
- **Blows, spells, potions:** the game's sounds are the feedback.

## 9. Decisions log

All 2026-12-25 unless dated, chosen while writing this contract. The owner has since agreed to 1 and 5. They were told of 2 and
3 and raised no objection. The rest are unratified. Each names the alternative.

1. Bare yards after the direction, not "12 units" before it.
2. Life spoken at 50, 25 and 10, falling only, not at eleven steps both ways, cutting in only from 10 down.
3. Drops from rare up are spoken; items walked over, townsfolk, rooms and places are not, rather than the reverse.
4. A party member's low life is spoken, not left to a request, which would come too late to help.
5. Voiced dialogue isn't read over the voice. Reading it at once is faster, but is two voices in one ear.
6. The next target is named with its direction, not "Dead, Fallen. Fallen Shaman, left."
7. Only life may cut in unasked, 4 times a minute at most, and nothing holds it back. Effects used to do both.
8. Unasked speech in a fight goes stale, rather than all being said late. (2026-12-30: spaced by silence, not by 2 seconds.)
9. Menus wrap, and say neither "Start" nor "End" (the owner, 2026-12-30). Stopping instead is a setting; wrapping being the
   default, and a held arrow stopping at the end without repeating, are unratified. No click: it competes with cues.
10. Rank and quality lead the readout, so "unique" is heard before "Ring", rather than after it.
11. Re-orient counts enemies and gives their main direction, rather than a separate crowd command.
12. Ordinary enemies' life is a band and bosses' a percentage, rather than a percentage for both.
13. An outcome that can't be read is "Arrived", never "Refused" (2026-12-26). The alternative, silence, breaks the rule
    that a key press is answered.
14. "Refused" waits 5 seconds for stairs or a portal and 2 for a teleport pad, not 1 (2026-12-26): a level has to load, and a second warp sent meanwhile closes the game.

Chosen 2026-12-26, while building it. All unratified.

15. An item arriving in the bag is "New, Ring", not "Picked up, Ring": the same event covers purchases, gifts and
    items taken from the stash, where "Picked up" would be wrong.
16. The life key also says the harmful states on the player, because their endings are no longer said.
17. Which quest a new objective belongs to is left to the quest log, so the objective is heard first.
18. A drop is said with its direction and no distance, and waits 300 ms for the rest of the pile.
19. A harmful effect's ending is a setting of its own, off, until there are presets to put it in. A shrine's ending is
    still said, because no key tells whether the blessing is on.
20. With the townsfolk announcer off, the chime for a quest mark overhead still plays.
21. A quick cast leaves out the skill's name (10.2), with a setting to bring it back.
22. Assassin charges, and trouble in the mod itself, are news and no longer cut in.
23. A held jump key steps once, rather than at a pace a listener can follow: one press, one answer, and a tap is never
    made to wait for the pace.

Chosen 2026-12-27, from the first run in the game. Unratified.

24. A screen change says nothing, since each screen names itself; joining a game is "Loading", as its area is named only seconds later.
25. The list of skills opens with the hand in the game's own words, "Right Mouse-Button Skill", then the skill and its key. The game's hint about F1 to
    F8 is said only when our own keys can't assign.
26. The tutorial's question waits until the reader is silent, 10 seconds at most, so that the arrival is heard first.
27. A level gained is said with the points to spend, both counts even when one is zero, and waits its turn.
28. A skill point spent says the skill, its new level and the choices left. One that isn't spent says "0 Skill Choices Remaining" or
    "unavailable", not what the skill needs, which its description has.
29. "Found" is for what this map adds. In a town the stash and the waypoint are never found, since every town has them, and the ways out
    are not when they are listed on arrival; the page keys have them all. This holds for the first visit too. Outside a town every map
    is new, so an entrance or waypoint beside the arrival is said, after the area's name. A quest object is said anywhere.
30. The game's own wait box is read only once it has stayed for a second. "Connecting to Battle.net" is one, gone in 18 ms.
31. F on a way out too soon after the last is "Waiting" and its name, and is done when the area has settled, rather than "Refused".
32. A walk that is stuck and tries another way says "Blocked, going round" each time, without the name, which the end has.
33. A plain question opens with its own words. "Confirmation Modal" before it and "Confirmation Modal closed" after it are gone.
34. Enter in a dialog on something that is no button is "Not on a button", rather than the game's own yes. In other menus
    Enter clicks what a key brought the cursor to. With nothing touched yet it is the game's, except over the bag, the
    stash and a trade (on a text, and over those: 84, 102).
35. A skill put in a hand from the list says the skill, then the hand in the game's words: "Attack, Right Mouse-Button Skill".
36. A class is "Paladin, checked" as the game takes the click, without the description, which was said on coming to it. Once the
    cursor has gone on, that waits its turn instead of cutting in.
37. The first of two presses at the tutorial's question says what the second does, "Not now? Press again". It stands until another key (88).
38. A hand that can't be given back its skill after a skill key says what it holds now, "Right skill, Fire Bolt", as news; a lost aura is still "Off, Prayer".
39. A skill key that takes the place of one not cast yet says its own skill's name, "Ice Bolt", cutting in. Naming the dropped one, "Stopped, Fire Bolt", would be longer
    and about what no longer matters.

Chosen 2026-12-29. Unratified.

40. An item dropped or sold says so with its name, "Sold, Buckler, 12 gold", and only once it is seen on the ground or paid for. An item sold
    with another in the same moment is said without its sum, rather than with a guess.
41. K gives the player's own corpse, or the way to where they died, before nearer objects. Only by distance it was the last of a long list.
42. What is switched off at the start is named by feature, and small losses as "some details", rather than by the name of each check: the log has those.

Chosen 2026-12-30, for the main menu and dialogs. All unratified.

43. Play is no stop of the main menu's lists: Enter on a character does the same. The alternative is one more press past it.
44. The things to do are ordered by how often they are used, Multiplayer first and Exit last.
45. Tab goes round the lists even with wrapping off. A held Left or Right stops at the last list.
46. The main menu's news and links are no longer read by themselves (`main-menu-news`, now off).

Chosen 2026-12-30, for the skill tree. All unratified.

47. The first press on a skill says "Level 4? Press again" and then what the next level gives; the second spends. A
    setting makes one press spend.
48. A skill says what is in its way only with a point to give: with none, every skill is off and none of them is at fault.
49. Alt+A on a skill, the game's reset, asks too ("Alt click? Press again"): where the reset is off, it may be a plain click.

Chosen 2026-12-30, for the multiplayer window and boxes of text. All unratified.

50. Coming to a box doesn't type in it; Enter does. It costs one press, and the menu's keys work on every box until then (the owner, 2026-12-30).
51. A password's echo is its length with the noun, "7 characters": a number alone could be taken for the digit typed.
52. Hosting and joining say the whole character, "Joining as trialpal, Level 3 Paladin", as the key is pressed. It isn't said on
    coming to the button, where backslash has it, so that passing by stays short.
53. Enter on a game joins it. A game's description and pages wait for J or for their tab.
54. "No answer yet" comes once, 3 seconds after a game was asked for, if the loader has shown nothing at all by then: a button that
    did nothing and a slow one sound alike. The loader's own wait is read out instead, and lasts until it ends.

Chosen 2026-12-30, for the speech faults. 55 is the owner's; the guard in 56 the owner saw and raised no objection to. The rest to 64, and 69, is
unratified.

55. F always puts enemies before loot: what is chosen, else the nearest enemy on screen, said with its name and direction, else the nearest
    thing to use, else "Nothing near" (the owner, 2026-12-30).
56. After a kill, F with no enemy on screen says "No enemies" and doesn't walk the character off to loot, until the player has been told so once,
    by F or unasked: the press was likely meant for the enemy that died. The next one goes for loot. Our choice, under the owner's rule on time.
57. A key is answered at once, and a death it didn't ask about waits for a silence, on its own (2.9).
58. An outcome waits for a silence, until a newer one or another area, rather than being dropped when another key is pressed: whether the potion was picked up still matters.
59. An enemy a key takes by itself is said with its direction and no distance: it is near, and the direction is what tells it from the last one.
60. "Can't read the world", refused, dead, loading and switched off each have words of their own (7), instead of "unavailable" for all.
61. Gold that F was pressed at is told as the outcome of that order (72). Gold walked over is news, and its sum waits for calm.
62. A scroll, key or tome that may have gone to somebody else is "Arrived, Scroll of Town Portal" when the player's own stack can't settle it,
    by decision 13. Silence was the alternative.
63. The way to where you died names only the next way out or waypoint, not the area you died in as well.
64. Arriving at unexplored ground is "Arrived" alone: by then it is explored.

Agreed by the owner 2026-12-30, not yet heard in play.

65. When a name was the last thing heard, what became of it is the word alone: "Picked up", "Dead", "Arrived", "Out of reach".
66. A grey item says "Socketed" or "Ethereal", never "silver", which tells nobody anything.
67. A new area is its name alone, "Blood Moor", not "Entering The Blood Moor".
68. The scanner says neither "Start" nor "End", for any kind of thing: coming round to the other end just reads that item. The owner knows a list of
    one then sounds like a full circle. Keeping the words for some kinds would be inconsistent.

69. A death nobody asked about is "Killed Fallen", without a comma, also when the player has gone on to another enemy, and never "Killed 1". A boss's is
    "Killed Andariel". Chosen by the coordinator on 2026-12-30, not yet agreed by the owner. "Dead, Fallen" stays for the answer to a key, and for the
    mercenary and friends.
70. Each sort of announcement is on or off. The levels, "cuts in" among them, are gone (the owner, 2026-12-30).

Chosen 2026-12-30 while building 2.9. Unratified.

71. A held attack that goes on to the next enemy tells an ordinary death by that enemy's name. A champion's, a unique's or a boss's death is a line of its own.
72. A pile F went for is "Picked up" when its name, with that very amount, was just heard (65), else its sum alone, "450 gold".

Chosen 2026-12-31 from the runs in the background. Unratified, and nobody has heard them. [Why](devlog/2026-12-31-in-play.md).

73. On the death screen every key is "You are dead" unless it is on the list of those that work there, rather than only the keys on a list of the
    living's. So D, Shift+A, U and the switches' own keys are too.
74. A death drops what is still to be said of the area; what others write, quests and the like stay.
75. "Used, Mana Recharge Shrine" and then the game's own words, both whole, rather than a wait for the game's words.
76. Stamina speaks only as it runs out, not at 50, 25 and 10.
77. The first answer of a question queues, though a key was pressed while the question was being read.
78. The character's own "I can't use this yet." is left to its voice.

Chosen 2026-12-30 while fixing the menus ([why](devlog/2026-12-30-menus.md#after-the-runs-in-the-background)). Unratified.

79. A place is named when the readers have looked and the game owes them nothing, and not after a time. A list's name and the place are one line, the title is not
    part of it.
80. The act and the quest are one line, where they were two.
81. "Dropped, 2 gold", or "Refused, 2 gold" if it stayed. Nothing said so before. A sum put in a stash keeps its own words.
82. The settings list stays open till the player shuts it.
83. A control without words is its role alone. Its internal name spelled out, "Community Link", was turned down: it sounds like the game's own words and is a guess.

Chosen 2026-12-31 while fixing the menus ([why](devlog/2026-12-31-menu-outcomes.md)). Unratified.

84. Enter on a text the player went to is "Not on a button" in every menu, not only in dialogs. The game opened its chat there.
85. D with an item in hand is "Refused, Bolts" on every place: over another item, an empty cell, a slot or a belt key.
86. The headings of a game's extensions are said once, before the first of them.

Chosen 2026-12-31 by an assistant, for the death screen ([why](devlog/2026-12-31-death-words.md)). Unratified.

87. The death's words come in two parts: that you died at once, "Press ESC to continue." and "Continue" only as the game takes the key. The alternatives
    were one line that asks too early, as before, and keeping the player's Escape for them till the game takes it.

Chosen 2026-12-31 by an assistant, under the owner's rule on time ([why](devlog/2026-12-31-questions-and-news.md)). Unratified.

88. A question that wants a second press stands until something else happens, with no limit of time. Shift+O's ends silently on any other key, another area, a window
    opening or closing, or death, and the next press asks again. The tutorial's is asked again at once, as before.
89. Loot is what the game shows falling, and a pile is said as the last of it lands. What only came into sight lying there is no news, however long after arriving.
90. A building or a cliff stairway is named again once the player was off its screen, and a room or place whose threshold is walked along is named when the
    character stands in it or is a tile further in. Before, both went by seconds.

Chosen 2026-12-31 by an assistant, for the menu keys ([why](devlog/2026-12-31-menu-presses.md)). Unratified.

95. A click key pressed anew acts or answers. One that can't act safely until the last one's outcome is told is "Not yet", and does nothing; that outcome
    still follows. Holding the key acts once. Which of the two it is goes by whether the key came up, not by a time.
96. Filling the belt says "To the belt: 3" once the game shows them there, "Nothing for the belt", or "Refused" (with an item in hand "Refused, Bolts").
97. Ctrl+Tab in a shop, where no other menu opens beside it, says where the cursor is again, as at an end of a list. The game menu would shut the shop.
98. Enter on the help button beside the version list in character creation says the version chosen: "Game Version, Reign of the Warlock".
99. Texts put one after the other get no full stop after one that ends in a colon or a stop of its own: "Gold: 350".

Chosen 2026-12-31 by an assistant ([why](devlog/2026-12-31-updates-and-time.md)). Unratified.

100. A key for one of the game's screens, in a menu beside which that screen doesn't open, is "Unavailable". It goes for Alt+C and Alt+Q and for the game's own I, B, T, O, P, M, C, Q and H, beside a shop, the stash, a townsperson's
     choices and the game menu. A key that opens or shuts anything says no more than the window does.
101. In a text Left, Right, Home and End say the character as the caret comes to it, also while the key is held. Before, a held key was read only where it stopped, and that only on a slow screen.

Decided by the owner, 2026-12-31 ([why](devlog/2026-12-31-owner-yes.md)). Not played by them.

102. Over the bag, the stash and a trade Enter opens no chat: on anything it can't act on it is "Not on a button", as in
     every other menu. A button there is pressed once the cursor has been moved to it. In play, with no window open,
     Enter opens the chat, so to write to a friend the window is shut first. The chat, once open, keeps its Enter.
     A shop's question before buying keeps the game's Enter, which answers it (an assistant's reading of "real
     buttons"; unratified).
103. With the controller, A on a skill that can take a point asks first and spends it on the second press, with
     Enter's question and words, under the same setting. Any other button, a stick, a trigger, another tab and shutting
     the window end the question. A held A spends nothing.
104. Hiring says "Hired, Annor, 220 gold", once the gold has gone and that mercenary is in service, before the
     townsperson's "talk". The mod asks nothing of its own, since the game asks before it replaces one. A refusal
     keeps the game's words; a name or price that is unknown is left out.

Of 2026-12-31, for S among enemies ([why](devlog/2026-12-31-s-when-ringed.md)). The owner agreed that S runs through a gap
and names whom to cut through when there is none, that it prefers ground already seen, and that these lines have no
direction.

105. "Surrounded" when enemies are on every side and "Blocked" when walls shut some of them, each with the enemy. The
    alternative is one word for both.
106. The enemy is said by rank and name without a direction, and Tab's readout says where it is.
107. It is said only once the character has come to a halt, unless it answers the press, and again only for an enemy of
    another name, once the one named is dead, or from 5 subtiles away.
108. The next plain Tab names that enemy first. The alternative, choosing it as S says it, takes the player's target away
    unasked.
109. S says nothing while it runs, through a gap or over open ground. It was "Gap", and the direction at every turn; the
    owner, 2027-01-01: feedback, but chatter for no good reason.

Of 2026-12-31, for packs of enemies ([why](devlog/2026-12-31-packs.md)). The owner decided the keys, boss or middle, and that a pack is gone through without
asking; the lines are an assistant's proposal, not played by them.

110. A pack is said as one line: "Bishibosh, Fallen: 7, up right, 15", the boss first and left out of the count. With Ctrl+B at another than the boss it is
     "Fallen: 7, up, 5. Bishibosh". With no boss the commonest name stands for all, and a champion is counted among them, "Champion, Fallen: 4, up, 9". A pack of
     one is said as any monster.
111. Within a pack nothing is said of moving to the next member, or of a member's death. A boss's death is told; of champions, only the one named as the boss.
     Nor do F or a walk name the member they set out for: the blow and the steps are heard, and the pack was named.
112. The end is one line, once: "Pack dead" while other enemies are on screen, else "No enemies"; "Gone" when the last was lost unseen; "Out of reach" once for
     a held key that can reach none.
113. Comma describes, name first, without where it is (10.9). Decided by the owner, 2027-01-01; the lines are ours.
114. A chest that stays shut because it is locked is "Locked, Chest" and not "Refused, Chest" (2027-01-01): the player can do something about it. Always with the name.

## 10. Phrase book

### 10.1 Jumps, scan and read target

One form for all: **exception, name, direction, number.** Then a full stop and details, which the next key press
cuts off. The exception is what sets this one apart, and is usually absent. Direction precedes distance because
loudness hints at distance, while one ear has no hint of direction.

- **Enemy:** "Fallen, up right, 4." "Unique, Bishibosh, up, 12. Magic Resistant, Fire Enchanted." Details:
  enchantments, immunities, minion. Undead or demon, and life, only on read target. An enemy a key takes by itself has its rank and
  no details, "Unique, Grief Tongue the Cold, down right"; an outcome has the name alone, "Killed Grief Tongue the Cold".
- **Loot:** "Rare, Ring, left, 3." "Ist Rune, down, 6." "Crystal Sword, right, 5. Sockets: 4." Gold with its amount: "42 gold, right, 2."
  A grey item says "Socketed" or "Ethereal", not "silver" (66). A superior or low-quality one is called as the game calls it, on the
  ground as in the bag: "Superior Dagger", "Crude Club".
- **Object:** "Chest, left, 7." `corpseOwn` comes first in the list, then where you died, from another area with the next way out, "where you died,
  Blood Moor, right, 86", or the waypoint and where to go by it, "where you died, Waypoint, Dark Wood, right, 86". Used chests and shrines aren't listed. An open
  Chaos Sanctuary seal is, because the fight depends on which are left: "Opened, Seal 3, up right, 12."
- **Exit:** the destination, never the sign's "To The Den of Evil", in the terrain overview too. "Den of Evil, up left, 40." Detail:
  "unexplored" if nobody has been there. A portal is `portalOwned`.
- **Teleport pad:** where it leads is a detail: "Teleport Pad, left, 12. Leads somewhere new."
- **Player:** "Raine, down, 20." Below half life: "Raine, down, 20. Life 40." "Dead, Raine, down, 20." (Of a friend this is a state, not an outcome; the direction behind it tells them apart.) In
  another area: the name, then `inArea`, no direction.
- **Townsfolk:** "Akara, up, 12." With an exclamation mark overhead: "Quest, Akara, up, 12."
- **Unexplored:** "Unexplored, up right, 30", measured to its near edge. Places that can be entered now come first. Within each part
  the order is by rooms away, not by the number said, so the numbers can jump about. After a
  refused walk the first is the place it named.
- **No known way there** is the first detail: "Chest, left, 7. No known way." Only when the route search said no,
  not when it couldn't look.

Pressing again:

- A key held down answers once. Its repeats would each cut the last name off.
- The next nearest not yet heard in this pass (unexplored ground: the next in its order), so moving enemies can't trade places forever.
- Past the last comes the nearest again, back past the first the farthest, each just read (68).
- The next press begins at the nearest once the spot of the last press is off the screen, the area changed, what was said last is dead, taken or gone,
  or another kind was asked for. The current target counts as heard. A few steps end nothing, or pressing on the run would only ever name the nearest.
- The scanner and the companions' key begin again the same way, but for the thing that is gone.
- None: "No enemies", "No loot", "No objects", "No exits", "No players", "No townsfolk", "No unexplored ground".
  The old target stays. With a loot filter hiding some: "No loot. Filtered: 3."
- Page-key browsing uses the same readouts, naming the kind when it changes. Never "2 of 5".

A pack, by B (110):

- "Bishibosh, Fallen: 7, up right, 15." "Fallen: 8, up right, 15." "Fallen: 7, up, 5. Bishibosh." Home says the same of those still alive, and with the boss
  aimed at, its enchantments and immunities follow.
- None: "No enemies", and an earlier choice stays.

### 10.2 Actions

The start says the target's name alone; the key already said the verb. Then one outcome: **token, name.**
The start answers the key and cuts in; the outcome waits for a silence (2.9). Of a held attack only the words of the look its press begins with cut in.

- **Accepted:** "Akara." Silent if its name was the very last thing said. Said all the same when the order takes the place of a
  skill key that had yet to cast, so that the player doesn't wait for the cast.
- **Arrived:** "Arrived, Akara." Not said when the arrival speaks for itself: a conversation, an item, a new area. At unexplored ground: "Arrived."
- **Done:** "Used, Chest." A shrine's gift, in the game's words, stands for "Used", or follows it when it comes later. "Picked up, Ist Rune.", or "Picked up." alone when the item's name has just been heard (65). Gold gone for is "Picked up" when just named with that amount, else "450 gold"; gold walked over is its sum once it is calm. "Dropped, Buckler." "Sold, Buckler, 12 gold." "Drunk, Minor Healing Potion."
- **Blocked**, once replanning gives up: "Blocked, Akara." Also when a shut door or a thing stands in the only way over
  ground the player knows. It follows, worded as K does, when it can be told: "Blocked, Den of Evil. Door, up, 4."
  While another way is still tried: "Blocked, going round."
  A held arrow with no step that way: "Blocked, up", once per wall. It cuts in when it answers the press, and waits after a walk.
- **Waiting**, for a way out used too soon after the last: "Waiting, Catacombs Level 2", then what the use brings.
- **No known way:** "No known way, Den of Evil", for what walls or unknown ground cut off, whatever the command. If exploring may open one, where to go
  follows, worded as H does: "No known way, Den of Evil. Unexplored, up right, 30." The next H names that place first.
- **Out of reach**, no line or path for an attack: "Out of reach, Fallen." Once per target per hold.
- **Refused:** also a skill that can do nothing with the target chosen: "Refused, Unsummon." Else sent, but nothing changed: in the bag and for a weapon swap by the time the game has answered ([when](inventory.md#when-an-answer-is-over)), elsewhere within a second. What comes late after all is told too. "Refused, Chest", then the game's reason if it shows one, and "Locked, Chest" for one still locked (114). Always with the name. An item there is no room for: "Refused, Short Bow".
  Also a weapon swap, or a skill without mana, once per hold.
- **Got there, and no more is known:** "Arrived, Lever." For what gives no sign that can be read ([which sign for
  what](current-target.md#what-came-of-it)).
- **Target lost:** "Gone, Ring." Briefly out of sight isn't gone. Gold is never "Gone" when the player has more than before.
- **Nothing selected:** "No target.", only when a key needs a target and none is chosen. F with no enemy, loot or chest on screen: "Nothing near."
- **Stopped** by its key: `walkStopped`. By the arrows or another action: silent.
- **Walking to a friend:** "Raine", then "Arrived, Raine" or, when stuck, "Blocked, Raine". If they change area,
  say where they are now, and the walk ends.
- **Toward an enemy:** as a walk. **Away:** nothing while it runs, by whatever way: the running is the outcome.
  No gap: "Surrounded, Fallen", or "Blocked, Fallen" with enemies on one side and walls on the others; an elite keeps its
  rank, "Surrounded, Unique, Bishibosh". No way out even without them: "Blocked". Each again only for another enemy or from
  5 subtiles away (107) ([W and S](back-away.md)).
- **Filling the belt:** "To the belt: 3", "Nothing for the belt", "Refused" (96).
- **An item key in the bag:** the outcome first, then what the cursor is on after it, neither cut off: "Equipped: Buckler", "Amulet. Unidentified".
- **Skills and potion keys in play:** silent when they work, skill names included. Otherwise "No enemies", or "Empty" for a potion key whose slot is.
- **A skill key pressed instead of another,** which is then not cast: the new skill's name, "Ice Bolt".
- **A hand that keeps a key's skill,** because its own didn't come back: "Right skill, Fire Bolt", or "Off, Prayer" for an aura.

### 10.3 While attack is held

Said, in order of claim on the ear:

1. Danger.
2. **Target dead, taking the next** (setting): its name and direction, "Fallen Shaman, left". The new name reports
   the death. If the name is the same: "Next, left." Several kills within a second: only the final target.
   F with nothing chosen says the same form, always with the name.
3. **Target dead, stopping** (setting): "Killed Fallen." Several waiting: "Killed 3."
4. None left: "No enemies", once, in place of the death. Of a pack, 111 and 112: members' deaths are silent, no switch is said, and its end is "Pack dead".
5. A champion, unique or boss coming on screen: "Unique, Rakanishu, up." Once each.
6. Boss life falling through 75, 50, 25 and 10: "Andariel, 48 percent" (`bossLife`), then "Killed Andariel." A death
   is said once, by whichever part of the mod sees it first.

Merged: life with mana, drops that wait together, and effects beginning together.

Never said: blows, misses, damage, ordinary enemies appearing or their life, others' kills, the game's nameplate
for anything but the target, buffs renewing.

### 10.4 Danger, life, mana and mercenary

- **Life:** falling through 50 is news; through 25 and 10 it cuts in. "Life 23": the real figure, without
  "percent". Several steps at once speak once. A step rearms 10 points above it. Rising is silent.
- **The heartbeat** at 25 percent stays, since it works at any speech rate.
- **Mana:** falling through 20 is news, "Mana 18", rearmed at 30. Casting empties it by design.
- **Stamina:** only running out is news, "Out of stamina", because the character walks from then on. It rearms at 10 percent. What is left is in the full report.
- **Mercenary:** falling through 25 is news, "Mercenary 22", then "Dead, Mercenary."
- **Asked:** "Life 23, 47 of 203." The full report adds, in this order: effects, broken or low gear, ammunition, stamina if not full, the mercenary, minions, running skills and experience. When the orb can't be read: "Life
  unknown", then what to switch on.
- **Effects:** "Poisoned", "Frozen", "Stunned". A curse is its name alone. Endings are digest, or in verbose
  "Ended, Amplify Damage."
- **Gear:** "Low durability, Gloves", then "Broken, Gloves." Ammunition as in `ammoLeft`, at 20 and 5.

### 10.5 Drops

- Spoken as they land on screen: quest items, runes, sets, uniques, rares. "Unique, Ring, right." Setting: also
  magic, or without rares. Friends can take loot, so this can't wait for a jump.
- Several at once: the best, then a count. "Unique, Ring, right. 3 more."
- Everything else is a sound. What the player drops, or what was already there and wasn't seen to fall, isn't a drop (89).

### 10.6 Friends

- Deaths, joins, leaves and level-ups: the game's own message, unchanged.
- A party member falling through 25 percent: "Raine, life 22", rearmed at 50. Others see it on the portrait.
- A friend's portal appearing in this area: `portalOwned`.
- Chat: name, then the whole text. Trade: "Trade request, Raine." A friend changing area is digest.

### 10.7 Dialogue and menus

- A panel opens with its name and first item. Closing by key is silent, otherwise `panelClosed`; the chat goes by the same rule. A
  key counts when the window went in the next two updates after it, or within a quarter of a second (`close_cause`).
- The title is a line of its own, and what stands in the window waits behind it. A list's name and the place in it are one line: "Belt. Key 1, Empty".
- A place is named once the game has its words, and is never called "Empty" before (79).
- A control the game gives no words is its role alone, "button" or "text field". An internal name is never said.
- A number at its limit says the number again; "unavailable" only when it can't be changed either way.
- In a box being typed in, a key that moves says the character it came to, a space by its name, and "Blank" behind the last. Of a password it
  says the place, "3/8". Backspace or Delete with nothing to take: "Blank". What a key adds or takes is all that is said, in the middle of
  the text too; what replaces something says the whole text.
- A click where there is nothing to click, such as a line of the character's stats: "Not on a button". An item in hand that a belt key or a cell won't take, or that D
  was pressed with: "Refused, Bolts".
- Gold dropped: "Dropped, 2 gold", or "Refused, 2 gold", then what the cursor is on. An item laid down is "Placed in Row 1, column 3" and is not named again, and the place an item is
  taken from says only "In hand".
- An arrow with no control to go to reads a townsperson's words again. Ctrl or Shift with an arrow, where nothing has lines: "Nothing more".
- A switch whose name ends in a verb has a comma before its state: "Status effects ending, on".
- Moving focus cuts in and speaks only what changed. A changed value speaks alone.
- A control, whichever reader finds it: name, role, value, states, "unavailable", with commas, then a full stop and what explains it.
  "Difficulty, dropdown, Normal. Filter by difficulty." In a game most have no role: "Stony Field, undiscovered."
- A place is named once for each time the player comes to it, whichever reader finds it first; a later one adds only what is
  new. The same goes for coming back to it as what covered it closes, and for a changed value ([`place_speech`](architecture.md)).
- A key that leads to the same place, or asks for it again, always has it named, however lately it was said.
- In a menu of a set order an end has no word of its own: wrapped, the other end is named; stopped, the same thing again. A
  held arrow is silent at the end. Backslash adds the place in the list, "1/3". Menus never say "Start" or "End".
- A box of text is "Typing" once the game takes letters for it, never before; "Can't type in this box" when it won't,
  "Typing stopped" when it no longer does, "Out of the text box" after Escape. After Enter the next control is all that is
  said. A letter the box refuses is "Not accepted", an empty paste "Nothing pasted". Unratified.
- The bag's lists are headed by name, "Inventory, items: 11" the first time, then "Equipment", "Belt", "Stash, Gems".
  With the stash open its tab leads the first words: "Personal. Inventory, items: 11", without "Stash", since the player knows they opened it (the owner, 2026-12-31).
  A cell under a held item is "Free, row 2, column 3" or "Over Cap, row 2, column 3". U with an empty hand is "Room for
  3 by 4. Free: 12", or "Full"; with an item and no place, "No room". After Alt+S, "Sorted" and then the same words. An
  item put on by key is "Equipped: Short Sword". A belt cell on the keyboard is "Key 4". All of these unratified.
- The skill tree opens with the points and the tab, "1 Skill Choice Remaining. Offensive Auras", then the skill:
  "Might, 1, Q". A tab come to later is named alone. A blocked one, with a point to give: "Holy Freeze, 0, Needs: level
  18" or "Needs: Might", else "unavailable". The first press: "Level 2? Press again". With no points, a press says "0
  Skill Choices Remaining". U with points and nowhere to put them: "No skill can take a point". Backslash: "3/10,
  Offensive Auras, Row 2, column 1, 0 Skill Choices Remaining". A description ends "Needs: Might" and "Leads to:
  Fanaticism". All of these unratified.
- What is first read under a tab waits for the tab's name, and does not begin with it again.
- The quest log opens with its title, then the act and the quest in one line: "Quest Log", "Act 1. Den of Evil. Kill all the monsters in the
  Den." An act that is not reached is "Act 2, unavailable", there and at a waypoint.
- A shop's answer in the box beside it ("You do not have enough gold for that") cuts in while the cursor stays on the goods.
  When the box closes, the place the cursor is on is named again.
- Confirmations: the question once, then the button the cursor is on by the text on it. With a pad, the question and its two buttons.
- Items: quality, name, unmet requirements, comparison. The rest by line, on request.
- Quests: the objective's new text only.

### 10.8 Quiet by default

The tap that marks the nearest townsperson or player is off, with its setting kept (the owner, 2026-12-27).

The jumps replace these, so each is off with its setting kept: nearby item speech (`itemSpeechEnabled`), the NPC
announcer (`npcEnabled`), room passages (`roomsEnabled`), place names inside an area (`placesEnabled`). An area's
own name is always spoken, alone: "Blood Moor" (67). The owner decided the NPC announcer on 2026-12-31: townsfolk are not named as the player
walks past or arrives, and the scanner and every key still name them. The rest are unratified.

### 10.9 What comma describes

The name, then the details, never where it is: the jumps and Home say that. A skill over or a Shift held changes nothing.

- **Enemy:** "Fallen. Over half. Minion". Life is a band (section 3), a boss's a percentage in the head; then nature, enchantments and immunities.
- **Player:** "Raine. Life 40, in Lut Gholein", the area only when it is another. Another player's level isn't read.
- **Way out:** "Blood Moor, unexplored", or "Cave. Dark Wood" with where it leads.
- **Ground item:** its label.
- **Townsperson with a quest mark:** "Akara. Quest". A teleport pad and a Chaos Sanctuary seal have their notes.
- Nothing to add: "Warriv. Nothing more". No target: "No target". A lost or dead target is told as Home tells it.
- **A skill**, comma held with its key: "Prayer. " and the game's description with the numbers of the player's level, without those of the next. Where that can't be built, the game's
  plain sentence, with no numbers rather than wrong ones. A key with none: "Empty".

## 11. Before and after

This table lists the inherited phrases most worth changing, with the reason for each. The top of this page says
which are built.

| Now | Becomes | Why |
|---|---|---|
| `surveyEmpty` | one "No ..." string per kind | An inserted noun breaks grammar |
| `vitalsLife`, `vitalsMana`, `mercenaryLife` | "Life 23" | Drops "percent" from the most urgent phrase |
| `conditionsStarted`, `curseStarted` | "Poisoned", the curse's name | "You are" is always true |
| `itemArrived`: "New in inventory: Ring, Row 1, column 4" | "New, Ring" | The cell can wait for the bag |
| `placeFound`: "The radar has logged a new place: Crypt" | "Found, Crypt" | Seven words before the news |
| `itemInHandWorld`: 21 words | "Holding, Ring" | An alert, not a lesson |
| `faultAction`: "Mod action failed. ..." | "Mod: action failed, stopped" | Drops the courtesy, keeps the source |
