# Native in-game text adapter

Written 2026-09-15 for D2R 3.3.93787 and D2RCore 1.2.1-beta, and since read again in the code of
3.4.95041 under loader 1.4.1-beta (2026-12-29): every address below is still the function named,
though several of the functions changed inside. This is a read-only adapter; no inline hooks or
additional runtime libraries. Validated in play: testers finished Acts I to V with it (2026-11-01).
Synthetic native-object and service tests validate memory guards, classification, speech policy and
lifecycle.

## Evidence

The existing plugin log recorded these live RVAs on 2026-09-15 at 07:08:39:
PanelManager global `0x3440170`, FindPanel `0x89F760`, FindChildWidget `0x855C90`,
TextBoxWidget::SetText `0x86DD50`. They match the existing analyzed Ghidra program
`re/ghidra/D2R.gpr`, `D2R_live.exe`. The reusable `re/scripts/D2RDecomp.java` script
was used to inspect the functions below. RE files/game assets are gitignored;
this document preserves the conclusions needed to maintain the adapter.

| Field or operation | Verified live code | Finding |
|---|---|---|
| Widget child vector | `0x855C90`, especially `0x855D25` | Pointer array at widget `+0x58`, **element count** at `+0x60`, 8-byte entries; recursive search compares child name at `+0x8` |
| Parent | `0x8562A0`, `0x8562F0` | Parent widget at `+0x30`; stock position calculation walks this chain |
| Visibility | `0x886840` | Selector visibility compares byte `+0x51` and changes it through vtable `+0x50`; hidden ancestors must also hide their children |
| Availability | `0x886420`, `0x8864C5` | Stock list navigation excludes rows whose byte `+0x50` is zero; read as unavailable, without hiding their text |
| Runtime type | `0x89F760`, `0x867400`, `0x8856D0` | Widget vtable `+0x58` returns a native type descriptor; game checks ancestry via descriptor `+0x10` |
| Type descriptor | `0x851030`, instructions `0x851068–0x851070` | `+0x8` holds the NUL-terminated class name, `+0x10` the base descriptor |
| Focus manager | `0x846020` | Reads PanelManager global, then manager `+0xD0` |
| Focused panel/control | `0x868230`, `0x867400`, `0x876CA0` | Focus manager `+0x188` is the active panel, `+0x190` the actual focused widget. `0x876CEE` compares the latter against the control whose selection changed |
| Button label | `0x8496CA–0x8496D6` | Stock modal code calls TextBoxWidget::SetText on button `+0x818`; the embedded textbox's text at `+0x88` gives **button text at `+0x8A0`** |
| Textbox contents | `0x86DD50` | Copies supplied string into widget `+0x88`, then refreshes its layout |
| Linked text | `0x87D950`, `0x87DAB0`, `0x87DC10`, `0x87EFE0` | TextBoxWithLinksWidget derives from **FocusableWidget**, not TextBoxWidget. Update/render delegate to the embedded textbox at `+0x570`; its string is at `+0x5F8` |
| Notification list source | `0x84CC70`, `0x8BA3A0` | ChatListWidget uses source enum at `+0x300`: 0 = ChatHistory, 1 = ChatNotificationMessages, 2 = PartyNotificationMessages. Only source 1 uses the HUD notice reader |
| Notification delivery identity | `0x84DC80`, `0x84D0B0`, `0x850060` | The stock new-entry handler asks list vtable `+0xC8` for the count, then `0x84D0B0(list, count - 1)` for the latest message. Source 1 uses a 19-slot ring (18 usable), entry stride `0x2E8`. Its first engine string is the message body; appending advances the entry address even for identical text |
| Managed panels | `0x89F760` | Additional panel pointer/count vectors at manager `+0x88/+0x90` and `+0xA0/+0xA8`, alongside root children |

**What checks them.** `src/widget_layout.h` holds a whole-function fingerprint for the functions the
offsets rest on, and `NativeWidgets::Initialize` checks them. The loader must also resolve FindPanel,
FindChild and SetText to the game's own functions. What fails turns off its own part and no more:

| Table | Off when it differs |
|---|---|
| Tree | everything read from the widget tree: menus, in-game text |
| Text, Captions, Legends, Links | the words of text boxes; of buttons; of an icon button's legend; of text with links |
| Focus | which control the game has in focus |
| Rects | the place a control has on the screen, read from the widget |
| Tabs, Grids, Slots, Rows | tab strips; the inventory's and the stash's cells; worn items, belt and stash stacks; the rows of a list |
| Notices | telling a notice given twice from one that stays |
| Tooltips | the tooltip hook |

