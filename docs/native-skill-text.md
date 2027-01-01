# A skill's description without a window

How the mod can get the text of the skill tree's tooltip, with the numbers of the player's current level, while nothing is open. The code is `src/native_skill_text.*`; `src/skill_text_probe.*` holds it
against what the game draws. The describe key speaks it, and the skill tree takes its levels from it. Addresses are RVAs of 3.4.95041, READ in the running image; 3.3.93787 had at least `0x14F0F20` at the same place.

## The game's builders

Each writes a description into a string its caller gives it, bottom line first, as [tooltips](native-tooltips.md) are stored. The table lists them; the short of it is that the tree has two and the skill bar one.

| Builder | Who calls it | What it holds |
|---|---|---|
| `0x28A6B0` | the skill tree `0x14C3F00` | name, long text, this level, the next level, synergies |
| `0x28ADE0` | the same, for a skill that takes no point now | name, long text, this level, synergies, the character level the next point needs |
| `0x28B950` | the skill bar's and the list's icons `0x237CE0` | name, short text, this level |
| `0x28B4B0` | the mercenary's icons `0x14F0F20`, `0x14F0B20` | as the bar's, for the mercenary |

```cpp
EngineString* Tree(EngineString* out, Unit* player, int skill, int level, int zero);            // 0x28A6B0, 0x28ADE0
EngineString* Bar(EngineString* out, Unit* player, int skill, int level, int zero, int zero2);  // 0x28B950
```

- **The player** is the local one, `0x9A480(0x8B2D0())`, which all three callers pass.
- **The level** is with what worn things add: `0x33D1E0(player, node, 1, 0)`, the node being `0x33DCD0(player, skill, -1)`. With 0 for the third it is the points spent. The loader has its own code in the place of `0x33D1E0`.
- **Which of the two the tree takes** hangs on its button being disabled (+0x67A). `0x14C7720` enables it if points are left (stat 5), the skills before it are learned (`0x339330`), it is below its highest level
  (`0x214220`), the character level and attributes suffice (`0x339C00`), and the points cover the cost (`0x3B5160`). A skill that only worn things give is shown by `0x28A6B0` in any case.
- **The string is the caller's.** `out` needs no value before. If the top bit of its capacity is clear, the data goes back through the allocator, `0x12063C0()`, vtable +0x20, as every caller does (`0x14C437A`).
- **An id or a description outside its table stops the game:** the row getters assert it with an `int3`. `NativeSkillText` looks at both tables first and calls nothing for such a skill.
- **It is cut at 2048 bytes,** the builder's own buffer, as the tooltip is.

## Whether a call changes anything

The game builds the text anew in every frame that the pointer rests on a skill, and the bar's in play with no window open, through the same line builder (`0x287A50`). So a call does no more than such a frame.
What was found in the code that the builders reach, some 500 functions:

- They format into buffers on the stack and read the player, the tables and the strings. Calls through pointers were not followed, and writes through a pointer were not searched for.
- **One flag is set for good:** `0x28E610` notes at +0x2A994EC that some skill of the class has been learned. Until then both of the tree's texts end with the game's hint on how to learn one. The tree sets the same flag.
- The first damage line may make the pool that the game keeps its stat lists in (`0xA20BB0`), which it does once whoever asks.

**The thread** is the UI thread: the game drew its tooltips on the thread our updates run on (MEASURED, both had the same id).

## Proven

MEASURED on 2027-01-01 in background games, English, with the probe: it builds a text when the game draws a tooltip, compares all bytes, keeps the game's, and compares again with the window shut.

- **The tree:** all 30 skills of each of the eight classes, learned or not, at character level 30. With no points left, with five more points, and with an amulet that adds a level to all skills. None differed, with the tree open or with nothing open.
- **The list of skills** for either hand, which is the bar's form: 5 to 8 entries a class, the same.
- **The comparison can fail:** texts kept from before that amulet and a higher character level differed for the five skills those changed.
- **Cost:** 0.01 to 0.03 ms a call, 0.5 ms at most. Over 100000 calls the process grew by 0.8 MB, where unfreed texts would have taken some 20 MB. No call failed.

`tools/background_run/scripts/checks/66-skill-text.txt` plays the tree's part for the paladin.

**Not tested:** a guest's game, other languages, a skill from an item's charges, and the hovering of the bar itself. INFERRED for a guest: the builders read the client's own player and tables, as the tree's tooltip does there, and
nothing of the server's, so it should hold.

## For whoever speaks it

- `NativeSkillText::Build(skill, form)` gives the raw text, and `ProgressionText::SkillLines` or `TooltipText::Read` the lines, name first.
- For a class skill `TreeLocked` has the current level and the synergies without the next level, but adds the character level the next point needs. `TreeForm` says what the tree would show.
- For Attack, Throw and the other skills that are in no tree, take `Bar`.
- `LevelOf` is 0 for a skill not learned and for one from an item's charges. The numbers are then not the player's: `Bar` says "Current Skill Level: 0". The level of a charged skill stands in a node of its own, by the item's id, which
  `0x33DCD0` takes as its third argument; the bar's icon has it at +0xC0C. `NativeSkillText` doesn't read it yet.
