# How a run stays away from the owner

What a run does to keep off the screen, the keys and the files of whoever uses the computer. [When it may be used](../testing.md#in-the-background).

## What it keeps its hands off

- **No real click, wheel or key is ever sent**, by any route. What the mod would do with one goes to the game's window alone or is left out, and the log then says
  `[test] left out`. The real pointer may move now and then: the game does that itself, and it doesn't bother the owner. A real click outside the game's window must never happen (the owner).
- **Menus are clicked through the game's own mouse events**, which the mod already used for controls outside a small window. Shift, Ctrl and Alt are down [for the test's game alone](driving.md#keys-that-are-held).
- **It doesn't take the front.** The game is started without being activated, and the guard keeps [the right to come to the front](../engine-facts.md#who-may-take-the-front) from it. In the game, test mode refuses every
  activation while another program is in front, and marks the window so that Windows doesn't choose it when another closes. The log says what was refused.
- **If it is in front all the same,** and not by the owner's Alt+Tab, the guard ends it at once without asking, gives the front to the window that had it, and says in `guard.log` how that went. Commands under way
  fail, and `check` starts no other game. The guard looks a hundred times a second at which window is in front and whether Alt, Tab and Shift are down, and at no other key. How long ago somebody typed doesn't count.
- **Alt+Tab to the game is fine;** its keys are then the player's. In the few seconds until it makes its first update it may need a second try. Only Alt+Tab counts: a game brought to the front with the mouse or from the taskbar is ended,
  and so is one that gets the front back after another window came up over it.
- **It doesn't keep the pointer.** A game that confines the pointer to its window while behind is closed.
- **Nothing is spoken.** PRISM isn't loaded. Phrases still take their turn and about their time, and the log's `[speech]` lines say what a player would have got.
- **The real keyboard and pad don't play.** The mod sees only the keys a test holds down, and the game sees no pad once `PadFilter` has its slot, which the log says with `[pad]`. What the game asks for keys it is told by us.
- **Only the test's characters can be deleted.** On a row of the character list Delete is pressed, and over the question that follows any key, only while the loader itself says that it runs the test's mod, whose folder holds copies and nothing else
  (`OnTestsCharacter`, `DeletesAnothers`).
- **Nothing reaches other players.** While the multiplayer window, the party, a trade or the chat is open, only Escape is pressed; the chat of a player who is alone in the game may be written in. With the game's focus or the mod's cursor on the button that opens the first, keys and
  actions that move or read work, so that the cursor can leave it, and all others are refused.
- **A typed text is not logged.** Nor is a line that is no command, or sent back, so nothing typed in the wrong place ends up in a log.
- **Some keys can't be pressed at all:** F4, which with Alt would end the game, the slash and the grave accent, and P and M, the party and its messages.

## Two ways to keep it away from the owner

`--desktop shared` puts the game behind the owner's windows. `--desktop own`, the default, puts it and the guard on [a desktop of its own](../engine-facts.md#a-desktop-of-its-own) that is never shown and goes with the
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

## What it makes and puts back

A process of its own, the guard, does all that changes something and undoes it, also when the runner or its terminal is gone. It writes each thing down before doing it, in
`%LOCALAPPDATA%\d2r-access-test`, and says what it did in `guard.log` there. If the guard itself is ended, `run.py restore` does the rest. For a
test copy the [next check](pool.md#test-copies) does it itself.

- A `-mod` folder, `d2ra-test`, or `d2ra-test-<n>` in a test copy, with its own characters and shared stash. The mod reads characters from there too. The game's `Settings.json` and the mod's `settings.txt` are copied in, and only the copies are written.
  VSync is switched off in the first copy, against [the slow pace](../engine-facts.md#about-7-updates-a-second), and the frame cap set to 60, the pace of play. The window and the graphics are [the smallest that work](pool.md#one-pool-of-games). All 18 scripts took 6 min 51 s with it, one game at a time, and 26 min 22 s before (2026-12-31).
- A folder `d2r-access\test` beside the mod's own files, for the settings, explored maps and tutorial of the test.
- The loader's backups of the test's characters, which it puts in the owner's save folder under `D2RLoader Backups\<the mod folder's name>`: removed only if they weren't there before.
- The folders `mods` and `D2RLoader Backups` in the owner's save folder, if they weren't there. Runs at the same time share them, so `shared.json` says who still needs them, and the last run removes them.
- The game's sound is muted for the run. Windows remembers a mute when a program ends, so the guard gives it back after the end.
  So never run `run.py start` or `check` under a time limit of the shell: on 2026-12-31 one killed the runner and the guard in the middle, and the game stayed
  muted for the owner. Then move `%LOCALAPPDATA%\d2r-access-test\run.json` aside, start a run and stop it, and look for "unmuted the game" in `guard.log`.
  To break off a check, use `run.py stop`, which ends the checks from this worktree and leaves the others alone. A check that is killed gives its game back to the pool; one that was started for a single script ends.

At the end the owner's saves, the mod's data and the loader's settings are compared with copies made before. A difference is reported, and the copies stay in `before`; nothing is
overwritten. A run doesn't start if the owner's game is running, if one of its folders is there already, or if the installed build has no test mode.
