# Building and testing

## Build

You need Visual Studio 2022 or later (or its Build Tools) with the C++ desktop workload, including its CMake tools, FFmpeg on PATH (the build converts sounds with it), and the PluginSDK submodule (`git submodule update --init`). CMake and Ninja do not need to be on PATH.

```powershell
.\build.ps1
```

The script prints the game folder it chose and copies the plugin into its `d2rloader\plugins` folder. The folder comes from `-GameDir`, else the `D2R_GAME_DIR` environment variable, else Steam's libraries. Close the game first; the script stops if it is running from that folder.

To build without touching the install, stage into any other folder:

```powershell
.\build.ps1 -GameDir C:\temp\d2r-stage
```

`-Warm` also brings the [warm copies](#warm-copies) up on the build once it is done, while you run the unit tests. The next build without `-GameDir` goes back to the real game folder. Changing the folder rebuilds nearly everything, so give each worktree one stage
folder and keep it. `-Jobs 10` caps the compilers when several trees build at once.

## Run the tests

```powershell
.\test.ps1
.\test.ps1 -Filter quest-service
```

`test.ps1` runs what `build.ps1` last built, so build first. `-Filter` is a regular expression on test names. Both scripts take `-BuildDir` for a tree other than `build`.

## Test design

- The suites are standalone executables under `tests/` and do not need a running game.
- Each is declared in `CMakeLists.txt` with `d2r_test` and `add_test`. A test links only the sources it lists, so it can stub the rest; keep game access behind those seams and the policy testable.
- Each test has a 60-second limit. `quest-service-eclipse` waits out a real 10 seconds, so keep the limit well above that. `quest-service` has one test per scene; `-Filter quest-service` runs them all.
- **No test may open a window that can be seen or take the focus:** the owner works on the same machine. Windows of ours are off the screen with `WS_EX_NOACTIVATE`, and every program a Python
  file starts gets `CREATE_NO_WINDOW`, which a test checks. On 2026-12-30 the stand-in's console windows moved the owner's focus again and again.
- **A test that tries to take the focus runs on a [desktop of its own](engine-facts.md#a-desktop-of-its-own)** (`tests/background_front_tests.py`), and the program that tries refuses anywhere else. Such a desktop shows whether the game's own calls activate
  its window. It can't show who is in front, whom Windows chooses or refuses, or Alt+Tab: those are modelled there, and only the real game shows them.
- A passing suite shows the policy is right, not that a native read matches the live game or that a cue can be understood by ear. Those need a live check.

## Logs

The plugin logs to `<game>\d2rloader\logs\d2r-access.log`. The last session starts at the last line containing `d2r-access loaded.`.

## In the background

The game can run behind the other windows, silent, and be played by name while somebody else uses the computer. The owner asked for this on 2026-12-30, after a
live run had locked them out for an hour. A run may take as long as it needs: it gets no time limit, which would make a tester skip things (the owner).
`run.py start` starts the owner's game, and [check scripts](#check-scripts) play in [test copies](#test-copies) of it. Neither needs a yes of its own: the owner said on 2026-12-30 not to worry about
asking, and that they will say when they don't want it. The same goes for installing a build of ours, after a backup. If the owner's game is running, they are playing: leave it and try later.
**With `--desktop shared`, start a run only while the display is off,** which means that nobody is at the computer: that way isn't proven to keep the front. On its own desktop, the default, a run can start at any time.

Seen in the game on 2026-12-30: the title, the menus, entering a level, the scanner, and the stash with its lists. Everything was put back after each run.
[What the game does behind other windows](engine-facts.md#running-behind-other-windows).

Close the game, deploy a build with `.\build.ps1`, and then:

```powershell
python -B tools/background_run/run.py start --saves <folder with a test character's files> [--desktop shared]
python -B tools/background_run/run.py send settle "press space" settle "do keyboard-repeat"
python -B tools/background_run/run.py stop
```

`start`, and `check --saves` for each game, say in one line that the game is about to start. `stop` ends that run and the checks from this worktree; `stop --all` ends everybody's, and the [pool's](#one-pool-of-games) loaded games.

`send` exits with 1 if a command was not done. For each one it prints the name after `>`, what the mod said, and the answer after `=`:

```text
> press tab
[speech] interrupts: Multiplayer, button
= done
```

What stands between two names came after the first and before the second, also below the answer: a tooltip can come later. What the mod says once `send` has ended is printed first by the next one,
under `> still of <the last command>`. So no line is lost or printed twice. `--all` prints every line of the mod's log. The mod's log itself drops lines when flooded, and then says
`[test] the log could not keep up`. `send -` reads commands from the input. `--with-pid <pid>` at the start ends the run when that process ends, for an assistant that may not come back.

These are the commands. Every one is answered when it is over, and a test should send `settle` rather than wait.

| Command | What it does |
|---|---|
| `do <action>` | taps the key of an action of the mod, as in the loader's list of keys; `names` lists them |
| `press <key>` | a key of the game's own: space, enter, escape, tab, the arrows, 1 to 4, i, b, t, o, and where a text has the keys backspace, delete, home and end |
| `hold <action or key>`, `release <action or key>` | the same, for a key that [is held](#keys-that-are-held); shift, ctrl and alt can only be held |
| `walked <n>` | while a key is held: waits until the character stands `n` subtiles from where it stood, or has stood still for 90 updates; the answer says which |
| `quiet` | while a key is held: waits until the mod has said nothing for longer than a held arrow takes to step again |
| `type <text>` | [types a text](#typed-text) where a text has the keys |
| `settle` | waits until the mod has nothing under way, [is owed no answer](#what-settle-waits-for), has said nothing for 300 ms and has made 5 updates |
| `status` | playing, loading, in front, how much real input was left out, `owed=` with what `settle` would wait for or `none`, updates a second, the focus, the open windows |
| `look` | the level, the place, life, mana, points and gold of the player, the enemies, what lies on the ground and in the bag, and open ground 10 subtiles away |
| `console <line>` | sends a line to the loader's console, below |
| `create <quality> <code> bag` | makes an item, below |

### What settle waits for

It asks rather than waits it out. `TestDriver` knows what is under way (a set-up, a walk, a skill key, the pointer, a
load), and `owed_answers` asks each service that waits for the game in silence whether it still may say or do something:
a weapon swap, a refused equip, a sort and so on, one row each. A new wait of that kind needs a row, or its line comes
after `settle` and shows as `> still of <command>`. News that waits for calm has no row, or a settle in a fight would not
end; nor has what the mod brings up unasked after a while, as the tutorial's lessons.

A pretended line isn't waited out to its end: once all else is done for those 300 ms, it counts as said. The 300 ms are
for what the game says unasked, which nothing announces. A settle that does not end names what keeps it in the log,
`[test] settle still waits for equip`, and a script that fails there repeats the line.

**The game may be slow.** With the display switched off it makes [about 7 updates a second](engine-facts.md#about-7-updates-a-second) instead of 60. Test mode is built for both: a tap is let go
once every service has seen it, and the two clicks on a row go to the game in one update. The guard writes in `guard.log`, which `run.py status` prints for a run under way, when the display goes on or off
and when the pace doubles or halves, with the time since the last key or mouse. Outside test mode those two clicks are still some updates apart.

### Keys that are held

A held key exists for the test's game alone. Windows never hears of it: `GameWindow` keeps the list of the keys a test holds, and gives it to whoever asks there.

- **The mod** asks nobody else for keys, so a held arrow, W or skill key works as in play.
- **The game** asks Windows for Shift, Ctrl, Alt and the keys it polls. In test mode `ToldKeys` puts a function of ours in the place of the [one pointer](engine-facts.md#where-the-game-asks-for-keys) it does that through. It answers with the list,
  and with the real keyboard only while the player has come to the game's window. So a click with Ctrl sells and drops, one with Shift equips, and the mod presses the key around its own clicks the same way.
  If the pointer isn't found the log says so, and such a click is left out, `[test] left out`, as all of them were before.
- **It ends with the test.** All keys come up when the runner goes, however it goes, when the mod is unloaded, and with the game's process, which is the only place they were ever down.
- While a key is held nothing settles, so the runner sends no `settle`; `walked` and `quiet` wait instead. Put `hold` and `release` in one `send`.

### Typed text

`type Anna B_2` types as a keyboard does, letter after letter, with Shift for the capitals. Each letter goes to the game's own window as a key, the game makes the character of it itself, and `done` means
that it made them all; whether the box took them, the mod's echo says. The character is put right on the way, so the layout, the real Shift and Caps Lock change nothing.

- **Letters, digits, space, comma, `-` and `_`,** 200 at most. Without the slash and the grave accent no order to the game and no console can be typed.
- **Only where a text has the keys,** by the mod's own reading: a box that is being typed in or that the cursor is on, or the chat. It stops as soon as that is no longer so, and says after how many characters.
- **The chat only when alone.** With anybody else in the game, in the multiplayer window, the party and a trade nothing is typed.
- **No text is ever kept.** The log, the runner's output and its `seen.json` have `type 7 characters`. The mod's own echo of a plain box is in the log as always, and that of a password box is a count.

### Set-ups by the loader

For trying which situations the loader can make for a test. What each line does, and its traps, is in [engine facts](engine-facts.md#the-loaders-cheats). Check scripts can't use these commands: they say
what they want with [set-ups](#set-ups), not how it is done.

- `console <line>` goes to the loader's own `ExecuteConsoleCommand`. Its first word must be `access-say`, `cheat`, `clearcorpses`, `clearitems`, `goto`, `heal`, `help` or `spawnloc`, and after `cheat` comes one of
  `gold`, `killme`, `killmonster`, `level`, `monster`, `mspawn`, `sethealth`, `setmana`, `skillTestCleanup`, `skillpoints`, `spawn`, `spawngoldpiles`, `stat` or `waypoints`. **Never add one that switches something on
  and off or that the loader saves,** such as `freeze`, `god` or `savecheatitems`: it may write them into `d2rloader/config`, which the owner's games share.
- The answer `accepted` proves nothing: the loader takes lines that do nothing too, and what it writes to its console can't be read. Go by what the log says changed, and by `look`. The answer also says how long the call took, on which thread, and whether the loader is in debug mode and runs a mod.
- `create normal cst bag` makes an item by the SDK's `createItem`, in the first free place of the bag. The qualities are `normal`, `magic`, `rare` and `unique`, of which only the first was played, and the code is the game's own.
  It can't make one on the ground, for the one try ended the game; `console cheat spawn cst,num=1` can.
- After either, the log says what changed for 60 updates, a loading screen not counted: `[test] after 3 updates and 2 turns of the game: life 45/50 -> 20/50`. A turn is one of the game's own thread. `settle` waits for the end of it.
- A held key is let go when `run.py send` ends, so `hold`, what is to happen meanwhile and `release` belong in one `send`.
- `run.py send --loader` prints what the loader's own log gets meanwhile, after a bar. `run.py start --debug-mode` starts the loader with `-debug_mode`, which also loads the cheat settings it has saved.
- Both are refused when the loader says that it runs another mod than the test's, and while other players are near.

### Set-ups

`make <set-up>` changes the game and is answered when the mod's own readers show it. `status` can be asked for it afterwards: it has `level=<id> life=<percent> enemies=<n> loot=<n> dead=<0|1> skill-points=<n>`,
enemies and loot being those on screen, and `?` for what can't be read. The table says what each set-up does; the short of it is that a set-up makes the world before the act, never the act or its outcome.

| Set-up | What is made |
|---|---|
| `place <level> [x,y]` | a warp to a level, by id or name (`blood-moor`) |
| `clear` | monsters and items of the loaded rooms go, then a warp to the same spot |
| `monster <id> [groups] <way> <n> [still]` | a MonStats id on open ground `n` subtiles away |
| `item <code> ground` | an item within 5 subtiles |
| `item <code> [quality] bag` | an item in the bag |
| `bag full [code]` | the bag filled with a 1 by 1 item, `gcv` unless named |
| `life <percent>` | the life left |
| `skill-points <n>` | that many more to spend |
| `dead` | death |

The ways are `up`, `up-right`, `right`, `down-right`, `down`, `down-left`, `left` and `up-left`, as the arrows walk. `n` is in subtiles, while the mod speaks yards. A count is of groups, so a script never expects an
exact number of Fallen; a `brute1` comes alone. Of a group only the first stands still. Towns refuse `monster` and `clear`.

A set-up that doesn't show is given up after 50 turns of the game's thread and 120 updates, never after seconds, and its answer says what was read. All of them are refused outside test mode, with another mod
than the test's, with others in the game, as a guest and while dead. The table of them is `src/situation_command.cpp`, the waiting `src/situation_service.cpp`.

### Two ways to keep it away from the owner

`--desktop shared` puts the game behind the owner's windows. `--desktop own`, the default, puts it and the guard on [a desktop of its own](engine-facts.md#a-desktop-of-its-own) that is never shown and goes with the
run. It worked at the first try, 2026-12-30, with the display off. The table compares them; the short of it is that the second can't take the focus at all, and that nobody can look at it.

| | shared | own |
|---|---|---|
| The game takes the front | prevented; if it does, ended and the focus given back | impossible |
| Alt+Tab to the game | yes | no |
| The owner's pointer moved by the game | now and then | no, by the documentation |
| The game sees the owner's keys | not known | no, by the documentation |
| An error box of the game | comes before the owner | nobody sees it: the guard ends the run and logs its title |
| Works with the game | yes | yes |

Either way the guard ends a run that gets nowhere, with the reason in `guard.log`: the loader says that the graphics are up and there is no window, or that the title screen is open and the mod has had no update, or
neither has logged anything for a minute, which is the only wait, as nothing signals a game that hangs.

### Check scripts

A check script holds commands and what the mod should say to each, so that a routine check takes minutes and only what differed needs looking at.

```powershell
python -B tools/background_run/run.py check tools/background_run/scripts
python -B tools/background_run/run.py check tools/background_run/scripts tools/background_run/scripts/situations --saves
```

The first plays in the run that `run.py start` began, a folder's `.txt` files in the order of their names. The second starts and ends games itself, several at once in [test copies](#test-copies), and says first
which build of the mod it plays. It takes any number of scripts and folders, and what comes of a script is printed together once it is over, so the order varies.
It prints `passed <name>` for each that passed, and at the end the number of each outcome, the time, and the names of those that did not pass. For a failed one it gives the step, what was expected and what came:

```text
FAILED 03-stash: line 30, "press tab": more was said than expected
  expected: interrupts Belt
  came: interrupts Belt
  came, not expected: queued Key 1, Empty
```

What the mod tells as news, which nobody asked for, never fails a script that doesn't name it: a passed script prints it as `also told: ...`. The mod's log marks it (`[news] ... after <n> ms`). `never` still forbids it.

The exit code is 0 only if every script passed and everything was put back, 1 if one failed or was not run, and 2 if nothing could begin, as when the owner is playing.

A script is plain text, one command or expectation to a line. A line starting with `#` is a comment.

```text
start main menu
character claudetest

press enter
  interrupts Loading
  queued Rogue Encampment
  queued <any>, <direction>, <n>

until playing=1 loading=0
```

It first says where it starts (`start title`, `start main menu` or `start play`) and which character it needs (`character <name>`). The commands are those of the table above, and one more:
`until <words of the status>` settles until the status has them all. Do not write `settle` after `do`, `press` or `type`: the runner sends it, and judges the step when the mod is at rest.

In a script that starts in play, `given <set-up>` stands before the first command and does a [set-up](#set-ups) before the first step, and `make <set-up>` does one as a step. A `given` waits for the game to
show it and for nothing that is said; after the last one the runner settles once, so that what they left being said is not judged. One that doesn't come about is `not run <script>: the situation did not
come about: line N, "given ...": <answer>`, never FAILED, and the exit code is 1. In a run you started yourself its set-ups go on top of what is there.

A line `fresh` before the first command asks for a game that no script has played in.

`repeat <n> <command>` sends a `do`, `press` or `make` that often, and `repeat <command> until <words of the status>` until the status has them, at most 100 times. Its expectations are of all the rounds together.
`quick <do|press ...>, <do|press ...>, ...` sends two or more of these one right after the other, without the `settle` that comes between steps, for what only quick fingers show.

After a command stand its expectations:

- `interrupts <phrase>`, `queued <phrase>`: the whole phrase, spoken that way. `says <phrase>`: either way. Phrases must come in the order written.
- `each <phrase>`: said once for each time it is written, in any order.
- `allow <phrase>`: may also be said, any number of times. **Anything said that is neither expected nor allowed fails the step**, for doubled lines are a common fault of this mod. `allow <any>` switches that off.
- `log <text>`: some line of the mod's log contains it, spoken or not: `log command="OpenPanel" text="BankExpansionLayout"`.
- `never <text>`: nothing said in the step contains it. The log's other lines don't count, those of speech left unsaid among them.
- `answer <text>`: the command's answer contains it. Without this, `error`, `refused` and `not taken` fail the step, so `answer refused` tests a refusal.

`allow` and `never` written before the first command hold for every step. What varies is written `<n>` (a number), `<direction>` (up, down left and the others), `<any>` (a name, or anything) or `<Personal|Shared>` (one of
these). `<name:this|that>` is one of these and is kept, and `<=name>` in a later step stands for what came.
All else is taken literally, capitals included.

**While a key is held** nothing settles. What is said is expected after the next `walked` or `quiet`, or after the `release`. Other commands may come between, such as a `do` with Shift down, and only their `answer` is judged.

**Waiting.** A step waits for the mod to settle. If a phrase or `log` line is still missing, it settles again for as long as the mod said something or opened or shut a window in the last round.
No step waits a number of seconds. A game that is starting or loading is waited for without limit; `run.py stop` ends such a wait, and the whole check.

**Where a script starts.** The runner gets there from the title (Space), from the main menu with the cursor on a character (Enter) and from a level with a window open (Escape). It knows no way from a level back to the main
menu to the title. Then, in a run of its own, it starts a new game; in yours, it says `not run` and why, and goes on with the next script.

**One game for many scripts.** With `--saves` each script gets a copy of its prepared character under a name of its own (the name with two letters after it; `roster.py`), which is put into the save folder of a loaded
game. The runner reads that name back as the prepared one, so scripts are written for `claudetest` whichever copy they get. Between scripts it saves and leaves by the game's menu and picks the next copy from the
list. What the scripts still share is [the process](#warm-copies). A script that starts at the title or says `fresh` gets a game of its own, which ends with it, and after a script that failed or a game that ended the
rest go on in a new one. So does a script that can't get to its start in a loaded game: the check says why, and that game's log is kept as `<script>-not-reached.log`. `--fresh` gives every script its own; on 2026-12-31 both ways gave the same results on ten scripts, 937 s together against 968 s for each alone.

**Characters.** A prepared character is a folder `%LOCALAPPDATA%\d2r-access-test\characters\<name>` with `<name>.d2s` and the files beside it (`--characters` names another place). It is copied into the test's mod for each
game the runner starts, and never written back. Save files are never committed. `--saves <folder or name>` takes that one for every script instead, here and in `run.py start`.

The scripts in `tools/background_run/scripts/situations` make their own situations on the character `claudetest`, and those in `scripts/checks` play items of [the live checks](live-checks.md). Each
run tells the time each script took, on the error output.

The scripts expect the prepared character as it was on 2026-12-30: a paladin of level 5 with no skill on a key, a corpse in the camp, and javelins, bolts and arrows in the inventory.

### Measuring answers

`answer_times.py` says how long each key of a check waited for its words, from the logs in `logs`; `--table` puts each kind of key in one line. In test mode the mod logs for it when a key arrived, when a line went to the speech queue, each order the game handled with
its result, never its bytes, and each change the game shows, as `[measure] ... at=<ms> update=<n> turn=<n>`. Of each order of a walk it logs the cell, why it was given and where the game's own path ends, and where the character came to stand; `answer_times.py --walks` reads these for each act key. What the looks of a walk or a fight cost is there too, every 5 seconds: `[measure] look <part> n=<looks> mean=<ms> worst=<ms>`. The scripts in `scripts/measure` expect nothing and play the usual keys. Play them [alone](#one-pool-of-games):

```powershell
python -B tools/background_run/run.py check tools/background_run/scripts/measure --saves --alone
python -B tools/background_run/answer_times.py $env:LOCALAPPDATA/d2r-access-test/logs/<worktree>/02-bag.log
```

A log also holds the scripts played before it in the same game. What was found is in [answer times](answer-times.md).

### Test copies

`check --saves` plays in folders of its own, `D:\d2r-test\1` and so on, and leaves the owner's installation alone: it is only read. A copy has hard links to the game's large data files, 8 MB and more, and real
copies of the rest, 218 MB in half a second. The files of the owner's play, the logs, the loader's `state.json` and the dumps of the code are left out. A copy is made when it is missing and made anew when a file of the owner's game or
the build of the mod has changed. The code is `copies.py`.

- **A build is tested without installing it.** The mod comes from the newest folder under `C:\temp` that `build.ps1 -GameDir` staged into, or from the one that `--build <folder>` names; `--build installed` takes the one
  in the owner's game. The first line of the output says which it was and of what time. With several worktrees at work the newest may be another's, so name it when it matters.
- **A linked file is the owner's own file under a second name,** so nothing may write to it. The game doesn't, as far as seen. The guard compares size and time of the originals after each game and reports a difference as `CHANGED`.
  Deleting a copy removes only the names. `D:\d2r-test` can go at any time while no test runs; until then, the space of a data file that Steam replaces isn't free.
- **Scripts are shared out as copies get free** (`sharing.py`): the longest known one first, by the times of earlier checks in `times.json`. A script that needs a game of its own goes before those that share one,
  and a copy starts another game only if that is sooner than leaving the rest to the others.
- **A copy whose game doesn't start** tries once more, and is then left out by this check. One where an earlier run was not put back is left out by all until `run.py restore`. The rest go on, and what nobody could play is `not run`.
- **While the owner's Diablo runs, no test starts,** also not in the middle of a check. A game counts as the owner's by the path of its program: every one outside `D:\d2r-test`, and one whose path Windows won't tell.
- `--game <folder>` plays in an installation instead, one game at a time, when it is its turn [alone](#one-pool-of-games). `--desktop shared` plays in one test copy, each script in a game of its own.
- **A build that is still being written isn't taken.** `build.ps1` holds a file in the staging folder until it is through, and Windows removes that file however the build ends. A copy is also compared with its build once more after it is made.
  A build never fails because a test game runs: a copy has the mod's files as real copies.

Each copy has its own run, guard and `guard.log`, in `%LOCALAPPDATA%\d2r-access-test\copy-<n>`. The mod's log of each script is in `logs\<worktree>` beside them, as the last line of a check says. `run.py status` and `restore` are for all of them and the owner's installation at once.

### One pool of games

All checks, from whatever worktree, share the test copies, and the pool alone says who plays in how many (the owner, 2026-12-31). Ask for a check once, in one process, and leave it: it waits its turn and then
plays. There is no number to ask for, nothing to try again, and more shells win nothing.

```text
Waiting for a game: 2 checks ahead.
Waiting for a game: nobody ahead, the next free one is ours.
```

It prints such a line when the number changes. Under it are the rules, which `turns.py` holds and `pool.py` keeps on disk:

- **Everybody has one game before anybody has two,** and what is left over is shared evenly. This is looked at anew after every script, so a newcomer waits for one script at most, unless more callers wait than there
  are games; then they take turns, whoever has waited longest first.
- **A caller is a worktree,** known by the folder the tool itself lies in. All checks from there count as one.
- **A game is held for one script.** Scripts share a loaded game by each getting it anew, so nothing is kept for a whole check.
- **A loaded game with the right build is preferred,** but only between those whose turn it is anyway. A check starts one more game only if that is sooner than leaving the rest to those it has.
- **The build is handed in with the check:** the mod is copied as the check comes into line, so the staging folder can be built into again at once.
- **`--alone` is for measuring times.** The check waits in line like the others. When its turn comes nobody gets another game until it is through, and it starts once the last script beside it has ended and every loaded game is at
  rest. It uses one game for all its scripts. Whoever waits at its end gets a game before the next one that wants to be alone.
- **`--copies <n>`** only lowers what a check takes.
- **What ends with whom:** Windows lets go of a file that a process has locked when the process ends, however it ends, and so a check that was killed is out of the line and its game back in the pool. No time limit decides that somebody is dead.
- **`run.py status`** says who is in line and who plays where.

**Why it can't lock up:** whoever holds a game gives it back after one script and waits for nobody in the pool meanwhile, so every wait ends when a script ends.

No program runs for the pool. `%LOCALAPPDATA%\d2r-access-test\pool` has the table, a locked file for each check, and the builds handed in. Whoever wants something locks the table, removes those who have gone, looks, writes and lets go; that takes 1.5 ms.

**How many games there are:** seven (`GAMES` in `pool.py`), limited by the graphics card's memory. Measured on 2026-12-31 on the owner's computer (32 GB on the card, 64 GB of memory) with all 19 scripts. The first number of a cell is the time with no game loaded before, the second with
all loaded. "Spilled" is what Windows had moved from the card to main memory, on top of the 0.1 GB that each game has there anyway.

| Games | Time | On the card, all programs | Spilled | Updates a second |
|---|---|---|---|---|
| 4 | 2 min 1 s, 1 min 27 s | 18 GB | not measured | 56 to 59 |
| 6 | 1 min 25 s, 1 min 3 s | 26 GB | not measured | 56 to 59 |
| 7 | 1 min 20 s, 57 s | 30 GB | nothing | 56 to 59 |
| 8 | 1 min 12 s to 1 min 33 s, 48 s to 1 min 13 s | 31 GB | up to 2.7 GB | 55 to 59 |

Seven were measured at half the resolution scale, four and six at the full one, eight at both. Eight keep the pace too and pass the same scripts, but they leave about 1.5 GB of the card to the owner's programs, and Windows then moves things about. Processor (about 45 % with eight) and main memory (16 GB free with eight, 25 with seven) are no limit.
The games are made cheap for this in the copies' `Settings.json` (`GAME_SETTINGS` in `session.py`): a window of 1280x720 and the lowest graphics take a game on the card from about 7 GB to 4, or 3 at the main menu. Half the resolution scale
saves 0.2 GB of that. A window of 800x600 saves more, but scripts can't start a character in it.

### Warm copies

Every game that a check starts stays loaded for the next script of whoever's turn it is, for a start takes half a minute. `run.py warm` loads some before anybody asks (the owner's wish, 2026-12-31).

```powershell
.\build.ps1 -GameDir C:\temp\d2r-stage -Warm; .\test.ps1
python -B tools/background_run/run.py warm 2 --build C:\temp\d2r-stage
python -B tools/background_run/run.py check tools/background_run/scripts --saves --build C:\temp\d2r-stage
```

The first line and the second do the same for the copies. `warm` returns after a few seconds, while the games still load for about half a minute, and a check may be asked for at once. Each game waits at the main menu, for from there a script begins soonest.
Its guard brings it back there whenever it is given back. The code is `warm.py`.

- **They belong to the pool,** not to who started them, and stay whatever build they hold. A check whose turn it is and that finds none with its build takes, in this order: one with an older build of its own folder, which is of use to nobody; a copy with no
  game; the one that was not used for longest among those nobody in line wants.
- **A script that needs a game of its own** goes to a copy without a loaded one if it can. That game ends with the script, and so does one in which a script failed.
- **They end by themselves** when the owner starts Diablo, at once and without being asked, also from under a script, which is then `not run`. `run.py start` counts as that too, for it plays in the owner's installation, and is refused while checks are under way.
- **They end with the last process that uses the pool:** the assistant that names itself in `CLAUDE_PID`, as Claude Code does, else the nearest process above the command that is no shell, such as a terminal window. For `warm`, `--with-pid <pid>` names another. `run.py stop --all` ends them all.
- **`run.py status`** says of each in one line whether it is ready, which build it has, how many scripts it has played and what it ends with. With loaded games alone the last line is `No other run.`
- **`warm` takes nothing from a check:** it is refused while one is under way, whose games stay loaded anyway.
- **What they cost:** about 3 GB of memory and 3 to 4 GB on the graphics card each, and a game at the main menu goes on drawing 60 times a second.

**What a script could still see of an earlier one.** Each script gets a character that this game never had: the game [follows its save folder](engine-facts.md#characters-that-come-and-go), so a copy under a new name is put in and the one before
the last taken out. What the process holds stays, as between the scripts of one check, but for longer:

- The shared stash. The game reads its file once, so it can't be put back from outside. No script puts anything there; one that does should say `fresh`.
- The mod's settings and the lessons the tutorial has given. A script that changes a setting should say `fresh`.
- Explored places are kept by the character's name, so none is met again. Their files, the loader's backups and the mod's log grow until the game ends. `logs/<script>.log` has only what came in the check at hand.
- The owner's settings and the prepared character's are those of the moment the game was started, and the character's is of the moment the script begins.

How many scripts one game may play is not limited but by the names, 676 for one character. The most played so far is 34 in one game, through many checks (2026-12-31), at the same pace and with the same results. After 16 scripts its memory had gone from 2.7 to about 3.6 GB, so look at it again if a game
is to play hundreds.

**What it saves** (2026-12-31): one short script takes 8 to 10 s and not 41 s, and all 19 with seven games 57 s and not 1 min 20 s. Most of what is left is the 16 s that each script takes to leave the last level and enter the next, and the start of a game for the script that begins at the title.

### What it keeps its hands off

- **No real click, wheel or key is ever sent**, by any route. What the mod would do with one goes to the game's window alone or is left out, and the log then says
  `[test] left out`. The real pointer may move now and then: the game does that itself, and it doesn't bother the owner. A real click outside the game's window must never happen (the owner).
- **Menus are clicked through the game's own mouse events**, which the mod already used for controls outside a small window. Shift, Ctrl and Alt are down [for the test's game alone](#keys-that-are-held).
- **It doesn't take the front.** The game is started without being activated, and the guard keeps [the right to come to the front](engine-facts.md#who-may-take-the-front) from it. In the game, test mode refuses every
  activation while another program is in front, and marks the window so that Windows doesn't choose it when another closes. The log says what was refused.
- **If it is in front all the same,** and not by the owner's Alt+Tab, the guard ends it at once without asking, gives the front to the window that had it, and says in `guard.log` how that went. Commands under way
  fail, and `check` starts no other game. The guard looks a hundred times a second at which window is in front and whether Alt, Tab and Shift are down, and at no other key. How long ago somebody typed doesn't count.
- **Alt+Tab to the game is fine;** its keys are then the player's. In the few seconds until it makes its first update it may need a second try. Only Alt+Tab counts: a game brought to the front with the mouse or from the taskbar is ended,
  and so is one that gets the front back after another window came up over it.
- **It doesn't keep the pointer.** A game that confines the pointer to its window while behind is closed.
- **Nothing is spoken.** PRISM isn't loaded. Phrases still take their turn and about their time, and the log's `[speech]` lines say what a player would have got.
- **The real keyboard and pad don't play.** The mod sees only the keys a test holds down, and the game sees no pad once `PadFilter` has its slot, which the log says with `[pad]`. What the game asks for keys it is told by us.
- **Nothing reaches other players.** While the multiplayer window, the party, a trade or the chat is open, only Escape is pressed; the chat of a player who is alone in the game may be written in. With the game's focus or the mod's cursor on the button that opens the first, keys and
  actions that move or read work, so that the cursor can leave it, and all others are refused.
- **A typed text is not logged.** Nor is a line that is no command, or sent back, so nothing typed in the wrong place ends up in a log.
- **Some keys can't be pressed at all:** F4, which with Alt would end the game, the slash and the grave accent, and P and M, the party and its messages.

### What it makes and puts back

A process of its own, the guard, does all that changes something and undoes it, also when the runner or its terminal is gone. It writes each thing down before doing it, in
`%LOCALAPPDATA%\d2r-access-test`, and says what it did in `guard.log` there. If the guard itself is ended, `run.py restore` does the rest.

- A `-mod` folder, `d2ra-test`, or `d2ra-test-<n>` in a test copy, with its own characters and shared stash. The mod reads characters from there too. The game's `Settings.json` and the mod's `settings.txt` are copied in, and only the copies are written.
  VSync is switched off in the first copy, against [the slow pace](engine-facts.md#about-7-updates-a-second), and the frame cap set to 60, the pace of play. The window and the graphics are [the smallest that work](#one-pool-of-games). All 18 scripts took 6 min 51 s with it, one game at a time, and 26 min 22 s before (2026-12-31).
- A folder `d2r-access\test` beside the mod's own files, for the settings, explored maps and tutorial of the test.
- The loader's backups of the test's characters, which it puts in the owner's save folder under `D2RLoader Backups\<the mod folder's name>`: removed only if they weren't there before.
- The folders `mods` and `D2RLoader Backups` in the owner's save folder, if they weren't there. Runs at the same time share them, so `shared.json` says who still needs them, and the last run removes them.
- The game's sound is muted for the run. Windows remembers a mute when a program ends, so the guard gives it back after the end.
  So never run `run.py start` or `check` under a time limit of the shell: on 2026-12-31 one killed the runner and the guard in the middle, and the game stayed
  muted for the owner. Then move `%LOCALAPPDATA%\d2r-access-test\run.json` aside, start a run and stop it, and look for "unmuted the game" in `guard.log`.
  To break off a check, use `run.py stop`, which ends the checks from this worktree and leaves the others alone. A check that is killed gives its game back to the pool; one that was started for a single script ends.

At the end the owner's saves, the mod's data and the loader's settings are compared with copies made before. A difference is reported, and the copies stay in `before`; nothing is
overwritten. A run doesn't start if the owner's game is running, if one of its folders is there already, or if the installed build has no test mode.

### How it is switched on

The runner sets the variable `D2R_ACCESS_TEST` for the game it starts, to the mod's folder and 32 random hex digits. Without it the mod opens nothing and behaves as for
every player. The digits name the pipe, `d2r-access-test-<digits>`, which takes one client, and only the user the game runs as: other users, sandboxed programs and anyone over the network are
refused. If the pipe can't be made, the mod doesn't load. [How it hangs together in the code](architecture.md#the-one-way-to-the-players-keys-pointer-and-window).

### Still wanted

- **A way from a level to the main menu** for check scripts, by the game menu's Save and Exit.
- **A test character kept ready,** with a level, points to spend and a mixed bag, so that no run starts by earning them.
- **The mod's keys themselves.** `do` starts where the loader calls the mod, so it proves nothing about the way from the keyboard to there. The lost letters of 2026-12-30 were on that way.

## Live check

The game's text language is English, and the player uses NVDA and hears with one ear.

1. Build into the real game folder with the game closed.
2. Write each step as an input followed by the speech or cue expected. Never ask the player to look at the screen.
3. Do not rely on stereo position: anything left and right panning conveys must also be clear in one ear, through speech or a difference in the sound itself.
4. Confirm the result in the log, and ask the player what they heard. A log line shows that speech or audio was submitted, not that it was audible or useful.
