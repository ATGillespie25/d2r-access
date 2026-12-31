# How long a key waits for its words

Measured on 2026-12-31 with game 3.4.95041 and loader 1.4.1 beta, in one [test copy](testing.md#test-copies) alone in its game, at 60 updates and 25 turns of the game's thread a second. The scripts are in
`tools/background_run/scripts/measure`, played three times or more; `answer_times.py` reads the lines test mode logs (`src/stopwatch.h`). Read this before replacing a [time limit](time-limits.md).

Three things that hold for all of it:

- **The game is fast.** It handles an order in the update after we give it, 12 to 18 ms, and shows the outcome in that same update. Only points take up to two more. The long waits are ours.
- **A turn means handled.** In 136 orders none was still unhandled when the first turn after it was counted. So on a host, one turn and two updates without the outcome is a refusal. A click counts from the button coming up.
- **What isn't in the numbers.** Commands come through the test's pipe, which skips the loader's delivery of the key. The wait for the next update is 0 there; for a real key it is 0 to 17 ms (inferred). "Words" is the moment the
  line is handed to the speech queue, not the screen reader's own time.

## A. From the key to the words

The rows of the bag and the swap are of the build [that waits for the game's turn](#before-and-after), the others from before it. Milliseconds, middle / worst. "Ours" is the part spent in waits of our own; the rest is the game, walking or the next update.

| Key | Words | Ours | Seen |
|---|---|---|---|
| D on a thing that can't be used | 184 / 202 | all | 3 |
| Swap in a blow, refused | 83 / 102 | 67 / 86 | 14 |
| Put on, refused | 200 / 201 | all | 15 |
| Swap, no weapons in either set | 22 | 0 | 1 |
| Next menu: the bag | 500 / 517 | about 480 | 16 |
| Stash, 5 yards off | 452 / 467 | 124 | 3 |
| Quest log: title | 118 / 120 | 100 | 6 |
| then the first quest | 392 / 466 | 374 / 449 | 6 |
| Next menu: skill tree | 338 / 339 | about 300 | 3 |
| Main menu, a character out of view | 316 / 333 | nearly all | 34 |
| List of skills: title | 133 / 134 | 117 | 9 |
| then the first skill | 250 / 282 | 233 | 9 |
| Character sheet: title | 117 / 119 | 100 | 23 |
| then name and points | 137 / 168 | 120 | 23 |
| then the first row | 250 / 268 | 233 | 23 |
| Stat point spent | 192 / 234 | about 125 | 12 |
| Skill point spent | 183 / 184 | about 108 | 6 |
| Body taken up | 135 / 250 | 116 / 232 | 7 |
| Drink | 100 / 102 | 83 / 85 | 9 |
| Arrow to an item, skill or stat | 118 / 152 | 101 / 135 | 131 |
| Take in hand | 117 / 136 | 100 / 118 | 31 |
| Lay down, put on | 117 / 135 | 100 / 118 | 24 |
| Swap, weapons change | 18 / 20 | 0 | 30 |
| Game menu by Escape | 35 / 53 | 17 / 35 | 38 |
| Arrow to an empty slot | 17 / 36 | 13 / 32 | 57 |
| Arrow in the main or game menu | 17 / 35 | 16 / 34 | 167 |
| Skill point asked | 18 / 19 | 0 | 6 |
| Scanner and reading keys | 4 / 12 | 0 | 117 |
| Say it again, life, settings | 0 to 4 / 6 | 0 | 46 |
| Skill key, an aura | 0 / 19 | 0 | 24 |

Some keys say a name first and act then. For these the act matters more than the words, and most of the delay is walking:

- **F on an enemy** says its name after 2 ms. If the character is free, the blow is ordered after 3 or 4 ms (8 seen), with a skill key after 20 (15). During the last blow it waits for that to end, which is the game's, and then 30 / 32 (14).
- **F on an enemy a step off:** the blow is ordered after 202 / 218 (10), and nearly all of that was `ActMs`, [gone since](#walking-up-and-acting-since-they-look-when-something-changed).
- **F on an enemy 13 or 14 yards off:** the blow is ordered after 1647 / 2453 (10). On the way the character stood still 113 / 857 in all.
- **F on an item** says its name after 2 / 4. The item is the player's after 84 / 86, most of it the walk (15), and the mod knows in that update. A refusal is known after 19 with the character beside it (8), 84 with the walk (2).
  "Picked up" and "Refused" then wait for the name to be heard out, by [design](speech-design.md#29-what-is-said-now-and-what-waits). In a test that is a pretended 0.3 s.
- **F on a townsperson** says who it is 148 / 148 after the window opens (3).
- **F on a door** says "Used" 51 / 117 after the game opened it (6).
- **Escape** out of a window closes it in 20 / 24 and says nothing (39).

## Waits of ours

Slowest first: the constant, the key it is felt on, and the fact that could replace it. Several are felt on one key: a click and what follows add up. The facts are proposals and none has been tried.

| Wait | Middle / worst | Seen |
|---|---|---|
| Scrolling: `SettleMs` 60 several times, `menu_mouse.cpp` | 316 / 333 | 34 |
| `SettleMs` 150, `quest_progress.h`, after a click | 274 / 349 | 6 |
| `AfterClickMs` 250, `menu_model.h` | 267 / 268 | 3 |
| `ActMs` 200, `movement_service.cpp`: standing on the way (gone) | 214 / 783 | 33 |
| `ActMs` 200, the same: a step off (gone) | 185 / 200 | 10 |
| `settleMs` 80, `ui_text.h` | 148 / 170 | 9 |
| `LookMs` 100, `act_watch.cpp` (now for items and exits only), `GoneLooks` 2, `act_outcome.h` | 116 / 232 | 7 |
| `SettleMs` 90, `menu_landing.cpp` | 101 / 135 | 131 |
| `SettleMs` 60 and `HoldMs` 40, `menu_mouse.cpp` | 100 / 103 | over 100 |
| `LookMs` alone (gone for doors) | 51 / 117 | 6 |
| `GrainMs` 16, `cast_gate.h` | 30 / 32 | 14 |
| `PollMs` 33, `game_text_reader.cpp` | 17 / 35 | about 280 |

What each is, and what could take its place:

Numbers 1 to 4, 13 and 14 were the bag's and the swap's, and are [gone](#before-and-after).

5. **Scrolling:** a step in a list to a row out of view. *Instead:* the rows are drawn elsewhere than before, looked at in each update.
6. **Quest `SettleMs`:** the first quest as the log opens, and the click on it is part of the time. *Instead:* the game's `SelectQuest` message, which came with the click, and the pane read in the update after.
7. **`AfterClickMs`:** what the cursor is on after a drink from the bag. With the landing after it, those words come after 368 / 368. *Instead:* the item is gone from the place.
8. **`ActMs`:** walking up to anything. The character stood until the next look, once or several times on a way. *Replaced* by a look when something changed: [below](#walking-up-and-acting-since-they-look-when-something-changed).
9. **`settleMs`:** a townsperson's window, 148 / 148 after it opens (3), and "Key 1, Empty" after a drink from the belt, 109 / 170 after the potion is gone (6). *Instead:* none known; two looks alike would take 33.
10. **`LookMs`, `GoneLooks`:** the player's body, a door. *Replaced* by a look in each update. That a thing is gone still takes two looks and 100 ms (`GoneMs`), as nothing tells a missed look from a thing gone.
11. **`SettleMs` of the landing:** each arrow in the bag, the skills and the sheet, and the first place of every window. The game drew the new tooltip after 17 / 20. *Instead:* a tooltip drawn since the pointer was moved.
12. **`SettleMs` and `HoldMs` of a click:** every click, so every window, taking, laying down, drinking and point. Going to the next menu is two clicks, 300 / 318. *Instead:* the game has the widget under its pointer, and one update has passed with
    the button down. In play the button also stays down as long as the player's key.
15. **`GrainMs`:** a blow after a blow. It keeps an order from being lost, and stays. The character's mode can't replace it: it stood again 18 to 233 ms after the order of a blow that lasts 520 (24 blows), so an order given then would be lost.
   *Instead:* a finer clock than the one that steps by 16 ms; not tried.
16. **`PollMs`, and the same 33 in `focus_tracker.cpp`:** taking, laying down, and arrows to places without a tooltip. *Instead:* a look in the update after a key.

`GraceMs` 60 (`menu_keys.cpp`) shows as 70 on Tab in the test logs. That is the test's: the loader delivers a real Tab, so Tab is left out above.

What isn't ours: a blow under way (0.5 s here), the walk itself, 50 to 66 ms between the button coming up and the game asking for a skill or stat point, and one update for each order.

### Walking up and acting, since they look when something changed

What `ActMs` and `LookMs` cost and what is left. A walk or a fight now looks when the character or its target is on another cell, when the character comes to stand or is free again, or when a monster near it comes, goes or dies
(`src/look_due.h`); after an order the thing is looked at in every update. **The times after are to be measured:** the change has only run in unit tests. "Before" is this build's last without it, one copy, 60 updates a second.
Milliseconds, middle / worst.

| What | Before | After | Seen before |
|---|---|---|---|
| F on an enemy 20 subtiles off, to the blow | 1650 / 1884 | to be measured | 7 |
| of it standing on the way | 131 / 281 | to be measured | 7 |
| F on a door some way off, to its use | 1058 / 1167 | to be measured | 4 |
| of it standing on the way | 25 / 84 | to be measured | 4 |
| F on an enemy a step off, to the blow | 200 / 217 | to be measured | 3 |
| Body taken up, to the words | 135 / 250 | to be measured | 7 |
| A door open, to the words | 51 / 117 | to be measured | 6 |
| A blow after a blow, between them | 550 / 551 | not changed | 21 |

In the unit tests the blow goes out within two updates of being in reach, at 7, 16, 33 and 140 ms an update, and up to 33 the character stands for one update on the way at most. `16-step-off` and `05-fight` measure it in the game.

### The cost of a look

Why not everything is read in every update: nearly all of a look is the map of the ground. Milliseconds for one, at 60 updates a second with few monsters about; an update has 16.7 there and 6.9 at 144.

| Part | Mean | Worst | Seen |
|---|---|---|---|
| Ground | 2.09 | 4.88 | 892 |
| Route | 0.23 | 0.67 | 205 |
| Things | 0.13 | 0.74 | 892 |
| The character and its rooms | 0.04 | 0.57 | 892 |
| Whole look | 2.19 | 4.81 | 329 |
| What every update reads now | to be measured | to be measured | - |
| After an order, each update | to be measured | to be measured | - |

Test mode logs these as `[measure] look <part>`, every 5 seconds: "watch" is what every update reads, "outcome" the look after an order.

### Known from the code, not measured

- `BegunMs` 250 and `SpeakingPollMs` 100, twice (`screen_reader.cpp`): from the end of a line until the next fact is said. Tests have no screen reader. It should be felt after F on an item, whose outcome waits for the name (inferred).
- `RefusedMs`, `OwnMs`, `LateMs` (`act_outcome.h`): a refused pick-up was seen at once by the item falling back. No chest, bed or shrine that refuses came up.
- `WayMs`, `BorderMs`, `PadMs`, `TeleportSettleMs` (`act_outcome.h`), `WaitMs` (`warp_guard.h`): no stairs, pads or Teleport in the set-ups.
- `WaitMs`, `LostMs` (`item_hand.h`), `GoneMs` (`inventory_moves.h`), `AnswerMs` (`gold_moved.h`), `SettledMs` (`sort_report.cpp`): selling, dropping and moving gold need a click with Ctrl or Shift, which tests leave out; sorting was not played.
- `HandMs` (`skill_cast_plan.h`), `FreeMs`, `WalkMs`, `DryMs` (`skill_press.h`): only spent when something fails, and nothing did.
- `UnsentMs`, `AnswerMs` (`progress_watch.h`), `TurnMs` (`menu_cursor_service.cpp`), `NamesItemMs` (`tooltip_match.cpp`), `PointsWaitMs` (`character_stats_reader.cpp`): likewise.
- `RuntimeTitleDelayMs` (`window_announcer.cpp`), `FocusedDelayMs` (`question_reader.cpp`): windows and questions that did not come up.

### Before and after

Refusals of the bag and the swap [wait for the game's turn](inventory.md#when-an-answer-is-over) since 2026-12-31. From the key to the words, in milliseconds, middle / worst and how often seen, all as a host at 60 updates a second.
Nothing is slower, and the click, about 100 of every row but the swap's, is still in it.

| Key | Before | After |
|---|---|---|
| D on a thing that can't be used | 1134 / 1168 (3) | 184 / 202 (3) |
| Swap in a blow, refused | 701 / 716 (5) | 83 / 102 (14) |
| Put on, refused by its requirements | 667 / 700 (15) | 200 / 201 (15) |
| Swap, no weapons in either set | 651 / 686 (32) | 22 (1) |
| Drink | 133 / 168 (9) | 100 / 102 (9) |
| Swap, weapons change | 101 / 119 (28) | 18 / 20 (30) |
| A false refusal after taking a worn item off or one from the belt | 12 of 12 | 0 of 12 |

- The after is of ec6c4cab. What was changed since doesn't touch these ways, but the build that is handed in was not played.
- **To be measured:** a refusal that only the turn tells, on a slot (arrows on the head) and on a belt key (`measure/17-refused-in-hand`); more swaps without weapons (`measure/01-scanner-swap`); swaps at any moment of a blow and a
  cast (`measure/16-swap-at-any-moment`); a potion refused; Ctrl+A and Shift+A, by hand, which still have their second.
- **A guest** was not measured. By the code: red requirements, D on a useless thing, a swap in a blow and a swap without weapons as fast as here, the rest as before.

## B. What the game answers to an order

A refusal shows in one of two ways: the order comes back with result 1, or the game never sends it. The result is only told to the host, by the loader's observer (`src/command_log.cpp`). All ran with "handled"; "dropped" and "ignored" never came.

"Turns" is how many were counted between the order being handled and its outcome showing, and "ms" is from giving the order to that outcome.

| Order | Success | Refusal | Turns, ms | Seen, yes / no |
|---|---|---|---|---|
| Swap 0x50 | set and items change | result 1 | 0-1, 17 | 61 / 8 |
| Pick up 0x16 | off the ground, in the bag | result 1; off the ground, back after 0.65 s | 0-1, 17 | 15 / 10 |
| Put on 0x1A | in its place | nothing sent | 0-1, 17 | 9 / 15 |
| Drink 0x26 | gone | nothing sent | 0, 17 | 9 / 3 |
| Take in hand 0x19, 0x1C, 0x24 | in hand | not seen | 0-1, 17 | 31 / 0 |
| Lay down 0x18, 0x23 | in its place | not seen | 0-1, 17 | 15 / 0 |
| Own body 0x13 | the things worn | not seen | 0-1, 18 | 7 / 0 |
| Door, stash 0x41 | open | not seen | 0-2, 17 | 9 / 0 |
| Townsperson 0x2F | window | not seen | 0, 17 | 3 / 0 |
| Skill into a hand 0x3C | the client shows it at once | not seen | -, 0 | 51 / 0 |
| Skill on a key 0x48 | not looked at | not seen | -, - | 10 / 0 |
| Blow 0x06, 0x0D | the character strikes | not seen | 0-1, 15 | 67 / 0 |
| Skill point 0x3B | one point less | not seen | 1, 17-34 | 6 / 0 |
| Stat point 0x3A | one point less | not seen | 1, 17-50 | 12 / 0 |

- **Turns are enough for every order here,** with two updates beside them for the points.
- **Result 1 is not always news.** The walk order 0x03 had it 133 times of 305, each time as the character had already stopped, and nothing was wrong. So go by the result of the order one gave, never by any 1.
- An order in the middle of a blow is not in the table: the mod holds a blow back until the last is over.
- The heartbeat 0x8F comes every 5 s on a host, so it can't stand for a turn. For a guest it was not measured.

## Not measured

- **Belt potions by the keys 1 to 4:** they are the game's own keys, and test mode can't press them. Drinking from the belt in the menu was measured.
- **Selling, dropping, moving with a full bag:** they need Ctrl or Shift held, which test mode refuses.
- **Locked chest, bed or shrine:** no set-up makes one.
- **Teleport onto a wall:** no test character has it.
- **A guest, and another speed of updates.** The game was host and alone.
- **The way from the keyboard to the mod, and from the queue to the ear.**
