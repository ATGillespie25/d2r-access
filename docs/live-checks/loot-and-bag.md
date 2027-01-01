# Live checks: loot and the bag

Drops, picking up, the inventory, equipment, belt, stash, cube and gold. Guests' versions are on the [multiplayer page](multiplayer.md).

## First

1. Shift+A on an item, others about, pressing nothing else: "Equipped: Buckler", then the next item. Ctrl+A: "Dropped, Buckler", then the next. Shift+A on something worn: "Unequipped: Crude Club, Inventory". The outcome leads, nothing is cut off. With an arrow at once after the key: the arrow's item, then the outcome.
2. Ctrl+A and Shift+A tapped quickly do their work. Shift+A to equip a sword over a weapon, and on worn armour with a full bag: "Refused, name. No room". Ctrl+A on a worn item with the stash open.
3. Gold in the bag, A: "Drop Gold", then "text field, 0". Right "1", Left twice "0" and "0" again. Down thrice: "ok", "Back", "text field, 0"; Home, End, Tab stay in it; Ctrl+Tab "unavailable". Enter, 2, Enter, Down, Enter: "Typing", the number, then "Dropped, 2 gold" and the gold row with "5 gold" of 7, never "7 gold". With 0: no "Dropped". With the stash open "Deposit" 2: what went where, once.
4. Pick up a ring, a potion, a scroll with its tome, a key onto a stack, gold: "Picked up", with the name if something else was said since. Gold is "42 gold" with direction, taking it "Picked up", never "Gone". Choose a pile, press something else, F: "42 gold". With a friend in the game the scroll and key are still "Picked up"; "Gone" for one you got: keep the log.
5. Drop a rare from the bag: it must not be said as a drop. If it is, keep the log.
6. Pick an item up: arrows go by cell and say "Free" or "Over" with row and column. Is it clear what was picked up, and in what order? Put a 2 by 3 item down on the spoken cell: does it land there?

## Drops and the ground

1. Champion or good chest: rares, sets, uniques and runes are said once as they land, with direction; white items are not, and a pile is one phrase. One that lands while a menu is open is said once it closes. After teleport or area change, what already lay there is not said.
2. Walk over several piles: one "450 gold", once calm.
3. Run over gold without stopping, J: the pile isn't listed.
4. Drop an item and gold in an empty place, close the bag, F: "Nothing near". J to the item, F: "Picked up".
5. Loot filter on, J: what makes no sound is not named.
6. J to a potion, F, then K while walking: the chest is read whole, and "Picked up" and the potion follow. With nothing else pressed, "Picked up" as you take it, with no wait worth noticing.
7. A dozen things on the ground with Ctrl+I on: groups of up to four, one after another with no pause, none of what you took meanwhile.
8. A superior item on the ground, J: "Superior Javelin, left, 5".
9. A grey item, on the ground and in the bag: "socketed", "ethereal" or both, never "silver".
10. Use a townsperson with an item in hand: "Holding" and its name.

## Using and wearing

1. An item you can't wear, A on its slot: "Cannot equip: Required Dexterity: 21" as you let go, no "claudetest says". Does the character's own voice get in the way? Is "Cannot equip" or "Refused" ever said just before the thing works after all? Then a wait is too short.
2. Alone, D on a potion the game won't let you drink: "Refused" and its name, almost at once.
3. D on a potion: "Drunk, Minor Healing Potion", then the next item. Town portal scroll: "Used" and its name. A buckler: "unavailable" almost at once. Identify scroll or tome, and the cube: nothing of ours.
4. In a window under 1280x720, D on a Minor Healing Potion with life missing, at a place outside the window: "Drunk, Minor Healing Potion". A map that opens or shuts means the wrong button is sent. In test mode the log must also have no `AutoMap` line of `[ui]` after the D.
5. An item in hand, D on an empty cell: "Refused" and what is in hand.
6. An item in hand, A over two others: "No room".
7. Pick up with a full bag: "Refused" and the name, the character's remark not in the way.

## Moving through the lists

1. I: "Inventory, items: N", then the first item. Down and Up, each once. Is each named once?
2. Tab, Shift+Tab, Left, Right: equipment, belt, stash and its tab when open, a shop, a worn item. Each comes back where you were.
3. I: its title then the first cell. I and an arrow at once: the arrow's cell cuts the title off.
4. Home and End: first and last, with the settings list over the bag too, nothing else said.
5. Equipment: each slot named, empty and filled. Belt: "Key 1", upper rows, the count. Tab onto an empty belt: "Belt. Key 1, Empty" in one line.
6. A gem in hand over a socketed item: are its free sockets said?
7. U with an empty hand, and with an item in hand, in a full bag too.
8. Alt+S on the bag and a stash tab: "Sorted" and the room, once, before the item, and the next readings show the new order. Also on a sorted bag. Log: `[sort] grid ... sorted`.
9. Alt+F fills the belt, then 1 drinks from it. A potion above an empty bottom cell is warned of.
10. Stash tabs with Page Up and Down, a gem tab with and without gems, a shared page: what is said, is the tab heard? Is anything missed by not saying that a cube can be used beside it?
11. Page Up or Down from the shared stash to Personal with the cursor on the gold: the new tab, no gold of the old one.
12. Move through the bag: "rare, Ring", then what you can't meet. Close the inventory with a ring held: "Holding, rare, Ring".
13. Shift and arrows on a jewel read it without ranges; only Ctrl shows ranges.
14. Ctrl+A with Shift, where an item has two places to go: does the game take it? Log: `[menu-keys] left click came by watching the key`.

## Worn and broken

1. Let a worn item break: "Broken" and its name, not the slot.
