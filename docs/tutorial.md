# Tutorial for a new character

A new level 1 character is asked whether to take a hands-on tutorial. Each lesson teaches a few keys or buttons and
waits for one real action in the place the player stands, up to the Den of Evil's reward and the camp's waypoint. Built
2026-10-21 and played by upstream's testers; the keyboard's lessons were written anew 2026-12-26 for
[the new layout](target-design.md) and have not been played yet. "The user" below is the previous maintainer.

## Two ways through it

- **The keyboard** learns to choose, then to act: a jump, the name and direction, then F or a skill. It is never told of
  the radar, the beacon or the world's sounds, which nobody needs for that; the farewell names the settings and the
  sound glossary.
- **The controller** cannot act on what it scans, so it keeps the lessons it had: radar if it is on, sounds, scanner,
  route and beacon. The parts that said a sound comes from where its thing is are gone, since one ear cannot hear that.
- `Tutorial::GivenTo` says which device a step is for. The device is taken when a step is given, so a controller that
  falls asleep doesn't change the lesson under way. The lessons beside the steps follow the device in use.
- Nothing waits for something that is off by default. The radar's lesson is skipped with the radar off, the default.

This table lists the steps in order, with what passes each. "Both" steps have words of their own for each device.

| Step | For | Passed by |
|---|---|---|
| Vitals | both | asking for life or mana |
| Radar | pad, radar on | a wall heard |
| Sounds | pad | its sounds played |
| Scanner | pad | the scanner names Warriv |
| Choose | keyboard | any key names Warriv; it teaches apostrophe |
| MeetWarriv | both | his menu opens |
| Objects | keyboard | a jump to an object, or "No objects" |
| FindAkara, Route, Beacon | pad | she is named, a route asked for, the beacon arrives |
| Talk | both | her menu opens |
| LeaveTown | both | the player is in the Blood Moor; the monsters' sounds come first |
| Surroundings | pad | the area overview |
| Explore | keyboard | H and F, in any order |
| Fight | both | a monster killed |
| Loot | keyboard | J, whether there is loot or not |
| AssignSkill | keyboard | a skill put on a key |
| CastSkill | keyboard | a skill key casts |
| Steer | keyboard | W or S held |
| FindDen | both | the player is in the Den |
| DenRooms | pad | asking for a room's ways out |
| ClearDen | both | the Den is cleared |
| ReturnToTown | both | the player is in the camp |
| Reward | both | Akara's menu opens, or the quest is done |
| Shop | both | a shop was open since the reward |
| SpendSkill | both | no skill point is left |
| Waypoint | both | the waypoint menu opens |

A lesson waits for the command, not the key: `Tutorial::Practised` says what each `Play::Command` counts as, and
`KeyboardService` hands over every command it carries out in play (`Tutorial::Carried`), and `SteerService` each press of W or S.

## No lesson can hold the player

"Next message" (Alt+L, BACK + right stick right) on the newest message leaves the lesson and starts the next, whatever
the lesson waited for (`Tutorial::OnNext`). It is not marked with the step-done sound, and the log says `the one before left`.
If a message is still to come, the same key brings it at once. The welcome says so. While a lesson plays its sounds the
key goes on to the next sound instead, so it takes a press for each before the lesson can be left.

## The keys it names

`src/tutorial_keys.h` is the one table of them: a token, the key, and what the key is for. The texts write `{loot}`, never
"J", and each language gives the names of Shift, Tab, Page Up and so on in its `keyNames`. `tutorial-tests` holds
the table against `key_bindings.cpp` and `service_keys.h`, so a key that moves or changes its meaning fails there, for every
language at once. It also fails when a text spells a key out, or when a lesson doesn't name the key of what it waits for.

The names are those of a US keyboard. On others the keys called semicolon and apostrophe carry other signs, since the
loader binds the place, not the sign.

## Decided by the previous maintainer (2026-10-21)

- **Two sounds**, made for it: `sounds/one shot sounds/tutorial/message.ogg` (two soft notes: a
  message begins) and `step done.ogg` (a rising arpeggio). Sine partials with a soft attack, peak
  -9 dBFS, 48 kHz.
