# Trial: the game's own quick cast and click

A trial on the branch `native-click`, not a feature. It asks whether the skill keys and F can hand their work to the game's
own code instead of our walk-up, warp lockout and hand swapping. **Nothing here has been run in the game yet.** The log alone decides.
READ, MEASURED and INFERRED mean what they do in [keyboard actions](keyboard-actions.md).

- **Skill keys:** built, off at every start. Ctrl+Q in play turns it on and off and says "quick on" or "quick off", as `access-actions quick on` and
  `quick off` do in the console, which is shut off on the owner's machine.
- **F:** not built. It waits for a dump of the game's code ([below](#what-f-waits-for)).

## How the skill keys do it

With the switch on, a skill key picks its enemy by [the usual rules](current-target.md#which-enemy-an-attack-means), holds it for what the pointer is on
(`NativeHover::Hold`), and calls the game's quick cast (`0x149550`) with the slot, first pressed, then released as the player lets go.
Selecting, walking up, casting, repeating and giving the hand back are then the game's. `quick_cast_keys` holds the few rules left, unit tested;
`quick_cast_service` is its hands in the game.

- **Still the mod's way:** auras, corpse skills, Teleport and Leap, Town Portal, summons that stand where they are cast (a list of ours,
  INFERRED), Telekinesis and others with a target of their own, and any press with S, an arrow or Shift. The log says which and why. So is a press made
  while an earlier one of the mod's own way is not done, the hand given back included.
- A key is held for the game at least 100 ms, since the cast leaves on a later frame. It is let go of when its enemy dies, when an arrow, W or S takes
  the character, and at a menu, a death, End or another area. Going on to the next enemy of a hold is left out of the trial.
- "Refused" is said when the character only stands there for a second.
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
| Does it look at the real key while held? | unknown | |
| What does a release before the walk up is over do? | unknown | |

Whenever the game makes such a call itself while the switch is on, its first two arguments are compared with ours. If they differ our calls are off
for the session.

## What F waits for

No dump of the running game was found on this machine, and `D2R.exe` is encrypted on disk: four known functions were hashed there and none matched. So no
fingerprint could be made, and no address was guessed.

**The first start of this build takes the dump.** At the main menu it writes `D2R.text.bin` and `D2R.text.json` into
`<game>\d2rloader\plugins\d2r-access\`, unless they are there already, and logs `code dump: wrote ... bytes of .text`. If that line is missing, type
`access-dump-code` in the console. Never commit either file. File offset is RVA minus `textRva` from the json.

To read from it, each function whole, with its size, its `masked_hash` (`tools/layout_fingerprints.py`) and its arguments:

1. **`0xFE3B0`, the command function,** and its jump table at `0xFEB78`. Is `player` a unit or an index? Are `x`, `y` screen pixels or
   subtiles? What are the bits of `word`? What do actions 0 (new click), 1 and 8 (held) do, up to `0x1023D0`?
2. **Its mouse callers** at `0x840A9` and `0x8BA1A`: what they test first (interface under the pointer, an item in hand, `0xFFAC0`), and what a button
   coming up calls. A click that is never let go of may walk or strike on.
3. **`0x1023D0` and `0x102490`, the click core.** Is the target read from the hover entry (`0xF1900`) or from the command? Where is what is still to be
   used after the walk kept, and what clears it?
4. **`0x101910` and `0x101590`.** Everything between the arrival and the call at `0x101B83`, which is the same `PlayerCommand(0x41, player, 2, id)` that
   `NativeActions::Interact` makes. **Is there any test there that refuses a second use of a way out?** If not, the click doesn't protect from the
   crash either, and [our lockout](keyboard-actions.md#a-way-out-used-twice-2026-12-13) stays.
5. **`0x149550` and `0x122F30`,** for the unknowns in the table above. Our hooks overwrite the beginnings of `0x149550`, `0x118D50` and `0xFABE0` in the
   dump; the bytes that were there are the `...Prefix` arrays in `native_skill_hotkeys.cpp` and `native_actions.cpp`. No function of F's is hooked by us.

Then F gets a switch of its own, off, `access-actions click on`: hold the target with `NativeHover::Hold`, issue action 0, let go.

## The script, part one: this build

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
   - **The release comes too soon for a walk** if that line shows the aura instead (98), or if no such line comes. Then do it again and hold Q until the
     blow. If that works, the key must be kept down for the game until the cast, which `QuickCastKeys` can do.
   - `accepted=0`, or no `game command` at all: go on to step 9 at once.
4. **Two skills tapped quickly,** Q then E, at a monster beside you. Right: two casts, `0x0D` with the skill of Q in the hands, then `0x0D` with that of
   E, and at the end `the hands are back`. One missing: the game drops a press made in a cast, and a queue of ours stays.
5. **A skill held** for three seconds at a monster that lives that long. Right: `0x0D` again and again with one `down` and one `up`. A single one means that
   the game looks at the real key. Kill it with the key held: `enemy=1234 is gone`, then `up`.
6. **The hand given back.** Nothing to do: after 3, 4 and 5 `the hands are back` must be there each time, and its number is how long the aura was away.
   `the hands are NOT back` is a failure, `the hands never changed` means the skill was in the hand already.
7. **An aura kept.** Tap C: its name is said, `goes the mod's way: an aura stays on`, and no `the hands are back`. Tap Q at a monster: the aura is back
   after it.
8. **Out of mana.** Hold E until the mana is gone, let go, tap it once more. "Refused" once within about a second, `no cast shows`, then `the hands are
   back`. A `game command` line without `the character casts` means that the server refused it, no line that the client did.
9. **The game's own key.** Turn Quick Cast Skills on and tap F1 at a monster. `the game's own quick cast slot=0 pressed=1: manager as ours, player 0, ours 0`
   proves our arguments. `NOT ours` explains any failure above. Tap F1 at a far monster too: what the game does with a real key is the measure
   for step 3.

## The script, part two: F as a click, once it is built

Not in this build. One press of F for each, from about ten steps away, `access-actions click on`. The walk is `0x02` or `0x04` with the same `a` and `b`, or
none if the game walks by cells; after it exactly **one** last command must come:

1. A chest: `0x41 a=2`. 2. An item: `0x16 a=4`. 3. A townsperson: `0x2F a=1`, and the dialogue opens. 4. A monster: `0x06 a=1` with the left hand's own
   skill, once, not again and again. 5. Stairs: `0x40 a=5`, and the area's name is said. 6. A town portal, used once: `0x41 a=2`, the same.
7. A chest behind a wall or in the next room: does the game find the way? If not, our route stays and only its last step is the click's.
8. **LAST, AND IT MAY CLOSE THE GAME. Save first by leaving and coming back.** With the click switch on, press F twice quickly on a town portal. Do it for the
   click only: that our own command closes the game is known. One `0x41`, or two and the game lives on: the lockout can go. Two and it closes: the lockout stays.
