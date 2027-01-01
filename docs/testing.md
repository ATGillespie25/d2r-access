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

`-Warm` also brings the [warm copies](background/pool.md#warm-copies) up on the build once it is done, while you run the unit tests. The next build without `-GameDir` goes back to the real game folder. Changing the folder rebuilds nearly everything, so give each worktree one stage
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
- Each test has a 60-second limit. `quest-service` has one test per scene; `-Filter quest-service` runs them all.
- **No test may open a window that can be seen or take the focus:** the owner works on the same machine. Windows of ours are off the screen with `WS_EX_NOACTIVATE`, and every program a Python
  file starts gets `CREATE_NO_WINDOW`, which a test checks. On 2026-12-30 the stand-in's console windows moved the owner's focus again and again.
- **A test that tries to take the focus runs on a [desktop of its own](engine-facts.md#a-desktop-of-its-own)** (`tests/background_front_tests.py`), and the program that tries refuses anywhere else. Such a desktop shows whether the game's own calls activate
  its window. It can't show who is in front, whom Windows chooses or refuses, or Alt+Tab: those are modelled there, and only the real game shows them.
- A passing suite shows the policy is right, not that a native read matches the live game or that a cue can be understood by ear. The first is for a [check script](background/check-scripts.md), the second for a live check.

## Logs

The plugin logs to `<game>\d2rloader\logs\d2r-access.log`. The last session starts at the last line containing `d2r-access loaded.`.

`[pace] 57.6 updates a second, longest gap 78 ms, in a new area (area 1)` tells how fast the game went: over the first five seconds of the session and of each area, and whenever it goes twice or half as fast as the line before said. At
about 7 a second the display is off or the computer overloaded, and answers come later. A test's log also has a `[pump] ... ticks in` line every five seconds, which the runner reads.

## In the background

The game can run behind the other windows, silent, and be played by name while somebody else uses the computer; `tools/background_run/run.py` does it. The owner asked for this on 2026-12-30, after a
live run had locked them out for an hour. A run may take as long as it needs: it gets no time limit, which would make a tester skip things (the owner).
`run.py start` starts the owner's game, and [check scripts](background/check-scripts.md) play in [test copies](background/pool.md#test-copies) of it. Neither needs a yes of its own: the owner said on 2026-12-30 not to worry about
asking, and that they will say when they don't want it. The same goes for installing a build of ours, after a backup. If the owner's game is running, they are playing: leave it and try later.
**With `--desktop shared`, start a run only while the display is off,** which means that nobody is at the computer: that way isn't proven to keep the front. On its own desktop, the default, a run can start at any time.

Whatever runs, **no real click, wheel or key is ever sent**, and **never run `run.py start` or `check` under a time limit of the shell**: one killed the guard, and the owner's game stayed muted. [What a run keeps its hands off, and what it puts back](background/safety.md).

One command plays all check scripts, in test copies, on the newest staged build:

```powershell
python -B tools/background_run/run.py check tools/background_run/scripts tools/background_run/scripts/situations tools/background_run/scripts/checks tools/background_run/scripts/objects --saves
```

More, one page for each question: [driving the game](background/driving.md), [making a situation](background/set-ups.md), [writing a check script](background/check-scripts.md), [the pool of games](background/pool.md), [staying away from the owner](background/safety.md).

## Live check

Only for what is likely to need more work and can't be settled without the owner. Nothing is put on the [list](live-checks.md) because it is new, mended or unheard; what a script could prove goes to the [checks to write](background/checks-to-write.md).

The game's text language is English, and the player uses NVDA and hears with one ear.

1. Build into the real game folder with the game closed.
2. Say what to do and what would be wrong, in a sentence or two. Never ask the player to look at the screen.
3. Do not rely on stereo position: anything left and right panning conveys must also be clear in one ear, through speech or a difference in the sound itself.
4. Confirm the result in the log, and ask the player what they heard. A log line shows that speech or audio was submitted, not that it was audible or useful.
