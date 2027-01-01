# Inventory: the item in hand, selling, arrivals and the grid's edge

What happens to items, as the mod tells it. What a cell or slot says is in [native tooltips](native-tooltips.md).
Offsets and addresses are D2R 3.3.93787. The dated record of how this was arrived at is
[in history](history/inventory-npc-followup.md).

## The item in hand

`InventoryCursor` reads the SDK inventory service on the UI thread (`getLocalPlayer`, `getCursorItem`), re-acquiring
handles each poll. A missing service or a transient error is unknown, which never announces a release. While an item is
held a readout says "In hand"; out of the inventory, `hand_notice.cpp` says "Holding" and the item's name, since the
game lets you neither talk nor use things until it is put down ([keyboard play](keyboard-play.md#an-item-left-in-hand)).

The game draws no tooltip while an item is in hand, so names learned from earlier tooltips are reused (`ItemHand::Names`,
trusted only while the table name and quality still match). A low-quality item no tooltip was read of is called as the game does
([ground items](ground-items.md#low-quality-names-2026-10-12)).

A key pressed with an item in hand has an answer: "No room" over two others or more, since the game changes places with one
at most, "Cannot equip" when a slot leaves it in hand, and "Refused" and its name when a belt key does, or after a right click on any place: with an item in hand that button uses nothing, whatever is under it
(SEEN in a game, 2026-12-31).
Only a press made with an item in hand can be refused: one with an empty hand takes the item up. `equip_attempt.*` decides, in each update.

## When an answer is over

The game never says that it refuses. But a host's game has handled an order before the next turn of its own thread, and shows
the outcome in the update after ([measured](answer-times.md#b-what-the-game-answers-to-an-order)). So `answer_wait.h`, which
D on a potion, the slots, the belt's keys and the [weapon swap](weapon-swap.md#refused) share, calls it a refusal when nothing has changed after:

1. for a click, two updates and 30 ms from the button coming up, in which the game takes the click;
2. one turn of the game's thread;
3. two updates and 30 ms in which it would have shown the outcome.

Both updates and time are asked for in 1 and 3, as nothing signals either and an update is as long as the player's screen makes it. If a host's game
makes no turns, the wait ends after 3 s: a wrong refusal is worse than a late one.

A guest sees no turns. What the mod knows by itself it says after 1 and 3 there too: an item whose requirements its tooltip
draws in red, on the player's own slots, and D on a thing no right click uses (what is worn, charms and what goes in sockets). For the rest a guest waits as long as
before: 0.5 s for a slot or belt key, 0.7 s for the swap, 1 s for D on a potion.

Ctrl+A and Shift+A have their second on a host too. Tests can hold those keys by now, but nobody has measured whether the turn holds
for a sale, a drop or a move.

A refusal can still be wrong, on a slow line above all. What comes after it is told like any other outcome. For that the bag goes
on watching a refused item until it moves, another key is pressed on it or the window shuts.

## Where it went

An item that leaves the hand is not assumed to be where the focus is: the mouse may have let it fall outside the panel.
It is "Placed in" a slot only once it is read under the focus, and "Dropped" with its name once it is read on the ground
(an item keeps its id through both, measured 2026-12-27). One still falling counts as on the ground, since 400 ms after a
throw it may not be lying there yet (INFERRED from one thrown scroll). With a shop open and more gold than while it was
in hand, it was sold. One still the player's but not under the focus is "Hand empty" after 400 ms; one that is nowhere,
after 1500 ms. The pad's drop button is judged the same way. Log: `[item] id=N left the hand: on the ground`,
`gone, and paid for`, `under the focus` or `not seen where`.

## Sold and dropped

Ctrl+A (left click with Ctrl), the pad's long presses and Ctrl+click with the mouse sell, drop or send an item away
without its passing through the hand. `InventoryMoves::Watch` (pure, `tests/inventory_moves_tests.cpp`) follows it, fed
by `InventoryArrivalService` every 100 ms, and in each update while a key is to be answered. It claims only what it sees:

- **Dropped, name:** its id is on the ground, or falling to it.
- **Sold, name, 12 gold:** it is gone, a shop is open and the gold rose within 500 ms. Two sold in one look share a sum
  that can't be told apart, so each is only "Sold, name". A dropped or sold item is named without "Unidentified".
- **Refused, name:** the player pressed Ctrl+A or Shift+A and a second later it lies where it lay. Shift asks only of what
  is carried or worn, since on a stack in the stash it splits and the stack stays. "No room" follows when the item was to
  come off the body or out of the stash and the backpack has no free place of its size.
- **Drunk, name:** the player pressed D on a potion and it is gone, said at the first look that misses it. **Used, name** of
  anything else, and of a potion with Shift, which is the mercenary's. A potion still there once the game has answered was refused. For another
  item D does nothing with it is "unavailable". A scroll, a tome, the cube or a quest's item may work and stay, so nothing is said of one still there, and it has a second to go on a host too.
- **Gone, name:** Ctrl+A too, and after 1500 ms it is nowhere to be found.
- **Nothing** when it moved to another place or into the hand, which have notices of their own, and when an item nobody
  sent away disappears, such as a potion drunk with the pad.

The waits for the game are counted from when the key is let go, as our click ends then.

**A key has one answer, and the outcome leads it.** What came of an item, "Equipped" and "Unequipped" too, is put into one line
(`InventoryArrivalService::Tell`), which cuts in. While it is owed (`Owes`), the readers don't name what the cursor has gone to by
itself; that is read behind it and cuts nothing off (`PlaceSpeech::Book::ByItself`). It is not a hold: the watch always ends, and
another key ends the wait at once. The outcome is then said behind that key's answer. An item laid down is not named after "Placed in".

What the mod only noticed waits for a silence. `[inventory_arrivals] enabled = false` silences
neither. Log: `[items] moved id=N asked=1 gold=12: ... -> "..."`.

## Gold

The box for an amount closes at once, and the server's answer comes 0.2 to 0.8 s later (seen in the runs of 2026-12-30, at 7 updates a second), so what the player
carries is not read before it has changed (`gold_moved.*`). Then "Dropped, 2 gold" is said, and behind it what is left: "5 gold". With a stash open the gold went
there, or came from there, and [Arrivals](#arrivals) tells it; in a trade the offer is told by the trade's reader. The wait ends after 1.5 s without a change, and what was to be
dropped is then "Refused, 2 gold": the game sends nothing when it refuses. An amount of 0 moves nothing and is not waited for.

## Arrivals

`InventoryArrivalService` polls only while the inventory is open. It names a bought item ("New in inventory"), a
taken-off one with "Inventory", and one put on by Shift+A ("Equipped: Short Sword"). Ctrl+S `stash-notice` and
`[inventory_arrivals] enabled` control it.

Gold that leaves the backpack while the expansion stash is open says how much went to the personal or shared stash (the
tab from `InteractionReader::OpenStashTab`). It leads the queue, so the gold row's re-read of what is left queues behind
it. Log: `[items] gold deposited A -> B tab=`.

## Socketing

Stack and tome merges, swaps, drops and confirmed socketing are queued after the focus speech; plain pickup and release
stay silent. Socketing is claimed only on a one-socket increase on the same item with unchanged total sockets. Keyboard
and pad are treated alike.

## Socket contents

Socket totals come from the SDK. The SDK's `socketedItemCount` was reported as zero for filled sockets, so filled
counts come from the item's own inventory, after its ownership is verified (`UnderOf`, `ReadUnder` in
`item_hand_reader.cpp`; offsets in `entity_layout.h`). An invalid owner or count is unknown and never claims a socket.

## Equipment slots

Whether a slot holds something comes from the slot's own inventory getter, not from a missing tooltip. A confirmed empty
slot rejects a leftover rendered description; an occupied one says so while its description is awaited.
`InventorySlotWidget` vtable `0x1CF3F20 + 0xC8` is `0x2CA060`; at `0x2CA060-0x2CA0A2` it resolves the owner
(`0x2A7810`), loads its location at `+0x5D8`, obtains the inventory (`0x34A360`) and tail-calls `0x3886D0` with that
location, ignoring the selection argument. UI thread only, archetype, visibility and code checked, SEH guarded; a failure
is unknown, never empty.

## Grid edge knock

Switch `inventory-edge` (Ctrl+S): a knock, panned to the side, when the inventory cursor is pushed against its grid's
edge (`grid_edge.*` decides, `grid_edge_service.*`).

- A press on the edge cell is judged 100 ms later even if released, since a D-pad tap is short; the arrow keys without
  Ctrl or Shift count as a push beside the D-pad and left stick.
- A press that moves the cursor is no edge. If focus leaves the grid instead there is no knock: the controller layout
  sends the grid's left to `panelBoundary` (stash, vendor, cube), up to `slot_belt` and down to `gold_button`, and the
  focus tracker speaks that move.
- A button or slot in the panel of the grid last focused counts as a one-cell grid. Tabs, toggles and value controls do
  not, since a push changes them in place.
- A focused equipment slot counts as part of the backpack's panel, so pushing left from the gloves or the right-weapon
  slot into the stash or vendor knocks like a cell does.
- Log: `[grid-edge] push dx,dy from cell x,y of WxH: ...`, and `[grid-edge] crossed`.
