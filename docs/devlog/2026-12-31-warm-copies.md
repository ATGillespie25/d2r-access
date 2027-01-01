# Games that stay loaded between checks

2026-12-31. The owner, on a check that begins with loading games: not only is that the job, "we could even preload one or two to never have to pay the loading time". What follows was decided while building it, not by the owner.
How it works is in [the pool of games](../background/pool.md#warm-copies).

- **A warm copy is a run like any other,** with the same guard, records and way of ending. So whatever is killed, the same things put everything back, and `stop`, `status` and `restore` needed no second way.
- **The guard brings the game to the main menu,** not a process that would have to be watched too, and not the check, which would make the listener wait for it at the end.
- **Each script brings its character along.** The first idea was a game loaded with a stock of characters. Then we found that the game [follows its save folder](../engine-facts.md#characters-that-come-and-go), so there is no stock to run out, and a check may ask for any prepared
  character. Two at a time, because the list doesn't take more rows than it opened with.
- **The last to ask wins.** Warm copies are a comfort, so they give way: to the owner at once, to another session's check when it finds no free copy. Turned down: refusing the other check, and copies for each session, which cost 3 GB each.
- **They end with the assistant or the terminal.** A shell of a tool ends with the command. Claude Code names its own process in `CLAUDE_PID`; without that, the nearest process above that is no shell is taken. Parents alone were not enough: a script started by Git Bash has lost the way up. If neither
  tells, `warm` refuses and asks for `--with-pid`, rather than leave games that nobody ends.
- **The build script holds a file while it builds,** rather than the runner waiting for a build to look finished, which would be a guess about time.
- **A game that is ending is nobody's.** In the first try the warm copies ended because "the owner has started Diablo". It was a test game beside them on its way out: for some 100 ms Windows still lists it and no longer says its path, and what has no path counts as the owner's. Such a process has its exit code already,
  so that is asked now. The same could have stopped a check without warm copies.

## Seen only with stand-in games

Checks with warm copies, and a build that changed nothing beside them, were seen with the real game. These have only the tests of `warm_copies_tests.py`: replacing a warm copy after a new build, two sessions with different builds, the end for the owner's Diablo and with the assistant, and a killed runner or guard.

## What would change our minds

- A script that passes in a new game and fails in a warm one, or the other way round.
- The owner noticing the games at rest. They draw 60 times a second for nobody.
