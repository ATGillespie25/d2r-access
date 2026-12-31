# Time limits to replace

The owner's rule, 2026-12-30: no arbitrary time limits. Decide by what is true in the game or what has happened
([why](devlog/2026-12-30-speech.md#no-arbitrary-time-limits)). This is what a search of the code found that day. "Instead"
is a proposal, not yet checked against the code. Take a line out when its timer is gone.

## 1. Speech, the scanner and F: first

- `PromptMs` 3 s and `MessageMs` 60 s (`news_board.h`): unsaid kills, outcomes and chat are dropped. Instead: kills add up until
  a gap or "No enemies"; an outcome lasts until a newer one or the area is left; chat lasts until it is said.
- `CalmMs` 3 s (`news.h`): levels, quests and gold wait after a blow. Instead: no living enemy on screen and no window open.
- `JustSaidMs` 2 s (`screen_reader.h`): whether a name is said again. Instead: it was the very last thing said.
- `JustMs` 1 s (`kill_watch.h`): F mashed after a kill. Instead: the player has not been told "No enemies" yet.
- `LongestMs` 10 s (`kill_watch.h`): a late death by poison or fire goes unsaid. Instead: watch the enemy until it is dead or gone.
- `PassMs` 10 s (`jump.h`), `StaleSelectionMs` 10 s (`map_survey_service.cpp`), `RestartMs` 10 s (`minion_report.h`): a list starts at the
  nearest again. Instead: the player has moved or acted, or the area changed.
- `NamingMs` 5 s (`news_board.h`): news waits for the area's name. Instead: read the name as the area changes.
- Lines that wait behind another: `ArrivalMs` 2.5 s (`place_discovery`), `ArrivalHoldMs` 2.5 s (`detour_service`), `OrderLeadMs` 1.5 s
  (`cairn_scroll_service`), `LeadHoldMs` 2.5 s and `HeadingHoldMs` 0.7 s (`screen_reader.h`), `TitleMs` 1.2 s (`menu_cursor_service`),
  `InsteadMs` 0.7 s (`skill_key_service`), `SpeechGapMs` 0.9 s (`ground_items.h`), `UnderMs` 1.5 s (`place_speech`). Instead: the
  reader has fallen silent.
- `repeatMs` 10 s (`monster_names.h`) and 3 s (`crosshair.h`): the same name or lock sound again. Instead: it left and came back.

## 2. Walking and fighting: after the first live run

Each of these decides that something is stuck or over, so replacing one needs play to prove it.

- Skill keys (`skill_press.h`): `QueueMs` 0.5 s, `WalkMs` 8 s, `FreeMs` 2 s, `DryMs` 1 s. Instead: the character is free, the target alive, the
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
- `ForgetConfirmMs` 3 s (`terrain_service`): the same.
- `SettingsIdleMs` 30 s (`settings_menu.cpp`): the settings list closes itself.
- `SelectHintDelayMs` 5 s (`front_end_hints`), `PromptWaitMs` 3 s (`title_screen`), `HandFirstCheckMs` 4 s (`hand_notice`), `JoiningMs` 3 s
  (`progress_watch.h`), `ClaimMs` 5 s (`death_place.h`), `ActSettleMs` 10 s (`eclipse_watch.h`).

## Allowed

- **Waiting for the game's answer** where nothing signals a refusal: `act_outcome.h`, `warp_guard.h`, `inventory_moves.h`,
  `item_hand.h`, `skill_cast_plan.h` and others like them. No signal was found for these, but the search was not exhaustive.
- **Keys and hardware:** repeat, bounce, a tap against a hold.
- **The player's own settings,** and times that are the game's own.
