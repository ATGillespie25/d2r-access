# Using an object from where the game takes it

2027-01-01. "Refused, Bed" and "Refused, Chest" came again and again, and the next F often worked. 310 uses in test games showed why: a walk
counted as there within 3 cells plus half the object, which is farther than the game reaches, and every use sent from outside the game's own
reach was refused. An assistant measured it, and another built this. The owner has not played it.

## What the owner said

To have to step round to another side of a thing "wouldn't normally be necessary".

## What we chose

- **The game's own rule, cell by cell, in place of a smaller distance.** The reach is a rectangle with its corners cut that lies one cell farther
  right and down than the object. No one distance fits it: 2 leaves the far side of a bed unused, and 3 is what was refused.
- **An open door from two cells off.** F walked right up to it and was refused, with the character's own body in the doorway. Found by a check script once a monster had opened the door.
- **Every object goes by it,** doors, portals, waypoints and teleport pads too: a click asks the same of them all. Items, townspeople, stairs and
  borders keep the distance, since nothing of theirs was seen refused for it.
- **What tells whether a thing can be reached asks for the same cells,** the remembered map and W included. Else a chest would be offered and then not be got to.
- **One cell farther in, where that is no detour.** The host lags behind a running character. Waiting for a stand at every object would
  have done as well, and cost a moment each time.
- **The game's two tests have the last word.** Where they say no, the next cell is tried. The cells run out, so no clock has to end it.
- **"Locked, Chest"** goes by the lock alone. Whether a key is carried is not asked: one would have opened the chest. The first
  try asked, and still said "Refused, Chest" of a locked one, probably for a key in the stash, which our count takes in.
- **A second try at a bed or casket that stays shut** because its treasure roll came up empty. That waits for the owner.
- **Telling an empty roll from any other refusal.** The game gives no sign of it; the log line has all we know.
