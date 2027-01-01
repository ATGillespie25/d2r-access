# Driving the game in the background

How a run is started, what is sent to it and what comes back. [When it may be used](../testing.md#in-the-background), and [what it never touches](safety.md#what-it-keeps-its-hands-off).

Seen in the game on 2026-12-30: the title, the menus, entering a level, the scanner, and the stash with its lists. Everything was put back after each run.
[What the game does behind other windows](../engine-facts.md#running-behind-other-windows).

Close the game, deploy a build with `.\build.ps1`, and then:

```powershell
python -B tools/background_run/run.py start --saves <folder with a test character's files> [--desktop shared]
python -B tools/background_run/run.py send settle "press space" settle "do keyboard-repeat"
python -B tools/background_run/run.py stop
```

`start`, and `check --saves` for each game, say in one line that the game is about to start. `stop` ends that run and the checks from this worktree; `stop --all` ends everybody's, and the [pool's](pool.md#one-pool-of-games) loaded games.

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
| `press <key>` | a key of the game's own: space, enter, escape, tab, the arrows, 1 to 4, i, b, t, o, c, q, h, and where a text has the keys backspace, delete, home and end. Delete goes on a row of the character list too, and nothing is pressed over the question that follows, both only while the loader runs the test's mod |
| `hold <action or key>`, `release <action or key>` | the same, for a key that [is held](#keys-that-are-held); shift, ctrl and alt can only be held |
| `walked <n>` | while a key is held: waits until the character stands `n` subtiles from where it stood, or has stood still for 90 updates; the answer says which |
| `quiet` | while a key is held: waits until the mod has said nothing for longer than a held arrow takes to step again |
| `type <text>` | [types a text](#typed-text) where a text has the keys |
| `settle` | waits until the mod has nothing under way, [is owed no answer](#what-settle-waits-for), has said nothing for 300 ms and has made 5 updates |
| `status` | playing, loading, in front, how much real input was left out, `owed=` with what `settle` would wait for or `none`, updates a second, the focus, the open windows |
| `look` | the level, the place, life, mana, points and gold of the player, the enemies, what lies on the ground and in the bag, and open ground 10 subtiles away |
| `console <line>` | sends a line to the [loader's console](set-ups.md#set-ups-by-the-loader) |
| `create <quality> <code> bag` | makes [an item](set-ups.md#set-ups-by-the-loader) |

## What settle waits for

It asks rather than waits it out. `TestDriver` knows what is under way (a set-up, a walk, a skill key, the pointer, a
load), and `owed_answers` asks each service that waits for the game in silence whether it still may say or do something:
a weapon swap, a refused equip, a sort and so on, one row each. A new wait of that kind needs a row, or its line comes
after `settle` and shows as `> still of <command>`. News that waits for calm has no row, or a settle in a fight would not
end; nor has what the mod brings up unasked after a while, as the tutorial's lessons.

A pretended line isn't waited out to its end: once all else is done for those 300 ms, it counts as said. The 300 ms are
for what the game says unasked, which nothing announces. A settle that does not end names what keeps it in the log,
`[test] settle still waits for equip`, and a script that fails there repeats the line.

**The game may be slow.** With the display switched off it makes [about 7 updates a second](../engine-facts.md#about-7-updates-a-second) instead of 60. Test mode is built for both: a tap is let go
once every service has seen it, and the two clicks on a row go to the game in one update. The guard writes in `guard.log`, which `run.py status` prints for a run under way, when the display goes on or off
and when the pace doubles or halves, with the time since the last key or mouse. Outside test mode those two clicks are still some updates apart.

## Keys that are held

A held key exists for the test's game alone. Windows never hears of it: `GameWindow` keeps the list of the keys a test holds, and gives it to whoever asks there.

- **The mod** asks nobody else for keys, so a held arrow, W or skill key works as in play.
- **The game** asks Windows for Shift, Ctrl, Alt and the keys it polls. In test mode `ToldKeys` puts a function of ours in the place of the [one pointer](../engine-facts.md#where-the-game-asks-for-keys) it does that through. It answers with the list,
  and with the real keyboard only while the player has come to the game's window. So a click with Ctrl sells and drops, one with Shift equips, and the mod presses the key around its own clicks the same way.
  If the pointer isn't found the log says so, and such a click is left out, `[test] left out`, as all of them were before.
- **It ends with the test.** All keys come up when the runner goes, however it goes, when the mod is unloaded, and with the game's process, which is the only place they were ever down.
- While a key is held nothing settles, so the runner sends no `settle`; `walked` and `quiet` wait instead. Put `hold` and `release` in one `send`.

## Typed text

`type Anna B_2` types as a keyboard does, letter after letter, with Shift for the capitals. Each letter goes to the game's own window as a key, the game makes the character of it itself, and `done` means
that it made them all; whether the box took them, the mod's echo says. The character is put right on the way, so the layout, the real Shift and Caps Lock change nothing.

- **Letters, digits, space, comma, `-` and `_`,** 200 at most. Without the slash and the grave accent no order to the game and no console can be typed.
- **Only where a text has the keys,** by the mod's own reading: a box that is being typed in or that the cursor is on, or the chat. It stops as soon as that is no longer so, and says after how many characters.
- **The chat only when alone.** With anybody else in the game, in the multiplayer window, the party and a trade nothing is typed.
- **No text is ever kept.** The log, the runner's output and its `seen.json` have `type 7 characters`. The mod's own echo of a plain box is in the log as always, and that of a password box is a count.

## How it is switched on

The runner sets the variable `D2R_ACCESS_TEST` for the game it starts, to the mod's folder and 32 random hex digits. Without it the mod opens nothing and behaves as for
every player. The digits name the pipe, `d2r-access-test-<digits>`, which takes one client, and only the user the game runs as: other users, sandboxed programs and anyone over the network are
refused. If the pipe can't be made, the mod doesn't load. [How it hangs together in the code](../architecture.md#the-one-way-to-the-players-keys-pointer-and-window).

## Still wanted

- **The mod's keys themselves.** `do` starts where the loader calls the mod, so it proves nothing about the way from the keyboard to there. The lost letters of 2026-12-30 were on that way.
