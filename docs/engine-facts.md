# Engine facts

What is known about Diablo II: Resurrected, D2RLoader, the PluginSDK and PRISM that would take days to find again. How the mod is put together is in [architecture](architecture.md).

## How to read this page

- **Sources.** "Log" plus a date means the entry of that date in the [upstream status log](history/status-upstream.md); "log table" means its Derived facts and In-game native UI evidence sections. Other sources are a doc, a `src/` file, or a header under `external/PluginSDK/include/D2RLPlugin/`.
- **Versions.** Addresses are offsets from the game's image base (RVAs), derived on game **3.3.93787** unless a bullet says otherwise. The installed game is **3.4.95041**. The ones `src/` uses are checked at every start, and all pass on 3.4.95041 with loader 1.4.1-beta (log 2026-12-07).
- **Unchecked** marks an address no startup check covers, so nobody knows if it holds on 3.4. **Inferred** marks a conclusion nobody has seen directly.
- **Missing evidence.** The executable dumps and decompiled code (`re/`), the extracted game files (`game-data/`) and some workspace tools exist only on the previous maintainer's machine.

## The loader and the SDK

- D2RLoader is closed source (`D2RLoader.exe`, `D2RCore.dll`, `d2rloader.mpq`). The PluginSDK is an open C++20 header library, pinned here at 0.4.0, plugin ABI 5. Loader 1.4.1 came with SDK 0.5.0, same ABI (log 2026-12-07).
- A plugin exports `D2RLoaderGetPluginInfo`, `D2RLoaderLoadPlugin(const PluginContext*)` and `D2RLoaderUnloadPlugin` (`lifecycle.h`).
- From ABI 3 a plugin sets one role: `Client`, `Shared` or `Server`. Ours is `Client | NativeHooks` (`src/plugin.cpp`). Shared plugins must match between host and guest and are recorded in the character's plugin history; client-only ones neither (SDK README, "Load a Plugin").
- `ctx->QueryService(&svc)` picks the service from the pointer's type. Every service is ABI 1 except `LocalizationService`, which is 2 (`context.h`). Check a service's size before using a newer field.
- The context gives the **game** build and base address, not the loader version. `CoreSlots::LoaderVersion` reads that from D2RCore's file version resource (`src/core_slots.h`).
- `InstallInlineHook(rva, expected, size, fn, &orig)` takes an RVA. There is no pattern scanner (`hooks.h`).
- `lifecycle_events.h` lists the events: joining and leaving, act, level, town, resurrection, level-up and quest. Acts count from zero. QuestCompleted means the main goal is done, not that the reward was taken.
- `registerAction` keys take **one** modifier at most and don't fire while text is being edited or before a game starts (`input.h`). A raw key listener, unused in `src/`, runs before the game's bindings and can block a key. `RegisterConsoleCommand` adds debug commands.
- A key rebound in Options is saved only by Apply; Escape loses it when the game closes ([keys](keyboard-keys.md#changing-a-key)).
- Data tables are raw compiled rows with no field accessors, game thread only (`data_tables.h`).
- The inventory service returns copied `ItemInfo` for held, worn and carried items (`inventory.h`, `item.h`). **`socketedItemCount` read 0 on filled sockets**, so the mod reads the item's own inventory ([socket contents](inventory.md#socket-contents), log 2026-09-28; not retested on SDK 0.4.0).
- A DLL placed directly in `d2rloader/plugins` is taken for a plugin and rejected. PRISM therefore sits in `plugins/d2r-access/prism/` and is loaded by full path (`src/screen_reader.cpp`).
- **Each `logInfo` opens, writes, flushes to disk and closes the file**, on the calling thread. Runtime logging goes through a worker (`src/async_log.cpp`, [evidence](history/navigation-latency.md)). Logs are overwritten at each launch, so copy one before restarting ([multiplayer](multiplayer.md)).
- `BC_ASSERT` lines in `d2rloader.log` appear once per ID per session and rarely name the code at fault ([keyboard actions](keyboard-actions.md#the-stop)).
- Playing with the loader is offline or TCP/IP only, never Battle.net ([Battle.net and ladder](battle-net-and-ladder.md)).
- The 30-day licence is renewed only when the **unmodified** `D2R.exe` reaches the online main menu, which writes `User Last Online` to `Settings.json`. `"First Time": 1` there skips the calibration screens and intro ([launcher](launcher.md)). Linux needs more ([Proton](history/proton.md)).

### Widgets through the SDK

- **Older notes are out of date here.** Upstream's log says the SDK can't read text, focus, visibility or enabled state. SDK 0.4.0 has `getText`, `getInputText`, `getWidgetState` (visible, enabled, focused), `getWidgetScreenRect`, `getToggleState`, `getSliderValue`, `getDropdownSelection` and `focusWidget` (`widgets.h`). `src/` reads native memory instead. Whether `focused` follows the **controller** is untested; the header says "keyboard focus".
- There is still no way to list a widget's children, so you need a name or the native tree.
- A `WidgetHandle` is a name path the plugin owns, not a pointer. It survives the panel closing and reopening. The limit is 16,384 handles per plugin, 256 before loader 1.4.0 (`widgets.h`).
- Each `findWidget` or `getWidgetRect` walks the tree again, up to about 50 ms; re-reading a hundred rectangles froze the UI for a second (log table). Cache handles and re-read rectangles only near the focus.
- `getWidgetRect` is relative to the parent. The SDK applies the layout anchor only when the parent has a size; root panels report 0x0, so apply those anchors yourself against the **3840x2160** HD canvas (`src/widgets.cpp`, log table, runs 5 and 6).

### UI messages

- The listener receives `UiMessageEvent` (target, command, text, and hashes of both). Strings are valid only during the callback. It works on the title screen too (`shared_events.h`, log table).
- Stock panels send `PanelManager:OpenPanel` (or `OpenExclusivePanel`, `TogglePanel`, `ClosePanel`) with the panel name.
- **Moving focus sends no message**, by D-pad or keyboard. Focus must be read.
- Value controls send their `onUpdateMessage`, but with empty text, and a panel sends all of them when it opens. Messages with binary data also arrive with empty text.
- `MonsterHealth:ClearInfo` and `CharacterSelect:SelectAct` fire every frame. Filter them before logging.

## Threads and lifetime

- There is no per-frame callback. `runOnUiThread` that queues itself again is the pump (`src/ui_thread_pump.cpp`, `threads.h`). A failure code from it during startup is normal; retry.
- All widget calls belong on the UI thread. Item changes belong on the game thread, through `runOnGameThread`.
- **`runOnGameThread` returns Unavailable on a guest in a TCP/IP game** (`threads.h`), so nothing a guest needs can depend on it.
- PRISM's `speak` is a synchronous call and a fast one: median 0.1 to 0.4 ms, longest 1.7 ms (MEASURED, NVDA, a whole session in batches of 25 calls, 2026-12-28).
  Upstream's 300 to 800 ms came from a log of slow game ticks, not from timing it, and was wrong. Speech keeps a thread of its own, since a
  screen reader that hangs must not hang the game; `Speak` only queues.
- Game pointers are good for the current read only. Copy through `src/native_memory.cpp`, which catches faults.
- One `VirtualQuery` took 0.2 to 0.3 ms on a slow machine, against microseconds on the developer's (measured from a tester's log, 2026-10-12), so `native_memory` keeps the regions it found readable for a second. An empty XInput slot is slow too, and is asked every 2 s.
- Load PRISM in `D2RLoaderLoadPlugin`, never in `DllMain`. Forced exit is covered in [stability](stability.md).

## The loader's cheats

Game 3.4.95041, loader 1.4.1-beta, a single game on a copy of the test character, on 2026-12-30. "Seen" was read back from the game by the mod, in one run unless it says more. "Read" stands in the strings of
`D2RCore.dll` and was not tried. How to send these is in [set-ups](background/set-ups.md#set-ups-by-the-loader).

- **`ExecuteConsoleCommand` works from an update of ours on the UI thread, without debug mode, with a mod active and with the console window off** (seen). `IsDebugModeEnabled` answered 1 while the plugin was being
  loaded and 0 in every later call.
- **It answers true for a line that does nothing** (seen: `help`, a monster with an AI that makes none, a spawn place in another level). What the console writes, `help` too, is not in `d2rloader.log` (seen),
  and where it goes is not known. So only reading the game back tells whether a line worked.
- **How soon:** life, points, gold, monsters and warps show 1 or 2 updates after the call, items on the ground after 6, at about 7 updates a second (seen). At 60 a second it was not measured.

This table lists what each line did. The short of it: everything a first set of situations needs works, but for items at a given spot and an exact number of monsters.

| Line | What came of it | Source |
|---|---|---|
| `cheat sethealth 20`, `heal` | life 93 to 20, and back to full; the low-life warning came by itself | seen |
| `cheat setmana 5` | mana 5, a little later; this character's mana drains by itself | seen |
| `cheat skillpoints 1` | one more to spend | seen |
| `cheat stat gold,500` and `stat statpts,9` | sets the value, with a comma; of `gold,90` the game showed 180, so sums below 256 are left alone | seen |
| `cheat gold 500` | adds to it | seen |
| `cheat level 6` | level, points, life and mana as by play, and the mod says so | seen |
| `cheat waypoints` | the waypoint's list has the others of the act | seen |
| `goto 2` | the Blood Moor, beside the way into the Den of Evil; 276 ms the first time, 2 ms later | seen, twice |
| `goto 2,5235,6143` | that very subtile | seen, twice |
| `goto 1` | the camp | seen |
| `cheat spawn cst,num=1` | an item on the ground 2 to 5 subtiles away, wherever `spawnloc` points; F picks it up | seen |
| `cheat spawngoldpiles 1` | 100 gold on the ground, picked up by walking over it | seen |
| `cheat mspawn zombie1,1 @ x,y` | within 4 subtiles of the spot | seen |
| `cheat monster zombie1,2 @ x,y` | the same | seen |
| `cheat killmonster` | one monster beside the player | seen |
| `cheat skillTestCleanup` | every monster and item of the loaded rooms, not of one room alone | seen, 4 times |
| `clearitems`, `clearcorpses` | nothing to see, as nothing was left to clear | not known |
| `cheat killme` | dead: "claudetest was slain by claudetest", and the gold is gone | seen |

- **The count is of groups, not of monsters** (seen). `mspawn fallen1` and `mspawn fallen1,1` made 4 Fallen each, `monster fallen1,3` made 10. A group's size comes from `MinGrp`, `MaxGrp`, `PartyMin` and `PartyMax` in
  `monstats.txt` (inferred): one `zombie1` came for a count of 1, though its group is 1 to 2, and `brute1` is always alone.
- **Spawned monsters are like any others** (seen): they attack, flee, drop items, die by the mod's keys, and have their names. "Dead" was said as for a natural one.
- **The AI name `Idle` makes a monster stand still** (seen: a zombie and a brute for as long as they were watched), and it can be hit. Of a group only the first gets it, and the others behave as always. With `None` no monster came.
- **`spawnloc x y` seems to last** until `spawnloc` alone: with a place in the camp set, `mspawn` in the Blood Moor made nothing, and after `spawnloc` alone it did (seen; that this was the reason is inferred). `spawn` doesn't go by it (seen).
- **`skillTestCleanup` leaves the monsters' markers on the server's map** (seen, in all 14 games looked at). Nobody crosses one, and the client's map shows open ground. Test mode takes them off again
  ([the host's own map](collision-semantics.md#the-hosts-own-map)); typed in the console of a game without test mode they stay until the level is left.
- **`createItem` into the bag works** (seen, one item, automatic placement, fixed seeds), 1 update after the request. With `AllowDuplicateUnique` for a normal item it answers `InvalidArgument`. Magic, rare and unique items were not tried.
- **`createItem` on the ground ended the game** (seen once): `Ground`, `Exact`, 10 subtiles from the player in the camp, at a spot the mod read as open. The loader's crash report has an access violation at `AddUnitToRoom + 0x1A`, reading
  0xA8 past a null room, under `DispatchServerPacket`. Inferred: the item's packet named no room the client knows. The build of that run tried variants of the request until one was taken, and its log ends before saying which. Not repeated, and no other placement tried.
- **The camp's map was the same in two games** of the same copied character: seed 516194E8, the waypoint, the stash and the way out on the same subtiles (seen). The seed is the act's, for the Blood Moor had it too in the first game;
  that it repeats there as well is inferred, for the second game ended before it was entered. Townspeople walk, so they are elsewhere.
- **Files:** no cheat above made or changed a file of the loader's settings. The loader writes `d2rloader.toml` and `debugsettings.json` anew at each start, with the same bytes (seen). A crash leaves reports in `d2rloader/crashes`.

## Finding and guarding game code

### What D2RCore already knows

- D2RCore holds a table of about 1,071 game RVAs, a ready-made map of functions that matter ([decompile](history/decompile.md)).
- Each entry is 0x18 bytes in D2RCore's writable data: resolved address at `+0x00`, game RVA at `+0x08`. `CoreSlots::Resolve` finds an entry by its RVA and needs exactly one hit (`src/core_slots.h`).
- **Superseded: fixed offsets into D2RCore**, such as `0x5AA340` and `0x5A8CF8` in the log. They moved in 1.3.0 and again in 1.3.1.

This table lists the main entry points the mod takes from there; everything else hangs off them.

| Game RVA | What it is | Used in |
|---|---|---|
| `0x3440170` | global pointer to the PanelManager | `src/native_widgets.cpp` |
| `0x89F760` | FindPanel(manager, name) | `src/native_widgets.cpp` |
| `0x855C90` | FindChildWidget(parent, name), searches all levels below | `src/native_widgets.cpp` |
| `0x86DD50` | TextBoxWidget::SetText | `src/native_widgets.cpp` |
| `0x8B2D0`, `0x9A480` | local player index, player by index | `src/native_world.cpp` |

### Fingerprints

- `LayoutCheck` hashes whole functions, ignoring call targets, because the loader redirects calls differently at each launch. A mismatch turns off that one reader. After an update `tools/layout_fingerprints.py` compares every table in `src/` with a fresh code dump. The rules are in [architecture](architecture.md#native-access-and-build-guards).
- The loader detours some functions we only call; `0x2F5020`, the stat getter, has been one since 1.3.0. Mark those as allowed.
- Loader 1.4.0 filled several packet handlers with `int3` and runs its own versions, among them `0x12CB50`, `0x12CC30`, `0x12DE30` and `0x12D7E0`. The `loaderCallee` rule accepts these when D2RCore still names the game function they called (log 2026-12-02).
- Loader 1.4.0 also changed `0x293CC0` (ground items) and `0xD4310` (automap) without moving a field; 1.4.1 moved the stash page routine and changed one call each in `0x234820` and `0x8676E0`. `tools/layout_fingerprints.py` finds such changes (log 2026-12-02, 2026-12-07).

### Reading the executable

- `D2R.exe` is encrypted on disk (Arxan). Code has to be dumped from the running game: `access-dump-code image` in a local build writes the whole mapped image (`src/code_dump.cpp`). Never commit or ship a dump.
- **Dump the whole image, not just `.text`.** The first, text-only dump put data at the wrong addresses, so its strings and globals mislead. Two conflicting corrections were measured, `+0x6E3000` (log table) and `+0x5E40A0` ([decompile](history/decompile.md), measured 2026-09-19 on 3.3.93787: the protector expands the image as it maps it, so the live data sits above where the file's section table puts it, and code runs on past the end of `.text`); a full image needs neither.
- In a full dump, `.pdata` gives every function's bounds, and profiler zones and assert strings name or place thousands of functions ([decompile](history/decompile.md)).

### Build traps

- On a non-English Visual Studio, `/showIncludes` output doesn't match what CMake recorded, so Ninja stops tracking headers and links stale objects. `build.ps1` sets code page 65001 for this.
- After changing the SDK version, build once from an empty tree. A renamed macro in the resource file went unnoticed in an old one (log 2026-09-17).

## Native UI

[Native UI](native-ui.md) and [native tooltips](native-tooltips.md) hold the derivations; offsets live in `src/native_ui.cpp`, `src/native_widgets.cpp` and the reader that uses them.

### Widgets and focus

- An engine string is 0x28 bytes: data pointer, size, capacity (top bit set means it doesn't own the memory), then a 16-byte inline buffer. Displayed text is UTF-8 (log table).
- Every widget: name `+0x8`, parent `+0x30`, enabled `+0x50`, visible `+0x51`, children pointer and count `+0x58` and `+0x60`, rectangle `+0x70`.
- Class: the function at vtable `+0x58` returns a descriptor with its name at `+0x8` and base class at `+0x10`. Classify by ancestry, not by screen.
- **Focus:** PanelManager `+0xD0` points to an object with the focused panel at `+0x188` and focused widget at `+0x190`. This is what the controller has focused. The similar names in the executable's strings (`FocusManager`, `FocusableWidget`) led nowhere useful.
- **In keyboard mode almost no panel has a focused widget.** Character select, the NPC menu and the pause menu are the known exceptions ([keyboard play](keyboard-play.md)).
- A focused panel may draw nothing: `EmoteWheelPanel` and `ShowItemsPanel` open at the title screen, invisible, and never close ([native UI](native-ui.md), `src/panel_state.cpp`).

This table gives the text and value fields that vary by widget class.

| Widget class | Offset | Holds |
|---|---|---|
| TextBox | `+0x88` | displayed text (a second copy at `+0x200`) |
| InputTextBox | `+0x558` | typed text; not `+0x88` |
| Button | `+0x818` | embedded text box, so the caption is at `+0x8A0` |
| Button | `+0x67A` | disabled flag, separate from `+0x50` |
| ToggleButton | `+0xB88` | on or off |
| Focusable | `+0x88`, `+0x310` | tooltip string, button legend string |
| Focusable | `+0x544`, `+0x548` | selected column and row |
| TabBar | `+0x16C4` | selected tab; `+0x544` is only the cursor |
| Inventory grid | `+0x628`, `+0x62C`, `+0x630` | width, height, inventory page |
| Equipment slot | `+0x5D8` | body location 1 to 10 ([list](native-tooltips.md#inventory-action-labels-and-equipment-locations)) |

- Read-only offsets from static analysis, unchecked and unused: slider step `+0x5B0`, slider message `+0x590`, slider direction `+0x588`, panel default widget `+0x90`, modal confirm and deny messages `+0x1A0` and `+0x1C0` (log table).
- The item under a grid cell comes from vtable `+0xC8` with column and row; the grid's version is `0x2C49F0`. A cell whose tooltip hasn't drawn yet is not an empty cell ([native tooltips](native-tooltips.md)).
- To move a selection, call `0x876CA0`, the select function every focusable class uses ([keyboard play](keyboard-play.md)). In the controller skill tree, also clear the cursor's `+0xB0` and `+0x68`, or it snaps again on release ([the controller's skill tree](progression.md#the-controllers-skill-tree-one-press-one-skill)).

### The layout field table

- The game keeps one 0x30-byte record for each layout JSON field, 3,904 in all. From the qword holding the name pointer: type `+0x08`, member offset `+0x10`, member size `+0x20`. Types are 0 int, 1 bool, 2 float, 3 string, 4 struct, 5 enum, 6 message hash (log table, "corrected" row).
- Some records have only a name on disk and are filled at run time. Four were read live (unchecked): tooltip string `0x2535D90`, button legend `0x2535E20`, toggle state `0x2536F80`, equipment location `0x236C530`. This table gives new offsets without decompiling.
- The addresses the log gives for the other records (around `0x23FE4E0` to `0x2401000`) don't fit the live ones. Don't use them.

### Layout files

- Layouts are in `data:data\global\ui\layouts\`, with controller versions under `Controller\`. `X.json` is the legacy screen, `XHD.json` the HD one. They have trailing commas, `@Key` means a string table key, `$Name` a profile value, and about a third inherit through `basedOn` (log table; `tools/layout_index.py`).
- Controller layouts carry each panel's `defaultWidget` and per-widget `navigation` links. Buttons carry `onClickMessage` and `textString`. Console, Switch and Handheld variants don't load on PC. Catalogues made from these files are in `src/generated/`.
- The loader builds its own panels in code. Its multiplayer form has no layout file ([multiplayer](multiplayer.md)).

### Behaviour that surprises

- **The main menu** is four panels open together: `MainMenuPanel`, `MainMenuButtonRibbon`, `MainMenuLinks` and `CharacterSelectPanel`. Its buttons send `MainMenuHD:Play`, `PanelManager:OpenPanel:<name>` and `FrontEndNavigation:To...`.
- **Dropdown lists** reuse 13 rows, `DropdownListContents/Items/ListItem0` to `12`. Past the thirteenth option the list scrolls under a still highlight and sends `ScrollController:ManualScrollInput`. Read each row's `TextBox`; never work out the option from its position.
- **Other dynamic text:** character rows are `CharacterSelectPanel/CharacterList/ListItemN/Name` and `Level&Class`; modal text is `ConfirmationModal/Frame/Prompt`.
- **Sliders** create a child `Indicator` at run time: percent = (indicator x - slider x) / (slider width - indicator width).
- **Character creation:** the class figures announce themselves through `CharacterCreate:Hover`, `Unhover` and `Select` with a class key. The game has one sentence per class (`strAmazonDesc`, `strAssDesc`, `strBarbDesc`, `strDruDesc`, `strNecroDesc`, `strPalDesc`, `strSorcDesc`, `strWarlockDesc`). The version options are in the layout's root field `gameVersionNames`.
- **Settings:** the Controls tab is added only outside controller mode (`0x147CBC0`, unchecked); controller options sit under Gameplay ([menu focus](native-ui.md#menu-focus-and-value-controls)). With one voice pack, the hidden `Row VoiceLanguage` has the same rectangle as `Row TextLanguage`.
- **Deleting a character** opens a modal with nothing focused, and wants a button held ([delete modal](delete-character-modal.md)).
- **A skill's description** can be had with no window open, from the builders of the tree's and the bar's tooltips ([skill text](native-skill-text.md)).
- **Tooltips** are captured at the draw call `0x8DA7E0` inside `0x880550`. Lines are stored bottom-up with U+E07E font commands in them. There is none while an item is in hand ([native tooltips](native-tooltips.md)).
- **On a controller**, vendor actions exist only as `Legend1` to `Legend8` in the `ControllerOverlay` footer ([control help](native-ui.md#accessible-control-help)), and menu tabs are outside the focused panel ([tabs](native-ui.md#tabs-outside-controller-focus)).
- **Names worth knowing:** stat buttons pair with `<stat>Title` and `<stat>Stat`, and tree skills are `SkillButton<tree> <x>,<y>` ([progression](progression.md)). Quest buttons take their text key from the classic icon name, with an Act IV swap ([quests](quests.md#which-quest-a-button-stands-for)).
- **Windows under 1280x720** still get a canvas of that size, so some controls lie where the mouse can't reach (`src/ui_canvas.h`, [keyboard play](keyboard-play.md)).
- **`MainMenuLoadingPanel`** is open from the moment the main menu comes until just before `CharacterSelectPanel` opens, at the start and after every game (MEASURED 2026-12-30, 6 of 6 and the owner's log).
- <a id="characters-that-come-and-go"></a>**The list of characters follows the save folder** (3.4.95041, MEASURED 2026-12-31 in a `-mod` folder): a `.d2s` put in or taken out at the main menu shows within about half a second, and can be played. But the list keeps the number of rows it had when the menu opened: with more
  characters the last ones aren't listed, and with fewer a row for a character that is gone stays, on which Enter does nothing. Coming back from a level counts them anew. After a visit to the choice of class the list named characters again whose files were long gone (SEEN 2026-12-31, cause not looked for).
- **The shared stash is read once.** Gold written into `ModernSharedStashSoftCoreV2.d2i` at the main menu was 0 again after the next game (MEASURED 2026-12-31, once), so the game most likely keeps the stash in memory from its first level on (inference).
- **`QuestLogPanelMessage:SelectQuest`** comes as the log opens and after a click on a quest the player has, the one already open too, and the pane is filled then. A quest not given sends none (MEASURED 2026-12-30).
- <a id="the-mouse-in-the-games-window"></a>**The mouse in the game's window** (3.4.95041, READ, and SEEN in 44 clicks of a test). A window event has its own handler: a move `0x83F340`, the left button `0x83F400` down and `0x83F870` up, the
  right one `0x83FCC0` and `0x840120`. Each takes the pointer's place with `0x14FAE0`, which returns to `0x83F45B`, `0x83F8BB`, `0x83FD04` and `0x84016B` for the four, and hands the event to the widgets before it returns. A move works out
  what is under the pointer at once (`0x8676E0`): the widget is in the focus manager at `+0x178`. The place in a grid is not kept there, the grid finds it as it draws. So a press can follow a move in the same update, and what a click
  opens is open when the release has been handled. The mod counts both by where `0x14FAE0` returns to, without a hook of its own.
- **Movies** don't send their name; it and the playback clock are read from memory ([cinematics](cinematics-audio-description.md)).
- <a id="a-list-row-and-its-two-clicks"></a>**A row that takes two clicks counts them itself** (3.4.95041, READ in `0x8CDA00`): it acts if a button goes down on it less than 500 ms after the one before. Both times are taken as the row handles the press, so at 7 updates a second two clicks sent some updates apart are two single ones. Windows' double-click time and its double-click message play no part, and nor does the release. A third press in time acts again. The row must be the one under the pointer, or the first press is forgotten. So the mod's cursor, which clicked each row it came to, started a level without Enter when it went from a row to the next and back in time (SEEN in a game made to do it, 2026-12-31). Before it looks at the time the press only calls `0x886420` (list, place, false, true), which plays the list's sound, writes the place chosen at the list's `+0x248` and moves the mark. The cursor calls that itself now, and no press is counted.

## Coordinates, collision and movement

Full evidence is in [collision semantics](collision-semantics.md#the-player-and-the-rooms); offsets are in `src/native_world.cpp`.

- One tile is 5x5 subtiles, and units and collision use subtiles. All levels of an act share one coordinate frame ([detours](detours.md)). A yard in skill text is 1.5 subtiles ([attack reach](entity-cues.md#yards)).
- The view is rotated 45 degrees. On screen, up is world (-X,-Y), left is (-X,+Y), right is (+X,-Y) and down is (+X,+Y).
- A moving unit's path is at `Unit+0x38`: 16.16 fixed-point X at `+0x00` and Y at `+0x04`, so the collision cell is the 16-bit value at `+0x02` and `+0x06`. **`+0x08` and `+0x0C` are projected screen positions, not collision.** Objects and items use a static path with X and Y at `+0x10` and `+0x14`; on a moving unit, the 16-bit fields there are targets.
- Path also holds body shape `+0x5C`, its own footprint mask `+0x60`, the movement mask `+0x64` (`0x1C09` for the player), path type `+0x50` and owner `+0x40`. `+0x70` is the target, not the owner.
- A room's collision is at `Room+0x38`: origin and size, then 16-bit cells at `+0x20`. Neighbour rooms are at `+0x00` with the count at `+0x40`. Units start at `+0xA8` and chain through `Unit+0x160`.
- **Detailed collision exists only for loaded rooms near the player.** Leaving a room frees it. A route across a level must come from remembered cells or the room graph ([room routing](room-routing.md)).
- Units block walking only through the NO_PATH bit (`0x1000`) at their centre. The monster (`0x100`), corpse (`0x8000`) and pet (`0x2000`) bits never block.
- The player's own footprint is in the grid, [where the game has the character](collision-semantics.md#where-the-character-stands), which can be a cell from where `+0x00` shows it between two turns. Remove it before testing for walls, or you find a phantom one ([radar check](history/computer-use-radar-check.md)). The body is a five-cell cross and can't cut a corner a single point would pass.

### The game's own pathfinding

- `PlayerCommand` `0xFABE0` takes the same action numbers as the client's network messages: run to a cell, attack a unit, talk, use an exit. `MoveToPoint` `0x101EF0` is what a mouse click calls, so walking there uses the **game's own pathfinder** ([keyboard actions](keyboard-actions.md#the-command)).
- That pathfinder is short-range: a straight line that follows walls, a true search only within 18 subtiles, nothing past 100 (inferred: read in D2MOO, the open rebuild of the classic game; [collision semantics](collision-semantics.md#player-path-type-straight)). Longer trips need waypoints fed to it one at a time.
- Before stopping the player with `0xFE080`, first take them out of the walking mode as the game does, or a client assert fires ([keyboard actions](keyboard-actions.md#the-stop)).
- The game has no guard against a second exit command while one is in flight. It closed on a tester who sent two (cause inferred), so `src/warp_guard.h` blocks the second ([keyboard actions](keyboard-actions.md#a-way-out-used-twice-2026-12-13)).
- Stick movement is a separate path type (17) that tries other directions when blocked, which is why a character slides along walls ([wall sliding](wall-sliding.md)). See also [input commands](input-commands.md).
- Teleport reaches at most 50 subtiles on either axis, into the player's room or one near it; past that the cast is wasted. Read in classic code, matches live tests ([teleport](teleport.md)).

## Units and targeting

- The mode at unit `+0x0C` shows a cast for a moment only, not until it is over. The game's count of skill orders and the animation's frames tell more ([skill keys](skill-hotkeys.md#how-a-cast-is-known)).
- Unit types: 0 player, 1 monster, 2 object, 3 missile, 4 item, 5 exit tile. Type is at `+0x00`, class `+0x04`, id `+0x08`, mode `+0x0C`, data `+0x10`. `src/entity_layout.h` is the home of all other offsets; [entity units](entity-units-re.md) has the proof.
- `Align` in the monster table: 0 hostile, 1 friendly, 2 critter. Never speak the name "an evil force"; it is a placeholder shared by helper monsters ([entity units](entity-units-re.md)).
- Summons come from the client's pet list at `0x2A4DC10`, which holds every player's pets. The unit flag older notes call "player-owned" marks only hirelings on a client ([summons and corpses](summons-and-corpses-re.md)).
- What the pointer or pad is aimed at is in an array at `0x2A41630` ([target sight](target-sight.md)). In pad mode it is recalculated every frame with no line-of-sight test, so it picks monsters through walls ([controller targeting](controller-targeting.md)).
- A portal's destination is the single byte at `ObjectData+8`. The next byte is state, not the high half; the loader keeps the high byte at `+0x78` ([portals](portals.md#the-level)).
- A controller can take stairs only from within 4 subtiles of them ([level exits](level-exits.md)).
- Aim corpse skills at the corpse unit, not its cell ([keyboard actions](keyboard-actions.md#skills-aimed-at-a-corpse)).
- An item left in hand survives Save and Exit and blocks attacks and interaction ([keyboard play](keyboard-play.md)).
- Ground items: walked through `0x2EFD90` and `0x34B4A0`, position by `0x266690` ([ground items](ground-items.md)).
- More evidence by subject: [player corpses](player-corpse-re.md), [states on the player](status-effects.md#reading), [mercenary life](vitals.md), [quest flags](quests.md), [Cairn Stones](cairn-stones-re.md), [waypoints](waypoints.md).

### Dying

MEASURED 2026-12-31 in test games on 3.4.95041, by the mod's log.

- A character that dies falls first (mode 0) and then lies dead (mode 17), 1.07 s later. The death screen, `YouDiedModal`, opens as the fall begins.
- **The death screen takes nothing during the fall.** Escape was lost 3 times of 3, and so was a click on its "Continue", though the button's message went out. From mode 17 on Escape
  worked 6 times of 6. The screen shows "Press ESC to continue." all the while.
- An Escape that comes too early leaves no trace but that `MiniMenuPanel` goes. The screen stays, and the key has to be pressed again.
- Decide by the mode, never by the second: `BodyState::Falls`.
- Escape on a character that lies dead shuts the screen and sends command `0x3F` in one go (`0xD00B0`). In each update the game opens the screen again for a player who is still dead (`0xD0770`). So if the order is lost the
  screen comes back at once, and the key has to be pressed again.
- That order was lost only to the [rule on equal orders](#an-order-that-is-left-out), and only in test games. **A player doesn't meet it:** to rise must be the last thing
  ordered in one game and the first in the next, at the same time since the start of each, to 40 ms. One step between them prevents it. The belt's key 1 and I before the
  Escape have nothing to do with it: one death a game, 1 of 70 lost with them and 6 of 70 with no key at all. Of 210 deaths of which several were in one game none was lost. Since the order below, none of 140.

### An order that is left out

READ in `D2RCore.dll` of loader 1.4.1-beta (`0xA55790`, which the game sends all its commands through), and MEASURED 2026-12-31.

- **An order that is the same as the last one sent, byte for byte, and comes at the same time on the game's clock, is not sent.** Nobody is told: the host never sees it, and the SDK's observers have no event for it. Only `0x3A` is always sent,
  and some forms of `0x38`.
- The clock is the game's own, in milliseconds and in steps of 40 (`0x8F220`, which reads `+0x0C` of the structure at `0x2A236E0`). It begins anew with each game, **but what was sent last, and when, is kept from one game to the next.**
- So the first order in a game is lost if it equals the last one of the game before and comes at the same time since the start. Scripts that play the same thing in one loaded game do that. In 70 plays of a script that orders
  nothing but to rise, the clock was the same as in the game before 3 times, and those 3 were lost; it differed 67 times, and all were sent.
- In test mode the mod begins each game with an order to walk to where the character stands (`first_order`), so that the last one of the game before is no longer the last.

## Levels and rooms

Structures are in [act levels](act-levels-re.md), with offsets in `src/drlg_layout.h`, `src/level_exit_layout.h` and `src/preset_map_layout.h`.

- There are two kinds of room. The logical room (`RoomEx`) exists for the whole level once it is generated: first at `Level+0x10`, next at `+0x48`, tile rectangle at `+0x60` to `+0x6C`, level at `+0x90`. The active room, with units and collision, hangs off `+0x58` only while the player is near.
- So the level's shape, its exits and its room graph are known on arrival, even though walls and units aren't. [Distant exits](level-exits.md#distant-dungeon-transitions) uses this. The list doesn't grow while you explore ([room routing](room-routing.md#a-room-built-after-the-map-began)).
- Outdoor and other fixed levels get their position when the act is created, most dungeons on demand. Rooms come only when a level is first entered.
- Outdoor borders have no exit unit; they are inferred from rooms that touch. Stairs and caves do have one.
- Rooms next door can belong to another level. Filter by level before listing anything.
- Presets (NPCs, objects and exits set by the map) of an unbuilt room wait on its map piece ([entity scan](entity-scan.md)). In mazes, distant pieces have none yet, but every room names its map file, which places quest bosses ([quest bosses](quest-bosses.md)) and landmarks ([places](places.md)).
- The game has no count of explored rooms, and `WarpDist` in the level table concerns monster packs, not loading distance ([exploration](exploration.md)).
- Only the current automap layer is in memory, and several levels can share one ([automap reader](automap-reader.md)).
- Superseded: rebuilding routes from the coarse 5x5 path bytes external map tools use. The live grid is exact ([navigation research](history/D2RNavigationResearch.md)).

## Text, language and files

- **String keys need a namespace** since `LocalizationService` ABI 2: `d2r:strCancel` for the game's own, `d2rloader:` for the loader's, no `@`. A bare key is looked up under this plugin's id, finds nothing and gives no warning (`localization.h`).
- `getStringById` takes ids 0 to 65535. Ask for the size first, then the text.
- The source strings are in `data:data\local\lng\strings\ui.json`, UTF-8 with a BOM; `ui-controller.json` overrides them for a controller.
- `Language` in `Settings.json` is an index in this order: enUS, zhTW, deDE, esES, frFR, itIT, koKR, plPL, esMX, jaJP, ptBR, ruRU, zhCN. The options menu lists them in a different order (`src/control_state.cpp`). A change applies at once and reloads the front end.
- **The loader ignores Steam's language**, so set `text_locale` and `audio_locale` or the first start is in English. An empty `text_locale` lets the game's Options choose the text; voices follow only `audio_locale` (log 2026-09-26, 2026-11-01; not rechecked on newer loaders).
- Button pictures in text are private-use characters: U+E000 to E012 for physical buttons, E013 to E02A for actions ([glyphs](controller-glyphs.md)).
- Saves are `Saved Games\Diablo II Resurrected\*.d2s`: signature `55 AA 55 AA` at 0, version at 4, size at 8, checksum at `0x0C`, class `0x18`, level `0x1B`, last played `0x20`, name at `0x12B`. Version was 105 on game 3.3; not confirmed on 3.4 (`src/character_saves.cpp`). On the prepared test character (2026-12-31, version 105, one file) the checksum is, over the whole file with its own four bytes as zero, `sum = rotate_left(sum, 1) + byte`, and the game listed and played copies with another name at `0x12B`, a recomputed checksum and the files renamed to match.
- On Steam the game archive has no `.idx` files. CascLib opens it from the **game folder**, not `Data`, and gives real file names without a list file (log table).

## Input modes

- The game is in keyboard or controller mode, tested by `0x77E10`, and loads different layouts for each. Many rules on this page hold in only one.
- The game reads pads only through `XInputGetState` in `xinput9_1_0`, which exports no ordinal 100, so hooking the named function sees every poll. It looks at all four slots (empty ones about every 5 s) but obeys one pad, and a simulated pad **took over from the real one** (measured 2026-09-19, [controller mode](history/controller-mode.md)).
- The load of the plugin can run before the game has finished enumerating controllers: a slot read once at load can be wrong 200 ms later (measured 2026-09-19).
- Leaving controller mode is unsettled. In September, keyboard input didn't bring the keyboard scheme back. In October, a mouse click sent by the mod switched every panel to its mouse layout ([multiplayer](multiplayer.md#the-lobby-regression-measured-live-2026-10-17)). In December the log mentions the first key presses doing the switch (2026-12-02).
- That mouse switch rebuilds every panel and closes any modal, so don't fake clicks for a controller player.
- **In keyboard mode a text box takes keys only while it has the game's focus** (READ in 3.4.95041: `0x88B180` asks `0x876160`, which compares FocusManager+0x190 with the box, and the box's enabled byte +0x589). A click gives it that through the widget's select, virtual +0xA0, `0x876CA0`, and nothing else in the click is needed ([multiplayer](multiplayer.md#how-a-box-takes-the-keyboard)). Moving the pointer onto a box doesn't.
- **The game's mouse buttons in its own events:** left 1, middle 2, right 4, the two on the side 8 and 0x10 (READ in 3.4.95041: the window procedure's mapping at `0x1207CB0`, passed on to `0x120A2F0` with type 0x0A for down and 0x0E for up). They are bits, not the order of the buttons (`NativePointer::EventButton`).
- `0x88C810` begins editing in controller mode; `0x88B180` says whether a box is being edited (`src/native_pointer.cpp`, `src/native_text_box.cpp`).
- **<a id="where-the-game-asks-for-keys"></a>The game asks Windows for the state of a key through one pointer alone,** `0x1CB0F90`, which holds `GetKeyState` (READ in 3.4.95041, and the
  pointer's value seen at runtime on 2026-12-31). The function most of it uses is `0x120A100`: the key's top bit, 0 or 1. Some 65 places call it, among them the grids' mouse handler, for Shift and Ctrl with a
  click, and the text box. The window procedure's key handler asks the pointer itself. So whoever answers there decides what is held, for this process alone (`src/told_keys.cpp`, in test mode only). Seen to work
  for Ctrl (drop), Shift (equip, unequip) and the belt's keys with Shift.
- **A posted letter is typed:** the game translates `WM_KEYDOWN` into `WM_CHAR` itself, with the key's `lParam`, in which bits 25 and 26 come through unchanged (seen on 2026-12-31, in the name box and the chat).
- The box handles Ctrl+A, C, V and X itself, in its key handler `0x88B280` (READ, 3.4.95041).
- Its caret is a 64-bit count of characters at `+0x580`: the same handler sets it to 0 for Home and takes or adds one for Left and Right
  (READ, 3.4.95041; not yet seen live). The selection's two ends, in bytes, are at `+0x6A8` and `+0x6AC`.

## Running behind other windows

Seen on 2026-12-30 with 3.4.95041 and loader 1.4.1 in Window Mode 1: an experiment of two and a half minutes, and two runs in [test mode](background/driving.md).

- **It runs at full speed while the display is on,** 60 updates a second at the title, on the character list and in a level, and a level isn't paused.
- **<a id="about-7-updates-a-second"></a>With the display switched off it makes about 7,** up to 282 ms apart, often two close together and then a gap. Windows' log of the display (System log, Kernel-Power, event 566) fits every start
  looked at: off for all of both runs in test mode, after three minutes without a key or mouse; on for the experiment and for a run at 60 a second earlier that day; and in one run the rate rose from 7 to 60 a
  second within half a second of the display coming on. Being covered by other windows isn't the cause: 70 percent of the slow window was not. No use of idle time was found in
  the game's code, in a search that wasn't exhaustive.
- **The likely cause is VSync: a synchronised `Present` waits for Windows, which answers rarely then.** A small Direct3D 11 program of ours, on a hidden desktop with the display off and no game in it (three
  times, 2026-12-31), got the game's own numbers from `Present(1)`: 6.3 to 7.1 a second, 265 ms at the longest. `Present(0)`, not synchronised, came back over 14,000 times a second, at the longest after 266 ms;
  with tearing allowed that was 5 ms. `DwmFlush` came back 4 times a second. `Sleep(1)` took about 16 ms, and 1.5 ms after `timeBeginPeriod(1)`, so a coarse timer doesn't explain gaps of 266 ms.
  **Confirmed in the game the same day,** with the display off: `"VSync": 0` in the test's copy of `Settings.json` took it from 6.9 updates a second to 1,362, and `"Framerate Cap": 60`
  beside it to 58, so the cap is in frames a second. The runner writes both. Players without a lit screen may meet the slow pace too; that is a guess.
- **The game's names for it in `Settings.json`,** from the strings of `D2R.exe` 3.4.95041: `VSync` and `Framerate Cap`, beside those the file has already, such as `Window Mode`. The options screen has a checkbox
  for the first and a slider for the second (its layout file). The owner's file has neither, so the values the game uses then are not known. `Framerate Target` is another
  thing: the least rate before the resolution is lowered (the option's tooltip).
- **It takes posted keys:** plain `WM_KEYDOWN` and `WM_KEYUP` with scan codes, for Space, Enter, Escape, Tab, the arrows, I, B, T and the belt's 1 to 4, and letters in a text box.
- **It takes its own mouse events** (`0x120A2F0`): a click on NO in the question about quitting worked.
- **Opening the bag moved the real pointer,** 360 pixels to the left, with the game not in front. Inferred: the game does it itself, for any side panel. The function that sets the
  pointer (0x120A280) has two callers, and 0x14F690 has twelve; neither asks for the focus (read in the code). The owner was at the computer and didn't mind it.
  Our own calls go through `NativePointer`, which leaves the pointer alone while the game isn't in front.
- **NVDA said nothing from the game** (the owner, who had it running). The mod was loaded without its `prism` folder, and its `[speech]` lines were in the log all the same.
- **Whether it reads the real keyboard then is not known.** The player's typing elsewhere had no effect that was noticed.
- **`D2RLoader.exe -mod <name>` keeps its own characters and shared stash** in `Saved Games\Diablo II Resurrected\mods\<name>`. The loader's backups of them still go
  into the normal save folder, under `D2RLoader Backups\<name>`. Our `character_saves` reads the
  test's folder only in test mode, so with any other `-mod` it still reads the normal one.
- **It can take the front as it starts,** although it was started without being activated: on 2026-12-30 at 22:09:50, one second after the start, 48 s after the owner's last
  key. In five other starts that day it stayed behind. Being started unactivated covers only the first time a program shows a window, by the documentation of
  [ShowWindow](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-showwindow). Here that is the loader's, 0.1 s after the start (seen); the game's own comes after the
  plugins are loaded (order of the loader's log). So the game most likely just showed its window in the usual way (inferred). Why Windows let it is not known: [below](#who-may-take-the-front).
- **It can take the front in the middle of a run:** at 21:59:36 that day, probably because another program's window closed and Windows chose the next one (inferred).
- **Windows remembers a mute** when a program ends muted, for each output and each path of a program (seen in the registry, 2026-12-31). So a mute left on a test copy never reaches the owner's game.

### Several games at once

Seen on 2026-12-31 with 3.4.95041 and loader 1.4.1. [How the tests use it](background/pool.md#test-copies).

- **A second copy of the game starts beside the first** under this loader, without anything done for it. The event by which the game is known to look for other copies was not among the names that the running game holds.
- **It plays from a folder outside Steam's library** when `steam_appid.txt` and the rest are copied, without the loader's `state.json`, which it does without.
- **Its large data files can be hard links.** After every run so far, size and time of the 47 files of 8 MB and more under `data` were unchanged, so the game only reads those. The link and the original are one file: size, times
  and attributes are shared.
- **368 of the loader's files are read-only,** in `d2rloader\data`, and so are their copies; deleting one fails until that is taken off.
- **The game runs inside `D2RLoader.exe`** when started that way: that is the path by which Windows knows the program.
- **Eight at once keep the pace:** 55 to 59 updates a second in each under the cap of 60, with the display off, and about 3 GB of memory each. [What that takes](background/pool.md#one-pool-of-games).
- **The graphics settings are in `Settings.json` under plain names,** and 0 is taken by all of them: `Texture Quality`, `Shadow Quality`, `Character Detail` and so on. `Window Mode` 0 is a window, whose size is `Screen Resolution (Windowed)`, a text like `1280x720`. `Texture Quality` 0 to 3
  made no difference to the card's memory at the main menu (5.6 to 5.8 GB in use by everything), and the loader's log says "quality: Very High" at each.

### Who may take the front

By Microsoft's documentation of [SetForegroundWindow](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setforegroundwindow) (read 2026-12-30), a program may bring its window to the front
if one of these holds: it is in front already, **it was started by the program in front**, **nobody is in front at the moment**, it got the last input, the foreground lock has run out, or it or the
program in front is being debugged. The lock is at its maximum on the owner's computer.

- **The right given to a program ends** with the owner's next input elsewhere, or when a program that has the right calls
  [AllowSetForegroundWindow](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-allowsetforegroundwindow) for another. So the guard calls it for itself once the game is started, and
  writes in `guard.log` whether there was a right to take back.
- **A guess, not proven:** the right went from the terminal in front through the assistant's shell, the runner and the guard to the game, and with nobody typing nothing ended it. The documentation speaks only
  of a program started by the one in front itself. For it speaks that a small program of ours, started from the assistant's shell, took the front the same evening after 312 s without input.
  Against it: when the tests start a guard from that shell, it has no right.
- **`WS_EX_NOACTIVATE`** keeps Windows from choosing the window when another closes, and from activating it at a click, but the program's own calls activate it all the same: showing, raising, focusing
  (documented, and tried on a hidden desktop). Such a window isn't on the taskbar unless it has `WS_EX_APPWINDOW` too (documented). That Alt+Tab goes by the same rule is general knowledge, not documented there.
- **A `WH_CBT` hook that answers 1 to `HCBT_ACTIVATE`** stops every one of those calls (tried on a hidden desktop). On the owner's desktop, `SetForegroundWindow` and Alt+Tab probably change the front before the
  hook is asked (inferred), so the hook lets those through, and the game's own `SetForegroundWindow` is refused separately. All this is in `src/stay_behind.cpp`, for test mode only.

### A desktop of its own

Two different things are called a desktop (Microsoft's documentation, read 2026-12-30):

- **Task View's virtual desktops** are [groups of windows](https://learn.microsoft.com/en-us/windows/win32/api/shobjidl_core/nn-shobjidl_core-ivirtualdesktopmanager) that are shown and hidden together, on one and the same desktop object. The front
  window, the pointer and the keyboard are shared (inferred from that), so they don't protect the owner. The documentation asks programs not to switch the user from one to another; that activating a window does switch
  is general knowledge, and it doesn't say so.
- **A desktop object** ([CreateDesktop](https://learn.microsoft.com/en-us/windows/win32/winstation/desktops)) has its own windows, and only one such object at a time is shown and gets input. Window messages and hooks don't go
  from one to another. A program is put on it by `lpDesktop` as it is started, and what it starts follows. It goes when its last handle is closed and the last program on it has ended.

On such a desktop, while the owner works on theirs:

| What | Then | Source |
|---|---|---|
| `GetForegroundWindow` | no window, though one is active in its thread | tried |
| `SetForegroundWindow` | fails; the owner's front didn't change | tried |
| `GetAsyncKeyState` | 0: the owner's keys can't be seen | documented |
| `SetCursorPos` | needs the desktop that is shown | documented |
| `ClipCursor` from there | not known; the guard looks for it | |
| D2R: starting, drawing, updates, its mouse events, posted keys | not known | |

Python's `subprocess` drops `lpDesktop` without an error, and the window then opens before the owner (2026-12-30).

## Audio and speech

- PRISM is loaded as a prebuilt DLL; start-up order, exports and what to ship are in [prism-prebuilt](../reference/screen-reader-integration/prism-prebuilt.md).
- `acquire_best` hands back a backend that is already running, so "already initialized" is success (log, Known issues; PRISM 0.18).
- `registry_get` returns only what something has already acquired. To probe for a backend, use `registry_acquire` ([Proton](history/proton.md)).
- Not every backend can say when it has finished speaking (`src/screen_reader.h`).
- An audio device can stop returning buffers without an error. Time out and reopen it (`src/wave_out.h`).
- Footsteps (3.3.93787, static analysis; the mod no longer hooks them, [history](history/footsteps.md)): the animation sound-event dispatcher `0x7D9800` calls `0x7D9390` with the entity id on event value 1, and takes a null sound handle. The entity resolver is `0x769B50`. Player animation mode is Unit+0xC (walk 2, run 3, town walk 6), the path Unit+0x38, the 16.16 position Path+0.
- A sound instance keeps its volume, 0-255, at +0x24 (`GetSoundVolume` `0x19E9D0`, `SetSoundVolume` `0x19F900`); the game's sliders multiply later. The floor footstep is already at 255 (seen live), so it can only be made louder by playing it again.

## Multiplayer

- TCP/IP games use local characters. The host's default port is 4000, and a custom `game_port` must match on both sides ([multiplayer](multiplayer.md)). Being client-only, this plugin isn't compared between players.
- **Server data exists only on the host.** The [server units](history/server-units-re.md) structures (units in distant rooms, kill counters) aren't there for a guest. Those functions haven't been rechecked on 3.4.
- Read statically on 3.3.93787, unchecked ([server units](history/server-units-re.md)): single player's local game is `0x4062F0(0x4061E0(1))`. A room nobody is in is freed after a while, and its living monsters are kept as saved records, so counting a level's monsters needs both the units of live rooms and those records. Each level has a monster region at `game+0x1D0+level*8` with a spawn count at `+0x2CC` and a kill count at `+0x2D0`; the Den of Evil's counter is their difference. Never call `0x3267C0` to look a level up there: it creates a missing one.
- SDK network observers: only the host sees client commands, only a client sees server commands. `src/` uses them in test mode only (`command_log`).
- Other players' units exist on your client only when near. For party members farther away, read the roster at `0x2A4DB90`. Its position arrives only beyond 50 subtiles, so it is stale when someone is close ([party roster](entity-units-re.md)).
- How often that position is refreshed for a guest is **unmeasured**. The log's `[known] roster: member ... ms after the last` lines will tell; they are written at most once a second for each member.
- Trade state is in fixed globals ([trade](trade.md)). The host form's LAN Only box disables its text boxes, by the loader's design.
