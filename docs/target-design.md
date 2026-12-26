# Target design

How this fork is meant to play. "Decided" is the owner's call. "Proposed" is ours to argue about and has not
been agreed. Dates are when a decision was made.

## Decided, 2026-12-25

- The scanner is the main way to play: pick a target, then act on it. Sighted players work the same way,
  only with a mouse.
- Pathfinding is parity, not automation. A click walks around obstacles for everyone else.
- Walking uses known ground: explored, or what would be on screen. A setting, off by default, allows routes
  through ground nobody has seen.
- The player hears with one ear, so stereo position carries nothing on its own.
- Ambient cues are for enemies, loot and similar. Radar, wall sounds and beacons are not needed for play.
- Quick jumps to the nearest thing of a kind: player, enemy, loot, area transition and perhaps unexplored
  space.
- Multiplayer means D2RLoader's TCP/IP mode, with friends running the same versions.
- Keyboard first. Commands do not know which device triggered them, so the pad can reuse them, on the buttons
  that radar and beacon give up.
- Ground that other players explore counts as explored for us too. "Explored" is the mod's own idea, so it
  should never be what keeps the player from reaching their friends.
- Walking to a friend is the one exception to known ground. It heads toward them without using the hidden
  map, and says so if it gets stuck.
- When the target dies while attack is held, a setting chooses: take the nearest enemy on screen and name it,
  or stop and wait.
- The mod doesn't back away by itself. Automatic retreat becomes a setting, off by default. In its place the
  player gets commands to move toward or away from an enemy, or away from a group.
- Hands stay put in a fight. Everything needed in combat is reachable without moving either hand; a layout
  that sends them around the keyboard is rejected, however logical it looks.

- Key layout, agreed in outline: the left hand fights, the right hand chooses, and both stay on the home row.
  - Left: Tab for the next enemy, W to move toward the target, S to back away from the group and Shift+S from
    the target alone, F to act, 1 to 4 for potions, Z and X for life and mana. Skills are proposal 8.
  - Right: H unexplored, J loot, K objects, L exits, semicolon players, apostrophe townsfolk.
  - Shift with Tab or a right-hand key goes back one. The scanner's page keys stay for browsing.
  - It displaces the game's S (right-hand skill list) and F, which nobody has identified yet, and the mod's
    Shift+S (left-hand list), K and L (tutorial messages).

## Where the code is now

Surveyed 2026-12-25 by reading, not in a live game.

- A category scanner exists, with Page Up and Page Down, and it can already walk to its selection.
- There are three separate selections: the scanner's, the combat lock that Tab moves, and the pick list on
  comma, period and brackets. Attack ignores what the scanner selected, and so does the "use" key.
- Attacks, skills and interaction go to a unit by type and id through the game's own commands. Nothing needs
  the mouse.
- The pad can scan, but cannot walk to, attack or use what it scanned.
- Left and right are carried by pan alone in every positional cue.
- The mod's own walking and attacking have no recorded multiplayer test.

## Proposed

1. One current target. Every way of choosing sets it, and every action reads it.
2. A jump selects the nearest of its kind and speaks it. Pressing it again goes to the next nearest. It never
   moves the character, because looking must be safe. That includes unexplored ground.
3. One act key does the natural thing: attack an enemy, pick up loot, use an object, talk, take an exit, walk
   to a player. A second key only walks there.
4. Every action reports its outcome: arrived, blocked, out of reach or target lost.
5. The target survives being out of sight for a moment, and never silently changes to another one.
6. Cues replace left and right with something one ear can tell apart. The encoding needs listening tests.

7. Learn a friend's ground from their trail: wherever they have walked is walkable, so record their positions
   and route along them. To check first: how often a distant party member's position updates for a guest, and
   whether anything about the ground around them reaches our client. We can't see where they went before we
   joined or outside the party.
8. Skill keys cast directly. The game binds eight skills to F1 to F8 and its Quick Cast Skills option makes
   each key cast at once; the mod already aims those casts. Put the eight on Q, E, R, A, D, G, C and V, each
   aimed at the current target, instead of selecting a skill and then pressing an attack key. Shift with a
   skill key casts without walking. This displaces the game's quest log (Q), run toggle (R) and character
   screen (C), which need new keys, and whatever E and G do.

## Open

- What "away from a group" means: which enemies count, and what to do when the way out is blocked.
- Following a friend continuously, or only walking to where they are.
- Whether the radar code is removed or just left off once the new model has proved itself.
