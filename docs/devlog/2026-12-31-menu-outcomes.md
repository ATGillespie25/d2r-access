# Moving never starts a game, and every key has an answer

2026-12-31. Five faults of the menus, from the runs in the background and the owner's play. Decided by the assistant; the owner has not played any of it.

## A row is chosen without a click

The cursor used to click each character it came to, for Enter acts on the one the list has chosen. A row takes a second click within half a second for "begin", so going to a row, away and back began its game. That
was inferred from a log; a script that went to and fro in a test copy began a game at once.

The list's own function for choosing a row is called instead, the one a click calls before it counts anything ([engine facts](../engine-facts.md#a-list-row-and-its-two-clicks)). It says the same to the rest of the game, down
to the sound, and no press is counted. Its code was already checked at the start, for the reading of rows.

Turned down:

- **Waiting until the row has forgotten the last click.** It needs the game's clock and a choice held back, during which Enter or Delete would act on the wrong character.
- **Not clicking a row clicked lately.** Then the list has another chosen than the one just named.
- **Slower arrows.** An arbitrary time, and it takes from the player what the bug took.

## Enter on a text

Enter on a resistance opened the game's chat. That was no accident of the moment: the rule left Enter to the game on a text, and in every menu with places for items. Now it is the cursor's on whatever the player went to. The
second half of the rule is kept for the panel the cursor is in, no longer for the whole menu. So the character sheet beside an open bag is covered, and the chat can still be opened over the bag.

## D with an item in hand

Nothing was said over another item and on a worn slot. The game does nothing there, as on an empty cell, so the words are the same, "Refused" and the name of what is in hand. "Empty" for the slot would have been true but no answer.

## The belt key left empty

"Key 1, Empty" after "In hand" came when the reader saw the hand before the cursor did. The place is remembered while the item is in hand and the cursor stays. A potion that falls down the column is still said.

## The extensions' headings

Said twice on the page of a game's extensions. Why is not known: no test reaches that window, and its layout can't be read. The second pair is left out by its words alone, on that page only, and the log now has the page piece by piece.
