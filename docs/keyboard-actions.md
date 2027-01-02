# Keyboard actions: making the character act without a pad

How the keyboard walks, fights and interacts. No controller is imitated and no
input is sent to the game: the plugin calls the function the game itself calls
once it has decided what a click or a button means.

Everything here is for D2R **3.3.93787**, image base `0x140000000`. **READ**
means the disassembly shows it; **MEASURED** means the running game showed it.
Nothing in this file is MEASURED yet. The first live session decides the open
questions at the end.

## The command

`PlayerCommand(int cmd, Unit* player, int a, int b)` at RVA `0xFABE0`
(`D2Client\src\Unit\UnitMode.cpp`). READ: `mov r13d,ecx; movsxd r14,r9d;
movsxd r15,r8d; mov rbx,rdx`.

`cmd` is the client-to-server message number. `a`, `b` are a cell's x and y for
a command aimed at a place, a unit's type and id for one aimed at a unit.

| cmd | meaning | a, b |
|---|---|---|
| 0x01 / 0x03 | walk / run to a cell | x, y |
| 0x02 / 0x04 | walk / run to a unit | type, id |
| 0x05 / 0x0C | left / right skill at a cell | x, y |
| 0x06 / 0x0D | left / right skill on a unit | type, id |
| 0x16 | pick up an item | 4, id |
| 0x2F | talk to an NPC | 1, id |
| 0x40 | use a warp tile (stairs, entrance) | 5, id |
| 0x41 | use an object | 2, id |
| 0x42 | the controller's directional move | packed direction, 0 |

Unit types: 0 player, 1 monster, 2 object, 3 missile, 4 item, 5 tile.

READ, what it does: returns at once when `0xFFAC0(player)` says the character
cannot act; maps `cmd` to a local event; calls `0xFB1D0(event, player, ...)`;
and only if that accepts, calls `0xFC000(cmd, player, a, b)`, which builds and
sends the message. For the interaction commands `0xFC000` sends nothing: event
2 reaches `0xFA180(type, id)`, which sends the message for that unit type.

**The skill commands carry no skill.** READ: 5 and 6 use the player's left
skill (`0x34A540`), 0xC and 0xD the right (`0x34B400`).

### Why this function

Two independent static passes, one from the network side and one from the
input side, arrived at it separately. The game's own built-in test code calls
it directly (READ, from `names.txt` source attributions):

- `BVT\PlayerSkillsUtility.cpp` `0x140248DF0`: `ecx = right ? 0xD : 6; rdx =
  player; r8d = unit type; r9d = unit id`.
- `BVT\ProcessCombatBVT.cpp` `0x1402661F0`: `r8d = 4; r9d = item id; ecx = 0x16`.
- `BVT\ProcessGameSystemsBVT.cpp`: `ecx = 1, r8d = x, r9d = y`, seven sites.
- `BVT\ProcessAbilitiesBVT.cpp`: `r8d = 2; ecx = 0x41; r9d = object id`.

In **controller mode** that same test code presses pad buttons instead
(`0x1401452E0`, after `0x77D80` returns true). Whether the command works while
the game is in controller mode is therefore the first open question.

## A click's walk

`MoveToPoint(cmd, player, x, y)` at RVA `0x101EF0`, what a click on the ground
calls. READ: takes the player's path; unless the path is the controller's
directional kind (type `0x11`), sets the target (`0x342A50`) and has the game
find its own path (`0x340E70`); replaces x and y with where that path ends;
calls `PlayerCommand`. The plugin's moves go through it, so a keyboard walk is
the walk a click makes.

The click code refuses a cell 256 subtiles or more away on either axis
(`0x140100BB0`). The plugin's orders are at most `AutoWalk::Settings::reach`.

## The stop

`Halt(player)` at RVA `0xFE080` tells the server where the player stops (walk or
run to its own cell, `0xED930`). It first asserts that the player's mode
(`unit+0xC`) is not 2, 3 or 6 (walk, run, town walk); nothing else calls that
assert's lambda (`0xFCAE0`). READ in the 3.3.94995 dump.

