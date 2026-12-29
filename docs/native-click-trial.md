# Trial: the game's own quick cast and click

A trial, not a feature. It asks whether the skill keys and F can hand their work to the game's
own code instead of our walk-up, warp lockout and hand swapping. The skill keys were first run on 2026-12-27 ([what came of it](#the-first-run-2026-12-27)),
F as a click not yet. The log alone decides.
READ, MEASURED and INFERRED mean what they do in [keyboard actions](keyboard-actions.md).

- **Skill keys:** built, off at every start. Ctrl+Q in play turns it on and off and says "quick on" or "quick off", as `access-actions quick on` and
  `quick off` do in the console, which is shut off on the owner's machine.
- **F:** built, off at every start. Ctrl+G turns it on and off and says "click on" or "click off", as `access-actions click on` does. Our
  [wait before a second way out](keyboard-actions.md#a-way-out-used-twice-2026-12-13) stays in front of it. Alt+G takes the wait away, for F's
  clicks alone, and gives it back: "lockout off", "lockout on". It is back whenever the click is switched. Only the last step of the script needs it off.

## What came of it

Both ways were played on 2026-12-27 by an assistant, alone, with a Sorceress of level 1 to 3, judged from the log. **The mod's own skill keys and walk stay.**
The trial's code is parked on the branch `native-click`, off at every start and not merged; this document is kept for what it says about the game.

**Skill keys: ours.** The gain is too small for what is lost.

- Speed is the same to a player: 2 to 18 ms from key to command in the game's way, 7 to 35 ms in ours when no walk is needed.
- A held key repeats in the game's way only with its Quick Cast Skills option on, every 510 ms or so; ours always repeats, and goes on to the next enemy.
- The game drops a second skill pressed while a cast runs: always at 50 to 300 ms apart, both cast at 400 ms. Letting go of the first key does not help, and its own F keys do
  the same. So a queue of ours is needed either way.
- It also lost a press made under blows, and gave up on an enemy behind a wall.

**F: ours for now.** The click is better at one thing, and has a fault we can't explain.

- In reach the click sends its use once, after 0 to 17 ms.
- Farther away it was no faster in the closest pairs, walks and does not run, and stands for 10 s at an obstacle before our route takes over.
- **After a click on a townsperson who had to be walked to, the character could not walk away:** each step was pulled back, three times out of three, until a real mouse click
  on open ground or leaving the game. Not after a click beside one, nor on objects, items or stairs. Cause unknown; INFERRED: a use left waiting in the player's data.
- A mix is possible, our walk and then the game's click in reach. It is a question for the [architecture review](architecture-review.md).

**The lockout at ways out: stays.** Two portal uses were never really sent, since the area changes about 50 ms after the first. Stairs used again after 1.0 to 1.6 s worked, four
pairs, no crash. All of it alone; a guest's connection is slower.
## How the skill keys do it

With the switch on, a skill key picks its enemy by [the usual rules](current-target.md#which-enemy-an-attack-means), holds it for what the pointer is on
(`NativeHover::Hold`), and calls the game's quick cast (`0x149550`) with the slot, first pressed, then released as the player lets go.
Selecting, walking up, casting, repeating and giving the hand back are then the game's. `quick_cast_keys` holds the few rules left, unit tested;
`quick_cast_service` is its hands in the game.

- **Still the mod's way:** auras, corpse skills, Teleport and Leap, Town Portal, summons that stand where they are cast (a list of ours,
  INFERRED), Telekinesis and others with a target of their own, and any press with S, an arrow or Shift. The log says which and why. So is a press made
  while an earlier one of the mod's own way is not done, the hand given back included.
- A key is held for the game at least 100 ms. It is let go of when its enemy dies, when an arrow, W or S takes
  the character, and at a menu, a death, End or another area. Going on to the next enemy of a hold is left out of the trial.
- The game refuses a skill key while another is down (`0x1495C4`, READ). So when one key is pressed before the last is let go of, the game is told first that the
  last one came up. The first key does not go on afterwards, though it is still held.
- "Refused" is said when the character only stands there for a second and nothing at all tells of a cast: the game's own count of the orders it took
  ([how a cast is known](skill-hotkeys.md#how-a-cast-is-known)), the character's mode, or falling mana. An enemy that is gone by then ends the wait quietly.
- A press made while the character is hit, or before the last cast is over, waits: one press, the newest, and no longer than 2 seconds. Then it
  goes to the game all the same. An arrow, W, S or a menu takes it back.
- Our call goes past our own hook, so nothing takes it for the player's.

What we know of the function:

| Question | Answer | Source |
|---|---|---|
| Arguments | `(manager, player, slot, pressed)`, returns whether it was accepted | READ by bladestorm360 |
| `manager` | the controller manager, for the keyboard too | READ by the same; that `0x144640` returns it is INFERRED |
| `player` | the local player's index, `0x8B2D0` | an index: READ; this one: INFERRED |
| Does it need the Quick Cast option? | Probably not: with it off the key ends in `Select` without coming here | INFERRED |
| Does it need controller mode? | No: the option casts on the keyboard | MEASURED, option on |
| What does the release need? | the same arguments with `pressed` false, after a press | READ for the call, INFERRED for the rest |
| Does it look at the real key while held? | No. It keeps the slot in the manager, `+0x196C`, and every frame `0x14C540` calls `0x14C210` for it, until the release | READ, 3.4.95041 |
| What does a release before the walk up is over do? | It does not cancel the cast. The press gives the walk and the blow as one order (`0x100970`), the release only frees the pointer's target (`0x145380`). The hand is given back when nothing waits any more (`0x14B380`) | READ, 3.4.95041; that nothing else ends the walk is INFERRED |
| What does a press in the middle of a cast do? | It waits in a queue of two (`0x14B920`), and a release waits with it. A second one is taken only some time after the first, by the skill's own setting. In play such taps were lost, so we wait ourselves | READ, 3.4.95041; the loss MEASURED |

So a tap is long enough for a far enemy, and `QuickCastKeys` needs no longer hold. The game's own key comes to the same function by way of `0x145680`,
which only asks whether the manager is set up.

Whenever the game makes such a call itself while the switch is on, its first two arguments are compared with ours. If they differ our calls are off
for the session.

### The first run, 2026-12-27

MEASURED, 3.4.95041, a level 1 and 2 Sorceress with Fire Bolt, before the two rules on waiting and on refusals were as above:

- The game takes our call, sends the command in the same update, and the character shows the cast 14 to 16 ms after the press. The arguments are right.
- **A held key casts once.** The game's code calls its quick cast every frame for a held key, but one command went out. So a held key was "Refused" a second after its
  cast. Whether holding should repeat is a decision for the end of the trial.
- **A tap about 250 ms after a cast is lost.** The command goes out, but no cast shows and no mana is spent. The next tap, 250 ms later, casts.
- **So is a tap while the character is being hit:** it is accepted and no command follows.
- The character shows a cast for one update or none, so its mode misses real ones: from 08:05 to 08:07 mana fell four times and two casts showed.

## How F does it

With the switch on, F holds its target for what the pointer is on (`NativeHover::Hold`) and calls `0xFE3B0`, the function every mouse click on the world
goes through, with action 0 (left button down) and the target's cell. 50 ms later it calls it again with action 2 (button up). Walking up, the
use or blow and any refusal are the game's. `native_click` holds the calls and a fingerprint table of its own: a mismatch turns this switch off alone, with a log line.
`click_watch` decides what became of a click, unit tested; `click_service` is its hands.

**Which targets go this way.** We don't work out in advance whether the game can get there. A target is clicked on when it is a unit, is on the screen, and the
game's own filter takes it for the pointer. The rest goes our way at once, and the log says why: borders, places, unexplored ground, anything off the
screen, a corpse the filter refuses, an enemy while a skill key still owes the left hand its skill. A click is left for our own route when the game sends nothing
for 150 ms, or the character stands for 1.5 s with the use still to come. The game's pathfinder is
[short](engine-facts.md#the-games-own-pathfinding), so a chest behind a wall should end there. Our route then does the whole rest, its last step included.

- `act_watch` begins when the use leaves, not at the press, so a long walk is not "Refused".
- With an item in hand F does not click, since the game drops it then (INFERRED); the item is named as before.
- While a use waits for its walk the game ignores every order to walk. So whatever takes the character, End and a menu included, first has the game forget it (`0xFD930`).
- F again on the way there is a second click for the game to judge.

## What the game's click does

READ in a dump of the running game, 3.4.95041, unless marked. All addresses in our notes for 3.3.93787 were checked against it by our fingerprints: 316 of 336 match, and
the other 20 are our own hooks, functions the loader replaces, and two entries outside the dump. In this table each question of the old reading list has its answer.

| Question | Answer | Where |
|---|---|---|
| Arguments | the player's **unit**, the action, a **cell** x and y (not pixels), and a word: low byte Shift, high byte run | `0xFE3B0` |
| What refuses a click | one of two open panels (which: INFERRED, the pause menu is one), or a click taken in this frame already (`0x2A475FC`) | `0xFE3B0` |
| What is clicked on | the hover entry, not the command. A hovered object or item also replaces the cell | `0xF1900` |
| Left button down | needs a left skill that can be used now and no item in hand; else nothing is clicked | `0x9A8C0` |
| Button up | a click learns it only by action 2. That frees the pointer's target and may walk on to the cell | `0x1023D0` |
| Does a click repeat by itself? | No. The repeat is the frame function's, while `0x2A23454` is set, and only the real mouse handler `0x83FC0` sets it. Ours does not | `0x8BA1A` |
| Where the use waits | in the player's data, `[unit+0x10]`: set `+0x1C8`, command `+0x1CC`, type `+0x1D0`, id `+0x1D4` | `0xF9680` |
| Who carries it out | every frame: in reach it is sent, else the walk is given again; if the character then does not move, it is dropped | `0xF9BC0`, `0xFBEF0` |
| What clears it | the next click (`0x101020`), its own use, and `0xFD930`. Neither Halt nor our stop event does | |

**Is a second use of a way out refused?** Only in part:

- On the way there, yes: a click on what is already waited for does nothing (`0x102250`).
- A town portal (class 0x3B), yes, once the player has state 0x66, "just came through a portal" (name INFERRED from D2MOO; `0x101910`, `0x101590`). A permanent portal
  (0x3C) is not tested for it.
- Stairs and passages, for 500 ms after the last use (`0x8B0A0`, `0x8DB00`).
- **In between, no.** Nothing in the client refuses a second portal use after the first was sent and before the state comes from the server, nor a second
  use of stairs after half a second. When the character stands in reach, a click sends the same `PlayerCommand(0x41, player, 2, id)` as we do (`0x101B83`).

The server refuses a portal to a player with that state too, and gives it for 75 frames at each use (`0x58F680`). Its handler of the message itself was replaced by the loader, and that
of stairs was not found: neither was read. So the click makes the crash less likely than our bare command, and does not rule it out. The lockout stays until the last step below has been tried.

**A click at a bare cell, for Teleport and corpse skills later.** Not built. `0xFE3B0` is that layer: it takes a cell, and with nothing hovered the click core sends the skill there
(`0x102B70`); the right button is action 3, its release 5. From the pointer the game gets the cell with `0x8F3D0(int* x, int* y)`, which turns window
pixels into a cell in place (249 bytes, hash `0x83F2C4BE641BB424`); the pointer is at `0x14F1F0` and `0x14F200`. How a skill picks a corpse under the pointer (`0xF1610`) was not read.

**The dump.** Its first start at the main menu writes `D2R.text.bin` and `D2R.text.json` into `<game>\d2rloader\plugins\d2r-access\` unless a dump of this game and loader version is there; without the line
`code dump: wrote ... bytes of .text`, `access-dump-code` does it. File offset is RVA minus `textRva`. Our hooks overwrite the beginnings of `0x149550`, `0x118D50` and `0xFABE0` in
it; the original bytes are the `...Prefix` arrays in `native_skill_hotkeys.cpp` and `native_actions.cpp`. Never commit either file.

## The script, part one: the skill keys

A single-player Paladin outside town, with Zeal or another blow on Q, a different skill that costs mana on E, and an aura on C that is also in the right
hand. The game's Quick Cast Skills option is **off**. All lines but two begin with `[native-click]`; the ids and numbers are examples.

1. **Start the game and move about in the main menu.** `code dump: wrote ...` once. `[speech] speak calls: 25, median 4.0 ms, maximum 21.3 ms` after 25 phrases:
   the median settles how long PRISM takes. Each call of 100 ms or more has a line `[speech] slow speak call`.
2. **Load the character, leave town, press Ctrl+Q.** You hear "quick on", and Q casts nothing. Log: `quick cast on`.
3. **Skill key at a far monster.** Choose one about a screen away with Tab, then tap Q once.

   ```
   hands left=0 right=98, standing
   slot=0 skill=106 down: held for the pointer=1234 aimed=1 called=1 accepted=1
   hands left=0 right=106, standing
   game command 0x02 a=1 b=1234 from RVA ..., hands left=0 right=106
   slot=0 up: called=1 accepted=1
   the hands are back, 40 ms after the last key
   game command 0x0D a=1 b=1234 from RVA ..., hands left=0 right=106
   slot=0 skill=106: the character casts, 1800 ms after the press
   ```

   - **It works** if a last command `0x0D` (`0x06` for the left hand) names the monster and its `hands` show the skill of Q (106).
   - **The release comes too soon for a walk** if that line shows the aura instead (98), or if no such line comes. The game's code says it does not. Do it
     again and hold Q until the blow: if only that works, the reading is wrong, and `QuickCastKeys` has to keep the key down until the cast.
   - `accepted=0`, or no `game command` at all: go on to step 9 at once.
4. **Two skills tapped quickly,** Q then E, at a monster beside you, once with Q let go of first and once with Q still down. Right: two casts each time, `0x0D` with the skill of Q in the hands, then `0x0D` with that of
   E, and at the end `the hands are back`. Between them comes `waits: a cast is under way`, and `skill order 0x0D: taken=1` for each. One missing: the wait is too short.
5. **A skill held** for three seconds at a monster that lives that long. Expected: a single `0x0D` and no "Refused". Kill it with the key held: `enemy=1234 is gone`, then `up`.
6. **The hand given back.** Nothing to do: after 3, 4 and 5 `the hands are back` must be there each time, and its number is how long the aura was away.
   `the hands are NOT back` is a failure, `the hands never changed` means the skill was in the hand already.
7. **An aura kept.** Tap C: its name is said, `goes the mod's way: an aura stays on`, and no `the hands are back`. Tap Q at a monster: the aura is back
   after it.
8. **Out of mana.** Hold E until the mana is gone, let go, tap it once more. "Refused" once within about a second, `no cast shows`, then `the hands are
   back`. The `skill order` line has `taken=0` when the client refused it.
   Then tap E while several monsters hit you: `waits: the character is hit or in a blow`, then `down`, and the cast.
9. **The game's own key.** Turn Quick Cast Skills on and tap F1 at a monster. `the game's own quick cast slot=0 pressed=1: manager as ours, player 0, ours 0`
   proves our arguments. `NOT ours` explains any failure above. Tap F1 at a far monster too: what the game does with a real key is the measure
   for step 3.

## The script, part two: F as a click

Ctrl+Q off, Ctrl+G on: "click on", log `click on, lockout on`. One press of F for each step, from about ten steps away. What a step should log, here a chest:

```
click down on id=77 unit=2 at=5012,4980 name=Chest: called=1 taken=1 lockout=1
the game walks up, its use is still to come
click up: called=1 taken=1
game command 0x41 a=2 b=77 from RVA ..., hands left=0 right=98
click on id=77: the game sent its use, 1450 ms after the press
```

followed by the `[act]` line with what came of it. Within reach the second line is missing. After the press exactly **one** command of the use must come:

1. A chest: `0x41 a=2`, and it opens.
2. An item: `0x16 a=4`, and it is picked up.
3. A townsperson: `0x2F a=1`, and the dialogue opens.
4. A monster: `0x05` or `0x06 a=1` with the left hand's own skill, **once**. More of them mean that the click was not let go of: look for `click up`. Shift+F at one
   ten steps away: a blow in the air, no walk.
5. Stairs: `0x40 a=5`, and the area's name is said.
6. A town portal, used once: `0x41 a=2`, the same.
7. A chest behind a wall or in the next room. Either the game finds the way, or `the game did nothing with it` or `the character got nowhere` comes, and right after it
   `[keyboard] use: the target` and our own walk, which gets there.
8. End, and then an arrow key, in the middle of a walk to a chest: `click on id=...: something else takes the character`, the character stops or goes with the arrow at once,
   and no `0x41` comes later.
9. An item picked up from the inventory and F at a chest: the item is said to be in hand, and no `click down`.
10. F twice quickly on the portal of step 6, the lockout still on. Either `, again` and still a single `0x41`, or `a way out is still being taken`.
11. **LAST, AND IT MAY CLOSE THE GAME. Save first by leaving and coming back.** Press Alt+G: "lockout off". Stand **beside** a town portal, where a click sends its
    use at once, and press F twice as fast as you can. `click down` twice, both with `lockout=0`. Then the same with stairs, the two presses half a second to a second apart.
    - One use sent: the game refused the second by itself. Try again: only a pair with **two** uses sent tests what we want to know.
    - Two, and the game lives on, several times over: the lockout can go for the click.
    - Two, and it closes: the lockout stays. That our own bare command closes the game is known already.

    Alt+G or Ctrl+G afterwards puts the lockout back.

`goes the mod's way: ...` at any step names why F did not click. `click stays off` at Ctrl+G, with a `[native-click] Unsupported layout` line at the start, means that a fingerprint did not match.
