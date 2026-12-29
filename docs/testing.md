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

The next build without `-GameDir` goes back to the real game folder. Changing the folder rebuilds nearly everything, so give each worktree one stage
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
- A passing suite shows the policy is right, not that a native read matches the live game or that a cue can be understood by ear. Those need a live check.

## Logs

The plugin logs to `<game>\d2rloader\logs\d2r-access.log`. The last session starts at the last line containing `d2r-access loaded.`.

## Live check

The game's text language is English, and the player uses NVDA and hears with one ear.

1. Build into the real game folder with the game closed.
2. Write each step as an input followed by the speech or cue expected. Never ask the player to look at the screen.
3. Do not rely on stereo position: anything left and right panning conveys must also be clear in one ear, through speech or a difference in the sound itself.
4. Confirm the result in the log, and ask the player what they heard. A log line shows that speech or audio was submitted, not that it was audible or useful.
