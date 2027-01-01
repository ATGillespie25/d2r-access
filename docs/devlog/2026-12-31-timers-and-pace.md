# Timers, and why the tests were slow

2026-12-31. The owner, on the half second of the skill keys and on tests that took 26 minutes: "that's why those timers need to go", and "it can't possibly take that long to print text".

## What the time went on

The first guess, the pretended speech, was wrong. Of 137 seconds of waiting, loading was 52, a fixed second of quiet after each step 41, the pretended voice 28 and the game itself 16. Three things were changed:

- **Settling asks.** A test's step ended after a second in which nothing happened. Now the runner asks each service whether it still waits for something (`owed_answers`), and needs 0.3 seconds of quiet. The owner thinks
  0.3 is still a lot; five updates take under 0.1. It can go lower once somebody has measured what comes late.
- **VSync is off in the tests' copy of the settings.** With the display off the game waited for a screen that never answered, and made 7 updates a second. That was most of the time.
- **The frame rate is capped at 60.** Uncapped it made 1,362. The owner asked whether the cap matters. The game's own world runs at 25 steps a second either way, but about ten places in the mod count updates, so at 1,362 a test
  would prove things no player meets. Uncapped was 5 seconds faster in one try.

All 18 scripts now take 6 min 51 s. Before it was 26 min 22 s.

## Updates are a time limit too

Counting updates was meant to be better than counting time. It isn't: their length is the player's screen. The owner put them after the timers in the [list](../time-limits.md#4-after-those-what-is-counted-in-updates). The owner also suspects that some odd
reports about upstream's mod come from the screens that blind players have. Upstream hardly counts updates, but has waits of 60 to 150 ms, which can end between two updates when the display is off. No report has been matched to it.

## What a check is strict about

At the new pace three scripts failed on lines that were no fault: the character's own words in the Blood Moor, a place found, a townsman near where the character wakes. The first mend was to allow each by name.
The owner called the checks fragile, and the order of such lines "not a game-breaker". So now what the mod tells as news never fails a script that doesn't name it. It is printed as a note. Answers to keys are as strict as
before, and `never` still forbids any line.

Turned down: letting every queued line pass. Answers are queued too, and one said twice is a fault we have had.

## Several games at once

The owner wants more scripts not to mean more minutes. A second copy of the game starts without a fight: the known check for other copies was not among the names the running game holds, under this loader. What stood in the way was our runner.
Two copies played seven scripts each at the same time and all 14 passed. Each had a game folder of its own, with hard links to the large data files, so the owner's installation is not used.

The same day `check --saves` got that as its [default](../background/pool.md#test-copies). How it works was decided while building it, not by the owner. All 18 scripts passed in 1 min 47 s with four copies, 2 min 14 s with three and 3 min 0 s with two, against 6 min 51 s one at a time. Four is the default; more were not tried.

- **A queue, not a fixed share.** A copy takes the next script when it is free. Shares worked out beforehand would be wrong as soon as one script fails or a game starts slowly.
- **Scripts that share a game stay together,** for a start costs more than most scripts.
- **The build under test comes from a staging folder,** so testing no longer needs an install into the owner's game. The newest one is the default; that can be another worktree's, so the output says which it was.
- **Turned down: comparing the linked files' contents** after a run. They are some 40 GB; size and time are enough to notice a write.

## What would change our minds

- A fault that a note hid.
- The game starting to write to its data files, which the copies share with the owner's.