The log's `[text] Verified the widget tree and 12 of 12 parts of it.` means all hold. The toggle's
(`0x882D40`) and the text input's (`0x889EC0`) getters are reached through the widget's own vtable, so
`native_ui.cpp` compares the instruction that names the offset at each read instead.

Read again in 3.4.95041 and used as evidence beside the rows above: `0x876160` compares a widget with the
focus manager's `+0x190`; `0x8562A0` copies the rectangle at `+0x70`; `0x86EFB0` lays out the text box at a
button's `+0x818`; `0x875CB0` registers the legend at `+0x310`; `0x878D30` and `0x878CA0` read a tab strip's
`+0x16C4`, `+0x558` and `+0x1788`; `0x2A89C0`, `0x2C5FA0` and `0x2C49F0` a grid's `+0x544`, `+0x628` and item getter;
`0x2CA060` a worn slot's `+0x5D8`; `0x2CF990` a stash stack's `+0x618`; `0x227440` takes a belt slot from the cell's x;
`0x885AC0` keeps a list's rows at `+0xD8`.

## Shared reading pipeline

- `native_memory.*`: guarded copies and bounded engine strings (up to 64 KiB).
  Page protection checks plus SEH contain invalid reads, including freed strings.
- `native_ui.*`: traverse visible child objects, identify widget classes through
  their native type ancestry, and snapshot current text. Cache type metadata by
  vtable, never widget objects across updates. Bounds: 512 nodes and 32 levels.
- `ui_text.*`: engine-independent menu/text archetypes. Menu entry reads heading
  and focused option together; moving focus reads only the option. Narrative and
  tutorial bodies are read in full. Recycled controls are diffed by text, not just
  by pointer; two looks alike avoid partially populated reads.
- `control_phrase.h`: a control's name, role, value and states as one phrase, for this pipeline and the front end's.
- `dialogue_voice.*`: whether a narrative's body is spoken or left to the game's voice (below).
- `game_text_reader.*`: read in every update with a window open, at 30 Hz in play, after LocalPlayerReady. Sessions,
  panel visibility and focus decide which text owns speech. Covering menus suppress
  underlying NPC text; area banners do not interrupt a conversation. The existing
  front-end/value reader continues to handle its established controls.
- `ui_notifications.*`: notification rows are read independently of menu focus.
  New text settles for 80 ms and queues without interrupting; unchanged visible
  messages and recycled rows remain silent. A new native delivery rearms only its
  matching visible text, including identical repeated warnings. The latest ring
  identity is compared with its predecessor, so slot reuse after intervening
  deliveries is supported. Closed/disabled sessions clear the reader. Only source 1 is read;
  chat history and unrelated HUD lists are excluded.

Class mappings: NpcDialogPanel → menu; ScrollSpeechPanel/QuestLogSpeechPanel →
narrative; TutorialTooltip/DismissibleTooltipPanel → tutorial; LevelNamePanel →
area banner; NotificationPanel → temporary notice; HUDMessagePanel → notification
feed. TextBoxWidget, TextBoxWithLinksWidget, ButtonWidget, ListItemWidget/HoverListItemWidget,
ListWidget, FocusableWidget and ScrollingSpeechWidget are reusable archetypes;
subclasses inherit their readers. An unknown focused panel can expose scrolling
speech through its children. Uncatalogued buttons and runtime list rows also have
a native focus fallback.

The NPC layout has a `Templates` container; runtime clones may still be named
`ItemTemplate`, so filtering every name ending in "Template" would hide real
options. Only the container and genuinely invisible branches are omitted.

## Dialogue the game speaks aloud (2026-12-25)

The owner hears with one ear, so the mod does not read a dialogue over the voice that is saying it.

- **How it is known.** `NpcSpeech::Current` reads the game's NPC Speech option (`SoundOptionsPanelHD.json`:
  audio only, text only, audio and text) through `ControlState`: `Settings.json`, then changes made in the
  options menu. On audio only and audio and text a dialogue counts as voiced. An option that can't be read is
  unknown, and the text is read.
- **What is not known.** Nothing found so far tells whether one particular line has a recording, or whether the
  voice is playing. So a line with no recording is held back too while the option includes audio. The Voices and
  master volumes are not looked at: a player who turns them down needs text only, or the setting below.
- **What is held back.** Only the body of a `Narrative` surface: `ScrollSpeechPanel`, and `QuestLogSpeechPanel`,
  the journal's Play Quest Dialogue, which replays the recording. A control in focus beside it is said alone.
  Choices, the journal's own objectives and the game's hints are always read. The decision is
  `DialogueVoice::Part`, tested in `dialogue_voice_tests.cpp`.