- **Keyboard or pad words** go by what was used last, not by what is plugged in (`InputDirection::PadPlayed`): the keyboard until
  a pad's button or stick is used, and again from the next key. The owner's PC reports a pad nobody touches, and the question
  asked for its buttons (2026-12-27). Menus go by the same rule.
- **Message history** with BACK + right stick and BACK + D-pad up, on the keyboard Alt+K, Alt+L and Alt+J.

## Messages and their controls

The tutorial's messages are a list. A new message plays its sound, is spoken and moves the cursor
to it, so a step that changes always leaves the player on the newest message. This table gives the controls.

| | Pad | Keyboard |
|---|---|---|
| previous message | BACK + right stick left | Alt+K |
| next message, or leave the lesson | BACK + right stick right | Alt+L |
| first message | BACK + D-pad up | Alt+J |

- `InputDirection::TakeBackWithRightStickSide` / `TakeBackWithDpadUp`; BACK + right stick up and
  down stay the beacon service's (area words, route).
- **The game never gets BACK + D-pad up during play** (no potion drunk by accident): `PadFilter`
  keeps it like BACK's face buttons, decided on the press's first frame (`pad_filter_tests`), and
  the press counts as no ordinary D-pad edge for the mod's other readers.
- Browsing works in play only, cuts in on the message being said, and says "First message" / "Last message" before the
  text when it cannot move further ("Last message" only once the tutorial is over). New messages queue (speech kind `Tutorial`, "waits its turn").
- The history is rebuilt from the step reached when a game resumes the tutorial, so only the step
  is saved. A sound's name in it carries its sound: read back, the name is said and the sound
  plays after it (`ReadMs`), so any sound taught can be heard again later.

## Hearing a lesson's sounds (2026-10-21, a tester)

The tester: "whenever you introduce a sound, add an option to immediately replay it before allowing
the player to hear the next one", and the sounds should be the ones the player chose. Three steps
play sounds, each after its name (`Tutorial::Audition`, pure and tested; one `Audition` action in
the queue): the radar's and the world's, for the controller, and the monsters' for both, in the camp
before leaving it. The step's message ends with how to steer them (`auditionAgain` or
`auditionWait`), as in this table.

| While a lesson's sounds play | Pad | Keyboard |
|---|---|---|
| the last sound again; the lesson then holds | BACK + right stick left | Alt+K |
| on: the next name and sound, or past a hold | BACK + right stick right | Alt+L |

