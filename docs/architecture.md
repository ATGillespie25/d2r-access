# Game and plugin architecture

Source survey by the previous maintainer, 2026-10-03. This is a map of the
implementation and the game structures it reads. Feature documents retain their
detailed evidence and validation history. Current work is in [status](../STATUS.md),
and where the design is heading is in [target design](target-design.md).

## Runtime boundaries

`d2rl-d2r-access.dll` is a native C++20 D2RLoader client plugin, ABI 5 (SDK 0.4.0, loader 1.4.0-beta or newer). The loader
hosts the game and supplies lifecycle, input, UI-message, localization, threading
and hook services through `external/PluginSDK`. `plugin.cpp` wires services,
registers console commands and controls their lifetime. Behavior belongs in the
services and their smaller policy modules.

There are two important game interfaces:

- The modern native widget tree handles menus, inventory, dialogue, the journal
  and HUD. The SDK's widget handles are name paths, not native object pointers.
  SDK 0.4.0 added calls for text, focus and screen bounds, which we don't use
  yet ([engine facts](engine-facts.md)). `native_widgets.cpp` reaches the game's PanelManager and lookup functions through D2RCore.
- The gameplay simulation uses typed units, paths, streamed collision rooms,
  logical rooms and the act's dungeon generator. World readers copy this state
  into plugin-owned values. An object's name alone does not establish whether
  it is an exit, container, quest mechanism or teleport pad.

The plugin does not have an independent authoritative game simulation. Offline
play also contains server-side game functions in the mapped executable, but the
readers use client-visible world state. Quest solutions should be exposed through
the game's displayed information, such as the visible journal image, rather than
by querying server quest state.

## UI updates and workers

`UiThreadPump` queues one callback through `ThreadService::runOnUiThread`, then
requeues after each root-widget update. The services are the rows of one table, `Services` in `plugin.cpp`, and
everything done with them runs from it (`service_table.h`): the table is the order of an update and names the
parts in the `[pump]` lines; `StartOrder` beside it is the order of starting, and unloading goes back up it. A new
service is one row, and its name in `StartOrder` if it has a start or an end. The plugin does not compile when a
row starts without ending, when a name is missing or given twice, or when an order that others rely on is broken:
the `static_assert`s below the table give each with its reason. What a service throws as it starts or ends is
logged or passed over, and the others still start and end.

