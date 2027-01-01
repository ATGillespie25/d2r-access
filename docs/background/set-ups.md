# Making the situation a test needs

A test makes its world before it acts: by the loader's console for trying things out, and by set-ups in [check scripts](check-scripts.md).

## Set-ups by the loader

For trying which situations the loader can make for a test. What each line does, and its traps, is in [engine facts](../engine-facts.md#the-loaders-cheats). Check scripts can't use these commands: they say
what they want with [set-ups](#set-ups), not how it is done. The one exception is the mod's own probe, `console access-skill-text ...` ([what it compares](../native-skill-text.md#proven)).

- `console <line>` goes to the loader's own `ExecuteConsoleCommand`. Its first word must be `access-say`, `access-skill-text`, `cheat`, `clearcorpses`, `clearitems`, `goto`, `heal`, `help` or `spawnloc`, and after `cheat` comes one of
  `gold`, `killme`, `killmonster`, `level`, `monster`, `mspawn`, `sethealth`, `setmana`, `skillTestCleanup`, `skillpoints`, `spawn`, `spawngoldpiles`, `stat` or `waypoints`. **Never add one that switches something on
  and off or that the loader saves,** such as `freeze`, `god` or `savecheatitems`: it may write them into `d2rloader/config`, which the owner's games share.
- The answer `accepted` proves nothing: the loader takes lines that do nothing too, and what it writes to its console can't be read. Go by what the log says changed, and by `look`. The answer also says how long the call took, on which thread, and whether the loader is in debug mode and runs a mod.
- `create normal cst bag` makes an item by the SDK's `createItem`, in the first free place of the bag. The qualities are `normal`, `magic`, `rare` and `unique`, of which only the first was played, and the code is the game's own.
  It can't make one on the ground, for the one try ended the game; `console cheat spawn cst,num=1` can.
- After either, the log says what changed for 60 updates, a loading screen not counted: `[test] after 3 updates and 2 turns of the game: life 45/50 -> 20/50`. A turn is one of the game's own thread. `settle` waits for the end of it.
- A held key is let go when `run.py send` ends, so `hold`, what is to happen meanwhile and `release` belong in one `send`.
- `run.py send --loader` prints what the loader's own log gets meanwhile, after a bar. `run.py start --debug-mode` starts the loader with `-debug_mode`, which also loads the cheat settings it has saved.
- Both are refused when the loader says that it runs another mod than the test's, and while other players are near.

## Set-ups

`make <set-up>` changes the game and is answered when the mod's own readers show it. `status` can be asked for it afterwards: it has `level=<id> life=<percent> enemies=<n> loot=<n> dead=<0|1> skill-points=<n> gold=<n>`,
enemies and loot being those on screen, and `?` for what can't be read. The table says what each set-up does; the short of it is that a set-up makes the world before the act, never the act or its outcome.

| Set-up | What is made |
|---|---|
| `place <level> [x,y]` | a warp to a level, by id or name (`blood-moor`) |
| `clear` | monsters and items of the loaded rooms go, then a warp to the same spot |
| `monster <id> [groups] <way> <n> [still]` | a MonStats id on open ground `n` subtiles away |
| `item <code> ground` | an item within 5 subtiles |
| `item <code> [quality [unidentified]] bag` | an item in the bag |
| `bag full [code]` | the bag filled with a 1 by 1 item, `gcv` unless named |
| `bag empty` | the bag emptied, each item destroyed |
| `life <percent>` | the life left |
| `skill-points <n>` | that many more to spend |
| `gold <n>` | so much gold carried, 256 to 10000 |
| `character-level <n>` | the level, 2 to 99, with its points |
| `dead` | death |

The ways are `up`, `up-right`, `right`, `down-right`, `down`, `down-left`, `left` and `up-left`, as the arrows walk. `n` is in subtiles, while the mod speaks yards. A count is of groups, so a script never expects an
exact number of Fallen; a `brute1` comes alone. Of a group only the first stands still. Towns refuse `monster` and `clear`. `monster ... still` never shows
near 5229,6145 and 5234,6145 in the Blood Moor: something holds the ground there, [what isn't known](../live-bugs.md#in-play).

A set-up that doesn't show is given up after 50 turns of the game's thread and 120 updates, never after seconds, and its answer says what was read. All of them are refused outside test mode, with another mod
than the test's, with others in the game, as a guest and while dead. The table of them is `src/situation_command.cpp`, the waiting `src/situation_service.cpp`.
