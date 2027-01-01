# Target design

How this fork is meant to play. "Decided" is the owner's call. "Proposed" is ours to argue about and has not
been agreed. Dates are when a decision was made.

## Decided, 2026-12-25

- The scanner is the main way to play: pick a target, then act on it. Sighted players work the same way,
  only with a mouse.
- Pathfinding is parity, not automation. A click walks around obstacles for everyone else.
- Walking uses known ground: explored, or what would be on screen. A setting, off by default, allows routes
  through ground nobody has seen. Built 2026-12-26 ([known ground](exploration.md#known-ground)).
  The limit is open again since 2026-12-31: the owner keeps H and the maps remembered between games, and will say after playing
  whether the limit stays the default.
- The player hears with one ear, so stereo position carries nothing on its own.
- Ambient cues are for enemies, loot and similar, and stay on by default: they tell the player what is around without a key press (confirmed
  2026-12-29). Radar, wall sounds and beacons are not needed for play, and were removed that day.
- Quick jumps to the nearest thing of a kind: player, enemy, loot, area transition and perhaps unexplored
  space.
- Multiplayer means D2RLoader's TCP/IP mode, with friends running the same versions.
- Keyboard first. Commands do not know which device triggered them, so the pad can reuse them, on the buttons
  that the beacon gave up, BACK+LB and BACK+A.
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
- Directions are spoken as the arrow keys: up, up right, right and so on. The word is always the key that walks
  that way. Compass and clock stay as settings.
- "Up" follows the game's grid, toward the top right corner of the screen, so rooms are square and corridors run
  straight. The corner is an arbitrary pick and lives in one constant. A sighted friend's "top right" is our up,
  and their "straight up" is our up left.
- Key layout: the left hand fights, the right hand chooses, and both stay on the home row.
  - Left: Tab for the next enemy, W to move toward the target, S to back away, F to act, 1 to 4 for potions, Z and X for life and mana.
  - The eight skills the game binds to F1 to F8 are on Q, E, R, A, D, G, C and V. Each casts directly at the
    current target and walks into range if it must. Shift with a skill key casts without walking.
  - Right: H unexplored, J loot, K objects, L exits, semicolon players, apostrophe townsfolk.
  - Shift with Tab or a right-hand key goes back one. The scanner's page keys stay for browsing.
  - One key per kind always takes the nearest, wherever the player is in a list. Decided by the owner, 2026-12-26, with
    Ctrl+Tab for enemies. Ctrl with H, J, K, L, semicolon and apostrophe for the others is our choice. The switches on
    Ctrl+H, J, K and L went to the settings list and the console. The accent key stays the game's, for the belt.
  - It displaces the game's S (right-hand skill list) and F, which nobody has identified yet, and the mod's
    Shift+S (left-hand list), K and L (tutorial messages). The skill keys displace the quest log (Q), run
    toggle (R) and character screen (C), and whatever E and G do. All of these need new keys.

## Decided by the owner, 2027-01-01, on the describe key

Why is in [the devlog](devlog/2027-01-01-describe-key.md). Built, not yet played.

- Comma describes. In play it says the chosen target's name and details, not where it is. In a menu it does what J does.
- Comma held with a skill key says what the skill does, and that press casts nothing.

## Using an object, 2027-01-01

F on a chest, a bed, a door or a portal walks to a place from which the game takes the use, on whichever side that is, and only then sends it. The player never has to
step round a thing by hand: the owner's word is that this "wouldn't normally be necessary". With no such place to walk to, F says so ("No known way", "Blocked", "Out of
reach"), and "Refused" is left for what has no known reason. The rule is the game's own ([reach](keyboard-actions.md#interaction-reach)); the rest is ours
([why](devlog/2027-01-01-object-reach.md)).

## Decided by the owner, 2026-12-29

- Other players get no sound of their own; semicolon finds them.
- The place of death is forgotten on leaving the game, since the game moves the body to town.
- When the chosen enemy is out of reach, a skill key says so and never switches to another that is hitting the player. Tab does that. A pack (below) is the
  exception.

## Decided by the owner, 2026-12-31, on packs

Why is in [the devlog](devlog/2026-12-31-packs.md). Built.

- B chooses a group of enemies, aimed at its boss or else its middle; Ctrl+B takes the group by its nearest member and stays on the nearest.
- A chosen pack is gone through without retargeting by hand: this is the exception to keeping the target.
- A skill over an area centres on the group.
- No rule for a particular kind of enemy yet. A priority list the player can set is left for after they have played.

## Menus, decided 2026-12-30

How we got here is in [the devlog](devlog/2026-12-30-menus.md).

- Every menu works the same way, and the opposite arrow always goes back.
- Up and Down move through one list in a fixed order. They skip nothing and never leave the list.
- Tab and Shift+Tab go to the next and previous list, on the place left there. Left and Right do the same, except on a
  screen with values to adjust, where they only change values.
- At an end, a setting decides: go round to the other end, or repeat the item. "Start" and "End" are never said.
- The bag, the stash and the skill tree are lists as well. With an item in hand, the arrows move it cell by cell.
- Row, column and position are said on request, with backslash.
- Spending a skill point takes two presses. The first says what it buys. A setting turns the second off.
- There is one implementation of all this, and a screen only says what its lists hold.

## Where the code is now

Surveyed 2026-12-25 by reading, not in a live game.

- A category scanner exists, with Page Up and Page Down, and it can already walk to its selection.
- The scanner, the jump keys, the attack keys, quick cast and F share one [current target](current-target.md).
- Attacks, skills and interaction go to a unit by type and id through the game's own commands. Nothing needs
  the mouse.
- The pad can scan, but cannot walk to, attack or use what it scanned.
- Left and right are carried by pan alone in every positional cue.
- The mod's own walking and attacking have no recorded multiplayer test.

## Proposed

1. One current target. Every way of choosing sets it, and every action reads it. Built.
2. A jump selects the nearest of its kind and speaks it. Pressing it again goes to the next nearest. It never
   moves the character, because looking must be safe. That includes unexplored ground. Built for the keyboard, with
   Ctrl for the nearest again.
3. One act key does the natural thing: attack an enemy, pick up loot, use an object, talk, take an exit, walk
   to a player. A second key only walks there. Built for the keyboard, on F.
4. Every action reports its outcome: arrived, blocked, out of reach or target lost. Built for the walks and F
   ([what came of it](current-target.md#what-came-of-it)).
5. The target survives being out of sight for a moment, and never silently changes to another one.
6. Cues replace left and right with something one ear can tell apart. The encoding needs listening tests. Two ideas are kept
   from the radar and the beacon, which are gone. Neither has had a listening test.
   - Distance as pace: a ping every 160 ms beside the thing, slowing to one every 1200 ms at 40 units and beyond.
   - Up and down as a breath of filtered noise, 180 ms long, that rises for up and falls for down. Two short pips after a cue
     (35 ms each, 30 ms apart, at 900 Hz) mark it without changing the cue itself.

7. Learn a friend's ground from their trail. Built 2026-12-26 ([friends' ground](exploration.md#friends-ground)). The rooms
   that were on a party member's screen count as explored. We can't see where they went before we joined or outside the
   party. Still to measure in a real game: how often a distant member's position reaches a guest.

## Known ground: our defaults, awaiting the owner's word

The owner decided that walks keep to explored or on-screen ground, that friends' ground counts, that walking to a friend is
the exception, and that a setting lifts the limit. These details are ours. Each can be changed in one place.

- Whole rooms: a room counts as known once any part of it was on screen, so a walk may use a corner that was not.
- Rooms friends explored leave H's list, since they are explored. H then leads only to what nobody has seen.
- Friends' ground is kept for the session, not between games. The player's own is saved as before.
- Only the party's ground counts. Anyone's position is followed for a walk to them, in the party or not.
- The share of a level spoken by the area overview stays the player's own.
- When only unknown ground is in the way nobody moves, and the refusal names where to explore. The walk doesn't go as far
  as it can.
- Retreat, fights on screen, S and the arrows are not limited. S prefers ground already seen.

## Building the keys

Planned 2026-12-25 from code and docs. Nothing here has been tried in the game.

- A skill key selects its slot's skill with the game's own `Select` (0x118D50), waits until the hand holds it, then
  casts through the fight code. If the hand doesn't change within 500 ms it says "Refused" and casts nothing. The
  game's `QuickCast` is not used: it aims at the parked pointer.
- A tap casts once, walking up first if needed. A hold repeats.
- Afterwards the hand gets back what it held, so a Paladin's aura returns by itself, as it does with the game's own
  quick cast. A key whose skill is an aura switches to it and stays. A skill the player has bound to the left hand
  never disturbs an aura in the right. Decided by the owner.
- Teleport, and other skills that move the player to a spot, go where the player is already pointing: with an arrow
  held, that way; with S held, away as S would go; otherwise toward the current target, whatever kind it is. With none of these it says "No target". Every hop lands on ground the skill
  can reach, by the rules in [Teleport](teleport.md), and says when it didn't move the player.
- Skills aimed at the ground, such as Blizzard, go to the target's position, also while backing away.
- Assigning: in the skill list, Shift with a skill key assigns the skill under the cursor. The mod says each change.
- F acts, and strikes an enemy once with the left-hand skill. Shift+F strikes in place.
- No command needs Shift and S together: Shift with a skill key already means cast without walking, and three keys
  under one hand is too many. S alone decides what to back away from. It weighs every enemy that counts, the
  current target more than the rest, so a targeted boss is fled before its minions. With no enemies on screen it
  backs away from the target, whatever that is.
- With the middle finger on S, every skill key is still free: Q and A for the ring finger, the rest for the index.
- W and S act while held and stop on release. S weighs the enemies on screen within 20 subtiles that can reach or
  see the player, or all on screen if none is that near. It only uses reachable ground on screen. It brings an enemy
  closer only on the way through a gap in a ring of them (the owner, 2026-12-31), which it takes without a word: with no such gap it names whom to cut
  through, and Tab picks that one. It prefers ground already seen, without being limited to it (the same day). It speaks
  only when the player has to act, and without a direction, the owner's choice; the rest of the details are ours ([W and S](back-away.md)). None of it has been
  played by the owner.
- Displaced functions go to Alt with a letter: Q quest log, C character screen, S and A the right-hand and
  left-hand skill lists, R run or walk, K, L and J the tutorial's previous, next and first message.
- The mod keeps E, F and G from the game in play and leaves them to it in menus, so what the game does with them
  doesn't matter.
- An action whose key or meaning changes gets a new id, so an old saved key for it lapses. We never write the
  loader's binding file or the character's `.key` file.

## Open

- What "away from a group" means: which enemies count.
- Following a friend continuously, or only walking to where they are.

## Settled

- The radar, the wall sounds and the beacon are removed, not left off (2026-12-29). Our player does not play by them: choosing a
  target and acting on it does their work. A held arrow against a wall says "Blocked", and the way to a target is still
  described on request.
