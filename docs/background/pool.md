# Where checks play, and who plays when

Checks play in copies of the game that all worktrees share.

## Test copies

`check --saves` plays in folders of its own, `D:\d2r-test\1` and so on, and leaves the owner's installation alone: it is only read. A copy has hard links to the game's large data files, 8 MB and more, and real
copies of the rest, 218 MB in half a second. The files of the owner's play, the logs, the loader's `state.json` and the dumps of the code are left out. A copy is made when it is missing and made anew when a file of the owner's game or
the build of the mod has changed. The code is `copies.py`.

- **A build is tested without installing it.** The mod comes from the newest folder under `C:\temp` that `build.ps1 -GameDir` staged into, or from the one that `--build <folder>` names; `--build installed` takes the one
  in the owner's game. The first line of the output says which it was and of what time. With several worktrees at work the newest may be another's, so name it when it matters.
- **A linked file is the owner's own file under a second name,** so nothing may write to it. The game doesn't, as far as seen. The guard compares size and time of the originals after each game and reports a difference as `CHANGED`.
  Deleting a copy removes only the names. `D:\d2r-test` can go at any time while no test runs; until then, the space of a data file that Steam replaces isn't free.
- **Scripts are shared out as copies get free** (`sharing.py`): the longest known one first, by the times of earlier checks in `times.json`. A script that needs a game of its own goes before those that share one.
  [How many games a check starts](#how-many-are-started-and-how-many-stay) depends on the work that waits.
- **A copy whose game doesn't start** tries once more, and is then left out by this check. The rest go on, and what nobody could play is `not run`.
- **A copy whose guard was ended,** as when a check is stopped while its games start, is put back by the next check that looks for a game, as `run.py restore` would, and then used. Nobody waits for it: until then it counts as a copy whose game is ending.
  If that fails, or the owner's game is running, the check says so and leaves the copy out, and `run.py restore` is for a person. The owner's installation is never put back by a check.
- **While the owner's Diablo runs, no test starts,** also not in the middle of a check. A game counts as the owner's by the path of its program: every one outside `D:\d2r-test`, and one that runs and whose path Windows won't tell. Every game in a test copy ends then, [warm](#warm-copies) or with a script of its own, and on the shared desktop too: at once, everything put back, and its script `not run`. A check that ends for this says which process it was and why.
- `--game <folder>` plays in an installation instead, one game at a time, when it is its turn [alone](#one-pool-of-games). `--desktop shared` plays in one test copy, each script in a game of its own.
- **A build that is still being written isn't taken.** `build.ps1` holds a file in the staging folder until it is through, and Windows removes that file however the build ends. A copy is also compared with its build once more after it is made.
  A build never fails because a test game runs: a copy has the mod's files as real copies.

Each copy has its own run, guard and `guard.log`, in `%LOCALAPPDATA%\d2r-access-test\copy-<n>`. The mod's log of each script is in `logs\<worktree>` beside them, as the last line of a check says. `run.py status` and `restore` are for all of them and the owner's installation at once.

## One pool of games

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
- **A loaded game with the right build is preferred,** but only between those whose turn it is anyway.
- **The build is handed in with the check:** the mod is copied as the check comes into line, so the staging folder can be built into again at once.
- **`--alone` is for measuring times.** The check waits in line like the others. When its turn comes nobody gets another game until it is through, and it starts once the last script beside it has ended and every loaded game is at
  rest. It uses one game for all its scripts. Whoever waits at its end gets a game before the next one that wants to be alone.
- **`--copies <n>`** only lowers what a check takes.
- **What ends with whom:** Windows lets go of a file that a process has locked when the process ends, however it ends, and so a check that was killed is out of the line and its game back in the pool. No time limit decides that somebody is dead.
- **`run.py status`** says who is in line and who plays where.

**Why it can't lock up:** whoever holds a game gives it back after one script and waits for nobody in the pool meanwhile, so every wait ends when a script ends.

No program runs for the pool. `%LOCALAPPDATA%\d2r-access-test\pool` has the table, a locked file for each check, and the builds handed in. Whoever wants something locks the table, removes those who have gone, looks, writes and lets go; that takes 1.5 ms.

**How many games there can be:** seven (`GAMES` in `pool.py`), limited by the graphics card's memory. Measured on 2026-12-31 on the owner's computer (32 GB on the card, 64 GB of memory) with all 19 scripts. The first number of a cell is the time with no game loaded before, the second with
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

## How many are started, and how many stay

The owner asked that the pool not bring all seven games up, but what the work needs, and more as work accumulates (2026-12-31). A game takes memory for as long as it stands, and a start is worth it only if it has something to do.

- **A check has one game for the asking** when it has work and none to play it in: none of its own is playing and no free one has its build.
- **Each further one has to be earned:** with it, every game would still have a start's worth of scripts, 40 s (`START_SECONDS`), by the times of earlier checks. Counted are what waits, what is left of the scripts that are being
  played, the games they are played in, and the free loaded ones with this build, which are used before any is started. It is looked at anew after every script, and each new check brings its own. A few short scripts load one game to three; a large check still loads all seven at once.
- **A script that needs a game of its own** still gets one started for it, which ends with it and so leaves nothing loaded.
- **The price** is that a small check can take longer than with a game for each script. A check that counted on a loaded game which goes to another, and has none, starts one at once.
- **When the last check leaves the line,** the loaded games beyond two (`KEEP_LOADED` in `pool.py`) are told to end, the longest unused first. The check says how many. Nothing is timed: an empty line decides it. Their guards put everything back, and until a game has gone its copy is nobody's.
- **Games that `run.py warm <n>` asked for stay,** however many, also when a check replaces one with a newer build. They count among the two. A failing script, or one that needs a game of its own in that copy, ends such a game as it ends any other.
- **A check that was killed** is noticed at the next use of the pool. If nobody else is in line then, as with `run.py status`, the games are trimmed there and then; if that use is a new check, it is the one to trim when it is through. With no next use, they stand until
  [what they end with](#warm-copies) ends.
- **Worktrees with an older version of these tools** trim nothing, and what their `warm` loads is not marked as asked for, so a newer one may end it.

## Warm copies

A game that a check starts stays loaded for the next script of whoever's turn it is, for a start takes half a minute, and [up to two stay](#how-many-are-started-and-how-many-stay) after the last check. `run.py warm` loads some before anybody asks (the owner's wish, 2026-12-31).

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
- **They end by themselves** when the owner starts Diablo, [as every test game does](#test-copies). `run.py start` counts as that too, for it plays in the owner's installation, and is refused while checks are under way.
- **They end with the last process that uses the pool:** the assistant that names itself in `CLAUDE_PID`, as Claude Code does, else the nearest process above the command that is no shell, such as a terminal window. For `warm`, `--with-pid <pid>` names another. `run.py stop --all` ends them all.
- **`run.py status`** says of each in one line whether it is ready, which build it has, how many scripts it has played and what it ends with. With loaded games alone the last line is `No other run.`
- **`warm` takes nothing from a check:** it is refused while one is under way, which has its games already.
- **What they cost:** about 3 GB of memory and 3 to 4 GB on the graphics card each, and a game at the main menu goes on drawing 60 times a second.

**What a script could still see of an earlier one.** Each script gets a character that this game never had: the game [follows its save folder](../engine-facts.md#characters-that-come-and-go), so a copy under a new name is put in and the one before
the last taken out. What the process holds stays, as between the scripts of one check, but for longer:

- The shared stash. The game reads its file once, so it can't be put back from outside. No script puts anything there; one that does should say `fresh`.
- The last order that was sent, and when by the game's clock. The same one at the same time in the next game [is left out](../engine-facts.md#an-order-that-is-left-out), so in test mode the mod gives an order of its own first: to walk to where
  the character stands. The log has it as `[test] the first order of this game`, and a `command 0x03` after it.
- The mod's settings and the lessons the tutorial has given. A script that changes a setting should say `fresh`.
- Explored places are kept by the character's name, so none is met again. Their files, the loader's backups and the mod's log grow until the game ends. `logs/<script>.log` has only what came in the check at hand.
- The owner's settings and the prepared character's are those of the moment the game was started, and the character's is of the moment the script begins.

How many scripts one game may play is not limited but by the names, 676 for one character. The most played so far is 34 in one game, through many checks (2026-12-31), at the same pace and with the same results. After 16 scripts its memory had gone from 2.7 to about 3.6 GB, so look at it again if a game
is to play hundreds.

**What it saves** (2026-12-31): one short script takes 8 to 10 s and not 41 s, and all 19 with seven games 57 s and not 1 min 20 s. Most of what is left is the 16 s that each script takes to leave the last level and enter the next, and the start of a game for the script that begins at the title.
