# Time limits to replace

The owner's rule, 2026-12-30: no arbitrary time limits. Decide by what is true in the game or what has happened
([why](devlog/2026-12-30-speech.md#no-arbitrary-time-limits)). This is what a search of the code found that day. "Instead"
is a proposal, not yet checked against the code. Take a line out when its timer is gone.

## 1. Speech, the scanner and F: done

All replaced on 2026-12-30. What decides instead is in the speech design ([2.4, 2.9](speech-design.md#29-what-is-said-now-and-what-waits), 10.1) and in
[speech delivery](speech-priority.md).

## 2. Walking and fighting: after the first live run

Each of these decides that something is stuck or over, so replacing one needs play to prove it.

- `RestMs` 0.2 s (`look_due.h`): a walk or a fight in which nothing has changed looks again all the same. No answer waits for it. Needed as long as the walks below end by time; after that only for what gives no sign.
- `unstartedMs` 0.4 s (`auto_walk.h`): an order is given again to a character that never set out. Instead, for a host: the order's result.
- `orderIntervalMs` 0.25 s (`auto_walk.h`): a character on its way is given no new order sooner. One that went and stands waits no more (2026-12-31), except with S.
- `DearLookMs` 0.1 s (`act_watch.cpp`): how often an item or a way out is looked at after F. Instead: every update, if the look proves cheap enough.
- `MissMs` 0.2 s, three times (`current_target.cpp`): a held attack gives up an enemy that is not there. Instead: whether its room is still loaded.
- Skill keys (`skill_press.h`): `WalkMs` 8 s, `FreeMs` 2 s, `DryMs` 1 s. Instead: the character is free, the target alive, the
  key still down.
- Walks: `stallMs` 1 s, `wanderMs` 2.5 s, `headwayMs` 8 s (`auto_walk.h`), `StuckMs` 1 s (`walk_orders.h`), `BackMs` 1.5 s (`combat_service`).
  Instead: the game has the character standing.
- `RefusalMs` 60 s (`walk_obstacles.h`): a blocked spot is avoided. Instead: what stood there moved, or a door opened.
- `LingerMs` 1 s and `StandMs` 0.4 s (`standing_units.h`): the way goes round a monster that left. Instead: it still stands there.
- `RememberMs` 3 s, `CorneredMs` 0.4 s, `SayAgainMs` 1 s (`back_away.h`). Instead: the enemy is dead or far, and no way is open.
- `UnseenMs` 1 s (`combat_service`), `UnreadMs` 2 s (`steer_hold.h`): "can't read the world". Instead: whether the game is loading.
- `SeparateHoldMs` 15 s (`places.h`), `settleMs` 1 s (`rooms.h`), `ArrivalMs` 2 s and `MergeMs` 1 s (`drops.h`).

## 3. The rest

- The tutorial's waits and its two second presses (`tutorial_*`, `speech_pace.h`). A question should stand until another key.
- `FightMs` 3 s (`tutorial_player.cpp`): its next words wait after a blow. An enemy on screen would not do, since a step can be about that very enemy.
- `ForgetConfirmMs` 3 s (`terrain_service`): a question that should stand until another key.
- `SelectHintDelayMs` 5 s (`front_end_hints`), `PromptWaitMs` 3 s (`title_screen`), `HandFirstCheckMs` 4 s (`hand_notice`), `JoiningMs` 3 s
  (`progress_watch.h`), `ClaimMs` 5 s (`death_place.h`), `ActSettleMs` 10 s (`eclipse_watch.h`).

## 4. After those: what is counted in updates

An update is as long as the player's screen makes it: 7 ms at 144 a second, 33 at 30, and up to 266 with the display off (measured,
[engine facts](engine-facts.md#about-7-updates-a-second)). So a count of them is a time limit too, and one that differs from player to player.
The owner put these after the timers (2026-12-31). Replace each with a fact where there is one; where there is none, ask for updates **and** time.

- `NearUpdates` 15 (`close_cause.h`), `Updates` 2 (`text_field_edit.h`).
- Right already, both together: `missed_press.h`, `menu_answer.h`, `cursor_voice.cpp`, the click that is never counted (`menu_mouse.cpp`), `MissMs`, and `GoneLooks` 2 with `GoneMs` 0.1 s (`act_outcome.h`). How long a look can miss a
  thing that is there was never seen; both could be shorter once it is.
- The other way round, short times that can end between two slow updates: not listed yet. Look for limits under about 300 ms that wait for something the mod only sees once an update.
- Write the update rate in the log in normal play as well, so that a report from a player shows a slow screen.

## Allowed

- **`OverrunMs` 5 s** (`speech_queue.h`): the way out when a screen reader never reports that it stopped speaking.
- **Waiting for the game's answer** where nothing signals a refusal: `act_outcome.h`, `warp_guard.h`, `item_hand.h`, `skill_cast_plan.h`, `gold_moved.h` and others like them. On a host there is one: the order is handled before the next turn of the game's thread, and its result says whether it was refused
  ([measured](answer-times.md#b-what-the-game-answers-to-an-order)). `answer_wait.h` waits for the turn; D on a potion, the slots, the belt's keys and the weapon swap go by it. Ctrl+A and Shift+A don't yet: `GuestMs` 1 s of `inventory_moves.h`, until one has been measured by hand. A guest has neither, and no signal was found for it: each `GuestMs` is that wait.
- **`NoTurnsMs` 3 s** (`answer_wait.h`): the way out when a host's game makes no turns.
- **`ItemMoveGraceMs` 0.5 s** (`weapon_swap.h`): only when a set changed, holds weapons, and they are still to come. Never seen as a host.
  are there ([how soon a menu answers](menus.md#how-soon-a-menu-answers)).
- **`SettleMs` 15** (`ui_text.h`): new text is said at the second look that finds it the same, since nothing tells when a window is written. The time is less than an update at 60 a second and only counts on faster screens.
- **`SettleMs` 150** (`quest_progress.h`), now for the quest alerts and the pad alone: with the keyboard the game's `SelectQuest` ends the wait.
- **Keys and hardware:** repeat, bounce, a tap against a hold, and two keys played as a pair (`PairMs` 0.25 s, `skill_press.h`): only the
  player's hands tell a pair from a change of mind.
- **The player's own settings,** and times that are the game's own.
