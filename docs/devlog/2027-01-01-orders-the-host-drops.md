# Orders to walk that the host drops

2027-01-01. Now and then the character stood before open ground and took no order, and the walk ended in "Blocked, Bed" for a bed that can be reached. An assistant found two causes, mended both and measured it in test games. The owner has not played it.

## How it was found

Alone in the game the mod is in the host's process, so test mode was given a view of the host: where it has the player, what path it made, and what stands on its map. Over about 1900 walks, in the camp and round the hut in the Blood Moor, every order that was dropped for a second had one of two things, and never both:

- In the camp, without the loader's `clear`: the host had the character one cell from where the client showed it, and from that cell there was no straight way. 8 walks of about 800.
- In the hut, after `clear`: a marker on the host's map on the cells of the way, where a Fallen had stood. 14 walks of about 1100.

## The character a cell off

The game shows a unit gliding between two turns and keeps its real place aside meanwhile. We read and ordered from the place shown. The game's own path then began on a cell the character wasn't on, and the client stamped it there as well: this is also where the markers came from that the mod had been taking off the map since September ([the details](../collision-semantics.md#where-the-character-stands)).

Now the player is read where the game has it, and every order of ours is made from there. It is the client's own memory, so a guest has it too. No guest was tried.

With the same scripts before and after: 922 walks with 6 stalls, then 935 with none, and 1035 more with none. Ends short of the cell ordered went from 448 walks to 60, and markers taken off from 330 to 0.

## What the test itself left

The loader's `skillTestCleanup`, which is `clear` in a script, removes the monsters and leaves their markers with the host. No client sees them. So a walk in a script failed when the Fallen had happened to stand in the doorway, and the same script passed the next time. This can't happen in the owner's games. Test mode now takes the markers off after each `clear`. It is also the likely reason for the circle [of the day before](2026-12-31-walking-stops.md) near 5234,6146, whose scripts all began with `clear`. A brute set down round there never showed before; with the markers gone it did in all 11 plays that tried.

## Turned down

- A walk planned from both cells, with an order to the character's own cell where they differ: it mends only walks, and leaves the second stamp.
- Calling the game's own function that puts the real place back: it puts back the animation too, and a frame could be seen to jump.
- Asking the host where the character is: a guest can't.
- A longer wait, or another try: from that cell each try fails alike.
