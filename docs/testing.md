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

## Wanted: testing without taking over the machine

Asked for by the owner, 2026-12-30. The second run that day locked them out of their computer for an hour, and they asked us to do our best to avoid
that. Until this is built, a live run tests a few named things and needs its own yes. It gets no time limit, which would make a tester skip things
(the owner). Once testing runs in the background, it can take as long as it needs. Today a live run needs the whole computer: the game must have the focus, real keys are
sent to it, and the owner can't use anything else meanwhile. Wanted instead: a way to send key presses into the game's window alone, and to get
what the mod says as a stream of text.

What we know from the code:

- **Speech is the easy half.** Everything goes through `ScreenReader::Speak`, and spoken lines are already in the log. Missing are a stream made
  for reading, and a way to leave the screen reader out, so that a test doesn't talk over the owner.
- **Posting key messages to the window isn't enough.** The mod also asks Windows directly which keys are down (`GetAsyncKeyState` in
  `keyboard_service`, `key_watch`, `menu_keys`, `input_direction`), and that answer is for the whole machine. Those reads need one shared
  source that a test can feed.
- **Our menu clicks move the real pointer** (`SendInput` in `menu_mouse`), so they would still disturb whoever is using the machine.
- **`NativePointer::Select` never asks whether the game is in front.** With stat points unspent, opening the character screen
  (`OfferPoints`, `character_stats_reader`) can move the pointer while the player is in another window. Read in the code, not seen. It should refuse.

A cleaner way in for most tests: run the mod's commands by name, with no key at all. Commands are meant to be independent of the device
that triggers them, and the loader lets us register console commands (`access-route` already does what Ctrl+E does). Fake keys would then
be needed only to test the keys, typing and the game's own menus. That part can't be skipped: the lost letters of 2026-12-30 were there.

It should be quick as well. In the first 37 minutes of the live run of 2026-12-30, 44% of the time was silences of over 5 seconds in the
mod's log. Many were probably the assistant deciding on its next step, though quiet walking counts too. What should shorten a run:

- **A script for what is already known.** Keys, then the lines expected, checked against the log in one go. An assistant is only needed
  for what fails and for what is new.
- **A test character kept ready,** with a level, points to spend and a mixed bag, so that no run starts by earning them. Its save is put
  in place for the run and taken out afterwards.

An experiment settled the main question the same day: [the game runs and takes keys behind other windows](engine-facts.md#running-behind-other-windows). The way chosen
is a test mode inside the mod: commands by name over a pipe that only this user can open, `[speech]` lines from the log, no screen reader, and a `-mod` folder for the
test character. In test mode neither the mod nor the game may move the real pointer. A second Windows session is out, since only one is active at a time. A
hidden desktop and a virtual machine stay in reserve.

It must be off by default and reachable only from this computer, and text typed into a password box must never appear in the stream.

## Live check

The game's text language is English, and the player uses NVDA and hears with one ear.

1. Build into the real game folder with the game closed.
2. Write each step as an input followed by the speech or cue expected. Never ask the player to look at the screen.
3. Do not rely on stereo position: anything left and right panning conveys must also be clear in one ear, through speech or a difference in the sound itself.
4. Confirm the result in the log, and ask the player what they heard. A log line shows that speech or audio was submitted, not that it was audible or useful.