- **The voice starts clean.** Holding a line back stops the readout of the choice that opened it.
- **On request.** The dialogue still owns the text reader, which keeps the line as its last words. Backslash, say
  it again, reads it for as long as the dialogue is open; so does `access-text repeat`. A pad has no such command in
  a menu.
- **The character's own refusals.** "claudetest says: I can't use this yet." comes as a game message while the voice says it.
  `DialogueVoice::OwnRefusal` knows such a line by the game's own text (`Playersubtitles*` in `vo.json`, joined by `DialogSpeakerFormatString`; READ,
  3.4.95041) and it is left to the voice, under the same option and setting. The log: `silent, game voice, game message`.
- **The setting.** "Voiced dialogue reading" (Ctrl+S, Items and menus, `voiced-dialogue`, off) reads it at once,
  over the voice, whatever the option.
- **Log.** `[speech] silent, game voice, dialogue: <text>`, once per line while its dialogue is open. A line that
  is read logs `[text] dialogue read: NPC Speech is <option>` first.
- **The review buffer**, when it is built, takes held lines in `ScreenReader::Withhold`, their only way out.

**Unverified live:** that on audio only the game still fills the panel's text, which the repeat needs.

## Text sources and remaining verification

Sources are the installed game's extracted layout JSON:

- `NpcDialogPanelHD.json`: title TextTemplate, ListTemplate and row TextBox, ButtonTemplate.
- `ScrollSpeechPanelHD.json`: DialogBorder/ScrollSpeechWidget/ScrollingText.
- `QuestLogSpeechPanelHD.json` and Controller override: ScrollingSpeechParent/ScrollSpeechWidget/ScrollingText.
- `TutorialTooltipHD.json`: Title and TutorialTextDescription, Confirm and Dismiss.
- `DismissibleTooltipPanelHD.json`: TooltipText.
- `HUDLevelNamesHD.json`: NameText and DesecratedText.
- `HUDMessagePanelHD.json`: ChatListWidget with ChatNotificationMessages, cloned
  ListItemWidget rows and TextBoxWithLinksWidget/MessageText. Controller mode uses
  this same HD layout.
- `NotificationPanelHD.json`: NotificationBorder/Prompt plus a Confirm control;
  the informational prompt is readable even when the panel has no input focus.

### Graphics-toggle warning (2026-09-15)

The user reported that **G** displays an unread restriction. Localization key
`NoSDSwap`, id 27990 in `local/lng/strings/ui.json`, is the exact Spanish text
"Solo disponible en partidas de clásico y de expansión". Live `.rdata` has the
key at RVA `0x1D70418`; `0x849870` references it at `0x8498CA`, resolves the localized
text through `0x5F4990`/`0x5F4A50`, and submits it to the chat/notification manager
returned by `0x85E5C0` with message kind 4. The prior session logs repeatedly report
`ChatListWidgetMessage:ChatEntryPushed` with an empty SDK `text` field. Neither
list rows nor TextBoxWithLinksWidget were covered by the first text reader.

The current live `.rdata` differs from the synthetic `re/D2R.rebuilt.exe` data
section. Function bodies in the analyzed live Ghidra program still match; use
live `.rdata` for name/xref lookup. Old disk-data addresses are not runtime offsets.
This investigation briefly opened and closed the game at the front end; it did
not exercise the new warning reader in a character session.

The user subsequently confirmed the first warning at 10:04:54 but reported that
further G presses stayed silent. The log contains new `ChatEntryPushed` events at
10:04:56 and later, while content deduplication suppressed speech until the old
warning disappeared. `native_widgets.cpp` now reads the latest native delivery
using the stock count/entry accessors, under SEH. It requires the Notices fingerprints
and the count-vtable target `0x84CC70`. Counts outside 1–18 fail closed.
Native strings still use guarded copies, and only bodies matching currently
visible text can rearm speech. If metadata is unavailable or a custom formatted
body does not match, ordinary visible-text change detection remains available.
No key-specific handler or hardcoded Spanish warning is used. Very fast bursts
within the 80 ms settling window coalesce into the latest delivery.

The existing log at 2026-09-14 16:35:38–16:36:52 confirms NPC and scrolling-speech
panels opening separately and the NPC list being rebuilt after ListItemClicked.
The new build must still be exercised against live widgets; synthetic fixtures
cannot prove that all live types, visibility changes or controller hints match.
`access-text dump` logs visible nodes, types, enabled states and text on demand.
Normal `[text]` logs contain announcements/lifecycle only (SDK log lines cap at
1024 bytes; the actual speech string is not truncated to that log limit).