The game takes the player out of the walk first. Of `Halt`'s seven callers, four
(`0xFA2AF`, `0xFA518`, `0xFCEC0`, `0xFF828`) come after `0xFF010(7, player, 0,
r9)`, r9 1 (0 for the last); the first two make that call only in mode 2, 3 or 6.
`0xFF3CA` and `0xFF450` come after `0xF9860(player, mode)`, whose body was not
read, nor was the way to `0xFF30F`. Up to 1.0.22 `NativeActions::Halt` called
`0xFE080` alone, so a stop given while the character still walked tripped it:

    BC_ASSERT: playerUnit->playerMode != PMODE_WALK && ... PMODE_RUN && ... PMODE_TOWNWALK
    D2Client\src\Unit\Player.cpp:581, caller D2RLoader.exe+0x7600A, ID 466E673466849BCB

- The message and file come from testers' `d2rloader.log`; the image keeps no
  such strings, so the match with `0xFE080` is by the modes it compares.
- `0x7600A` is in a thunk many asserts go through: it does not name the site.
  "Scope: vanilla" and the short stack do not clear the mod.
- A 1.0.18 log (3.4.95041, 2026-11-16): the session's first keyboard step at
  19:07:39.059, the assert at 19:07:39.433. One line in a session with 11
  `ended: arrived`, so the loader logs each ID once a session (MEASURED:
  five such stops, one line).
- A pad session (1.0.17, no keyboard walk) has no such line.
- Harm: none reported, none seen; the character stopped all the same.

**Fixed 2026-11-23:** in mode 2, 3 or 6 `Halt` first calls `0xFF010(7, player, 0,
1)`, as the game does. Event 7 (`0xFF6EE`) with no place puts the character in
its standing mode (1, or 5 in town) through `0xF9860`. `0xFF010` has its own
fingerprint; if it fails, a stop goes as before and walking stays on.

MEASURED on 3.4.95041, Rogue Encampment, running (`pruebalod`), the assert
counted in `d2rloader.log` for the whole session:

| Build | Done | Asserts |
|---|---|---|
| before | 5 arrow steps released while running | 1, at the first release |
| after | 12 arrow steps, Shift+Home to Akara and to the stash, End in mid-walk, D on the stash | 0 |

After the fix the position 0.25 s and 1.5 s past a stop was the same, and the
next order walked. Not tried: walking instead of running, outside town, a fight,
multiplayer.

## The selected skills

READ: `[unit+0x100]` is the player's skill list; `[list+0x08]` the left hand's
skill, `[list+0x10]` the right's (`0x33D1A0`, `0x33DB60`); a skill's first
field points at its `skills.txt` record, which begins with its 16-bit id
(`0x33E080`). `src/generated/skill_attacks.h` says what kind of skill an id is.

## Interaction reach

