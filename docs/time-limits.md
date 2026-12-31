# Time limits to replace

The owner's rule, 2026-12-30: no arbitrary time limits. Decide by what is true in the game or what has happened
([why](devlog/2026-12-30-speech.md#no-arbitrary-time-limits)). This is what a search of the code found that day. "Instead"
is a proposal, not yet checked against the code. Take a line out when its timer is gone.

## 1. Speech, the scanner and F: done

All replaced on 2026-12-30. What decides instead is in the speech design ([2.4, 2.9](speech-design.md#29-what-is-said-now-and-what-waits), 10.1) and in
[speech delivery](speech-priority.md).

## 2. Walking and fighting: after the first live run

Each of these decides that something is stuck or over, so replacing one needs play to prove it.

- `ActMs` 0.2 s (`movement_service.cpp`): how often a walk, a fight or a retreat looks again. No limit in itself, but at 60 updates a second it can hold an answer back for
  12 of them, such as the name of the enemy a tap goes to. Instead: a look in each update, and orders to the game no oftener than now. Measure what a look costs first.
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

## Allowed

- **`OverrunMs` 5 s** (`speech_queue.h`): the way out when a screen reader never reports that it stopped speaking.
- **Waiting for the game's answer** where nothing signals a refusal: `act_outcome.h`, `warp_guard.h`, `inventory_moves.h`,
  `item_hand.h`, `skill_cast_plan.h`, `gold_moved.h` and others like them. No signal was found for these, but the search was not exhaustive.
- **Counted in updates and looks, not in time,** where the game never says that nothing is coming: a place without words (`cursor_voice.cpp`) and a
  quest that doesn't open (`quest_pane.h`).
- **Keys and hardware:** repeat, bounce, a tap against a hold, and two keys played as a pair (`PairMs` 0.25 s, `skill_press.h`): only the
  player's hands tell a pair from a change of mind.
- **The player's own settings,** and times that are the game's own.
