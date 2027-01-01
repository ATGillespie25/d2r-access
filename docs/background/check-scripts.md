# Writing and playing a check script

A check script holds commands and what the mod should say to each, so that a routine check takes minutes and only what differed needs looking at.

```powershell
python -B tools/background_run/run.py check tools/background_run/scripts
python -B tools/background_run/run.py check tools/background_run/scripts tools/background_run/scripts/situations --saves
```

The first plays in the run that `run.py start` began, a folder's `.txt` files in the order of their names. The second starts and ends games itself, several at once in [test copies](pool.md#test-copies), and says first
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

It first says where it starts (`start title`, `start main menu` or `start play`) and which character it needs (`character <name>`). The commands are those of [the table of commands](driving.md), and one more:
`until <words of the status>` settles until the status has them all. Do not write `settle` after `do`, `press` or `type`: the runner sends it, and judges the step when the mod is at rest.

In a script that starts in play, `given <set-up>` stands before the first command and does a [set-up](set-ups.md#set-ups) before the first step, and `make <set-up>` does one as a step. A `given` waits for the game to
show it and for nothing that is said; after the last one the runner settles once, so that what they left being said is not judged. One that doesn't come about is `not run <script>: the situation did not
come about: line N, "given ...": <answer>`, never FAILED, and the exit code is 1. In a run you started yourself its set-ups go on top of what is there.

A line `fresh` before the first command asks for a game that no script has played in.

`repeat <n> <command>` sends a `do`, `press` or `make` that often, and `repeat <command> until <words of the status>` until the status has them, at most 100 times. Its expectations are of all the rounds together.
The mod can notice a death a few looks after the status has one enemy less, so the line for the last blow of a repeat may come in a later step: a script that checks something else after it
writes `allow <Dead|Killed Fallen>` above the first command.
`quick <do|press ...>, <do|press ...>, ...` sends two or more of these one right after the other, without the `settle` that comes between steps, for what only quick fingers show.

After a command stand its expectations:

- `interrupts <phrase>`, `queued <phrase>`: the whole phrase, spoken that way. `says <phrase>`: either way. Phrases must come in the order written.
- `each <phrase>`: said once for each time it is written, in any order.
- `allow <phrase>`: may also be said, any number of times. **Anything said that is neither expected nor allowed fails the step**, for doubled lines are a common fault of this mod. `allow <any>` switches that off.
- `log <text>`: some line of the mod's log contains it, spoken or not: `log command="OpenPanel" text="BankExpansionLayout"`.
- `never <text>`: nothing said in the step contains it. The log's other lines don't count, those of speech left unsaid among them.
- `answer <text>`: the command's answer contains it. Without this, `error`, `refused` and `not taken` fail the step, so `answer refused` tests a refusal.

`allow` and `never` written before the first command hold for every step. What varies is written `<n>` (a number), `<direction>` (up, down left and the others), `<any>` (a name, or anything) or `<Personal|Shared>` (one of
these). `<name:this|that>` is one of these and is kept, `<name:*>` keeps whatever came, as a name, and `<=name>` in a later step stands for what came.
All else is taken literally, capitals included.

**While a key is held** nothing settles. What is said is expected after the next `walked` or `quiet`, after the `release`, or after an `until`, which goes on through a fight that says nothing and is given up when the character dies or after 100 looks. `until owed=none` waits for a held attack to end; `enemies=0` may never come, since others wander in. Other commands may come between, such as a `do` with Shift down, and only their `answer` is judged.

**Waiting.** A step waits for the mod to settle. If a phrase or `log` line is still missing, it settles again for as long as the mod said something or opened or shut a window in the last round.
No step waits a number of seconds. A game that is starting or loading is waited for without limit; `run.py stop` ends such a wait, and the whole check.

**Where a script starts.** The runner gets there from the title (Space), from the main menu with the cursor on a character (Enter) and from a level with a window open (Escape). It knows no way from a level back to the main
menu to the title. Then, in a run of its own, it starts a new game; in yours, it says `not run` and why, and goes on with the next script.

**One game for many scripts.** With `--saves` each script gets a copy of its prepared character under a name of its own (the name with two letters after it; `roster.py`), which is put into the save folder of a loaded
game. The runner reads that name back as the prepared one, so scripts are written for `claudetest` whichever copy they get. Between scripts it saves and leaves by the game's menu and picks the next copy from the
list. What the scripts still share is [the process](pool.md#warm-copies). A script that starts at the title or says `fresh` gets a game of its own, which ends with it, and after a script that failed or a game that ended the
rest go on in a new one. So does a script that can't get to its start in a loaded game: the check says why, and that game's log is kept as `<script>-not-reached.log`. `--fresh` gives every script its own; on 2026-12-31 both ways gave the same results on ten scripts, 937 s together against 968 s for each alone.

**Characters.** A prepared character is a folder `%LOCALAPPDATA%\d2r-access-test\characters\<name>` with `<name>.d2s` and the files beside it (`--characters` names another place). It is copied into the test's mod for each
game the runner starts, and never written back. Save files are never committed. `claudefirst` holds
three, for the script that deletes one: copies of `claudetest` under the names claudefirst, claudesecond and claudethird, made with `roster.renamed`. Such a script also says `fresh`, since a game of the pool has two characters of its own. `--saves <folder or name>` takes that one for every script instead, here and in `run.py start`.

The scripts in `tools/background_run/scripts/situations` make their own situations on the character `claudetest`, those in `scripts/checks` play one thing each, and those in `scripts/objects` use a bed, chests and doors from every side. What to write next is in the [checks to write](checks-to-write.md). Each
run tells the time each script took, on the error output.

The scripts expect the prepared character as it was on 2026-12-30: a paladin of level 5 with Attack on Q and Prayer on E, two points in Sacrifice and one in Prayer, a corpse in the camp, and javelins, bolts and arrows in the inventory.

## Still wanted

- **A way from a level to the main menu** for check scripts, by the game menu's Save and Exit.
- **A test character kept ready,** with a level, points to spend and a mixed bag, so that no run starts by earning them.