READ in `0x140101910`: the game walks up first and only then sends the
interaction. An item is in reach at distance 4 or less (`0x140325140`); an NPC
at 2 or 5 by a MonStats flag. The server refuses one that is too far ("Item is
too far", "Player is too far"). The plugin walks its own route up to the unit
and sends the command once it is near: within 3 cells plus half the footprint (`play_reach.h`, a guess that no use was seen refused for).

An object (`0x101B45`), a door, portal or waypoint among them, has two tests of its own. READ in
3.4.95041: `0x34BC90(player, object)` is its reach, true when the footprints touch, else when the player's cell is at most 2 from the object's rectangle with the corners
cut (1 if a side is under 1); `0x350550(player, object, 0x804)` is 0 when no MISSILE_BARRIER or DOOR cell lies between. The rectangle goes from
`x - SizeX/2` to that plus `SizeX`, so it reaches one cell farther right and down. The host asks the same (READ in D2RCore 1.4.1-beta, `0x4643D0`, and
`0x593630`): out of reach it answers 4 and tries again for about a second, barred it answers 1.

MEASURED 2027-01-01 in test games, 310 uses of a bed and of chests: out of reach none was taken, in reach every chest without a lock was. None was barred. An answer of 0 is
not always a use. A locked chest (the sign bit of ObjectData `+8`) without a key gives 0 and stays shut (`0x58E2F0`), and so does a bed or a casket
(OperateFn 1, `0x58EDD0`) when the roll for its treasure gives nothing; using it again rolls again.

So a walk to an object ends by the object's own cells, not by distance:

- `object_reach.h` has the game's rule as it stands above. `WalkLeg` ends the route at the nearest of those cells that the character can walk to, whichever side
  that is on. Everything that says whether the thing can be reached asks for the same cells.
- An open door isn't shut while a body is in its doorway. MEASURED 2027-01-01 with doors of 3x1, 4x1 and 1x4: from within a cell of its line no use was taken, though
  the game's two tests say yes, and from two cells off each was. So those cells don't count for an open door (`ObjectReach::FromOpenDoor`), and F steps out of the
  doorway first. Someone else in the doorway gives "Refused, Open Door" (INFERRED).
- The host has a running character where it was a moment ago. So the walk goes one cell farther in when that costs no more than two steps, and on an outermost
  cell it waits until the character stands. An object's own cells keep the body two off on its left and upper side, so there the outermost is all there is.
- Before the use is sent the game's two tests are asked (`native_object_use.h`). If they say no, that cell is out and the walk goes on to another; with none
  left it is "Out of reach". If the functions don't match their fingerprints, our own rule stands alone, and the log says so at the start.

The log's `[object-use]` line has both tests with the cells, the size, the lock and the OperateFn: `sent`, `not sent` when the game said no, and `refused` once more when
no sign of the use came.

## Attackable objects

READ 2026-10-03. Objects whose `objects.txt` IsAttackable0 is set (the
Compelling Orb, the Hellforge, the Tainted Sun altar, Jack-in-the-boxes, urns,
barrels) are used with the same command as any object, `0x41` with type 2. The
client never sends a skill for them.

- `0x1CB528`: the client's object init copies the record's IsAttackable0 byte
  (`+0xE8`; `tools/objects_containers.py` proves it on all 587 rows) into flag
  `0x4` of `unit+0x124`. Getter `0x34F5A0`.
- Click core `0x102490` tests that flag at `0x1027B6`. Set: `0x101590`, which
  ends at `0x101705` in `PlayerCommand(0x41, player, 2, id)`. Clear: `0x101910`,
  the same command at `0x101B83`. Shift on an attackable object does nothing.
- The send step `0xFA180` tests the flag again (`0xFA520`), adds only a local
  attack animation, and checks the hand: class 404 (the Orb) needs `qf2`
  (Khalim's Will) at `0xFA641`, else an error and nothing is sent; class 376
  (the Hellforge) in mode 2 needs `hfh` (the hammer) at `0xFA6DA`. It sends
  `0x41(id, mode, hand item id or -1)`.
- Server, `0x4B0F80` (13-byte message): needs the object selectable in its
  mode, then runs its OperateFn. No IsAttackable test.

So the act key (D then, F now) needs no change: `NativeActions::Interact` already calls `PlayerCommand`
with `0x41, 2, id`, and `0xFA180`, whose fingerprint the plugin checks, makes
these checks itself. The game counts hits, so the player presses F once per hit:
two for the Orb (`0x5E9DE0`), three for the Hellforge (classic code; not read here).

## The message path, for reference

READ: all 32 message builders (`0x1400EC490`..`0x1400ED9FC`) end in a jump
through `0x143E2AD90`, a slot D2RLoader fills; in the dump it points into
`D2RCore.dll` (`+0x79BD10`), which drops a message identical to the previous
one in the same tick. In a local game the message is appended to an in-process
queue (`0x140640360`, mode 1). Walk and run messages are `0xD2` bytes and carry
the client's path; message `0x13` is corpse interaction here, not the generic
interaction it was in 1.13.

The server's table of handlers is at `0x141D2A790`, indexed by message number,
`0x67` entries (`PlrMsg.cpp:8501`, `bCmd < NUM_CCMDS`).

## Fingerprints

`src/native_actions.cpp` hashes each whole function before anything is called
and refuses the lot when one differs. The hash ignores the operand of relative
calls and jumps (`layout_check.h`), so a loader that redirects a call does not
break it.

## Open, and what settles each

| question | measurement |
|---|---|
| Does the command move the character while the game is in controller mode? | `access-actions run`, then the `[actions]` lines and whether the character moved |
| Which thread issues commands? | the hook logs `thread=` for the game's own and `ui_thread=` for ours |
| What does controller play send? | play with the pad; the hook logs each command the game issues |
| Does a walk work with the path in the controller's kind (`0x11`)? | `access-actions run` right after moving with the stick |
| How far does a ranged skill carry? | not in `skills.txt`; the reach is one policy distance until measured |
| Does F at the Orb or Hellforge play the swing and count a hit? | press F beside them with the item in hand; the log shows `[actions] interact with` and the quest advances |

The working files of the two static passes are kept in the workspace, outside
this repository, under `re/actions/`.

## A way out used twice (2026-12-13)

A tester pressed D twice quickly on a town portal and the game closed (client asserts: the control
unit in town, a warp to an unknown room, no act). The use command goes straight to the game, which
has no guard against a second warp in flight. `WarpGuard::Busy` keeps any portal, stairs or passage
from being used from the use until 3 s after the level or act changes (also after a
change triggered without it, such as a waypoint or click), or for 5 s if it never does. The 3 s are two
numbers: for a portal the server's own, which refuses one for 75 frames after each use (`PortalSettleMs`), and for stairs and passages a guess (`StairsSettleMs`), where the
game's own click waits half a second. What is neither waits the longer of the two. "Used", said of stairs that fold
open, ends the wait at once; "Refused" is not said before the 5 s are over, since it invites another press
([what came of it](current-target.md#what-came-of-it)).

A press of the act key in that time, or a walk that ends at the exit in it, is kept and carried out when it is over (`way_out`, `waiting_order`):
"Waiting, Catacombs Level 2" at once, then the use. Any later order, a skill key, an arrow, W or S replaces it, and End stops it. Only one order ever waits, for this or for [a tap's cast](skill-hotkeys.md#an-order-after-a-tap). If the way out goes, or the player is
taken elsewhere, "Gone" and its name. Opening a menu ends it with a log line alone. A second press on the same way out while the first
use still owes its answer is not kept: one answer serves both. Logged `[way-out] ...: kept for N ms`, `the wait is over`, `not taken`, `already being taken`.
In single player uses 1 to 1.6 s apart worked in four pairs (2026-12-27); the 3 s stay until a guest has tried less.

Waypoints are left out: they open a menu. No debounce on the use key in general: a chest or an item used twice is harmless and wanted.

## Skills aimed at a corpse

The nine a player can have (`TargetCorpse` in skills.txt; `Generated::SkillTargetsCorpse`): Raise
Skeleton, Raise Skeletal Mage, Revive, Corpse Explosion, Poison Explosion, Find Potion, Find Item,
Grim Ward, Engorge. At a bare cell the game casts nothing, which is what 0x0C at the player's own cell
did until 2026-11-05: a tester's log shows three usable corpses at 3.0 and no skeleton, and a pad
worked because the game's own aim picks the corpse.

The right and left hand's keys send 0x0D / 0x06 with type 1 and the id of the nearest usable corpse on screen, which is
what a click on it sends. READ: the client walks up first for `h2h` skills and queues the cast; for
the rest there is no walk and no client range test, and the server's cap is 50 subtiles on either
axis. With none on screen the mod says "No corpses". The corpses are read for every
class now; the rattle and the count stay the Necromancer's.

"Usable" is the core rule ([corpses](summons-and-corpses-re.md#4-usable-corpses)). Raise Skeleton also
wants a monster that walks and Revive more; on a corpse that fails those the server refuses, and the
next press goes to the same nearest one. `0x9E950` would answer that per skill, if it comes up.
