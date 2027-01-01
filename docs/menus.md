# Menus

There is one menu in the mod: one cursor, one set of arrow rules, one memory, one way to land and speak. A screen adds a
**part** to it, which says what lists the screen holds. This page is how that works and how to add a screen. What the
player presses and hears is in [keyboard play](keyboard-play.md#menus-in-a-set-order).

The main menu, the difficulty dialog, the `...Modal` dialogs, Drop Gold among them, the multiplayer window, the skill tree, and the inventory,
stash, cube, equipment and belt have parts. Every other menu still goes by
[the nearest thing drawn](keyboard-play.md#the-nearest-thing-that-way) (`menu_nearest.*`), which goes when the last screen
has its part.

## The way of a key

`MenuModel` reads the open menu into controls. Each part is given the controls of its own panels and answers with lists of
stops. The lists of all parts stand in one row, in the order of the table in `menu_parts.cpp`: a key moves in that row
whatever part a list is from. Then the cursor lands: the pointer goes there, the game's focus readers follow it, and the
place is said.

The table says which file has what. Only the last three know the game.

| file | what |
|---|---|
| `menu_part.h` | what a part is, and helpers parts share |
| `menu_order.*` | the arrow rules and the memory of each list |
| `menu_cells.*` | the walk over a grid with an item in hand |
| `menu_layer.*` | the row of lists, the cursor over it, and where it is after a change |
| `menu_parts.*` | the table of parts, and the layer over the open menu |
| `menu_cursor_service.*` | the cursor itself and landing, with what it says there |
| `menu_cursor_words.*` | what is said of the place again, and what no reader named |
| `menu_landing.*`, `menu_scroll.*` | the pointer, a row chosen; rows out of view |

**The layer has a menu only when every open panel that has a control has a part.** One panel without one, and the whole
menu goes by the nearest thing. A part's `check` still holds then ([asking first](#asking-first)). A part can also decline, by returning no lists and leaving nothing out: the main menu does
while only its frame has arrived.

## Adding a screen

Write a file with one `MenuPart::Part` and put it in `Parts` in `menu_parts.cpp`, where its lists belong from left to
right. `front_part.cpp` is an example. A part has no state, moves nothing, and reads no key.

- `owns(panel)`: which panels are the part's. The first part in the table that says yes has it. Count every panel that puts
  controls in the menu: the bag needs `HUDPanel` too, for the belt.
- `read(controls, hand)`: the lists. It gets the controls of its panels only (`menu_view.h`) and the item in hand, and a
  stop names a control by its index. Return them in the order Down should walk.
- `line(at)`, optional: the words of a stop, when they are known at once. Without it the focus readers name the stop, and
  the cursor does if they have no words for it ([below](#title-and-first-place)).
- `where(at)`, optional: what backslash adds after "2/11" and the list's name.
- `cell(controls, list, cell, hand)`, optional: the words of a grid's cell while an item is in hand.
- `room(controls, list)`, optional: what U says of a list with an empty hand.
- `takes(at)`, optional: whether a stop can be used now. U with an empty hand then goes to the next that can, through the
  part's lists and round, and says `room` when none can.
- `check(at, press)`, optional: before a press, whether to let it through, refuse it with words, or
  [ask first](#asking-first). `more(at, now)` adds to the question once it can.
- `press(at, press)`, optional: what A, D or Enter does there when it is not a plain click. True when it was dealt with. It
  and `step` are the only functions that may act and speak, for the outcome.
- `step(at, up, press)`, optional: what Left and Right do on a stop that is a number with two buttons. True when it was dealt
  with. Such a part returns `values = true`, which gives Left and Right to values in the whole menu.
- `enterAtOnce`: Enter is the cursor's on the part's stops before any key has moved the cursor.

Rules for `read`:

- **Ids.** A stop's id is the same whenever the same thing is there: a unit id for an item, a skill id, else `Ids`, which
  goes by panel and name. The cursor stays on its id when the game rebuilds the menu. No two in the menu are alike.
- **A list whose content belongs to a tab or a page has the tab in its id.** Each tab then has its own memory with no work.
- **Every control goes in a list, or in `leftOut` on purpose.** One in neither gets a last list of the layer's own, and a
  line in the log: `[cursor] in no part's list`.
- **A list behind a tab** has `shown = false` and `tab`, the control that opens it. Its stops may be known or not. Tab onto
  it clicks that, and the cursor lands when the list is there. If it does not come in a second: "unavailable".
- **A grid** is `grid`: with an item in hand the arrows walk its cells, the item's whole size kept inside, in place of the
  list's stops. Put one stop in an empty grid, or Tab passes it over.
- `opening` is said instead of the list's name when it is the first the cursor is in. Lists with one `section` are one
  heading, so that no name is said between them.
- `opens` and `enter` say where a list and the screen are entered with nothing remembered; `chosen` is the row the game has
  chosen, and `gamesFocus` enters a list where the game's focus is.
- `Layout::chooses` makes `enter` and that list's `opens` win over what was remembered, as the panel is opened.
- `keep` is how long places are remembered: while a panel of the part is open, for the visit to the menus, or for the game.

A stop with a slider or an option that steps gives the whole menu's Left and Right to values; Tab then changes lists. That
is read from the control, and a part says nothing about it unless it has a `step`.

**A panel drawn inside another** is a menu of its own when it stands in front. Only the multiplayer window has them, so
`MenuModel` asks `MultiplayerWindow::FrontOf` and collects that panel alone, under the name `Window/Container`. A part owns
that name as it does any other, and it is entered afresh each time.

## What the layer does by itself

- After a change: the same id in the same list; else the stop now at its index; else, when its list is gone or its tab
  shut, the list shown beside it. An item sent to the stash does not take the cursor along.
- When the lists of a part are replaced by others, as when a tab turns, the cursor goes to the one its new page enters on.
- A dialog's lists and those of the menu under it are remembered apart.
- The mod's own settings list, opened over a menu, has the arrows instead of the menu (`SettingsMenu::Arrow`). It steps by the
  same rule, `MenuOrder::Next`.
- The name of a list is said as the cursor comes into it, and never with only one list.
- Over a question, backslash says the question first, then the button and its place.
- **Home and End are the first and last of the list**, and of the mod's settings list over a menu. In the menus that have
  no part yet they still move between the main panels of the game.
- **Ctrl+Tab and Ctrl+Shift+Tab** move between the main panels in every menu but a dialog, which a click elsewhere would shut:
  "unavailable" there. Beside a shop no other one opens, and the cursor's place is said again. In play Ctrl+Tab is the nearest monster
  ([target design](target-design.md)). The two can't both happen: a key is the menu's only while the game is out of play.
- **U** asks the part: with an item in hand, the next free cell of the grid (`MenuCells::NextFree`); with an empty hand,
  `room`. A part with neither answers "unavailable".
- A part's own words (`line`, `cell`) stand for the place: the focus readers don't name it over them.

## A screen that does not open

Beside a shop, the stash and a townsperson's choices the game opens none of its other screens, and under the game menu neither. Alt+C and Alt+Q click a button of the HUD's, and the game's own keys go past the mod, so neither path hears of a
refusal: the game does nothing and says nothing. `screen_keys` watches both. Nothing signals that the game has done with a key, so when no panel has opened or shut three updates and 100 ms after it, the answer is
"unavailable". In the first three Alt+C and Alt+Q don't click at all, since the click took the pointer off the choice and had it named twice. A key that the game does answer, as I does by shutting the stash, gets no word. In play
the game's keys are not watched.

## A second press

A, D and their chords act once for each time the key goes down (`press_gate.h`). A held key repeats, and its repeats are dropped without a word; the loader's
release, the key's WM_KEYUP and the poll of `menu_keys` each let it go, as whichever path saw the press. A press anew is clicked, or answered "Not yet"
(`click_guard`), when:

- the click of the press before on this same place is still going to the game,
- it is on an item, or with one in hand, and what came of the last item key is still to be told, or
- no key has moved the cursor since the last click, and the item under it is another one that hasn't been named: what the click moved away has left it there.

Without the last, Ctrl+A twice would sell or drop an item the player has not heard. Enter keeps its own rule and is not gated.

## Title and first place

A window's title, the list's name, the place and the words of its tooltip come from different readers. Each was sent when it was found, and
so they cut each other off, the more so at 7 updates a second. The rules now, none of which is a time:

- **The title comes first.** `WindowAnnouncer` runs at its turn and again right after the menu's clicks, since a click of ours can open the window within that
  very update.
- **A list's name and the place in it are one line.** The cursor notes the name (`PlaceSpeech::Book::Owe`), and whoever names the place says both: "Belt. Key 1,
  Empty". So does the quest log with its act. A place already named has the list's name queued behind it.
- **The readers report** (`cursor_voice.h`): `Looked` when they looked at what is in focus, and `Waits` when the game has yet to give them its words, such as an
  item's tooltip, a quest's text, the number in a box, or a tab that is turning. After that the cursor names the place itself: at the second look with nothing to
  say and nothing owed, or with something owed after 15 looks and half a second. The row `MenuCursorService` in `plugin.cpp` does that, after all readers.
- **What the last key came to goes before what the cursor is on**: an item sent away (`InventoryArrivalService::Owes`), gold on its way (`GoldMoved::Owes`).
- **An internal name is never said.** A control without words is "button" or "text field", and anything else without words goes unsaid, with a line in the log.

A reader that returns early in a menu has to call one of the two, or the cursor names the place over it.

## How soon a menu answers

As soon as the game shows it, and nothing waits a set time ([measured](answer-times.md#a-from-the-key-to-the-words)). What each step goes by:

- **A step of the cursor.** The game knows what is under the pointer as it is put there, so the first tooltip drawn after the landing is the new place's ([why](native-tooltips.md#whose-tooltip-it-is-after-a-step)). The readers look in
  every update while a window is open. An empty cell is said at once.
- **A click** (`menu_mouse`). The button goes down in the update the pointer is put there, once the game knows a widget under it, and comes up in the next, once the game has had the press. The next step waits until it has had the release.
  Both are counted ([how](engine-facts.md#the-mouse-in-the-games-window)). The button is let go without waiting for the player's key, but for the one the game counts the hold of: Yes in the question whether to delete a character.
- **What a click changes** (`menu_answer.h`, `Lookout`). The menu is read again in every update for a while after it, so the cursor lands in the update that shows the change. Between two main panels nothing is read until the one asked for
  is open, or the cursor would land on what stands in between.
- **A list that scrolls** (`ListTurn`): the next step comes once the rows are drawn elsewhere and stand still. A row out of
  view still has a rectangle, over whatever stands below its list, so nothing may be concluded from where that lies.
- **New text** is said at the second look that finds it the same.

Every wait for something that may never come ends after a number of updates and a time, both.

## Asking first

For a press that can't be taken back. The part answers `check` with `Ask` and the words; the layer says them and clicks
nothing, and the next press of the same thing goes through. There is one question at a time, held by the layer
(`menu_ask.h`, pure). A part keeps nothing.

- The second press is A or Enter, both keys up since the first, and at least 250 ms after it. A held key, or a switch
  that bounces, does nothing and leaves the question standing.
- It ends, and the next press asks again, when: the cursor moves or the menu has put it elsewhere; any other key goes
  down, but not Shift, Ctrl or Alt alone (Ctrl hushes the screen reader); another command of the menu runs; a panel opens or shuts; the menu closes; the game ends; or `Check::state` differs.
- `check` runs on a view read just before the press, and is asked also when the layer does not have the menu (a panel
  without a part is open too). Then the menu moves by the nearest thing and the readers name the stops.

## The skill tree

`skill_tree_lists.*` is the part, without the game; `skill_tree_part.cpp` reads what it needs of it.

- A list for each tab, in the order the game draws the tabs, left to right, named by the tab's label. Stops go row by
  row. Only the open tab's skills have controls; the others are read from their tab's buttons, so U and the choice of
  where to open see all of them.
- A skill's line is its name, the number on its icon, what is in the way, and the key that casts it.
- **The game's own off flag decides who may take a point.** The mod only words why, and only with a point to give: the
  character level from `skills.txt`, else the required skills that show no level, else "unavailable". How many of a
  skill's points are the player's own is not read.
- The first A or Enter asks "Level 4? Press again", then what the tooltip says under the game's "Next Level" or "First
  Level" heading, up to the synergies. Ctrl+S `skill-spend-ask` (on) off makes one press spend. Shift, Ctrl and right
  clicks are not sent.
- The controller's A asks the same question (`skill_pad_ask.cpp`). The game is what spends, so the first press is kept
  from it at its poll of the pad (`pad_ask_gate.h`, `pad_filter.cpp`), and the second reaches it. It is decided on the
  press's first poll, so a held A spends nothing. Anything else of the pad ends the question. Where the pad can't be
  filtered, nothing is asked. Unit tested only: test mode has no pad.
- With points to spend the tree opens on a skill that can take one: the one that took the last in this game, else the highest, under whichever tab it stands.

## The gold dialog

`gold_part.*` has `DropGoldModal`, which drops, deposits, withdraws and offers: the amount, "ok", "Back". Left and Right on
the amount give the game's box its own Up or Down (`MenuKeys::GiveArrow`), which add and take one; the game keeps the
number within what there is. The new number is said by `text_field`, and one that stayed by the part. Enter types a number.
What came of it is in [inventory](inventory.md#gold).

## The bag, the stash, what is worn and the belt

`item_lists.*` is the part, without the game; `item_part.*` asks it the weapon set and the cube's name. The lists, left to
right: the stash, the cube, the inventory (where the screen is entered), equipment, the belt.

- With the stash open, the first words lead with its tab, "Personal. Inventory, items: 11", though the screen
  is entered on the inventory. The stash reader (`InventoryPlace::TickStash`) says nothing on opening then.
- With an empty hand a grid is a list of its items, one stop each whatever their size, in reading order. An empty grid
  has one stop, "Empty". The gold is the last stop of the inventory and of the stash.
- With an item in hand the two grids are walked by cell, and each says what the item would lie over.
- A stash tab has the tab and page in its list's id, so each remembers its own place.
- The gem, rune and material tabs list what there is some of, and every slot while an item is in hand.
- What is worn goes from the head down, not as it is drawn. The belt starts at key 1, which is drawn at the bottom.
- The heading of the grid under the cursor replaces the readers' panel name, and row and column are said only on request.

## Tests

`tests/menu_parts_tests.cpp` holds an example menu for each part in the table, and **fails for a part that has none**. Add
yours to `Menus`. Every one is walked by `tests/menu_properties.h`: Down visits each stop once and comes round, every key is
undone by its opposite, nothing is lost, ids differ. Test only what is particular to the screen beside that.
`tests/menu_layer_tests.cpp` has a bag with stash and a skill tree as parts of about forty lines each, to test the layer
apart from the shipped ones, every way a question ends among it.

## Not there yet

- The part of the multiplayer window is unit tested only, and tests can't play it: it is a [live check](live-checks.md). What
  scripts have yet to play of the bag is in the [checks to write](background/checks-to-write.md).
- A part that must speak or act without a key, or whose list continues past the rows the game keeps, has no way to say so.
