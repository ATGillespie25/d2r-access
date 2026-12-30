# Speech design contract: Diablo II: Resurrected

What the mod says from now on, in what order, and when it stays quiet. [Target design](target-design.md)
decides how the game is played; this decides how it sounds.

**Built** 2026-12-26 and tested without the game, not yet heard in it:

- The tier table (2.5), its danger at 25 and 10 percent, and the quiet defaults (10.8).
- Life, mana, mercenary, effects, gear and ammunition (10.4), boss life (10.3), drops (10.5), a party member's
  low life and trades (10.6), gold summed over 2 seconds (10.2), quest news (10.7).
- Quality before the name in item readouts, and an empty category's own phrase in the scanner.
- Section 11, and the outcomes of walking and acting.

**Not built:** spacing and staleness of news in a fight and the presets (2.4), the review buffer, repeat last,
re-orient, input help and last error (6),
a champion or boss coming on screen (10.3), a friend's portal (10.6), a skill's state in its first words (2.1):
the level comes only with the game's tooltip, so the skill is named first and its state is the first line of detail.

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

- In a fight, unasked phrases start at least 2 seconds apart. Setting: 1 to 5. Danger ignores it.
- One phrase per kind may wait; a newer one replaces it. After 3 seconds in a fight it goes to the review
  buffer unsaid, logged as stale.
- "In a fight" means attack or a skill key was held within the last 3 seconds.
- Presets. Terse: danger, target, outcomes. Standard, the default: also elites, bosses, drops, friends. Verbose:
  also effects ending, and places.
- Unratified.

### 2.5 Tiers and interrupt budget

- **Answer:** the reply to a key press. Cuts in.
- **Danger:** life falling through 25 or 10 percent. Cuts in unasked. Nothing else does. Being frozen or stunned
  waits its turn, since there is nothing to do about it until it ends.
- **News:** waits its turn. Everything else that is spoken, mod trouble included.
- **Digest:** never spoken unasked. Review buffer and log only.
- Budget: 4 unasked interrupts a minute. The usual 6 is too many for a shared ear.

This table gives the new default for each `SpeechPriority::Kind`: almost everything waits.

| Kind | Default |
|---|---|
| `LifeAlerts` | cuts in when urgent: 25 and 10 percent |
| `Arrivals` | cuts in, since it answers a key |
| `Places` | cuts in for a new area's name |
| All others | waits its turn |

Two faults were fixed ahead of it, in [the speech queue](speech-priority.md): nothing holds back danger, and
news not yet started survives an interrupt until said or stale.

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
is right. Distances are **units** (one collision subtile): a step of the character covers several.

### 2.8 Telling same-named things apart

- In the field: position. Two Fallen are "up right, 4" and "down, 9". Never a number or id.
- Players, portals, corpses: owner.
- Quest objects with a visible mark: the mark, as in `cairnStoneSymbol`.
- Menu slots: row and column.

## 3. Vocabulary

One word per meaning, everywhere.

