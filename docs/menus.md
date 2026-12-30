# Menus

There is one menu in the mod: one cursor, one set of arrow rules, one memory, one way to land and speak. A screen adds a
**part** to it, which says what lists the screen holds. This page is how that works and how to add a screen. What the
player presses and hears is in [keyboard play](keyboard-play.md#menus-in-a-set-order).

The main menu, the difficulty dialog and the `...Modal` dialogs have parts. Every other menu still goes by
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
| `menu_cursor_service.*` | the cursor itself, landing and speaking |
| `menu_landing.*`, `menu_scroll.*` | the pointer and choosing clicks; rows out of view |

**The layer has a menu only when every open panel that has a control has a part.** One panel without one, and the whole
menu goes by the nearest thing. A part can also decline, by returning no lists and leaving nothing out: the main menu does
while only its frame has arrived.

## Adding a screen

Write a file with one `MenuPart::Part` and put it in `Parts` in `menu_parts.cpp`, where its lists belong from left to
right. `front_part.cpp` is an example. A part has no state, moves nothing, and reads no key.

- `owns(panel)`: which panels are the part's. The first part in the table that says yes has it. Count every panel that puts
  controls in the menu: the bag needs `HUDPanel` too, for the belt.
- `read(controls)`: the lists. It gets the controls of its panels only (`menu_view.h`), and a stop names one by its index.
  Return them in the order Down should walk.
- `line(at)`, optional: the words of a stop, when they are known at once. Without it the focus readers name the stop, and
  the cursor does after 450 ms if none did.
- `where(at)`, optional: what backslash adds after "2/11" and the list's name.
- `press(at, press)`, optional: what A, D or Enter does there when it is not a plain click. True when it was dealt with. It
  is the one function that may act and speak, for the outcome.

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
- `opens` and `enter` say where a list and the screen are entered with nothing remembered; `chosen` is the row the game has
  chosen, and `gamesFocus` enters a list where the game's focus is.
- `keep` is how long places are remembered: while a panel of the part is open, for the visit to the menus, or for the game.

A stop with a slider or an option that steps gives the whole menu's Left and Right to values; Tab then changes lists. That
is read from the control, and a part says nothing about it.

## What the layer does by itself

- After a change: the same id in the same list; else the stop now at its index; else, when its list is gone or its tab
  shut, the list shown beside it. An item sent to the stash does not take the cursor along.
- A dialog's lists and those of the menu under it are remembered apart.
- The mod's own settings list, opened over a menu, has the arrows instead of the menu (`SettingsMenu::Arrow`). It steps by the
  same rule, `MenuOrder::Next`.
- The name of a list is said as the cursor comes into it, and never with only one list.
- Over a question, backslash says the question first, then the button and its place.
- **Home and End are the first and last of the list in every menu.** In the menus that have no part yet they still move
  between the main panels of the game. That gets a key of its own, probably Ctrl+Tab, when the first of them has a part.

## Tests

`tests/menu_parts_tests.cpp` holds an example menu for each part in the table, and **fails for a part that has none**. Add
yours to `Menus`. Every one is walked by `tests/menu_properties.h`: Down visits each stop once and comes round, every key is
undone by its opposite, nothing is lost, ids differ. Test only what is particular to the screen beside that.
`tests/menu_layer_tests.cpp` has a bag with stash and a skill tree as parts of about forty lines each. They are not the real
ones, but a good start for them.

## Not there yet

- **The item in hand is not read from the game.** `MenuParts::Read` passes none, so grids are walked by cell in tests only.
  The first screen with a grid has to pass its size there (`MenuLayer::Hand`).
- `line`, `where`, `press`, list names, grids and lists behind tabs are used by no part that ships, and so have never run
  in the game.
- A part that must speak or act without a key, or whose list continues past the rows the game keeps, has no way to say so.