Inventories, item tooltips, general HUD/combat, full chat history and button-legend glyph
translation remain separate phases. No radar code is included.

## Where geometry still answers the focus

The focus indicator's rect is asked only when the game's own focus has no answer: no catalogued control, no
readable tree, or an open popup whose focus is no row with words. One more use remains: a character row's place
in the list on character select. Each place where geometry says where the player is logs `[focus] geometry
answered` once a session, with what the game's focus held. A controller run without such a line is what lets
the geometry go. A popup's focused row is said without it, its visible slot taken from its name (`ListItem4`),
which is INFERRED to be the row's place on screen from the one-clone-per-slot measurement of 2026-09-15.

A local build also logs, when they change: `[focus] SDK against the game's focus` (whether the loader's
`focused` flag follows the game's focus field), `[sdk] widget calls so far` and `[tooltip] longest gap`
(`focus_probe`).

## Open panels: the game's list and its messages

`PanelState` says which panels are open. A message from the PanelManager is the event: the panel is open, or shut,
from that moment, on top of those that opened before it. What the game shows is the state: `panel_list` reads its
list (`NativeUi::Panels` and the visible flag) once at the start of each update, and `PanelState::Sync` holds it
against the messages.

- **A menu that the game's list has said otherwise of for 500 ms** is as the game has it, and the log says so:
  `[panels] X is not shown and no message closed it: closed`, or `X is shown and no message opened it: open`. The
  half second is a guess with room: a message comes before the game has acted on it, and a menu dropped and taken back
  would be read out twice.
- **A closing told by a message** holds until the game has hidden the panel once. A menu still told open that the game
  shows again is back at once, in its old place.
- **The HUD and the overlays** (`PanelState::NotMenu`) go by the messages alone. The game hides and shows some of them
  without closing them: `HireablesPanel` is hidden while there is no mercenary.
- **While a cinematic plays or the load screen is up** nothing is settled, since they may hide a menu that stays open.
- **Without the game's list** (native access off) the messages are all there is, as before.

`PlayScreen::InPlay` and `PlayScreen::Loading` take the panels the messages opened (`PanelState::Told`) and ask each
whether it is shown at that moment, so the pausing of cues does not wait for any of this.

MEASURED 2026-12-29, through one game: quest log, waypoint, character, inventory, skill tree, skill list, NPC dialog,
shop, stash, pause menu and options never differed at any update. What did differ: the main menu's four panels, for
which only `UnloadAll` comes, stayed in the messages' record for the whole game; `HireablesPanel` was told open and
hidden; `FocusManager` is a panel no message names and draws nothing. Three more differences lasted one update. Two (INFERRED from the messages around them) were the
messages' record behind the game, as a game was entered and left: `UnloadAll` came, an update ran, and the messages
that followed changed the difference. The third was in the first update of the game, and the log does not say which panel.
Reading the list took 0.01 ms, 0.5 ms at most.

`panel_audit_service` still logs where the two differ, for windows not yet compared. A difference still there on the
next update is logged once: what only one list has (with `not found`, `hidden` or `draws nothing`), both lists, and
what `PanelState` makes of them. `the lists agree again` closes it.

## Focus on a panel that draws nothing (2026-09-25)

`NativeUi::CurrentFocus` returns no focus when the focus manager names a panel
with no focused widget and no visible child. `EmoteWheelPanel` is opened at the
title screen and never closed; closing the wheel only hides its `Container`, and
the focus manager kept naming the panel. Readers that speak the world only
without a focused panel (world-target tooltip, monster plate) stayed silent
until another panel took focus (the user: open and close the inventory). The rule
is per panel shape, not per name, so any overlay that hides its content instead of
closing recovers the same way. `native-ui` suite; live check pending.

## HUD notice rows without text (2026-10-24)

A tester's "black square" (screenshot of 2026-10-23, Canyon of the Magi, 1920x1080): a dark,
empty rectangle at 20,515–570,840. It is `HUDMessagePanel/GlobalChatListContainer`
(`HUDMessagePanelHD.json`: rect x 40, bottom 910+770 = 1680 in the 3840x2160 layout, so 20 and 840
at half scale; its `MessageBackground` is black at 0.7 alpha) holding 13 rows (13 x 50 = 650 = 325
px) with no visible text.

The logs of that build push one `ChatListWidgetMessage:ChatEntryPushed` after nearly every
`LoadScreenPanel` unload (45 pushes, 43 loads, 5 readable notices in one hour; the same ratio in
the user's log of 2026-10-20). Those entries give the reader no text, so no `[notice]` follows
them. The mod never writes to this list: it calls only the stock count (`0x84CC70`) and entry
(`0x84D0B0`) accessors, the ones the game's own new-entry handler calls, and sends no UI messages
or chat commands. So the empty entries come from the game or the loader; which, and why they
stay on screen, is open.

`NativeWidgets::ReadLatestNotification` now logs an entry it cannot read, once per entry:
`[notice] row without text: entry <address>, string size N, text [first 32 bytes], entry [first
0x40 bytes]`. A string size of 0 means the game pushed an empty message; anything else means the
text lives elsewhere in the entry. The tester is also asked whether the square appears with the
plugin removed.

## A closed dropdown's option (2026-10-31)

The user: moving over character creation's game-version dropdown without opening it named the
dropdown, not the version chosen. The catalog reader took a dropdown's value from
`ControlState`, which knows only what `Settings.json` holds (the options panel) and what was
picked in the popup, so `CharacterCreatePanel/GameVersionDropdown` had no value until a pick.
`NativeUi::DropdownText` now reads the option the widget draws on itself (its button caption,
`+0x818`, the row above), the same text the native fallback already read, and the reader says it
before falling back to `ControlState`. Confirmed live by the user, 2026-10-31.

## A cataloged checkbox's own state; disabled controls (2026-11-01)

The user, in the main menu's Videos list (`CinematicsModal`): "Ver vídeos clásicos" said no state,
and videos not unlocked yet did not say so. A cataloged panel took a checkbox's state from
`Settings.json` only (`ControlState`), which has no key for `LegacyCheckbox`, and never asked the game
whether a control was disabled. Now, in `focus_tracker.cpp` `Announce`:
- A `ToggleButtonWidget` with no tracked state reads the widget (`NativeUi::Toggled`, the getter
  at +0xB88 the native fallback already used) and says checked or unchecked; while it stays focused
  a change is said alone (`[focus] <id> -> "<state>"`).
- Any natively resolved control whose own enabled flag (+0x50, `NativeUi::Enabled`) is off is said
  "unavailable". **Unverified live:** that a locked video is a disabled button rather than an
  enabled one drawn with a lock.

**Every cataloged value control, widget first (2026-11-01).** The user: depending on a JSON file
for what a control shows is odd. `NativeState` in `widget_values.cpp` now reads the widget for
checkboxes (`NativeUi::Toggled`), option carousels (`NativeValueControls::Shown`, the text the
game draws) and dropdowns (`NativeUi::DropdownText`), on arrival and one update after a change
message (`[value] <id> -> "<state>" (widget, ...)`). Each reader checks the widget's class and its
build check. What is unreadable is asked of the loader for checkboxes and fixed-option dropdowns
(`getToggleState`, `getDropdownSelection`, by name path), logged `sdk`; what it cannot answer falls back to
`ControlState` (`Settings.json` plus the last left/right), logged `settings`. A dropdown's change keeps the popup's row, which is exact;
sliders keep their handle's position. `ControlState` is still updated, as the fallback. **Unverified live** in the Options panels.

**Locked videos, a dropdown's rows, the values' names (2026-11-01, the user's test).**
- A locked video is an *enabled* widget: the +0x50 flag stayed 1. A one-off comparison of the
  Videos list's two unlocked and five locked `ButtonWidget`s found `ButtonWidget` +0x67A, set to 1
  by RVA 0x86EEC0 (which also swaps in the disabled frame), cleared by 0x86EFB0, and tested by the
  click handler. `NativeUi::ButtonDisabled` reads it for the `ButtonWidget` class only, once
  `NativeButtons` has fingerprinted both functions (`[buttons] Verified.`); the catalog path then
  says "unavailable". **Unverified live** after the change.
- DLSS's popup said a row twice: one press brought two `ScrollController:ManualScrollInput`
  messages though nothing scrolled, so the counted index (row + scroll) ran ahead. A popup row is
  now the focused `ListItemN`'s own `TextBox` (`PopupFocusedRow`), said once per row and text,
  `[focus] popup row -> "<text>" (counted option N)`; the count stays as the fallback.
- The text language said "Francés" on arrival with Spanish on screen, and value messages with no
  input read whatever was focused. `NativeState` now reads a widget only when its native name is
  the catalog entry's, and the arrival log says `state=widget` or `state=settings`.

## Help, Chronicle, loot filter and credits (2026-11-02)

The user's log of 2026-11-02 15:43–15:45: the help screen said only its title, the Chronicle's lists
said their internal names (`ItemScrollViewContainer`, `FilterRules`, `RewardsButton, casilla`), and
several loot filter buttons borrowed a neighbour's caption (`ImportProfile` said "Perfil:"). The
credits were reported silent too (no log of them open).

- **Labels.** `tools/gen_panel_widgets.py` gave an unlabelled control the first caption among its
  siblings. Now, among several captions, it takes the one sharing the longest name prefix
  (`EliteQualityCheck` → `EliteQualityText`, `HideBtn` → `HideText`), and a `ButtonWidget` with a
  tooltip borrows nothing: the tooltip names it (every modal's X said the modal's caption; the
  stash's gold buttons said "Cofre"; `TextToSpeechToggle` said "Daltonismo"). Icon buttons with
  neither got `WIDGET_LABEL_OVERRIDES` from the game's strings: `LootFilterMoreOptions`,
  `NewProfileTitle`, `ImportProfileTitle`, `LootFilterMoveRuleUp/Down`, `UIBack`,
  `ChronicleSearchPlaceholder`, `GameListFilters`, `ViewRewardsButton`, the rewards entries'
  `Unique`/`Sets`/`Runewords`.
- **Help.** `HelpPanel` opens `HelpPanelBackground` and `MiniMenuPanel` over itself in the same
  burst, so the modal reader took the empty `MiniMenuPanel` as the active panel. It now reads the
  topmost panel opened in that burst under panels that are no menu (`PanelState::NotMenu`, the list
  moved from `keyboard_menu.cpp`). An overlay alone over an older menu still counts as active, as
  before: it may have words of its own, as the game's wait box has. Help lines name keys as controller symbols; the reader decodes them
  (`ControllerText::Read`).
- **Chronicle lists (corrected after the user's test, 16:25).** Each list is a
  `FocusableListContainerWidget` the focus stops on whole first: its focus frame is the whole list
  (`ItemScrollViewContainer` 771x800, `TabScrollViewContainer` 300x605), no row is highlighted, and
  only then does the focus move to the `ChronicleItemListItem` / `ChronicleCategoryListItem` clones
  (`[field] focus name="ListItem"`), which the text reader reads. A first build looked for a
  framed row inside the list and found none; that code is gone. The lists are now named "Objetos,
  lista" (`AdvancedItems`) and "Categorías, lista" (a mod string: no game string says
  "Categories"). A row drawing `ItemSlotBackground_Locked` adds "undiscovered". Each new shape of row
  is dumped once a session (`[text-tree]`, with `toggled=`), to see what the rows hold.
- **Row checkboxes.** A row's one bare toggle (no words on or under it) gives its state: a loot
  filter rule's `EnableRuleToggle`. A Chronicle category has two toggles, one carrying its caption,
  and said "Armaduras. no marcado" in the first build; it now says its name only.
- **Icon buttons in play.** In a game, buttons belong to the interaction reader
  (`InteractionReader::HandlesFocus`), which spoke only the words a button draws, and it holds the
  speech, so the catalog reader never ran: the loot filter's `ProfileOptions`, `AddProfile` and
  `ImportProfile` were silent. An empty button now takes `FocusTracker::CatalogLabel` (its text key
  or label key, never the tooltip, which the reader already says). Borrowed captions that would have
  surfaced this way were overridden: the party panel's X, the trade's `ready_them`, unselectable
  waypoints.
- **Skill tree.** The modal reader read its counters and hotkeys on opening ("1, X, 1, B, 0 skill
  choices left"), ahead of the interaction reader's own branch and choices; it now leaves
  `SkillsTreePanel` to that reader, as it does the character panel.
- **Game classes in the catalog.** A cataloged control whose type is the game's own class (not
  `…Widget`, e.g. `ChronicleRewardsPanelEntry`) adds the words it draws after its name: a reward
  entry's completion.
- **Credits.** `CreditsModalHD.json` has one `CreditsWidget` reading `CreditsROTW.txt`.
  `CreditsReader` finds it by class and queues each line whose text box appears with text. In the
  user's test no box had text in 7 s: the widget seems to draw its lines itself. Silent 3 s after
  opening, it now logs once every widget under it (`[credits] widgets ...`) and the strings in and
  one pointer away from it (`NativeWidgets::LogStringsDeep`, `[native] deep probe credits`), to find
  where the lines live. The window is named by `strGameCredits`, not "Credits Modal".
  The probe (16:48): the `CreditsWidget` has no children at all, and its own object holds
  `"CreditsTextHolder"` at +0x200, a widget's name offset being +0x8: a widget embedded at +0x1F8.
  The reader now finds that holder by its name inside the object (only where a game vtable sits) and
  reads the holder's text boxes. **Unverified live.** Still silent, the log says
  `[credits] holder found/not found (...)` and lists the holder's widgets.
- **Back from an icon button (16:48).** Returning from the loot filter's icon buttons to the dropdown
  was silent: the focus reader still had the dropdown as its last words. When the interaction reader
  lets go of the speech, the focus reader now forgets them (`FocusTracker::Reset`).
- **Chronicle entries (16:48 dump).** An entry is `ListItem` / `ItemSlotBackground_Locked` /
  `ItemSlotText`: a unique not found yet shows only its base type ("Grebas de mirmidón") on the
  locked background, which the row reader now says as "sin descubrir".
- **Third test (16:56).** The holder at +0x1F8 was found, shown, with **no children** either; the
  deep probe found one text box named `CreditsTextEntry` holding "DIABLO II: RESURRECTED - REIGN OF
  THE WARLOCK" at its +0x88 (a text box's text), a widget of no tree. The reader now looks in the
  members of the credits and of the holder for a vector whose first element is such a box (begin and
  end pointers, the box checked for a game vtable) and reads its shown boxes; still silent, it logs
  `[credits] silent: holder ..., lines vector ..., N boxes, M shown` and probes the holder too.
  **Unverified live.**
- **Expanders (16:56).** A Chronicle set row is `ListItem` / `TabSlotBackground` / `ItemSlotText`
  plus `TabExpandButton` (`toggled=0`): the one bare toggle, said "no marcado". A bare toggle named
  `…Expand…` now says "plegado"/"desplegado" (new strings `expanded`/`collapsed`), so a parent
  category says its fold too; any other bare toggle stays checked/unchecked.
- **A tooltip with a placeholder (16:56).** Character creation's `GameVersionInfoButton` (the info
  icon by the game-version dropdown, no click message) said `Crea una versión "%s" de tu personaje.`:
  the catalog holds the raw `CharacterGameVersionTooltip`. A tooltip with `%s` is now the widget's own
  copy when the game formatted it (a button's +0x88), else the placeholder filled with the dropdown
  beside it (`NativeUi::DropdownText`). Heard right live (17:08): "Reign of the Warlock", "Expansión".
- **Categories select (17:08).** Pressing a Chronicle category sends `ChronicleListPanelMessage:
  FilterByCategory`: it selects the category (its `CategoryButton` toggles), it does not unfold it.
  Every category said "plegado" and never changed. Beside a face toggle only what is on is said now:
  "seleccionado" (new string `selected`) while it filters, "desplegado" if ever unfolded. A set row,
  with no face, keeps "plegado/desplegado".
- **Credits, fourth try (17:08).** No vector of boxes in the credits or the holder; the holder probe
  showed the one box at holder+0x980, i.e. credits+0xB78 again, a member of the `CreditsWidget`'s own
  object in both runs. The reader now scans that object (0x4000 bytes) for embedded boxes named
  `CreditsTextEntry` with a game vtable, rescans each second, and reads the shown ones top first
  (all with words when none is flagged shown). Heard working by the user (17:20).
- **Rows with the same words (17:20).** In Accessories every undiscovered unique shows its base type
  ("Anillo", ten times): the moves reached the reader (`[field] focus name="ListItem"` each time)
  but only the first of a run was said. A row read alone through the text reader's fallback is
  always at index 0 of its own snapshot, and that index was its focus key, so the same words under
  the "same" key were no change. That fallback now keys a row by its widget.

## A shop's answer beside the goods (2026-12-29)

MEASURED 2026-12-27 (session log, 39:24 to 39:43): a refused purchase fills `NpcDialogPanel`, which stays open and
empty behind `VendorPanelLayout`, with a title and one row to answer with. The game's focus and the cursor stay in the
shop, so the text reader, which leaves a dialogue alone while another menu has the focus, never read it.
`CoveredMessage` (`covered_message.*`) watches that box while the focus is in the shop: words with a row to answer
with are a message, said once they have stood 80 ms, and again if the box still stands 400 ms after another click.
Its going (`VendorPanelMessage ResetToIdle`) has the cursor's place named again. Log: `[text] beside the shop -> "..."`,
then `[text] the box beside the shop closed`. INFERRED: that every shop refusal uses this box; only the gold one was seen.

## A button's words (2026-12-29)

`NativeWidgets::ReadText` reads a widget's +0x88, which on a button is its tooltip. The words drawn on it are at
+0x8A0 (the table above): `NativeUi::ButtonCaption`. `WidgetWords::Label` read the first, found it empty, and called
YES and NO by their layout names, "Confirm" and "Dismiss". Any button with no words in the layouts was named that way.

## Menu focus and value controls

`native_focus.cpp` resolves the native focused object's name and complete parent path against the generated layout
catalogue, and rejects hidden objects and wrong ancestors, including another instance of a panel. Geometry is the
fallback; dropdown popup rows have their own reader. `DropdownListWidget`, `CarouselWidget` and the slider classes are
value controls even when their native base is `ButtonWidget`: the generic action reader leaves them to the value
reader, which would otherwise be replaced by their caption and help.

With a controller the options have three tabs, and that is stock behaviour. The layout lists Video, Audio, Gameplay and
Controls, but `SettingsPanel` setup `0x147CBC0` adds `Controls` only when controller mode (`0x077E10`) is false and
`0x847140` is false. The controller's own options (cursor speed, separate weapon-swap bindings, thumbstick swap) are
under Gameplay.

## Accessible control help

`ButtonLegendWidget` is a shared archetype, including `ButtonLegendScrollWidget`. `native_controller_help.cpp` reads its
active entries in native order, including the shared footer in `ControllerOverlay` outside the focused panel. It
requires current focus ownership and visible legends; removed actions stay absent. The inventory, button and skill
readers use it; unchanged actions are not repeated on moving between items, and repeat includes them.

| Native fact | Evidence |
|---|---|
| Legend vector `+0x88`, count `+0x90`, entry stride `0x40` | `0x874270` adds actions, `0x873B00` removes them; `0x87B080` renders them |
| Entry glyphs `+0/+4`, glyph count `+8`, caption string `+0x10` | Same renderer, bounded chords of at most two controls |
| U+E000…U+E012 controller symbols | `0x872E50` registers physical controls; `0x1441F0` maps XInput masks; live Xbox footer validates face labels |
| Binding modifier | `0x14D4A0` formats alternate assignments as LT + the bound button |
| Spend/bind visibility and hold wording | `0x14C73C0` adds/removes action 0/1 using `ControllerPromptAssignSkillPoint`, `ControllerPromptHoldFormatStringStandalone` and `ControllerPromptBindSkillButton` |
| Current assignment | `0x14C72C0` updates the selected skill's `HotkeyText`; the reader copies that text |

`controller_text.cpp` decodes control symbols for help and bindings; ordinary text cleaning still removes decorative
glyphs. Hidden labels, invalid records and unknown button codes do not invent bindings.

The addresses above were established for `ButtonLegendWidget`, and `ButtonLegendScrollWidget` is a different class.
When the vector read gives nothing, the reader takes the widget's declared sub-text slots instead: children named after
the legend plus an index (`Legend1`, `Legend2`, ...), walked until one is missing. That is where a controller's per-item
vendor actions are: `Controller/VendorPanelLayoutHD.json` drops the mouse panel's buy, sell and repair buttons, and the
`ControllerOverlayHD.json` footer (`Legend`, eight slots) takes their place. Availability stays the NPC's, quest's and
game state's; nothing hardcodes a repair button. Not confirmed live at a smith.

## Tabs outside controller focus

`TabReader` finds the shared `TabBarWidget` archetype across the visible panels, including controls hidden when the
panel opened, so the stash's tabs are said while focus is still in the player's inventory. It reads each control's
visibility and selected text on later polls and announces changed labels only; a tab change takes the current cell as
the new baseline, so delayed coordinate speech does not replace the tab name. Dialogues, switching the feature off and
session changes reset it. On the controller the top tabs are under
`ControllerOverlay/TopTabsContainer/D2RLoaderControllerTabViewport/UISwitcherTabs`. The selected tab is `+0x16C4`; the
inherited `FocusableWidget` selection `+0x544` is only the cursor (original tab input handler `0x878D30`).

## The title and the pad

A tester (2026-10-13): a pad press did not pass "Press Any Key to Begin". Static reading found no cause in our pad
path: the XInput filter (`pad_filter.cpp`) changes nothing outside play, and the mod's own poll uses xinput1_4 while the
game reads xinput9_1_0. So when the game has not answered a pad press at the title within 400 ms, `title_screen.cpp`
sends a Space, and logs `[modal] title: pad press seen` or `the game took the pad press in N ms`.
`[pad] the game polled slot N with buttons 0x... outside play` tells the two failures apart: without that line the game
never saw the button (slot or device); with it, the game saw it and ignored it. The version announcement is queued
behind the title's own (`TitleScreen::SetAnnouncement`).
