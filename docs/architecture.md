# Architecture

How the mod is put together. What we know about the game itself is in [engine facts](engine-facts.md), what the mod says
and when is in the [speech design](speech-design.md), and where it is heading is in the
[target design](target-design.md).

`d2rl-d2r-access.dll` is a client-only D2RLoader plugin (ABI 5, `external/PluginSDK`). The loader gives it the events of
the game and its interface, input callbacks, translated texts and a way onto the UI thread. The mod reads the rest from
the game's memory and acts through the game's own commands. It keeps no simulation of its own and never asks the server
side, so it works the same for a guest.

A **service** holds behaviour and runs in the update. Beside it, small **pure** modules without game types make the
decisions, and those have the unit tests.

## The update

`plugin.cpp` only wires. Its table `Services` has one row for each service: name, tick, start, end, the log line when it
doesn't start, and traits. The order of the rows is the order of an update. `StartOrder` beside it is the order of
starting, and ending goes back up it. The functions that run both are in `service_table.h`.

The plugin doesn't compile when a row starts without ending, when a name is missing or doubled, or when an order that
others rely on is broken. Each `static_assert` below the table gives its reason.

This table shows an update in its order. What matters: input comes first, keys come before the readers that take what
they post, and window titles come before what stands in the window.

| Part | Rows |
|---|---|
| Input | `InputDirection`, which also tells `PadFilter` what to keep from the game |
| Open panels | `PanelList`, `PanelAudit` |
| Titles | `WindowAnnouncer` |
| Keys | `TutorialOffer`, `TestDriver`, `KeyboardService`, `KeyboardMenu`, the pad's menu navigation |
| Menus and texts | `GameTextReader`, `FocusTracker`, then the readers of single things |
| The world | quests, rooms, places, terrain, items, the scanner, enemies, life, trade |
| Checks for the log | `FocusProbe`, `LogRightStickPush` |
| The end | `News`, then `TestAnswer`, which answers a test's command after all that came of it in the update |

`GameTextReader` says whether it has the speech (`uiOwnsSpeech`). If it has, `FocusTracker` is left out, and quests,
items, the scanner and others hold back what nobody asked for.

Three traits change how a row is treated:

- `Hooks`: started only while `[native] enabled` in the config allows code hooks.
- `Vital`: without it the plugin doesn't load. `UiMessageMonitor` is, and `TestDriver`, which only fails in test mode.
- `Panels`: its tick may open or close a panel, so `PlayScreen::InPlay`, which is asked of the game once an update, is
  asked again after it.

