# Keyboard play

How playing from the keyboard alone, with no controller, works. Every key is in [keyboard keys](keyboard-keys.md); how
the character is made to act is in [keyboard actions](keyboard-actions.md); skills are in [skill keys](skill-hotkeys.md).
The live tests, reports and dated changes behind this page are [in history](history/keyboard-play.md), and what
only the player can settle is in [live checks](live-checks.md).

**MEASURED** means the running game or its log showed it. **READ** means the code or the game's data says so.
**INFERRED** means reasoned and not checked. Addresses are D2R 3.3.93787 unless said.

## Why menus need their own cursor

In keyboard mode the game keeps a focus cursor in almost no panel and opens no menu switcher (`UISwitcher`) with the
menus (MEASURED); character select, the NPC menu and the pause menu are the exceptions. So the mod keeps its own cursor,
puts the real mouse pointer on what the cursor is on, and clicks as a mouse does. The readers read that cursor as they
read the controller's focus (`NativeUi::SetCursor`). A panel counts as a menu by name (`PlayScreen::MenuPanel`): **a
panel that is open in play must never be in that list**, or nothing is in play.

## The pieces

| piece | file | what it does |
|---|---|---|
| the cursor's logic | `menu_cursor.*` | pure, tested: a step inside a grid, past its edge, from a control, and into a grid |
| steps made | `MenuCursor::Mend` | a place the arrows would miss gets a step from the nearest place reached; the log names each |
| rows under a picture | `MenuCursor::Row`, `menu_links.cpp` | character creation keeps left and right to the row of controls |
| a set order | `menu_layer.*`, `menu_parts.*` and the parts | which lists a menu has and where a key goes: [menus](menus.md) |
| the nearest thing | `menu_nearest.*` | where a step goes in a menu with no part, below |
| the menu | `menu_model.*` | the open menu's controls and grids, where each is drawn and what it is called |
| the cursor in the game | `keyboard_menu.*`, `menu_cursor_service.*`, `menu_cursor_words.*` | whether a menu is up, the cursor, and what is said of its place |
| landing | `menu_landing.*`, `menu_scroll.*` | the pointer put on a place, a row chosen, a row scrolled into view |
| keys and clicks | `menu_keys.*`, `menu_actions.*`, `menu_controls.*`, `menu_mouse.*` | which keys went down and are kept from the game; clicks, tabs, values; a click in steps, each once the game has had the one before |
| skills | `skill_list_hand.*`, `native_skill_hand.*`, `native_skill_icons.*`, `tools/gen_skill_tree.py` | the hand a skill list is for, the skill an icon stands for, where skills stand |
| values, classes, rows | `native_value_controls.*`, `native_class_choice.*`, `native_list_rows.*` | sliders and options that step, the chosen class, rows chosen and then acted on |
| swap, belt, sort | `native_swap.*`, `native_belt_rows.*`, `native_belt_fill.*`, `native_sort.*` | the game's own calls, below |
| key names in hints | `click_words.*` | "Ctrl + Left Click to Sell" is said as "Ctrl + A to Sell", in the game's thirteen languages |

## Menus in a set order

