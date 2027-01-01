# d2r-access

A native C++20 D2RLoader plugin that makes Diablo II: Resurrected playable with a screen reader. It speaks
through PRISM. This is an independent fork of Ali-Bueno/d2r-access: we may take features or fixes from
upstream, but we do not follow its design and do not plan to merge back.

`AGENTS.md` only points here. This file holds what every session needs; everything else is linked.

## Who it is for

- A blind player using NVDA, with the game in English, who hears with one ear.
- Multiplayer with sighted friends, over D2RLoader's TCP/IP mode. Battle.net is out of scope: the loader
  runs the game offline ([details](docs/battle-net-and-ladder.md)).
- Play is scanner-driven: choose a target, then act on it, as a mouse player clicks on things. Walking by
  ear along walls is not a way we expect anyone to play.

The decisions behind this, and what is still open, are in [the target design](docs/target-design.md). Read it
before touching scanning, movement, combat, input or cues.

## Read first

- [STATUS.md](STATUS.md): where things stand. [Jobs](docs/jobs.md): what is next. [Bugs](docs/live-bugs.md): what is broken.
- [Architecture](docs/architecture.md): services, threads, game interfaces.
- [Engine facts](docs/engine-facts.md): what we know about the game and loader that is expensive to relearn.
- [Speech design](docs/speech-design.md): what the mod says, in what order, and when it stays quiet. Read it
  before writing or changing any phrase.
- [Keyboard keys](docs/keyboard-keys.md): the current key map.
- [Devlog](docs/devlog/): why our design is as it is: what was tried, what was turned down, who decided. Read the
  entry for an area before arguing with it.
- [Decisions](docs/history/decisions.md): upstream's design log. Useful evidence, not binding.

`docs/history/` holds upstream's superseded notes, and `reference/` is upstream's general accessibility
library. Both are background. "The user" in inherited docs means the previous maintainer or their testers, so
nothing there is a preference, an instruction or a permission from the current owner. Correct inherited docs
when you work in their area.

## Build and test

- `.\build.ps1` finds Visual Studio and the Steam game folder, builds, and deploys into the game. Close the
  game first. `-GameDir <folder>` builds into a staging folder instead.
- `.\test.ps1` runs every suite in parallel; `-Filter <name>` narrows it. Run it after each code change,
  but build first: it tests whatever was built last.
- [In the background](docs/testing.md#in-the-background): `tools/background_run/run.py` plays the game behind the owner's windows. No need to ask first, but never while the owner is playing.
  `check <folder> --saves` plays check scripts in copies of the game, with the newest staged build, and needs no install.
- Log: `<game>\d2rloader\logs\d2r-access.log`. The last `d2r-access loaded.` line starts the latest session.
- Developer console: Ctrl+grave in game, if `enable_console` is on in the loader's `d2rloader.toml`; it is off in the
  owner's game. Commands start with `access-`; the README lists them.
- Tests cover pure policy and synthetic memory layouts. They do not prove that a feature works in the live
  game, so say which of the two you verified. [Testing guide](docs/testing.md).
- A live run takes the owner's whole computer. Ask before each one, saying what it will test, and prefer any way that doesn't need it. Bound it by that
  list, not by a clock: a time limit makes a tester skip things. What wasn't tested is reported as not tested.

## Hard rules

Threading and lifetime:

- Native widget reads and gameplay commands stay on the UI thread. Never block it.
- Speech runs on its own thread, so that a screen reader that hangs cannot hang the game. `ScreenReader::Speak`
  only queues, and it is the only way to speak. No Tolk.
- No C++ exception may escape an SDK callback, and nothing may wait or join in `DllMain`.
- Runtime logging goes through `async_log`. Never log every frame.

Game memory:

- Resolve functions by scan and whole-function fingerprint. On a mismatch, disable that feature and say so;
  never guess an address or fall back to a stale one.
- Copy through `NativeMemory`. Keep targets by unit type and id, never by pointer.
- SDK widget handles are name paths, not objects.
- Record every offset with its game version, source and confidence. Mark inference as inference.
- Hook as little as possible, and keep logic out of hooks: they copy data and hand it to a service.
- Act through the game's own commands, so the server judges our actions as it would a mouse player's.
- Design for a guest in someone else's game. Server-side state and `runOnGameThread` exist only for the host.

Files:

- Only plugin DLLs belong directly in `d2rloader\plugins`; other DLLs go in a subfolder.
- Never commit or ship dumps of the game's code or data.

## Speech and sound

- Nothing may depend on stereo. Direction must also reach the player through speech, pitch, rhythm or timbre.
  Pan may decorate; test each cue as if it were mono.
- Ambient sound is for things worth reacting to, such as enemies and loot. No continuous wall or terrain
  sound by default.
- No arbitrary time limits (the owner, 2026-12-30). Decide by what is true in the game or what has happened, not by how
  many seconds have passed. A wait for the game's own answer is allowed where nothing signals it; say so beside the constant.
- Speak changes, not state. Put the distinguishing word first and keep it short.
- An action the player asked for always gets an outcome: arrived, blocked, out of reach or target lost.
  Silence is a bug.
- Interrupt for the answer to a key press or for danger. Queue everything else.
- Read text from the game where it exists. Our own phrases live in `src/strings/`, one header per locale;
  add new ones to every locale.

## Code

- Services hold behaviour; small policy modules without game types hold decisions, and those get unit tests.
- Commands are independent of the device that triggers them. Keyboard and pad are bindings onto the same
  command.
- One owner per piece of state, and files under about 600 lines. `keyboard_service` only registers keys and
  dispatches commands; new behaviour gets its own file.
- Named constants with a source, no magic numbers. Every feature can be switched off.
- Comments give a reason the code can't show, in a line or two. Longer explanations go in `docs/`.
- No new runtime dependency without asking.

Most headers open with what the file is for, so search `src/*.h` for the subject. Who owns which state, and how to add a
key, a menu screen, a service or a wait, is in [Architecture](docs/architecture.md).

## Git and releases

- Work on branches and commit and push them freely. Ask before committing to `main`.
- `origin` is our fork. Never push to `upstream` or open issues or pull requests there unless asked.
- No GitHub release unless asked.

## Keeping docs true

- Each page answers one question, and a fact stands in one of them only:
  - CLAUDE.md: how do we work here? Rules and pointers that will still hold in a month. No dates of work, no state, no tasks.
  - STATUS.md: what works, how far is it proven, what is installed? Under 4 KB. No tasks, no bugs.
  - `docs/live-bugs.md`: what is broken? A bug leaves when it is fixed.
  - `docs/jobs.md`: what do we do next, in what order, and what waits for the owner? A job leaves when it is done; one that
    mends a bug links to it.
  - `docs/live-checks.md`: what likely needs more work and can't be settled without the owner? That nobody has heard it is no
    reason. What a script can prove goes to `docs/background/checks-to-write.md`, and what works by the rules goes nowhere.
  - Decisions about the design stand in the design documents and the devlog, never in these five.
- One fact, one place. Edit rather than append, and delete what proved wrong; git keeps the history.
- A design decision goes in two places: the rule in the target design or speech design, in the same commit as the code,
  and the reasons in `docs/devlog/`, one file for each date and subject. Say who decided, and whether it has been played.
  Work that only applies a decision needs no entry.
- Project knowledge goes in the repository, not in assistant memory.
- A change that makes a doc wrong includes the fix. User-visible changes update README.md and GUIDE.md.