`UiThreadPump` queues the update with the loader's `runOnUiThread`, again after each one. An exception ends the update:
`CallbackBoundary` catches it, `KeyboardService::CancelAfterFault` drops what was under way, and the pump tries again
after a second and says so. The `[pump]` lines in the log name an update of 30 ms or more and its slowest parts, and the
worst of every five seconds from 8 ms. `[pace]` lines tell how fast the updates come ([when](testing.md#logs)).

## Threads

The game's UI thread does all reading of the game, every command to it and every decision. Nothing on it may block. The
loader's game events and interface messages come on it too, between two updates. This table lists the other threads; each
gets copies through a queue and never touches the game, but for the game's own, in test mode.

| Thread | What it does |
|---|---|
| Speech, `screen_reader.cpp` | the calls into PRISM; `SpeechQueue`, pure, decides the order |
| Test pipe, `test_pipe.cpp` | carries lines between a test's runner and `TestDriver`; only in test mode |
| The game's own, `situation_items.cpp`, `situation_look.cpp` | makes an item for a test, empties the bag and counts its turns, by the loader's `runOnGameThread`; only in test mode |
| Log, `async_log.cpp` | writes the log, because the loader's logger flushes the disk |
| Sound, `item_audio.cpp`, `entity_cue_audio.cpp`, `low_life_audio.cpp`, `charge_chord.cpp` | mixing and playing |
| Archive, `ExploredStore::Store` | reads and writes the explored maps |

The loader may report a key on any thread, so an input callback only fills `Play::Requests` or posts a gesture.

The threads' owners are held in `ProcessLifetime`, which cleans up nothing when the process is killed. A normal unload
stops the pump first, then ends the services, then the log. Nothing waits or joins in `DllMain`
([stability](stability.md)).

## Who owns what

Each piece of state has one owner, and everyone else asks it. This table names the owners that matter across the mod.

| State | Owner |
|---|---|
| The player, the game, the level | `GameSession`, the only listener to the loader's gameplay events |
| The chosen target | `TargetService`, which holds a `CurrentTarget::Holder` |
| The pack chosen with B, while the target is one of its members | `PackService`; `Pack`, pure, holds the rules |
| Who has the character walking | `WalkOrders`: every order to walk and every stop goes through it in the giver's name (`By`) |
| What the mod is doing with the character | `MovementService` (`Mode`) |
| The walk to a thing | one `WalkLeg::Walk`, shared by the walks, the fights and W |
| What the character is about | `BodyState`, read once an update: standing, moving, acting, hit, down |
| The last order, until its outcome | `ActWatch` |
| The order that has to wait | `WaitingOrder`, held by `KeyboardService` |
| The skill key pressed last | `SkillKeyService`; `SkillPress`, pure, holds the rules |
| The enemy being fought | `CombatService` |
| W, S and the arrows | `SteerService` |
| The enemy S offers the next Tab | `JumpService` |
| What was seen of the levels walked | `LevelMemory` |
| Which ground a walk may cross | `KnownGroundService` |
| Rooms and places explored, also on disk | `ExplorationStore` |
| What the scanner lists | `MapSurveyService` |
| What menus have said | `PlaceSpeech::Book` |
| Titles of windows | `WindowAnnouncer` |
| A dialog's question | `QuestionReader` |
| Which panels are open | `PanelState` |
| What a failed check switched off | `FeatureReport` |

`GameSession::Now()` can't change within an update. A service that has to act at the event itself subscribes: to silence
a sound, save a map or forget what it said. Compare `revision` to see another game or level, and `Turns()` where a death
starts things afresh too.

Which panels are open is the game's own list, which `PanelList` reads at the start of the update. The game's messages are
the events: `PanelState` believes one at once, and the list corrects it
([open panels](native-ui.md#open-panels-the-games-list-and-its-messages)).

## From a key to its outcome

1. **The key.** The loader calls back with one of the actions in the table of `key_bindings.cpp`. `KeyBindings::Resolve`
   says what that key means now: in play, in a menu, while a text is typed (`TypingGuard`), in a cinematic. Commands
   (`Play::Command`) name no key. A press that the loader swallows is found by `KeyWatch`.
2. **The request.** A command for play waits in `Play::Requests`: a short queue, plus the holds with their down and up. A
   menu key goes to `KeyboardMenu`. A pad or the console posts to `KeyboardService::Post` and `KeyboardService::Hold`,
   and all the rest is the same.
3. **The update.** `KeyboardService` reads the body, takes one request and gives it to its service. What can't be done
   yet, behind a cast or just after stairs, waits in `WaitingOrder`.
4. **The choice.** The jump keys (`JumpService`) and the scanner only set the target. F (`ActService`), the skill keys
   and W read it. A target is kept by unit type and id, never by pointer.
5. **The walk.** `MovementService` walks a leg at a time over `LevelMemory`'s map, limited to known ground, round whoever
   stands still. A step refused by the game is planned round a few times before "Blocked" is said. What the game does with an
   order to walk is partly unknown ([walking](keyboard-play.md#walking)).
6. **The order.** `native_actions.cpp` calls the function that a click calls, so the server judges the order as it would
   a mouse player's. The game drops one given in the middle of a blow, so orders wait for the body to be free.
   An object is used only from where the game itself would take it: `object_reach.h` has the cells, and `NativeObjectUse`
   asks the game before the order goes out.
7. **The outcome.** The game answers no order. `ActWatch` looks for a sign that it was carried out, and `ActOutcome`,
   pure, knows the sign for each kind of thing. It ends in one phrase, such as "Used", "Gone" or "Refused"
   ([what came of it](current-target.md#what-came-of-it)).
8. **The words.** `ScreenReader::Speak` answers a key and may interrupt. Whatever nobody asked for is a fact: `News::Note`
   keeps it with the way to word it, and words it when the reader is silent ([speech priority](speech-priority.md)). `ScreenReader::Withhold` logs what is deliberately not said.

A held attack, W and S have the character through `MovementService`'s `Mode`, so one thing moves it at a time. The arrows
have no `Mode`, but their orders go through `WalkOrders` too. An owner stops the character only while the last order is
its own.

How each part behaves is described in [the current target](current-target.md), [skill keys](skill-hotkeys.md),
[toward and away](back-away.md) and [exploration](exploration.md).

### The one way to the player's keys, pointer and window

`game_window` is the only file that asks Windows which keys are down, where the pointer is and which window is in front,
and the only one that sends real input. `tests/input_seam_tests.cpp` searches the sources for calls beside it. Outside
test mode it says what Windows says. In [test mode](background/driving.md) the game counts as in front while it is
behind, the keys are the ones the test holds down, no pad is connected, and real input is refused and counted.

`stay_behind`, which `TestDriver` starts, keeps the game's window from the front in test mode: a hook on activation, a filter on the game's own `SetForegroundWindow`, and a style on its window.
`told_keys` answers in the place of `GetKeyState` when the game asks which keys are down, with those that `game_window` has from the test, and `test_typing` types a text as [keys for the game's window](background/driving.md#typed-text).

`TestDriver` does what a runner asks for by name. It feeds the action's key to `game_window`, calls the action's callback
as the loader would (`InputActions::Fire`) in the next update, and lets go at the end of that one, so all that follows is
what a real key does. What it may not do is decided in `test_command`, pure. To tell when the mod is at rest it asks
`owed_answers`, a table that asks each service whether it is [still owed an answer](background/driving.md#what-settle-waits-for).

`first_order` has the character ordered to where it stands as each game of a test begins, so that no order of the script is [left out](engine-facts.md#an-order-that-is-left-out) as a repeat of the game before.

Two things change the game for a test: `loader_console`, the only caller of the loader's `ExecuteConsoleCommand`, and
`situation_items`, the only one of `createItem`. Both ask `situation_gate` right before they act. `situation_look` reads back
what came of it, and `situation_facts`, pure, words it. [What they take](background/set-ups.md#set-ups-by-the-loader).

A [set-up](background/set-ups.md#set-ups) is asked of `situation_service`, which holds the one under way, waits for the game to show it,
and answers with an outcome that has no words, so that a debug menu can use it as `TestDriver` does. `situation_command`,
pure, has the table of them, the console line of each and what counts as made.

`game_turns` counts the turns of the game's own thread, for `situation_service`, for `answer_wait` ([when a refusal is one](inventory.md#when-an-answer-is-over)) and for measuring. In test mode only, `command_log` and `answer_log` write down what the game was told and what it shows, with the times of
`stopwatch` ([answer times](answer-times.md)), and `host_view` what the host has of the player and its map ([the host's own map](collision-semantics.md#the-hosts-own-map)).

## Menus and what they say

In a menu the mod moves the real mouse pointer. `MenuModel` reads the open menu into places. `MenuLayer`, the one menu all
screens share, says where a key goes among the lists the screens' parts give it ([menus](menus.md)); a menu with no part
yet goes by where things are drawn (`MenuNearest`). `MenuCursorService` owns the cursor and lands it, `MenuActions`
clicks, and `CursorVoice` names a place that no reader has named. Readers don't care who moved:
`NativeUi::CurrentFocus` gives the keyboard's cursor, or the game's focus when there is none.

- `NativeUi::Snapshot` copies the visible widget tree into `UiText::Node` values. The readers work on those copies.
- Before a game starts, `FocusTracker` finds the control in focus and names it, with help from a catalogue generated from
  the game's layouts.
- In a game, `InteractionReader` decides what is said of the focus and in what order. Its parts each read one thing: the
  cell or slot, the item's tooltip, the hand, the skill tree, the mercenary, waypoints.
- `PanelReaders` is the one table of who says which panel. `ModalReader` reads a panel whole when nothing in it has the
  focus.
- `ControlPhrase` puts a control's words in their order: name, kind, value, state, explanation.

Several readers can find out the same thing, in no fixed order. So each hands `PlaceSpeech` what it found and says what
comes back. The book knows the headings said and the place said, and leaves out what the player has already heard. A
reader that speaks of a place without handing it over makes the cursor say it twice.

[Keyboard play](keyboard-play.md) describes what each key does in a menu, and how Enter, lists and dialogs work.

The game's own texts come through `Localization::Text`. Ours are in `src/strings/`, one table for each of the thirteen
languages, and an incomplete table doesn't compile.

## Native access and build guards

The loader's widget handles are only names. The game's own widgets, units and tables are found like this:

- **Functions.** `CoreSlots::Resolve` searches the loader's `D2RCore.dll` for its entries by the address in the game that
  each stands for. Their places in the loader change with every build. An entry has to be found exactly once.
- **Fields.** Every offset stands in a `*_layout.h` table, with the game function it was read from.
- **Checks.** `LayoutCheck::Verify` hashes those functions whole, except the targets of calls and jumps, which the loader
  redirects. A table may mark a function that we only call as one the loader may detour. `VerifyAny` does the same for
  code that lives in the loader.
- **Reads.** Everything is copied through `NativeMemory`, which survives a bad address. One `NativeMemory::ReadScope`
  spans the update, so that Windows is asked about a page once and not at every read.

A check that fails switches off what stands on it, and nothing is guessed. Its tag goes to `FeatureReport::Note`. The
title screen then names what is off, such as "Mod: off, walking, fighting", and a key of that part answers
with the same words. The log names the functions that changed, or says `[features] Every check passed; nothing is off.`

Hooks are few, and most only copy data and hand it to a service: tooltips as they are drawn, the game's own commands, its
skill keys, and packets for quests, trade and the Cairn Stones. These change what the game does, so look at them first when
it behaves oddly: the pointer in `native_pointer.cpp`, the guard against sliding along walls in `native_wall_slide.cpp`,
the pad's longer reach in `native_pad_approach.cpp`, and `PadFilter`, which takes the mod's presses out of the pad's state.
`PadFilter`, and `stay_behind` and `told_keys` in test mode, replace pointers that the game calls Windows through (`image_slots`), not code.

### After a game patch

Dump the new code with `access-dump-code`, and let `tools/layout_fingerprints.py` compare every table with it. A function
that changed has to be read again before its hash is replaced.

The catalogues in `src/generated/` come from the game's files. These commands make the ones for panels and named places
anew. The extracted files stay out of the repository.

```powershell
cmake -S tools\casc-extract -B build\casc-extract -G Ninja && cmake --build build\casc-extract
$extract = "build\casc-extract\casc_extract.exe"
& $extract extract "<game folder>" game-data "global\ui\layouts\" "local\lng\strings\"
python tools\layout_index.py
python tools\gen_panel_titles.py
python tools\gen_panel_widgets.py
& $extract extract "<game folder>" <scratch> "hd\env\preset\"
& $extract extract "<game folder>" <scratch> "\pf_"
python tools\gen_places.py --hd-root <scratch>
```

The string keys of the skills' sentences come from two tables: extract `data\global\excel\skills.txt` and `skilldesc.txt` into `game-data`
the same way, and run `python tools\gen_skill_words.py`.

## The world

`NativeWorld` copies the collision of the rooms the game has loaded into a `CollisionWorld::World`. `NativeEntities` and
`NativeGroundItems` copy units into `EntityModel::Entity`, the one type that the scanner, the walks and the sounds share.
In it, `kind` is what the thing is, `category` is where it is listed, `id` names a loaded unit, and `placeId` names a
fixed place that outlasts its unit.

Units to keep apart:

- Positions are in **subtiles**. Rooms are measured in **tiles** of five subtiles; `NativeRooms::Subtiles` converts.
- Moving units keep a 16.16 position in their path, and objects, items and exits a plain one.
- Spoken directions and the arrows follow the collision grid, with up at `DirectionFrame::Up`. Sounds and the pad's stick
  follow the screen.
- Distances are said in yards unless the settings say otherwise. Two yards are three subtiles.

Only loaded rooms have collision. The level's plan of rooms and exits is known earlier, but that a room exists proves
neither that it can be walked nor that the player may know of it. This table lists what a route is made from, from the
nearest to the widest.

| Module | What it knows |
|---|---|
| `Navigation::Grid` | cells that can be reached on the loaded floor, up to 150 subtiles away |
| `LevelRoute` | the remembered floor of the whole level, its doors and teleport pads |
| `RoomGraph` | which rooms of the level touch |
| `KnownGround` | which of them the player may be walked through ([known ground](exploration.md#known-ground)) |

A walk gets a copy of the world with unknown ground blanked out. That copy must never be learnt as the real floor
(`LevelMemory::Limit`).

The archive of explored maps is in the plugin's folder, under `d2r-access\explored`. A map is known by its seed, level
and room layout, so another game's map never inherits it.

## Adding to it

**A key** is a row in `key_bindings.cpp` and a `Play::Command` in `play_command.h`. A service that answers its own key
lists it in `service_keys.h` instead. An action whose key or meaning changes gets a new id, so that a saved binding
lapses. `key-bindings-tests` fails when two keys clash, and `tutorial-tests` when the tutorial names a key that moved. Add
it to [the key list](keyboard-keys.md), and to the [guide](../GUIDE.md) if a player starts with it.

**A menu screen** is a part: one row of functions in the table of `menu_parts.cpp`, with an example menu in
`menu-parts-tests`, which fails without one. It brings no movement, memory, speech or key handling of its own.
[Menus](menus.md#adding-a-screen) says how.

**A wait** for what the game makes of an order is an `AnswerWait` (`answer_wait.h`), which tells a refusal by the game's turn.
Any time in which the mod still owes the player words is a row in `owed_answers.cpp`, or test mode takes the silence for the end.

**A service** needs:

1. A row in `Services`, its name in `StartOrder` if it starts or ends, and a `static_assert` if its order matters.
2. A subscription to `GameSession`, or a look at `revision`, to forget the old game or level.
3. A check for every offset it reads, with its tag in `feature_report.cpp`. `feature-report-tests` fails without it.
4. A switch in one of the `settings_groups_*.cpp` files. `SettingsPersist` saves it by its key.
5. Its phrases in every table of `src/strings/`.
6. Its decisions in a pure module with a test, declared in `CMakeLists.txt`.

Tests prove decisions and the reading of made-up memory, not the live game ([testing](testing.md)).