- Directions: the eight `arrowWords`.
- Rank, only when above ordinary: champion (the game's word) and `monsterUnique`.
- Quality, only magic, rare, set and unique (`itemQualities`): the colour others see.
- Outcomes: Arrived, Blocked, No known way, Out of reach, Refused, Waiting, Gone, Dead, Stopped, Used, Picked up, Dropped, Sold.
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
  spoken, cut off, stale or digest, and mod errors.
- **Re-orient:** target, enemies, area. "Fallen Shaman, up, 8. Enemies: 7, mostly up. Blood Moor." The
  target leads because it goes stale fastest. An empty clause is left out.
- **Input help:** while on, a key says what it does and does nothing, the game's own keys included.
- **Help here:** what can be done in this place.

First run only: `pluginLoaded`, then how to reach input help. Later starts say `pluginLoaded` alone, which proves
the mod is alive, and what is switched off, if anything (7). The tutorial never speaks in a fight.

## 7. Failure and silence

Every change either speaks or logs why it didn't.

- **Mod trouble** is news, unless it answers a key: "Mod:", what failed, then any internal name. "Mod: walking
  unavailable." "Mod: unmapped, TradeScreen." Never just "error".
- **At startup**, what failed checks switched off is said once, behind the mod's version at the title: "Mod: off,
  walking, fighting" (`featuresOff`). It names features as a player thinks of them (`featureGroups`), not checks:
  walking, fighting, scanner, menus with the keyboard, reading in menus, sounds. Whatever is smaller is "some
  details", once. Which check belongs to what is the table in `src/feature_report.cpp`. With nothing off, nothing is said.
- **A key whose feature is off** says "unavailable" (`unavailable`), or the phrase its feature has for that.
- **Last error**, on request, with its internal name. Missing today.
- **A key press is never silent.** If the answer takes over 300 ms, say the target's name at once and the outcome
  when known.
- **Transcript:** `[speech]` lines in the plugin log hold each phrase and whether it interrupted. News also has its
  kind, and a line when it is discarded. Still to add: the trigger.
- **Silence** is logged as `[speech] silent`, a reason, the kind and the text, once per event. The reasons, a
  closed set: no change, already named, below threshold, merged, stale, settling in, game voice, switched off,
  player took over, interrupted, stopped, replaced, game left.
- **Settling in:** for 2 seconds after joining or changing area, what is already there isn't news. Places on a new map are
  the exception (section 9, 29).

## 8. When the game's sound comes first

- **Voiced townsfolk:** don't read the text over the voice. Read it when the game's NPC Speech option is text only
  or can't be read. Choices are read as the player reaches them. Decided, 2026-12-25, with a setting that reads the
  text over the voice. Built ([native UI](native-ui.md)); say it again reads the held text while the dialogue is
  open. Still to add: keeping it in the review buffer, once there is one.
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
8. Unasked speech in a fight is spaced and goes stale, rather than all being said late.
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
    Enter clicks what a key brought the cursor to, and is the game's on plain text or with nothing touched yet.
35. A skill put in a hand from the list says the skill, then the hand in the game's words: "Attack, Right Mouse-Button Skill".
36. A class is "Paladin, checked" as the game takes the click, without the description, which was said on coming to it. Once the
    cursor has gone on, that waits its turn instead of cutting in.
37. The first of two presses at the tutorial's question says what the second does, "Not now? Press again", and has three seconds.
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

50. Coming to a box doesn't type in it; Enter does. It costs one press, and the menu's keys work on every box until then.
51. A password's echo is its length with the noun, "7 characters": a number alone could be taken for the digit typed.
52. Hosting and joining say the whole character, "Joining as trialpal, Level 3 Paladin", as the key is pressed. It isn't said on
    coming to the button, where backslash has it, so that passing by stays short.
53. Enter on a game joins it. A game's description and pages wait for J or for their tab.
54. "No answer yet" comes once, 3 seconds after a game was asked for, if the loader has shown nothing at all by then: a button that
    did nothing and a slow one sound alike. The loader's own wait is read out instead, and lasts until it ends.

## 10. Phrase book

### 10.1 Jumps, scan and read target

One form for all: **exception, name, direction, number.** Then a full stop and details, which the next key press
cuts off. The exception is what sets this one apart, and is usually absent. Direction precedes distance because
loudness hints at distance, while one ear has no hint of direction.

- **Enemy:** "Fallen, up right, 4." "Unique, Bishibosh, up, 12. Magic Resistant, Fire Enchanted." Details:
  enchantments, immunities, minion. Undead or demon, and life, only on read target.
- **Loot:** "Rare, Ring, left, 3." "Ist Rune, down, 6." "Crystal Sword, right, 5. Sockets: 4."
- **Object:** "Chest, left, 7." `corpseOwn` comes first in the list, then where you died, "way to where you died, Den of Evil" from another area. Used chests and shrines aren't listed. An open
  Chaos Sanctuary seal is, because the fight depends on which are left: "Opened, Seal 3, up right, 12."
- **Exit:** the destination. "Den of Evil, up left, 40." Detail: "unexplored" if nobody has been there. A
  portal is `portalOwned`.
- **Player:** "Raine, down, 20." Below half life: "Raine, down, 20. Life 40." "Dead, Raine, down, 20." In
  another area: the name, then `inArea`, no direction.
- **Townsfolk:** "Akara, up, 12." With an exclamation mark overhead: "Quest, Akara, up, 12."
- **Unexplored:** "Unexplored, up right, 30", measured to its near edge. Places that can be entered now come first. After a
  refused walk the first is the place it named.
- **No known way there** is the first detail: "Chest, left, 7. No known way." Only when the route search said no,
  not when it couldn't look.

Pressing again:

- A key held down answers once. Its repeats would each cut the last name off.
- The next nearest not yet heard in this pass, so moving enemies can't trade places forever.
- Past the last: "Start. Fallen, up right, 4." Back past the first: "End", then the farthest. A list of one says
  "Start" every time, which is how you know it is alone.
- After 10 seconds, or a jump to another kind, the next press begins at the nearest, without "Start".
- None: "No enemies", "No loot", "No objects", "No exits", "No players", "No townsfolk", "No unexplored ground".
  The old target stays.
- Page-key browsing uses the same readouts, naming the kind when it changes. Never "2 of 5".

### 10.2 Actions

The start says the target's name alone; the key already said the verb. Then one outcome: **token, name.**
Outcomes cut in, but the first words of an attack let the death of the last enemy be heard first. Of a held attack only the first words that answer its press do; the rest waits.
So does the name said by an order that waited for a skill key's cast.

- **Accepted:** "Akara." Silent if named in the last 2 seconds, that is when a key chose it so lately. Said all the same when the order takes the place of a
  skill key that had yet to cast, so that the player doesn't wait for the cast.
- **Arrived:** "Arrived, Akara." Not said when the arrival speaks for itself: a conversation, an item, a new area.
- **Done:** "Used, Chest." "Picked up, Ist Rune." "450 gold", summed over 2 seconds. "Dropped, Buckler." "Sold, Buckler, 12 gold."
- **Blocked**, once replanning gives up: "Blocked, Akara." Also when a shut door or a thing stands in the only way over
  ground the player knows. It follows, worded as K does, when it can be told: "Blocked, Den of Evil. Door, up, 4."
  While another way is still tried: "Blocked, going round."
  A held arrow with no step that way: "Blocked, up", once per wall. It cuts in when it answers the press, and waits after a walk.
- **Waiting**, for a way out used too soon after the last: "Waiting, Catacombs Level 2", then what the use brings.
- **No known way:** "No known way, Den of Evil", for what walls or unknown ground cut off, whatever the command. If exploring may open one, where to go
  follows, worded as H does: "No known way, Den of Evil. Unexplored, up right, 30." The next H names that place first.
- **Out of reach**, no line or path for an attack: "Out of reach, Fallen." Once per target per hold.
- **Refused:** sent, but nothing changed within a second. "Refused, Chest", then the game's reason if it shows one.
  Also a weapon swap, or a skill without mana, once per hold.
- **Got there, and no more is known:** "Arrived, Lever." For what gives no sign that can be read ([which sign for
  what](current-target.md#what-came-of-it)).
- **Target lost:** "Gone, Ring." Briefly out of sight isn't gone.
- **Nothing selected:** "No target."
- **Stopped** by its key: `walkStopped`. By the arrows or another action: silent.
- **Walking to a friend:** "Raine", then "Arrived, Raine" or, when stuck, "Blocked, Raine". If they change area,
  say where they are now, and the walk ends.
- **Toward an enemy:** as a walk. **Away:** the direction taken, "Down left", again only if it changes. Nowhere to
  go: "Blocked."
- **Skills and potions:** silent when they work, skill names included. Otherwise "No enemies" or "No potion".
- **A skill key pressed instead of another,** which is then not cast: the new skill's name, "Ice Bolt".
- **A hand that keeps a key's skill,** because its own didn't come back: "Right skill, Fire Bolt", or "Off, Prayer" for an aura.

### 10.3 While attack is held

Said, in order of claim on the ear:

1. Danger.
2. **Target dead, taking the next** (setting): its name and direction, "Fallen Shaman, left". The new name reports
   the death. If the name is the same: "Next, left." Several kills within a second: only the final target.
3. **Target dead, stopping** (setting): "Dead, Fallen."
4. None left: "No enemies", once, in place of "Dead".
5. A champion, unique or boss coming on screen: "Unique, Rakanishu, up." Once each.
6. Boss life falling through 75, 50, 25 and 10: "Andariel, 48 percent" (`bossLife`), then "Dead, Andariel." A death
   is said once, by whichever part of the mod sees it first.

Merged: life with mana, drops within a second, effects beginning together, and gold until the fight ends.

Never said: blows, misses, damage, ordinary enemies appearing or their life, others' kills, the game's nameplate
for anything but the target, buffs renewing.

### 10.4 Danger, life, mana and mercenary

- **Life:** falling through 50 is news; through 25 and 10 it cuts in. "Life 23": the real figure, without
  "percent". Several steps at once speak once. A step rearms 10 points above it. Rising is silent.
- **The heartbeat** at 25 percent stays, since it works at any speech rate.
- **Mana:** falling through 20 is news, "Mana 18", rearmed at 30. Casting empties it by design.
- **Mercenary:** falling through 25 is news, "Mercenary 22", then "Dead, Mercenary."
- **Asked:** "Life 23, 47 of 203." The full report adds effects, stamina if not full, and the mercenary.
- **Effects:** "Poisoned", "Frozen", "Stunned". A curse is its name alone. Endings are digest, or in verbose
  "Ended, Amplify Damage."
- **Gear:** "Low durability, Gloves", then "Broken, Gloves." Ammunition as in `ammoLeft`, at 20 and 5.

### 10.5 Drops

- Spoken as they land on screen: quest items, runes, sets, uniques, rares. "Unique, Ring, right." Setting: also
  magic, or without rares. Friends can take loot, so this can't wait for a jump.
- Several at once: the best, then a count. "Unique, Ring, right. 3 more."
- Everything else is a sound. What the player drops, or what was already there, isn't a drop.

### 10.6 Friends

- Deaths, joins, leaves and level-ups: the game's own message, unchanged.
- A party member falling through 25 percent: "Raine, life 22", rearmed at 50. Others see it on the portrait.
- A friend's portal appearing in this area: `portalOwned`.
- Chat: name, then the whole text. Trade: "Trade request, Raine." A friend changing area is digest.

### 10.7 Dialogue and menus

- A panel opens with its name and first item. Closing by key is silent, otherwise `panelClosed`.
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
  With the stash open its tab leads the first words: "Stash, Personal. Inventory, items: 11".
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
- The quest log opens with its title, the act and the quest: "Quest Log", "Act 1", "Den of Evil. Kill all the monsters in the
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
own name is always spoken. Unratified, and not so for the NPC announcer: the settings file we ship turns it on
([open question](live-bugs.md#questions-for-the-owner)).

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