- They play one after another (the user's choice: nothing need be pressed), `CueGapMs` apart.
  "Again" stops speech, plays the last sound heard and holds; "next" goes on, saying again a name
  the replay cut. With the switch `tutorial-sound-wait` (Alerts, off) every sound holds.
- While a lesson's sounds play, the world's keep quiet (`Tutorial::QuietWorld`), so the monsters'
  lesson is not mixed with the camp's NPCs and stash.
- **The item sounds chosen** (`item-sound-set`: Diablo IV, Last Epoch's gold and potions, or the
  game's own drop sounds) are the only sound set the mod has. The world's lesson now plays gold, a
  minor healing potion and a short sword (`gld`, `hp1`, `ssd`) through `GroundItems::Heard`, the
  same choice the items on the ground make, read when each plays.

## When it starts and stops

- Decided once per game, after `LocalPlayerReady`, while the switch `tutorial` (Alerts group of the
  Ctrl+S list, default on) is on: the character's name and the roster (`ReadRosterCorpses`); with
  other players in the game it is not offered. A character with a record resumes at its step; one
  without a record is asked first (below), and only at character level 1 (`PlayerExperience`).
- Records (`tutorial_records.*`): `<pluginDirectory>/d2r-access/tutorial.txt`, `name@created=step`,
  the number of `Tutorial::Step::Finished` meaning finished, and `#version=4`. An older file is brought up to date once
  (`Tutorial::FromVersion`): version 1 (16 steps, before the Den's rooms and the waypoint) has the
  Den's step begin again at its rooms and the way back and the reward move on one; version 2 (18
  steps, before the shop and the skill point) has its waypoint (17) move on two; version 3 (20 steps,
  before the keyboard's own) has each step go by its name; finished stays finished;
  `created` is when the character's save (`<Saved Games>/Diablo II Resurrected/<name>.d2s`) was
  made, in Unix seconds, so a character deleted and made again under the same name starts afresh
  (the user, 2026-10-21: the new one resumed at the old one's Akara step). The game keeps a save's
  creation time as it writes it (MEASURED: yarkey.d2s created 2026-09-14, written 2026-10-20). A
  record of the same name under another time, or a bare `name=step` from before, is dropped when
  that name plays. Without a local save the key is the name alone.
- **Deleted characters:** made again within 15 s, a save keeps the deleted one's creation time
  (Windows's file name tunnelling; MEASURED 2026-10-21, the new arwen.d2s carried 10:04:23, the old
  one's), and the new character resumed the old one's step. So outside a game the service looks for
  each recorded character's save every second and drops the record of one gone on two polls in a
  row (`DropDeleted`, log `[tutorial] NAME@TIME was deleted`): character select leaves the name
  without a save for longer than that.
- **News waits for the tutorial** (`Tutorial::Busy`): while a message is under way (its length at
  60 ms a character) or still queued, the radar's new places (`TerrainService`, held as on arrival)
  and the NPC announcer wait, then speak (the user, 2026-10-21: the new exits broke in).
- Turning the switch off stops it; on again, the next poll resumes it.
- New messages wait outside play (menus, NPC dialogue, pause) and while the game's own text is
  read (`uiOwnsSpeech`). Not built: waiting while enemies are in sight.
- **Patience** (a tester, 2026-10-21: "the last few messages since entering the Den of Evil didn't
  fire"): a message waits for a pause in speech at most `PatienceMs` (10 s), then goes in line behind
  what is said, logged `[tutorial] no pause in speech`. In a long fight speech may never pause for
  1.5 s. The tester's own case was most likely the fight step, which waited for gold that never
  dropped (no log was sent).
- **Ahead of the tutorial** (`Tutorial::PassedBy`): the Den cleared or done passes the steps on the
  way to it (leaving the camp to the Den's rooms), and the reward taken passes the way back. A skill put on a key or cast
  during the level-up lesson passes the lesson about it. Passed
  steps are kept in the history, not said.
- **Arrival:** the first message waits `ArrivalMs` (3 s), and every message (its chime) waits until
  no speech has begun for `QuietMs` (1.5 s, `ScreenReader::LastSpoken`). The first live test
  (2026-10-21): the NPC announcer named Warriv at 0.5 s, the welcome was queued behind it, and the
  area's name ("Entrando en el Campamento de las Arpías", which interrupts) cut the welcome at 2.3 s;
  the radar's new places followed at 4.5 s. Queued behind such news, the message is no longer cut.
- **The radar alone:** for the controller, until the world's sounds have had their own lesson (Sounds) or it was left, they
  keep quiet: NPC loops and the "!" (`EntityCueService`), the stash, exits and other ground-item loops
  (`GroundItemService`), unexplored areas (`ExplorationCueService`), all through
  `Tutorial::QuietWorld`. The user, 2026-10-21: Warriv's and the stash's sounds played over the radar's
  lesson, and "people have to hear well what each sound means". Speech (the NPC announcer) is not
  silenced; the tutorial's own one-shot sounds are a separate channel. Their lesson begins
  `SettleMs` (4 s) after the wall that ends the radar's, so the two do not mix; it plays each sound
  after its name, as the radar's step does (`ItemAudio::Preview`, `EntityCueAudio::Play`, the sound
  glossary's players), then lets the world in.
- **The radar's words** (the user, 2026-10-21): its message says the tutorial plays the sounds and
  nothing need be pressed; each sound comes after its name and meaning ("Floor: you can walk that
  way; further on there may be anything, a passage too"), and the task after them is only to walk
  until a wall. A sound waits for its words: the screen reader's own word that it has stopped
  (below), else 45 ms a character, at least 1.2 s (`ReadMs`); the first, and the world's sounds let
  in, wait so for the message before (it was 60 ms: "a little shorter", the user).
- **Waiting on the screen reader** (2026-11-02, the user: "30 seconds or more" before the radar's
  sounds; the log: 20 s from the radar's words to the first name, which NVDA had long finished).
  `ScreenReader::Speaking()` asks PRISM's `prism_backend_is_speaking` on the speech thread every
  100 ms once all queued text is handed over and 250 ms have passed; two silent answers in a row
  end it. NVDA answers from its controller's third interface (PRISM `source/backends/nvda.cpp`,
  `NvdaController3`); an older NVDA or another reader cannot tell, and the guess stands. The log
  says once `[speech] the screen reader tells|does not tell when it stops talking`. What waits on
  it: the first sound after a step's words and each sound after its name (`Audition::Tick(now,
  said)`; the gap after a sound is kept), the world's sounds let in, a message read back's sound,
  news held while the tutorial talks (`Busy`), the calm the lessons wait for, and the question's
  closing words. The guess stays the bound: never later than before.
- **Place names** are the game's own (`NativeEntities::LevelName`, tokens `{den}` and `{moor}`): Spain's
  Spanish says Cubil del Mal and Landa de Sangre, Mexico's Guarida del Mal and Páramo Sangriento
  (`game-data/local/lng/strings/levels.json`). The texts avoid an article before them.
- Logs: `[tutorial] begins|resumes at step N for NAME`, `step N reached`, `finished for NAME`.

## The question before it (2026-11-02)

The user: before the tutorial begins, ask whether the player wants it; while asked, the game gets no
input at all; two presses answer, and anything else asks again. Asked where the welcome used to
start (`Question` in `tutorial_service.cpp`): `ArrivalMs` after the decision, once the screen reader has said all it was
given, the area's name above all, and is silent (`Pause`; a reader that can't tell gets `UntoldMs`), 10 seconds at most.

| Answer (twice) | Pad (XInput) | Keyboard | Then |
|---|---|---|---|
| yes | A (PlayStation cross) | Enter | the tutorial begins; its record is written |
| not now | B (circle) | Escape | nothing kept: asked again in the next game while the character is level 1 |
| never ask again | Y (triangle) | Backspace | the switch `tutorial` turns off and the settings file keeps it; turned on again, the question returns |

- Two presses of one answer within three seconds give it (`Tutorial::Offer`, tested). The first cuts the question
  off and says what the second will do: "Start the tutorial? Press again", "Not now? Press again", "Never ask again?
  Press again". It used to be the system's double-click time, with nothing said of the first press: two presses of Escape 830 ms
  apart asked the question again a dozen times (2026-12-27). One press alone, two different answers, any other
  button, key or mouse click, or a stick or trigger pushed past its threshold say the question again.
  Shift, Ctrl, Alt, Windows, Insert, Caps Lock and Num Lock are the screen reader's and count as nothing.
- Sounds (the user): the tutorial's message sound, then the question `ChimeMs` later, each time it is
  said; the step-done sound on the answer. Then `AnsweredMs` (1 s) before the welcome, or before the
  words that close it ("not now", or where to turn it back on), so neither is cut.
- From the decision until it is answered and closed, the world's sounds and the news wait
  (`QuietWorld`, `Busy`); after "not now" or "never" they come back once the closing words are said.
- **Nothing reaches the game** while it is open (`TutorialOffer::Tick`, right after
  `InputDirection::Poll`): `PadFilter::HoldAll` hands the game no buttons, triggers or sticks, and a
  button pressed meanwhile stays kept to its release, so the answering press does nothing in the
  game; `MessageHold` (a `WH_GETMESSAGE` hook on the game window's thread) turns key and mouse-button
  messages into `WM_NULL` the same way, Alt+F4 excepted; `InputDirection::DropGestures` keeps the
  mod's own pad gestures from every reader. Both holds lapse 500 ms after the last tick, so a
  question that stops ticking cannot leave input held.
- Log: `[tutorial] the question asked for NAME`, `asked again`, `answered: yes|not now|never ask again`.
- To check live: that the loader's own key actions (the mod's keys) do not fire while it is open;
  that holding the answering button or key does nothing in the game once it closes.

## With the radar off (the default)

The radar step waits for a wall cue, so with the radar off it is left out (`Tutorial::Offered`,
`Guide::Skip`): nothing of it is said or kept for reading back, and life and mana lead to the world's
sounds, or on the keyboard to choosing. Step numbers and saved records do not change: a record at the radar step resumes at the next, and the
radar turned off while on the step drops its words and sounds and gives the next. Turned on again
later, the tutorial does not go back. The controller's later messages that send the player to the radar (the world's
lesson, finding the Den, the farewell) are written `[with the radar|without it]` in every language,
and `TutorialText::Render` keeps one side. The radar is the only cue off by default that a step
waits for. No step waits for the wall bump or the room cues, though the controller's lesson on the
world's sounds still plays the unexplored-area sound, which is off by default.

## Words

Pad buttons are said by the game's glyph names (`ControllerText::Button`, tokens such as `{view}`
in `tutorial_text.cpp`), so they follow the language.

The words are one header per language in `src/tutorial_strings/` (as `src/strings/`). Spanish
(both locales) and English are the project's own; the other ten were machine-translated on
2026-10-21 from the English, with the game's own names (`game-data/local/lng/strings/*.json`)
and the mod's words in each `src/strings/<lang>.h`. `tutorial_tests` holds every translation to
the English text's `{tokens}`, string by string. The keyboard's words and the changed parts of the controller's
were written in every language on 2026-12-26, again without a native speaker, Spanish included. Native speakers' corrections are welcome. The game's own actions are written as their
default buttons (A talks and picks up, B closes).

Some of what passes a step (the table at the top) is read from the game:

- **A conversation:** the menu is open with Warriv or Akara the nearest town NPC, or the Den's quest runs.
- **A kill:** experience rises outside the camp.
- **The Den cleared:** its quest has the reward pending, the goal done, or is completed.
- **No skill point left:** `PlayerSkillPoints`, stat 5. Akara's trade entry is `{trade}`, ui.json `NPCMenuTrade`.
- **The world's sounds:** 8 s after they are let in (`ListenMs`).

**After the Den, 2026-11-02** (the user's live run): the reward step said "talk to Akara, then
spend the point" but finished as the quest completed, so the waypoint's words came over Akara's
dialogue and nothing followed the point; buying the tomes was never taught; and the waypoint step
sent the player through the Blood Moor to the Cold Plains, where they died. Now the reward is only
the talk, the shop and the point are steps of their own, each passed unsaid when already done
(`PassedBy`: a shop since the reward, no point left), and the waypoint is the camp's: its menu is
explained as it opens (`waypointMenu`: rows, "undiscovered", "you are here", A travels, LT/RT or
Page Up/Down change the act, the Cold Plains' next). The shop lesson is said again in the first
shop of the shop step, now with how to buy: the tabs (LT/RT, Page Up/Down), the cells, the
description, A and its confirmation or D, and Akara as the tomes' seller. LT/RT change a shop's tabs
on the pad (the game's glyph table, "tab left, right", [glyphs](controller-glyphs.md); confirmed by
the user, 2026-11-02).

The tester (2026-10-21): Ctrl+Y says the ways out of a room, and a room is a maze level's cell
(`docs/rooms.md`), so outdoors it says nothing: it moved into the Den. Gold is picked up by walking
over it (the game's Auto-Gold Pickup, on by default per the tester) and may not drop for long, so
the fight ends on a kill. "Go into the cave" became the Den's name among the scanner's exits. The
waypoint step answers the doc's open question: the game keeps quests, not the way back.

The way back with a pad adds the button the town portal is on when a bar holds it
(`SkillBarService::ButtonOf`, skills.txt 359, 219 or 220, the main bar before LT's): the tester
plays with LT X, the game's default on a new character.

The radar step's sounds (2026-10-21): passage, unexplored passage, floor, unexplored floor, wall, door, small
obstacle, each after its name and meaning; the unexplored ones are the radar's double pip
(`Radar::Marks`), as the sound glossary plays them.

**The level-up lesson** (the user, 2026-10-21: menus, attributes, tooltips and the skill tree once
the character levels up, but not in a fight, and without having to shut one menu to reach the
next) runs beside the steps, once per character. From level 2, once no monster has been within 15
units (`CalmRadius`, walking or standing; it was any on screen, some 25, for 3 s: the user,
2026-11-02, "the equipment lesson was long in coming") for 2 s (`CalmMs`) and the tutorial is not talking, it says in play to
open the character sheet (pad: Menu, the button the game's own "Press Menu to assign Stat Points"
names; keyboard: Alt+C), then follows the player through the menus (`WatchLesson`, every poll):

| Where | Said (pad; keyboard) |
|---|---|
| `CharacterStatsPanel` opens | on Strength's "+": D-pad up/down the attributes, hold A spends (`controllerRequireHold`), right stick up/down the lines and right the points left; arrows, A, J |
| its points line (`CharacterStats::Points`, `HasPoints`) had points and has none | RB until the skill tree, each menu says its name (INFERRED: the top tabs `UISwitcherTabs` cycle on LB/RB, the glyph table's "cycle left/right"; not pressed yet); T opens the tree beside the sheet |
| `SkillsTreePanel` opens | LT/RT the branch, the D-pad the skills, right stick up the description, A spends (no hold in `Controller/SkillsTreePanelHD.json`), right stick right the points left, B closes; Page Up/Down, arrows, J, A, Ctrl+Page Down, Escape |
| in the tree, its choices line (`CharacterStats::SkillChoices`) had a point and has none | how to put a skill on a button: X on it, then the button (the footer's "X: Bind Skill" and the game's "Press button to rebind skill", docs/skill-actions.md); keyboard Alt+S / Alt+A, arrows, Shift with a skill key. Said in play before "Done" if never said in the tree |
| back in play from the sheet, the tree not seen | Menu again opens the tree once the attributes are spent (the game's "Press Menu to assign Skill Points"); T |
| back in play from the tree | given (`<key>#levelup=1`): "Done", and the current step's message again |

Words for a menu are said there (`Action::menu`, put at the front of the queue, still behind a
pause in speech); they are dropped if the menu shut before they were said. Only play counts as
shut, since switching menus can show neither panel for a moment. Log: `[tutorial] level-up lesson
begins|given`. Not checked live.

**The inventory lesson** (the user, 2026-10-21: walking the inventory and equipping once something
is picked up, and that an unidentified item cannot be equipped) runs beside the steps the same way,
once per character (`<key>#inventory=1`). In play, the player's items are read every poll through the
loader's inventory service (backpack and worn); an item in the backpack never seen before whose class
is a weapon, armour, ring or amulet (`NativeGroundItems::ClassIsType`: weap, armo, ring, amul) arms
it, and at the next calm moment it says to open the menus (pad: Menu, which opens them on the
inventory, INFERRED from the level-up log, where Menu opened `UISwitcher` and the inventory before
the sheet; keyboard: I). As the inventory opens (`PlayerInventoryExpansionLayout` or
`PlayerInventoryOriginalLayout`): the D-pad (arrows) cell to cell through the backpack and what is
worn, right stick up (J) the description, right stick down the item's buttons, equip among them
(`ControlHints`; the game's own prompts, `ControllerPromptItemEquipOnSelf`), Shift+A on the keyboard,
and that an unidentified item cannot be worn until identified with a scroll of identify from Akara
(the user's words; no string of the game's says so). When that item is worn (container Equipment):
"You have it on". Back in play: "Done", and the current step's message again. A lesson followed
through its menus holds the other back; one only said in play does not. Log: `[tutorial] inventory
lesson begins|given`.

**The level-up lesson's skills** (a tester, 2026-10-21): the binding message says passive skills
(the masteries) need no button and cannot have one, and that the General Skills page (ui.json
`GeneralSkills`, reached with LT and RT past the class's branches: INFERRED, to confirm) holds
Town Portal and Identify, bound the same way. Back in play it asks to try the new skill once and
hear it; whether it was used is not read (no skill-use signal is known), so nothing waits for it.

**The gold and shop lessons** (a tester, 2026-10-21), once per character (`#gold`, `#shop`): the
first gold picked up outside the camp, at the next calm moment in play, says gold comes by walking
over it, that death takes part of what is carried (the game's "Death takes its toll of %d Gold")
and that the stash keeps it. The first shop (`VendorPanelLayout`) says, there, to buy the
Tome of Identify and the Tome of Town Portal from Akara if the gold is there (the tester's words,
2026-10-23): twenty scrolls each in one column by two rows, while loose scrolls fill the
inventory. How gold is deposited with the pad is left to the stash's own reading (not measured).
The tomes' and pages' names are the game's own (`Localization::Text`: `tbk`, `ibk`).

**The level-up lesson in its own menu** (2026-11-02, the user: it came over a minute after the
level-up, the Den full of monsters, and the player had opened the sheet meanwhile): the sheet or the
tree opened before the calm comes begins the lesson there (`[tutorial] level-up lesson begins in
its menu`).

**The level-up lesson by the points left** (2026-11-02, second run, the user: "track better the part
between assigning the skill and the attribute points"). The log: Menu opened the skill tree, not the
sheet; the point was never spent (the pad spends it by *holding* A, the game's own legend "A: hold
to assign skill point(s)", and the text said "A spends"); shutting the tree ended the lesson, the
attribute points never named, and the in-play "press Menu" was said after it. Now the lesson reads
the points left (`NativeStatus::PlayerUnspent`: ItemStatCost rows 4 statpts and 5 newskills, by
GetStat) and follows the sheet and the tree in either order: each one's words as it opens; in the
tree, the point spent: how to bind a skill, then, attribute points left, the way to the sheet
(`levelUpToSheet`: LB / C); in the sheet, its points spent with the skill point left: the way to the
tree. Both open (the keyboard's T beside the sheet): the one with points left speaks. Back in play
with points left, once: `levelUpSheetLater` or `levelUpTreeLater`, and the lesson waits for the
menus again; then, or with none left, it is given. The in-play prompts are dropped once a menu opens
(`Action::holds`). The pad's tree and skill-point texts say "holding A". Log: `[tutorial] level-up
lesson: N attribute and M skill point(s) left`.

**Akara's reward in one talk** (2026-11-02, second run: the first talk opened her menu 2.4 s, the
quest unchanged, `201e`; the second gave the reward, `2001`, 0.5 s after it opened; the first run's
single talk gave it at once). The reward step now ends on her menu open with the Den cleared
(`RewardTalk`) or the quest completed, and the shop step's words are said in that menu
(`[tutorial] the shop step said in Akara's menu`), so Trade can be chosen there; a shop opened since
the Den was cleared counts for the shop step, and the shop's lesson is said in it. Shut without
trading, the shop step is said in play ("if you closed it, talk to her again"). Third run (12:41):
the shop words came over her speech (opened 16.6 s, speech ended 21.5 s, "Akara. Talk" read after
it), so they now wait for a choice of her menu to have the focus (`DialogChoices`). And the game
marked the Den done (`2001`) only at a later talk (12:43:03), after the player had spent the point
(12:42:11, `UseSkillPoint`): the skill point step now ends on no point left, the quest's flag aside. Nothing need be
bought: the shop opened and left ends the step, and the shop lesson says so (the user, 2026-11-02:
there may be no gold for the tomes). The skill point step
ends when no skill point is left.

**The tutorial first** (2026-11-02, the user: "the tutorial's text should have priority, cutting in
on what the reader says"): `priority-tutorial` defaults to "cannot be cut off" (`Level::Holds`), and
each message is said whole (`SpeechPriority::SayWhole`): it cuts in, and what would cut in meanwhile
(all but the player's own life falling low, after which it is said again) queues behind it until the
reader says it is over (`ScreenReader` lets a held phrase go when
`is_speaking` answers silence), the guessed length at most. The settings list can still set it back. A menu message is now tied to its menu (`MenuMessage(text, shown)`) and dropped once
that menu shuts: the sheet's words were said in the tree after the player had moved on.

**Words in a menu** (fixed 2026-10-21): the first level-up test heard nothing in the sheet. In a
menu the reader of what has focus always owns speech (`GameTextReader::Tick` returns true while the
interaction reader has focus), so a menu message waited for `uiOwnsSpeech` to clear, which it never
did. Menu messages now wait only for a pause in speech.

**No spoilers** (the user, 2026-10-21): the welcome says "until the first quest is done", Warriv's
step only to walk up to him and listen to what he has to say, and Akara "has a quest for you"; the Den is named only once she has given it. **Finding the Den** says the
map is made anew each game, so the entrance may be near or far. The controller's then says to follow the radar (or the wall tones
if on), its new-exit news and then the scanner's exits, and the unexplored area category if lost; the
keyboard's, to go on with H and F and to look for the Den with L.

Warriv comes first because he stands a few steps from where a new character begins and greets
them (the user, 2026-10-21); with the controller the route and the beacon are taught on Akara, who is far enough for
them to matter.

An **event** (a readout asked, a scan, a wall heard, gold taken, Akara's menu) counts only once its
step is current, so each step asks for its own action. A **state** (where the player is, the quest's
progress) counts while it holds, so a quest already further on passes its steps at once.

The radar's sounds are audition cues (`CueSource::audition`), which no radar reading drops.

## Signals and their sources

| Signal | Source |
|---|---|
| ChoseObject, ChoseLoot, ChoseUnexplored, Acted | `Tutorial::Practised`, for each command `KeyboardService` carries out in play |
| Steered | `SteerService`, as W or S takes the character |
| SkillCast | `SkillKeyService`, as a skill key's cast is given to the game |
| SkillAssigned | `SkillAssignService`, once one of the eight slots holds a skill put there in the list of skills |
| Vitals, RoomWays, Terrain | `Tutorial::Post` at the top of `VitalsService` `Report`, `RoomService` `Layout`, `TerrainService` `Overview` |
| Wall | `RadarService` after a generated cue set with `State::Blocked` |
| ScannedWarriv (the jump keys count), ScannedAkara, RouteToAkara, AtAkara | `TutorialService::Scanned` (after `BeaconService::Offer` in the scanner), `Routed` (`DescribeRoute`), `Arrived` (the beacon's arrival when reached); an NPC is known by its `placeId`, `TownNpcs::Identity(row)`: Akara's row is 148 and Act I's Warriv's 155 in `game-data/global/excel/monstats.txt` |
| TalkedToWarriv, TalkedToAkara | `NpcDialogPanel` open with that NPC the nearest town NPC (`NativeEntities::Read` with town NPCs, which gives their identity), or the Den's quest running or done |
| InTown, InBloodMoor, InDen | `LevelChanged`: Levels.txt rows 1, 2 and 8 (`src/generated/level_flags.h`) |
| DenCleared, DenDone | `NativeQuestFlags::Read(1)`: row 1 inferred from the save's order (the Tower is 5, Act II begins at 8); bits 1 and 13, and `QuestDoneBits` |
| Kill | `NativeStatus::PlayerExperience()->total` rising outside the camp |
| Waypoint | a `WaypointsPanel*` open, the camp's included |
| Shopped | a `VendorPanelLayout` open while the Den's quest is done (state, per game) |
| SkillsSpent | `NativeStatus::PlayerSkillPoints() == 0`: ItemStatCost row 5, newskills, by the game's GetStat (state) |
| (gold lesson) | `NativeGroundItems::PlayerGold()` rising outside the camp |

## To check live

- What must be heard in the new lessons is in [live checks](live-checks.md).
- ~~The Den's quest row and bits~~ MEASURED 2026-10-21 (Morga, the whole tutorial played through):
  row 1 is the Den. It stays 0000 after Akara gives the quest, turns 201e as the cave is cleared
  (step 14 reached 13:27:24) and 2001 with the reward (finished 13:28:20). Row 0 turns 0001 the moment
  Akara's dialogue opens (twice: 12:31:47 and 13:00:21), not at Warriv's, so it is now also a state
  for both talks (`IntroDoneBit`). The Den's row is never "running" before it is cleared, so the
  quest-running fallback for the talk does not fire in a fresh game.
- Warriv's and Akara's menus are `NpcDialogPanel` with them as the nearest town NPC.
- The welcome is heard whole on arrival, after the area's name and the NPC announcer.
- Whether the scanner lists the Den's entrance before it is seen (the words for leaving the camp cover both).

## Open

- A lesson for gems, runes, sockets and the stash's tabs (the tester's suggestion): the game's
  strings name no dedicated gem or rune tab, so the controls are not known; the farewell points to
  right stick down in every menu instead.

## The crosshair (2026-10-22)

A tester asked for the crosshair beep ([crosshair](crosshair.md)) in the fight after the camp. Its
sound is the sixth of the monsters' sounds ("Crosshair: your attack is aimed at a monster you
can see"), and the fight says what it means: attack when it beeps; with a pad, turn toward the growl
until it does. The ten machine-translated languages got the new sentences the same way, with each
language's own word for the crosshair from `crosshairOn`.

## Tomes from Akara, five points on X (2026-10-23)

The tester (build test-2026-10-23): the shop lesson now reads "If you have the gold, buy a Tome of
Identify and a Tome of Town Portal from Akara", and a tome is one column by two rows, not one cell.
The character sheet's pad text adds that holding X spends five attribute points at once (the
tester's report; the keyboard text is unchanged, no key for it is known). The eleven other
languages got the same sentences, Akara spelt as the game's own `npcs.json` spells her.