Which panels are open is read from the game at the start of the update (`panel_list`) and settled in `PanelState`,
which every reader asks; the messages between updates change it at once
([open panels](native-ui.md#open-panels-the-games-list-and-its-messages)).

Input is sampled first; `KeyboardService` and `KeyboardMenu` post
gestures before menu/text readers consume them. `GameTextReader::Tick` runs before
the older `FocusTracker` and returns whether it owns UI speech. That ownership
also defers ambient and quest announcements. Interaction/tooltips are handled
within the text-reader path. World, quest, catalogue and combat services
follow in the same update.

`GameSession` (`game_session.h`) is the only listener to the loader's gameplay events and the one owner of who
the player is, which game and which level. A service asks `GameSession::Now()`, from any thread, or subscribes
to what it must do at the event itself: silence a sound, save a map, forget what it said. The loader tells of
events on the UI thread between two updates, so `Now()` cannot change within one. Subscribers are told at once,
in the order they registered, while every reader already has the new state; one that throws is logged and the
others are still told. A game left and another entered between two updates reach each subscriber as two games.
Watch `revision` for another game or level, and `Turns()` where a death starts things afresh too.

`PlayScreen::InPlay` is asked of the game once an update (`PlayScreen::Update`), and again after the parts that act on
the game (`Panels` in the table), so that a panel a key has opened is seen by the readers after it in the same update.

`callback_boundary.h` contains C++ exceptions at that SDK `noexcept` callback.
An allocation failure unwinds the temporary snapshot, cancels keyboard mod
movement/queued actions through the shared cancellation helper, and waits one
second before retrying. It never returns a false empty/fully-explored map or
clears learned map data. A mod-side notice is queued on a later attempt.
Timing-destructor formatting uses fixed stack storage; `AsyncLog` enqueue is
best effort and cannot throw during recovery or unwinding.

Native widget access and gameplay commands run on this thread. Hook callbacks
must copy bounded data and respect their producer's thread; quest packet captures
use atomics/session epochs and a protected cache. Do not move native traversal
onto a background worker merely to reduce an update's duration.

| Worker | Owns | Producer boundary |
| --- | --- | --- |
| `screen_reader.cpp` | PRISM backend and synchronous speech calls | `Speak` and `Tell` queue owned text; the pure `speech_queue.cpp` decides the order |
| `async_log.cpp` | Runtime SDK log delivery, which flushes disk | Callbacks enqueue bounded messages |
| `item_audio.cpp` and the entity audio modules | Audio rendering and buffer/device management | Services submit copied sound state |
| `explored_store.cpp` | Exploration archive I/O and migration | `ExplorationStore` submits room/place snapshots |

All static thread owners, and the exploration store's archive-store owner, use
`ProcessLifetime<T>` (`process_lifetime.h`). Normal service unload still stops
and joins workers; the store then resets the owner to release its archive cache.
The trivially destructible wrapper performs no cleanup under the loader lock
on forced process exit. Windows reclaims process resources. A normal DLL unload stops
the pump, ends every service of the table and stops the log last; it
still requires `D2RLoaderUnloadPlugin` first; never replace that lifecycle with
a wait/join in `DllMain`. Local/test `ExploredStore::Store` RAII is unchanged.
See [stability repair behavior and tests](stability.md).

`NativeMemory::ReadScope` shares page-permission checks across synchronous read
passes for about a second (`RegionCacheMs`; [latency](navigation-latency.md)). It
caches permission information, never game contents or pointers between updates.
`NativeMemory::Copy` still contains access faults, and a fault clears the cache. The `[pump]` timing
report names slow services and page checks, making it the first place to look
for UI stalls. See [navigation latency](navigation-latency.md).

## Native access and build guards

`CoreSlots::Resolve` scans D2RCore's writable PE sections for descriptors carrying
known **game RVAs**. The descriptor locations change between loader versions;
hardcoded offsets into D2RCore are obsolete. A descriptor must occur once and
resolve to an appropriate game address. See `core_slots.h` and
[native UI](native-ui.md).

Reader-specific `*_layout.h` tables name recovered offsets and their source
functions. `LayoutCheck::Verify` compares complete-function FNV hashes, masking
relative call/jump operands because the loader can redirect them. A detour is
allowed only for an entry explicitly marked as a function the reader calls;
code whose instructions justify a field offset must still match. Failure
disables the affected reader rather than guessing a replacement offset.
`VerifyAny` does the same for a function that lives in the loader's own code. The
widget tree's checks are in `widget_layout.h`, in parts that fail one by one.

Each check has a tag, its prefix in the log. A failed check or a refused hook
gives its tag to `FeatureReport::Note`; when every service has registered,
`plugin.cpp` turns the tags into one phrase by features (`feature_report.cpp`),
which the title screen says once behind the version. The log has
`[features] Every check passed; nothing is off.` or the tags and the phrase. A new
tag needs an entry in that table, or `feature-report-tests` fails.

For offline RE, use workspace `re/D2R_image.exe` or `D2R.image.bin`: file offsets
equal live RVAs. `tools/image_xref.py` in the **workspace parent of the checkout**
uses profiling/assertion strings, pointer references and `.pdata` ownership to
find functions without a new Ghidra analysis. `re/decompiled/` came from the older
text-only image; it is useful for control flow but lacks correctly placed data
and names. See [decompile provenance](decompile.md) and workspace `re/README.md`.
The local CASC extractor is also at workspace `tools/casc_extract.exe`; extracted
tables/layouts live in workspace `game/` and ignored checkout `game-data/`.

## Text, focus and graphics

`NativeUi::Snapshot` classifies a bounded visible tree using native class ancestry.
It reads live strings and values into `UiText::Node`; `UiText::Describe` and
`UiText::Reader` implement announcement/settling policy over those copies. Native
widget pointers are transient. `NativeUi::CurrentFocus` accepts the keyboard's
plugin-owned cursor where the game supplies no keyboard focus, while `GameFocus`
still reports the stock focus. Front-end `FocusTracker` additionally uses the
generated layout catalogue, and focus-indicator geometry only where the game's focus
gives no answer. It decides which control
the focus is on and says it; these hold the rest:

| File | Job |
| --- | --- |
| `focus_indicator` | where the selection border is drawn and which catalogued control it lies on |
| `focus_probe` | a local build's measurements of the loader's focus and calls |
| `dropdown_popup` | the list a dropdown opens and its highlighted option (`popup_scroll`, pure, counts the scroll) |
| `character_rows` | the character list's rows: which, who, and what the buttons do |
| `front_end_hints` | the character screens' hints, once per visit |
| `widget_words` | what a catalogued control is called and its kind |
| `widget_values` | what a slider, checkbox, dropdown or carousel is set to |
| `control_phrase` | the words of any control in their order, for the tracker, `UiText::Describe` and the cursor's own name; pure |

`native_tooltips.cpp` observes the verified draw path, copying rendered primary
and comparison descriptions. `interaction_reader` combines those with grid
occupancy, equipment location, tabs and the game's action help. A focused occupied
cell waiting for a tooltip is different from an empty cell. See
[native tooltips](native-tooltips.md) and [keyboard menus](keyboard-play.md).

Windows are said before what stands in them. The game's messages arrive between two updates; `ui_message_monitor` only
passes them on, and these hold the rest. `panel_readers.h` is the one table of who says which panel:

| module | what it holds |
|---|---|
| `window_announcer` | titles as windows open and close, and the class the creation screen is on: recorded as the message comes, said early in the next update. "Loading" is said at once, since the updates stop while a game loads |
| `question_reader` | the question of a confirmation, looked for every update until its text is there; the keyboard's cursor lands on the first answer after it |
| `modal_reader` | a panel nothing of which has the focus, read whole (`panel_text`), and the death and end screens |
| `title_screen`, `delete_countdown`, `loader_notifications` | the title's own words and its pad press, the count while deleting a character, the loader's notification center |

`interaction_reader` decides what is said of the focus and in what order. What it
puts together comes from these, each the owner of its own state:

| File | Job |
| --- | --- |
| `inventory_place` | where in a panel of items the focus is: panel, stash tab, page and gold, slot or cell |
| `tooltip_match` | whether the tooltip drawn belongs to what the focus is on |
| `item_tooltip_reader` | the words of an item's tooltip, its detail and the equipped item's |
| `item_hand_reader` | what the hand did with an item, a refused equip, the names tooltips gave |
| `skill_branch_reader` | which branch the skill tree shows, and when it is named |
| `world_label_reader` | which of the game's names for what is aimed at in the world is said, and the last line of the game's there that names no unit (`game_word.h`) |
| `mercenary_reader` | the mercenary panel's stats and skills |
| `waypoint_reader` | how a waypoint's acts are reached |
| `on_demand_reader` | detail, controls, size, comparison and lines, held until a stick or key asks |

`item_words` holds an item's words any of them needs. `screen_change` (what a change of the game's screen is worth
saying) and `phrase` (joining parts) are pure.

Several readers can find the same thing out, in no fixed order. `place_speech` is the one record of what was said of
where the player is: the heading (a window's title, a tab, a branch of skills) and the place, by its widget and cell
(`place_here.h`), with its name and value. It is pure and does not speak. A reader hands it what it found and gives
`ScreenReader` what comes back:

- **A heading:** `Window`, `Tab` or `Under`. The first place read under a tab follows it and drops the title it begins
  with (`Follows`), and the game's own report of the same tab is left out (`TabNews`).
- **A name:** `Name`. While the keyboard's cursor is on the place, words another reader has said of it are left out, and
  of longer ones only the rest is said. Without the cursor nothing is left out, so a controller hears each reader as
  before. The cursor asks `Named` before it names a place itself; other words in the same widget are a new name.
- **A key press:** `Landed` and `Again` ask for the name anew, however lately it was said.
- **A value:** `Step` as a key turns it, `Value` when somebody sees what came of it, and `Owed` until then.
- **Something done to the place** and said in full, a skill point or a skill's key: `SpokenFor`. What the place's own
  words then change to is not read.

A reader that speaks of a place has to hand it over, or the cursor will name the place after it.

The keyboard's menu is `keyboard_menu` (whether a menu is up and whose it is, and
the order of each update) over eight parts, each the owner of its own state:

| File | Job |
| --- | --- |
| `menu_model` | reads the open menu into places, where each is drawn and what it is called |
| `dialog_answer` | whether Enter over a dialog is the cursor's, and what it answers with |
| `menu_links` | the steps of the arrows laid down for one screen: character creation, the skill tree's tabs |
| `menu_cursor_service` | the cursor on it: stepping, landing, scrolling to a row |
| `cursor_voice` | names a place or a tab the cursor came to when no reader has |
| `menu_controls` | sees a value's step and a class's choice through over later updates |
| `menu_actions` | what the keys do where the cursor is: clicks, tabs, pages, menus, sorting |
| `menu_keys` | which keys of the menu went down, and which are kept from the game |

`menu_cursor` is the pure part: where an arrow leads, and which places are none.

Game text resolves through `Localization::Text`; mod vocabulary uses
`speech_strings.*` and the 13 `strings/<locale>.h` tables. Every table has a
compile-time completeness check. Generated catalogues under `src/generated/`
come from extracted game data; update their generators when a mapping changes.
Quest button identity specifically comes from **classic MENU filenames**, whose
numbering differs from HD display-slot filenames.

Not all visible information is text. The Tal Rasha quest marker is an
`ImageWidget` frame. Its guarded adapter appends a plain symbol name to the
copied objective in `NativeUi::Snapshot`. The generic quest reader then retains
its existing title match, 150 ms settle and repeat behavior. See
[Tal Rasha symbols](tal-rasha-symbols.md) and [quests](quests.md).

## World and coordinate model

`NativeWorld` resolves the local player through the same D2RCore lookup as other
readers, then copies collision rooms into `CollisionWorld::World`. A unit's type determines
how its `Path` is interpreted: dynamic player/monster paths contain packed 16.16
positions; static object/item/warp paths use their own coordinate fields.
Collision coordinates are subtiles, **not** the projected position fields.
Logical room rectangles are in tiles; one tile is five subtiles. Use
`NativeRooms::Subtiles` when crossing that boundary.

World X projects down/right and Y down/left. Screen direction, collision axes,
UI canvas coordinates and native projection are separate frames; use existing
projection/direction helpers. Spoken directions and the arrow keys share one frame,
square to the world axes, whose corner is the constant `DirectionFrame::Up`
(`direction_frame.h`); sound placement and the controller stick keep the screen. Distances are spoken in steps, not a claimed
physical metre conversion. Detailed source offsets:
[collision semantics](collision-semantics.md), [keyboard actions](keyboard-actions.md).

The act's DRLG retains logical `Level`/`RoomEx` metadata independently of active
`Room` collision. Unloading a room frees its collision. A logical room's existence
does not prove detailed walkability or player discovery. `NativeLevelExits` reads
existing warp nodes and presets; `NativeLevelAreas`/`LevelAreas` find adjoining
outdoor area borders, which have no ordinary warp unit. Distant preset reads are
explicit opt-ins, not an ambient full-map reveal.

`NativeEntities` names loaded NPCs, enemies, objects, players, corpses and exits
from unit state and active game tables. `NativeGroundItems` supplies item copies.
`EntityModel::Entity` is the common value type used by scans, the catalogue,
keyboard walking and cues. `kind` describes the native/logical entity;
`category` describes its navigation role. `placeId` identifies a fixed position
across unit recreation; `id` and `unit` identify a currently loaded game target.
`destinationLevel` is an exit's destination, not an object-class identifier.
`worldName` retains a HUD label before composed wording; `nameKey` allows stored
places to resolve their base label in the current language.

## Navigation, discovery and persistence

| Layer | Responsibility |
| --- | --- |
| `collision_world` | The copied collision, body sweeps and lines of sight |
| `Navigation::Grid` | Reachable cells and step counts in the current collision window |
| `NativeRooms`, `RoomGraph` | Logical room identity, connectivity and room exits |
| `MapSurvey` / `MapSurveyService` | Discovery/catalogue policy, category selection and spoken targets |
| `TerrainService`, `ExplorationStore`, `PlaceDiscovery`, `ExploredRooms`, `NavigationPolicy` | Ground visited/charted, exploration mode and fixed places |
| `LevelRoute` | Remembered whole-level ground, walking plans and reachability |
| `LevelMemory` | Holds what the game has shown of each level walked: the map, its pads, refused cells, searches |
| `KnownGround`, `KnownGroundService`, `PartyTrail`, `LevelView` | Which rooms a walk may cross, what friends explored, and the map without the rest ([known ground](exploration.md#known-ground)) |
| `PadLinks` | Observed same-class pad pairs in one room, joining route legs |
| `AutoWalk`, `MovementService` | Execute a selected route through native movement, arrivals and interaction |

The local navigation grid is bounded by `Navigation::MaxRadius` (150 subtiles).
`LevelRoute::Memory` learns streamed ground inside logical room bounds; unseen,
open, blocked and door cells remain distinct. `Reach` can pass a door when asking
whether a destination can eventually be reached; walking plans still treat a
closed door as blocking, while the spoken route plans past one where there is no way
without (see [the way over known ground](room-routing.md#the-way-over-known-ground)). A walk's world comes with unknown rooms blanked and is stamped; it must
never be learnt. Pad links participate in reachability and planning;
the player stops at a pad and uses F to take it. Ctrl+U's optional scanner filter
and the mandatory checks before walking use the same reachability policy.
See [keyboard routing and pads](keyboard-play.md).

`TerrainService::KnownPlaces` restores fixed landmarks; `RememberPlaces` records
ones the scanner found. The disk archive belongs to `ExploredStore`, under
`<pluginDirectory>/d2r-access/explored`, and keys each map by seed, level and room
layout digest. This differs from session-only caches: a new game must invalidate
live units/commands, but a matching saved map can retain discovered landmarks.
Layout validation prevents another generated map from inheriting them. Never
infer detailed collision from a remembered landmark. See
[exploration](exploration.md) and [multiplayer](multiplayer.md).

Keyboard play is split by who owns what. Each keeps its own state and offers functions:

| Files | Owns |
| --- | --- |
| `play_command`, `play_requests` | The commands, which name no key, and those asked for and not taken yet: a short queue, and the holds with their down and up |
| `key_bindings` | One row for each key of keyboard play, and `Resolve`: what a key means in play, in a menu, in a text, in a cinematic. Pure |
| `service_keys` | The default keys of the services that answer their own, so that a test sees two that clash |
| `tutorial_keys` | Every key the tutorial names, with the command it stands for; the texts hold tokens, and a test holds the table to the two above ([tutorial](tutorial.md#the-keys-it-names)) |
| `typing_guard` | Whether the player is typing in play ([while a text is typed](keyboard-keys.md#while-a-text-is-typed)) |
| `key_watch`, `missed_press` | The state of each key as the keyboard has it, to find a press the loader swallowed ([why](keyboard-keys.md#a-press-the-loader-swallows)); `missed_press` is pure. Before a game starts it finds the settings list's keys, which the loader doesn't report there |
| `click_modifiers` | Ctrl, Shift and Alt held for the game until a click is over, though the player let go sooner ([why](keyboard-keys.md#a-short-ctrla)). Pure; `menu_mouse` presses the keys |
| `keyboard_service` | Carrying out what `Resolve` answers, the tick order of keyboard play, the weapon swap |
| `current_target`, `target_service` | The one thing chosen, whatever key chose it, and what becomes of it ([the current target](current-target.md)) |
| `jump` | The jump keys' order: which things a key is for, what was heard, on, back and the ends. Pure |
| `jump_service` | A jump in the game: gathers the things of one kind, chooses the target and says it. Never moves the character |
| `target_readout` | How a thing and where it is are said: name, direction, number. Pure; the scanner, the jumps, Home and a retreat's end use it |
| `act_service` | Nothing: what the act key does with the target, by what that is, and the nearest usable thing without one |
| `body_state` | What the character is about, by its animation mode, and where: read once an update, for everything that update decides |
| `act_outcome` | What counts as an order carried out, refused or taken over, for each kind of thing ([what came of it](current-target.md#what-came-of-it)). Pure |
| `act_watch` | The one order last given to the game, until its outcome is said or it is replaced |
| `way_out` | When a way out was last used, whether the next may be yet, and which one a use waits for ([twice](keyboard-actions.md#a-way-out-used-twice-2026-12-13)) |
| `movement_service` | What the character is doing (`Mode`): walking to the target, using, into unexplored ground, retreating, taking pads |
| `way_in` | How the player came into the level and the last hop within it, which is where a retreat goes |
| `pad_watch` | The teleport pad last used, until it has sent the player |
| `steer_service`, `steer_keys` | The keys that walk while held, the arrows, W and S: which of them has the character, the walk toward the target and the walk away. `steer_keys` is pure |
| `steer_hold` | What a held W or S keeps between updates: who has the character, what was said, what is owed, and when it resumes. Pure |
| `back_away` | Where S goes, which enemies count, and what keeps the choice steady ([toward and away](back-away.md)). Pure |
| `walk_leg` | The walk to a thing, a leg at a time, past the loaded floor too. There is one, `MovementService::Leg`, for the walks, the fights and W: whoever takes the character starts it |
| `standing_units` | Who stands still on the loaded floor, by the markers of the collision map, for the walk to go round. Pure |
| `walk_retry` | Whether a walk that is stuck is planned again or given up. Pure |
| `carried_walk` | What a walk goes on to past a level only passed through, and when that is over. Pure |
| `walk_orders` | On whose order the character walks (`By`), and every order to walk and to stop: one it does not move on, and the markers left on the map |
| `melee_rule` | Nothing: the game's rule for how far a blow reaches, for the reach ping and the fights. Pure |
| `combat_service` | The enemy a hand fights, when to walk up and when to strike, falling back, the one blow of F or a tap, the quick cast's aim |
| `skill_key_service` | What the skill key pressed last is at, from choosing its skill to its last cast, and giving the hand back ([skill keys](skill-hotkeys.md)) |
| `skill_press` | What a press goes through, from its skill into a hand to the hand given back, and the rules between the modules below. Pure: it reaches the game through its `Game` |
| `hold_stack`, `skill_turns`, `skill_cast_plan`, `cast_gate`, `hand_restore` | Its decisions: which held key is on, when the hand holds the skill, when a cast is over, what goes back into the hand. Pure |
| `warp_guard` | How long after a change of area, or an untaken use, no way out is taken: one time for portals, one for stairs. Pure |
| `waiting_order` | The one order that can't be carried out yet, `KeyboardService::Waiting`: behind the cast of a tap, or behind a way out not to be used yet. When it goes, and what takes its place. Pure |
| `skill_facts`, `skill_aim` | Which skills are auras, go to the ground or move the player, and where a cast goes. Pure |
| `cast_service` | Nothing: one cast that needs no fight, a hop, a corpse skill or a buff |
| `kill_watch`, `kill_notice` | The enemy last struck, until its death is said; `kill_watch` is pure |
| `skill_assign`, `skill_assign_service` | The eight slots while the list of skills is open, and the assignment asked for; `skill_assign` is pure |
| `skill_list_hand` | Says whose hand the list of skills is for, as it opens |
| `escape_key` | Which presses of Escape are kept from the game over the list of skills; pure |
| `level_memory` | What was seen of the levels walked, and the searches over it |
| `border_crossing` | Nothing: where an area border is walked across, for every walk, hop and route |
| `blocked_step` | Which wall a held arrow has already been told of; pure |
| `area_description` | Which area the descriptions were last told of; the area's words on request |
| `route_description` | Nothing: answers Ctrl+E with the way to the target, planned on a walk's ground |
| `navigation_mode_service` | The switch between exploration and full assistance, kept in `navigation_mode` |
| `settings_menu` | The open Ctrl+S list; its rows are in `settings_groups_*`, `settings.txt` in `settings_persist` |
| `keyboard_console`, `hop_watch` | `access-actions`; where a Teleport landed, for the log |
| `free_probe`, `native_free` | A line in the log each time the game's word on whether the character is free differs from ours ([the gate](skill-hotkeys.md)) |
| `play_scene`, `play_reach` | Nothing: one fresh look at the world, the monsters on screen, and how near counts as there |

A fight, W and S have the character through `MovementService`'s `Mode`, so one thing moves it at a time. Off the screen a strike's walk is
`MovementService::Walk`'s, as any walk to a thing; once the enemy is in view each look is the fight's. Every order to walk and
every stop goes through `WalkOrders`, the arrows' too, which are no `Mode`: each gives its orders in its own name (`By`), and
`Stand(By)` stops the character only while the last order is that one's. A blow, a cast or a use sent since makes it nobody's
(`Overtaken`), and so does a new level. The console's `access-actions` tests alone go past it.
A device adds bindings, not commands: a pad button posts to `KeyboardService::Post` what a key does. The typing
guard sits with the keys, not in the queue, because a pad does not type.

Keyboard movement/fighting/interaction use `native_actions.*`, the game's own
player commands and projection functions. Menu actions use their native widget
paths and bindings. Physical controllers retain their existing reader/gesture
paths; `pad_filter` is narrow input filtering. There is no synthetic keyboard
XInput pad. Ctrl+R in gameplay walks to the remembered way into the level;
in a merchant menu it means repair all. Context decides the command.

## Working on a feature

Trace the producer first: native draw/packet/message or copied world state;
then its service, pure policy, speech/audio sink and lifecycle reset. For new
information, establish whether it is text, an image frame, a game-table property
or a transient interaction result. Preserve the entity's identities and original
label when adding wording, including its disk restore path.

Tests in `tests/` generally exercise pure policy or production native readers
against synthetic memory layouts. They prove those paths, not live game speech
or a new offset on another build. `CMakeLists.txt` registers the suites. Building
and running them is covered in [testing](testing.md).

## Additions integrated from upstream — 2026-10-03

Named preset places/corridors (`place_service`, `places`, `passages`) supplement
the room reader. `death_place_service` records death locations and known exits
toward them, with disk snapshots written by a dedicated worker. Town NPC spawn
presets supplement live units while preserving the local level-wide read and
map memory. Boss life (`boss_life_service`) and optional growls/reach cues add
combat information. Inventory hand/socket and arrival readers add feedback to
the existing interaction path. Skill-tree table names can speak before the
matching tooltip renders. [Merge review](history/upstream-2026-10-03.md) records scope,
deferred replacements and validation.