The main menu, every `...Modal` dialog, in a game too, the multiplayer window, the skill tree, and the inventory, stash, cube,
equipment and belt go in an order we set and not by where things are drawn (the reasons: [target design](target-design.md)). Every other menu goes
by [the nearest thing that way](#the-nearest-thing-that-way) until it gets one. How it is built, and how a screen is
added, is in [menus](menus.md).

A menu is one or more lists, and every control is in one list, once.

| key | what |
|---|---|
| Down, Up | the next, the previous in the list; never out of it |
| Tab, Shift+Tab | the next, the previous list, on what was last left there |
| Right, Left | as Tab and Shift+Tab; on a screen with sliders or options that step, they only change values |
| with one list | Tab and Right as Down, Shift+Tab and Left as Up, so a YES and NO answer to either pair |
| Home, End | the first, the last of the list |
| U, Shift+U | the next, the previous free place for the item in hand; with an empty hand, the room left; in the skill tree, the next skill that can take a point |
| Ctrl+Tab, Ctrl+Shift+Tab | the next, the previous panel of the character, in any menu |
| backslash | what you are on and where it is in its list: "trialpal, Level 3 Paladin, 1/3" |

- **Ends** (`menu-wrap`, on): the arrow goes round to the other end. Off, it stays and says the same thing again.
  Nothing says "Start" or "End". A held arrow stops at the end either way, and says nothing there. Tab always goes
  round the lists; a held Left or Right stops at the last of them. The mod's settings list follows the same setting.
- **Unavailable** controls keep their place and say "unavailable".
- **The main menu** is two lists. The characters, in the game's order, entered on the chosen one. Then the things to do:
  Multiplayer, the loader's environment warning when it shows, Create New, Options, Delete, Convert, Cinematics,
  Credits, the link tile, the loader's settings, its notifications, Exit. Play is left out, since Enter on a character
  does it. With no characters there is only the second list, entered on Create New. A control neither table names goes
  before Exit, so an update can't hide one. Up and Down can't leave the characters, so the chosen one stays the last
  one heard, and Tab back comes to it.
- **A dialog** is one list in reading order, entered on the game's focus or the top left. The difficulty dialog is
  Normal, Nightmare, Hell, entered on the highest that is open.
- **Coming back** from a dialog lands on what was left. What is remembered ends when play begins.
- While such a menu has the cursor, the arrows, Home, End and Tab are kept from the game (`MenuKeys::KeepOrderKeys`).
  Before a game the loader reports no key, so Tab is read from the keyboard.

- **The skill tree** is a list for each tab, and spending a point takes two presses ([menus](menus.md#the-skill-tree)).
  With the character screen open beside it the menu goes by the nearest thing; the two presses stay.

- **The bag, stash, cube, equipment and belt** are lists of items, and with an item in hand grids of cells
  ([menus](menus.md#the-bag-the-stash-what-is-worn-and-the-belt)). The shop, trade and mercenary's screens show the bag too,
  and go by the nearest thing still, as does the whole menu with them in it.
- **The multiplayer window** is lists too, and a panel in front of it is a menu of its own
  ([multiplayer](multiplayer.md#with-the-keyboard)).

`menu-order` (on) switches the whole of this off. Log: `[cursor] the menu goes in a set order`, and for each key
`[cursor] order down: ListItem0 -> ListItem1, moved`. None of it has been run live.

## The nearest thing that way

In the other menus, every element is reached by single presses of an arrow (the previous maintainer's rule). The rule is `Nearest` in
`menu_cursor.cpp`, in this order:

1. Only what lies that way at all: its middle is further that way than the middle of where the cursor is.
2. What lies more that way than to one side comes first.
3. Of those, a thing of the group the step is made from comes first: the skills of a tree or of a hand's list, the "+"
   buttons of the attributes. A step from a thing of no group has no such preference.
4. Then the nearest.

The same two steps do not always lead back, and no memory makes them by default, so that no place is reached only by a
remembered step. `tests/menu_cursor_tests.cpp` reaches every skill, tab and button of every class from every other.

Each arrow press is one log line with the control left, the control reached and why, a press that moves nothing too:
`[cursor] arrow down: DeleteCharacter -> D2RLoaderSettingsButton, fallback, nothing mostly that way`
(`menu_arrow_log.cpp`; controls go by their layout names, with the cell in a grid).

An arrow with nothing that way, like backslash, says the place again, once. The cursor leaves a reader's answer
alone; before a game, where only the focus reader runs, that reader says the control again.

## Menus, lists and dialogs

- **A panel that takes every click is the whole menu** (`Covers`): the game's `ClickCatcherWidget` on a shade, and by
  name modals, an open dropdown's rows and D2RLoader's first-start tutorial. Closing it gives the cursor back.
- **Where a menu is entered:** the game's own focus, else the first thing of the panel opened last; its way out, the
  loader's buttons, the weapon tabs and the quest log's acts only if there is nothing else.
- **A scrolling list is a group seen through a frame** (`FrameLists`). A row out of view is reached only along its list,
  and the mouse wheel brings it in; a list that keeps only the rows in view turns one notch at its edge. The rows'
  rectangles include the scroll (MEASURED). Where several lists stand side by side, a bar belongs to the list it is drawn nearest to
  (`list_bars.h`). A scroll bar is no place where the list has rows; an idle one in a panel
  with other controls is dropped (`IdleScrollBars`).
- **A click on a place for an item with nothing in it** says "Empty", with an empty hand.
- **A click on a line of the character's stats** says "Not on a button".
- **The mod's settings list** stays open until the player shuts it.
- **The pointer never leaves the window.** A click is refused, and said to be unavailable, when the pointer did not go
  to where the cursor is.
- **Tabs** (Page Up, Page Down) say the tab, then the first row of the new page. Where the skill tree goes by the nearest thing, a
  branch tab says whether it is the one shown. Acts not reached are in [waypoints](waypoints.md#acts-not-reached-2026-12-29).
- **Closing the menu** parks the pointer, see [below](#the-pointer-at-rest).
- D2RLoader's notification button opens `D2RLoaderNotificationCenterPanel`; D2RCore 1.4.1-beta handles
  `D2RLoaderNotificationCenterMessage:Toggle` (RVA `0x3C4A80`, layout bindings at `0x3C5710`).

### The main menu arrives in parts

The links (`MainMenuLinks`) can be up before the character list: 50 ms at some starts, 1.25 s after every game, while
`MainMenuLoadingPanel` is open (MEASURED 2026-12-29). The cursor waits for the list, or for the screen that makes a
character, for as long as that panel is open (`menu_arrival.h`): 4 to 9 s in a slow run, and it closed as the list opened each time, at the
start and after a game (MEASURED 2026-12-30). An arrow ends the wait: the cursor lands on what there is and stays there when
the list comes, also when its panel is built again.

### Enter answers with the button the cursor is on

In a dialog the game gives Enter to the Confirm button whatever is under the pointer (INFERRED from a game that closed
with the cursor on NO; the code was not read). So over a dialog Enter is kept from the game, the whole press, and clicks
the button the cursor is on (`dialog_answer.h` decides, `MenuKeys::KeepAnswer` keeps). A dialog is a visible `...Modal`
panel or D2RLoader's first-start box; a townsperson's choice (`NpcDialogPanel`) is treated the same.

- The cursor must have been on the button before the press. A dialog that opened under the key, or a place that is no
  button, gets "Not on a button"; a button switched off gets "unavailable".
- A key held since before the dialog opened answers nothing. Enter held is the mouse button held, so on Yes in the
  delete window it counts down as A does.
- A box being typed in has Enter first. With a pad in use Enter is the game's. With the mod's settings list open, Enter
  is the list's.
- Before a game it is the cursor's on every button, tab, checkbox, option, class or row of a list. In a game's menus it
  is the cursor's only once a key has brought the cursor there or turned a tab, since the game may
  open its chat, and a skill just come to must not cost a point. Over the bag, the stash and a trade it is the
  cursor's from the start, and presses a button there only once the cursor has been moved to it.
- On a plain text a key has brought the cursor to, it is the cursor's too, and "Not on a button". Left to the game, it opened the chat from
  a resistance of the character sheet (2026-12-31).
- Over the bag, the stash and a trade Enter never reaches the game, whose chat it opened: on an item, a cell, a slot,
  a text or nothing it is "Not on a button" (the owner, 2026-12-31). So to write to a friend the window is shut first.
  Elsewhere, with the cursor nowhere, Enter is the game's.
- While a townsperson's box stands beside a shop, as the question before buying does, Enter is the game's and answers it:
  the cursor stays on the goods.

Log: `[menu-keys] Enter over ConfirmationModal, kept from the game: Dismiss, clicked`, or `Enter left to the game`.

- Over the multiplayer window Enter never reaches the game, so that it can't begin a game from the character list behind.

### Typing in a box

The keys are in [keyboard keys](keyboard-keys.md#with-the-cursor-on-a-box-of-text). `box_typing.*` decides, `text_entry.*`
asks the game and speaks, `native_text_box.*` holds the game's functions.

1. Enter gives the box the game's own focus, by the function a mouse click on it ends in
   ([why that is needed](multiplayer.md#how-a-box-takes-the-keyboard)). The pointer isn't used.
2. The mod then asks the game whether the box takes keys, for up to 250 ms. Yes is "Typing", the first time with how to
   leave. No is "Can't type in this box", with the reason in the log as `[text-box]`.
3. While typing it asks on every tick. If the focus goes to another control, letters wait and the box is given it back; if it
   can't be, "Typing stopped". Letters that waited then go into the box in their order. A paste doesn't wait.
4. A letter that changes nothing within 400 ms is "Not accepted", and a paste "Nothing pasted".

The times wait for the game's own answer, which nothing signals.

### Held arrows, Tab's list and the way back

All in Ctrl+S, Items and menus, with `menu-order` and `menu-wrap` [above](#menus-in-a-set-order):

- `menu-arrow-repeat` (on): a held arrow steps again, after the longer of 500 ms and Windows' repeat delay, then the
  longer of 180 ms and Windows' rate; FilterKeys' times count when it is on (`key_repeat.h`).
- `menu-arrow-guard` (off): the same arrow pressed again within 250 ms of coming up does nothing, nor does an arrow
  pressed with another. The 250 ms is chosen, not measured.
- `menu-tab-list` (on): Tab and Shift+Tab step through what holds something as a list: items of grids, worn items, the
  skills of the tree or of a hand's list, panels left to right, each in reading order, round at either end. On a screen that holds none of these, such as
  character creation, they step through every control in the same order. In a menu
  of a set order Tab goes between its lists, whatever this says.
- `menu-arrow-return` (off): in menus that go by where things are drawn, the arrow opposite to the last step goes back to where it came from, step by step. A place
  reached only by the step it replaces is missed while this is on; Tab's list still reaches every item and skill.
- `item-cells` (on): an item in a grid says, after its words, the cell it begins on and, when larger than one, its size,
  since the pointer goes to the middle of an item.

Ctrl or Shift with an arrow reads tooltip lines and never moves the cursor.

### A pad used takes the menu back

A button, stick or trigger on any pad releases the keyboard's cursor (`[cursor] released: a pad was used`), whether the
pad was plugged in late or all along; otherwise every pad move read the cursor's place. An arrow takes it again.

## Values, classes and rows

- **Sliders and options that step:** left and right change the value and the cursor stays. With the pointer over one the
  game itself steps it as the arrow goes down, before the mod sees the key (MEASURED), so the mod keeps the value of the
  tick before, waits 120 ms and clicks the control's arrow only if nothing changed. A on a slider says its value, since
  a click on the track would set it; A on an option goes to its next state.

- **A dropdown's** rows are the whole menu while it is open.
- **A character's row** is chosen as the cursor comes to it, so Enter acts on that row; A clicks twice. The list is asked to choose it, by
  the function a click on it calls, and nothing is clicked: two clicks within 500 ms act on a row, and a cursor that went to a row, away and back began
  its game ([how a row counts](engine-facts.md#a-list-row-and-its-two-clicks)). Moving the cursor never starts a game.
- **A class** is a rectangle that a click chooses and a second click puts back; it is said as "Paladin, checked" about
  100 ms later. A click while the figure steps is lost (READ).
- **The name box** takes what is typed at any time (`alwaysAcceptsKeyInput`), so letters reach it only while the cursor
  is on it ([keys](keyboard-keys.md#with-the-cursor-on-a-box-of-text)). Enter creates the character once a class is
  chosen and the name is allowed: 2 to 15 letters, no digits or spaces, one hyphen or underscore at most, not at an end.
- **The list of skills** is one panel, `SkillSelect`, for both hands. The game keeps the hand in its UI registry,
  read with `0x238240`; the icons are `ButtonTemplate0` and so on with the skill id at `+0xC08`. Alt+S and Alt+A open it
  by clicking the HUD's buttons.
- **The hire list** (`HireMenuPanel`): each row is a place for name and level, its skill icons and price places beside
  it; A on a row hires, A on an icon or price says it again. `hire_stats.cpp` reads the row the cursor is on. The
  question before a mercenary is replaced is rows of the NPC's dialogue drawn over the list, and while those have places
  they alone are the cursor's.

### Sliders outside the catalog

D2RLoader builds its settings rows at run time, so no catalogue entry matches them. The row holds `XText` (the caption)
and `XSlider` (a `SettingsSliderWidget`); the number is in the slider's own object (`NativeValueControls::Shown`), since
`ValueText` is written an update after the value (READ: `+0x6C4` at once by `SetValue`, the text by `0x884E00`). Said as
caption, "slider", number; a step says the number alone.

## The pointer

`0x14F690` clamps only in controller mode; otherwise it stores the game's mouse position (`0x2A886F0`), turns it into
window pixels and calls `SetCursorPos`, so the mod uses the game's own "set the mouse position" (READ). Every focusable
class uses the base select `0x876CA0`, and a grid cell's rectangle (`0x2C47B0`) is moved by a held item's size to where
the pointer has to be.

### The pointer at rest

With the game's Quick Cast on, a skill key pressed while the pointer is over the HUD is lost: `PanelManager+0xB8` says
the message was taken (`0x8460D0`, read at `0x120327`; MEASURED). Over the world, the game names what is under the
pointer. So when a menu closes, and the HUD is drawn, the pointer goes to the bottom-left corner, which holds no widget
and where the game drops its target (READ `0xF2697`). Not seen at other resolutions.

### Windows under 1280x720

The game clamps its UI layout to at least 1280x720 (`0x846230`), so controls lie beyond a smaller window, and its mouse
handlers clamp the position to the client area (`0x14FAE0`). `ui_canvas.h` computes the addressable canvas,
`native_pointer.cpp` hooks `0x14FAE0` to keep coordinates inside it and dispatches through the window's mouse event
queue (`0x120A2F0`), and `menu_mouse.cpp` uses that only for points outside the client area.

## Sort, swap and the belt

- **Sort** (Alt+S) has no button in any layout. The controller's "Hold to Sort" ends in three calls:
  `GetOwner(grid)` (`0x2A7810`), `CanSortPage(owner, page)` (`0x15A680`), `SortPage(id, page)` (`0x160B00`), with the
  grid's page at `+0x630` and id at `+0x5C4` (handler `0x2C6BD0`; READ). `CanSortPage` refuses with an item in hand, at
  a merchant's buy-and-sell cursor and for another's page; `SortPage` sends one message (0x4E) the server checks. With a
  trade open it takes a path that was not read, and `NativeSort::Sort` refuses. The game says nothing when it has sorted, so
  the mod says "Sorted" and the room left once the items have moved, or after half a second (`sort_report.*`). Refused,
  it says "Not sorted".
- **Swap** (Y) calls the handler of the game's swap key (key action 44, `0x11BF00`, table `0x22A7930`), which asks
  whether input is free and the character able to act, then calls `0x1E33A0` with the set in use, which the server
  compares with its own (message 0x50). If the set has not changed once the game has answered,
  it is "Refused" ([weapon swap](weapon-swap.md#refused)).
- **The belt** has 4 to 16 slots, slot = column + 4 * row, row 0 the bottom. Upper rows are drawn and take clicks only
  while the belt is drawn in full (`+0x6A0`), which the game's show-belt key toggles (`0x11B1D0`); the mod turns that on
  while the belt is in the menu. A slot's click point comes from the belt's own hit test (`0x226C60`).
- **Fill** (Alt+F) makes the calls the belt's handler makes when the controller's hold completes: the plan `0x386FF0`,
  sent by `0x0ECA70` (message 0x5D). The server refuses the whole plan if one entry differs.

### Potions no key could drink

The keys 1 to 4 drink from the bottom row only, and a potion once went into the row above and could not be drunk. So the
belt is entered at its bottom row from every side (`Target::fromBottom`), a potion put above an empty bottom cell is
warned of, and a cell names its key while the keyboard has the menu ([belt](belt.md)).

## Walking

The previous maintainer's rule (2026-10-01): walking should be as smooth as a sighted player clicking tiles, never off
screen, only onto tiles the character can reach, in on-screen hops.

A route is found over the loaded floor and walked in hops: each is the game's click-to-move (`MoveToPoint`) on the
farthest cell of the route, at most 20 cells off, that the body walks to in a straight clear line, renewed within 6
cells (`auto_walk.h`; the numbers are guesses). Where it falls short of the rule:

- The screen the mod assumes is INFERRED, never measured; orders are inside it only because 20 is small.
- The straight line is tested on terrain, which leaves out monsters, the mercenary and other players.
- **What the game does with an order** is only partly known. `MoveToPoint` replaces the cell ordered with where the game's own
  path ends and sends that; the path's target fields (`+0x10`, `+0x12`) held the same cell after every order measured. MEASURED 2026-12-31:
  it was another cell than the one asked for in about two orders of three, mostly a cell off. A walk came to stand when an order was
  over before the next might be given: of 33 such stops on long walks 16 followed an order under 4 cells off, and 17 one whose path
  ended elsewhere than asked. One that went and stands is now given the next at once. An order given on the run does not as a rule stop the character. One the game takes back, the character a step out and back again, counts as not set out.
- A character without faster-run items covers 12 to 14 cells a second (MEASURED 2026-10-01).

### A wall the arrows run into

The arrows order a walk to a point no farther than the body walks straight, and with no step that way they order nothing,
so the game is silent. A held arrow then says "Blocked" and the direction, "Blocked, up", once per wall (`BlockedStep`):
another wall is one met after 3 units, another direction or another press. A creature in the way is said the same.
Nothing is said in the middle of a blow, when dead, or at the first look at a new area.

### A far walk: the remembered map

The game keeps collision only near the player and frees it again ([room routing](room-routing.md)). A walk planning on
the loaded floor alone went back and forth between two rooms for minutes (MEASURED 2026-10-01). `level_route.h` keeps
every room's floor as the game showed it, for the last eight levels, and finds the way over that: over ground seen open
only while such a way exists, then over unseen ground as well, never over ground seen shut. `walk_leg.cpp` uses it when
the loaded floor does not reach the target; the room graph leads only when the map has no way. Most walks plan with
ground the player could not know left out ([known ground](exploration.md#known-ground)). The scanner's distances know
only the loaded floor, so a far thing's number can jump as its surroundings load.

Log: `[keyboard] walk: led by the remembered map to NAME at x,y: ...`.

### Barricades, refused steps and circling walks

- **Immobile monsters are walls** (`walk_obstacles.h`): monstats rows that neither walk nor run (barricades, towers,
  nests; `Generated::ImmobileMonster`) block a walk's plan and the remembered map, as things, which cut nothing off. A
  fight only plans its walk up round them.
- **A refused walk plans again** (`WalkObstacles::Refusals`): the cells toward the last order, up to six past the body,
  only those a unit marks if any do, are shut for a minute. Each new plan says "Blocked, going round"; after three, or
  stuck twice within 3 cells, "Blocked" and the name ends it (`walk_retry.h`). In a fight nothing is blamed while a
  monster or a walking player stands in the way; the enemy is "Out of reach" and a held key goes on trying.
- **Stalls** (`AutoWalk::Settings`): no ground covered for 1 s gives the order again, and twice in a row is blocked;
  so is staying within 3 cells of a spot for 2.5 s coming no nearer, or not getting 5 steps nearer in 8 s.
- **A loop is known by its coming round:** the same order ending short on the same cell a second time in one walk, the way
  left no 2 steps shorter, is blocked too (`againBlocks`). A lap that covers ground passes the other checks until the time
  is up. Not for S, and not after a blow. MEASURED 2026-12-31 before an enemy behind something: such a pair came back in
  all 7 plays that circled, and the cells on the way to the order read as open. In the Blood Moor
  that was a marker [the test's own `clear`](collision-semantics.md#the-hosts-own-map) had left with the host (inferred).
- **Orders are made from where the game has the character**, not from where it is shown gliding to. Otherwise the host may find no
  way and do nothing ([where the character stands](collision-semantics.md#where-the-character-stands)).
- A walk goes round [who stands still](exploration.md#who-stands-in-the-way) before it is refused.

Log: `[keyboard] walk: blocked, ...`, then `walk: refused toward x,y from x,y: N cells newly shut ...`.

## What cannot be reached

`LevelRoute::Reach` searches the level's map from the player, over ground seen open, unseen ground and shut doors. A
thing is **cut off** when no cell the body stands on was reached near it; outside the level's rooms it is unknown, never
cut off (`LevelMemory::CutOff`, `NoWay`). Used by:

1. the scanner's filter, Ctrl+U (`reach-filter`, off);
2. a walk, before its first step and at every look: "No known way, NAME";
3. H, which leaves out a room neither walking nor a teleport pad gets to.

F with no target takes only what the loaded floor has steps to. Barrels and urns cut nothing off. A shut door is the
DOOR bit (`0x0800`) without WALL or NOPLAYER ([collision](collision-semantics.md)); some doors are marked OBJECT alone.

## Teleport pads

In the Arcane Sanctuary (level 74) walkways are joined by pads alone.

**Where a pad leads, READ in the game:** the operate table at `0x1423A51C0`, entry 27 at `0x14058EAD0` (objects.txt
TeleportPad1-4, classes 192, 304, 305, 306). The pad keeps no destination; it sends the player to another object of its
class, one in its own room first, onto a free cell within 3 of it (mask 0x1C09). In the level files pads come two of a
class in a room, so a pad leads to the only other pad of its class in its room (`pad_links.h`); what a pad was seen to
do wins over that. Pads on floor lead out from the waypoint; pads on a shut cell at a walkway's end lead back
(MEASURED), so those are taken from the walkway's end, two cells off, as [any object](keyboard-actions.md#interaction-reach) may be.

- Using a pad and jumping says "Teleported".
- The reach search goes through pads. A walk to something past them stops at the first pad ("Arrived at Teleport Pad"),
  and F uses it; a walk never uses a pad itself, and the target stays the thing past it.
- The game takes the use of an edge pad from the walkway's end: MEASURED 2027-01-01, the one at 25475,5392 from two cells off, out and back.

### Where a pad leads, said

A pad looks the same before and after use and the automap draws none (READ, `objects.txt`), so no "used" mark is given.
Where a pad leads is said instead. All on in Ctrl+S:

- `pad-leads`: the scanner says "Leads where you have been" or "Leads somewhere new" behind the pad's distance, or nothing when the room does not
  settle it. A pad is stood at when the player comes within 5 cells of it.
- `pad-sounds`: a loop at the nearest two pads, one for new and one for been.
- `pad-steps`: an unexplored area's distance is the steps of the way on foot and through pads, and the list sorts by it.
  No pad is named.

Verified in play 2026-11-03 with a controller.

## The retreat: Ctrl+R, back the way in

The way in is taken at the first look in each level: where the player first stood, and the way out standing within 10
cells of it (stairs, waypoint, portal or area border; one leading to the level just left first). With none, the place
itself is "the entrance". A jump of more than 20 cells between looks is a hop, and where the player lands is kept as the
way onto that ground.

Ctrl+R walks there on the same legs and remembered map as Shift+Home, though not held to known ground, and testing
monsters and other live blockers as well as terrain. It stops beside it; F takes it. Where only pads lead back it walks
to the first pad, or to the pad hopped onto. Arriving, it says the way out by distance and direction
(`retreat-direction`, on). Only the last hop is kept, and hops of 20 cells or less, about half the pad pairs, are not
seen. A surrounded character has no way.

Area borders are walked to where they are crossed (`BorderCrossing::Place`); with no crossing known, "No way" is said
only when the whole shared edge is cut off ([area borders](level-exits.md#area-borders)).

## An item left in hand

The game keeps an item in hand through Save and Exit, and while you hold one you can neither talk nor use things
(MEASURED). In play, `hand_notice.cpp` says "Holding, <item>" each time the hand fills: on entering a game with it
(after the area's name) or closing the inventory with it. The use key says it again. The item is not moved for you.
