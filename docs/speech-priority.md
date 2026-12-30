# Speech priority (2026-10-19)

A tester asked how the mod weighs announcements in fast combat; the user asked for a menu where the
player chooses what may cut in. Code: `src/speech_priority.*`; the settings list builds one entry
per kind in `settings_rows.cpp` (`Priority`), group **Speech priority**.

## How speech is delivered

The owner's rule and what follows from it are in [the speech design](speech-design.md#29-what-is-said-now-and-what-waits). All speech goes
through `ScreenReader`, whose own thread makes the PRISM calls. What is said next is decided by `SpeechQueue` (`src/speech_queue.*`), which is
pure and tested. There are three sorts of phrase:

- **Answers** cut in: the reply to a key, a new screen (`Speak(text, true)`).
- **Follow-ons** line up behind an answer: a tooltip, a hint (`Speak(text, false)`). They are handed to the
  screen reader at once, and the next interruption drops what is left of them, or menus would never catch up.
- **News** is everything else: what nobody asked for (`SpeechPriority`, `ScreenReader::Tell`) and what came of an order
  (`ScreenReader::Outcome`). It waits in our own queue until the reader has finished, one phrase at a time.

**Why a queue of our own.** PRISM's speak call takes an interrupt flag, and that is all the interrupting there is. But a screen reader empties
its own queue at the next interruption, and this player changes targets quickly, so news handed over early would be lost unheard.

**Once handed over, a phrase is done with.** If something cuts it off it is not put back, said again or kept count of. What follows is only
about news that has not been handed over:

- **An interruption leaves it waiting.**
- **Newer news replaces it** only if it is of the same kind and about all the same things (`News::about`).
  Newer life replaces life, but not a waiting mana figure; one boss's life replaces that boss's; the newest
  enemy name, place, nearest townsperson and fight target replace the last. An enemy's death is of the fight target's kind,
  so a newer one, or the next target's name, replaces it. An outcome gives way to a newer one about the same thing. Quests, items, trades and
  game messages (a friend's death among them) never replace each other.
- **It goes stale.** What a fight tells, a death and an outcome have 3 s (`ScreenReader::PromptMs`); everything else 60 s (`NewsExpiryMs`).
  Leaving the game drops it as well (`ForgetNews`).
- **`Stop`** silences the reader and drops follow-ons, not news.

The reader's silence comes from PRISM's `is_speaking`. For a reader that cannot tell, the end of each
phrase is guessed at 60 ms a character. One that never stops talking (it is reading something else) is
waited for `OverrunMs` (5 s) past that guess.

**Holds order our own lines.** A window's title comes with a reading of its first cell, which also cuts in; a notice that an item was moved
comes with a reading of the cell it left. The first of such a pair holds (`Urge`, `Lead`): until the reader is silent, or for the time given
at most, our own interruptions line up behind it. The player's next key or button ends every hold (`ScreenReader::Pressed`, from
`InputDirection::Pressed`), so nothing holds a line against the player.

**Danger** is the player's own life falling through 25 or 10 percent (`Vitals::DangerPercent`, `SpeechPriority::Danger`). It cuts in on
everything, holds included, and holds for about its length, so that the answer to a key pressed before it comes after it. A key pressed after
it cuts it off like anything else. Mana and mercenary life are plain news. Only the player's own setting, life alerts "waits its turn",
makes danger wait.

**A call cannot be broken off.** That costs nothing in practice: a PRISM call takes under 1 ms (MEASURED, NVDA, 2026-12-27; the two
`speak call` lines below). PRISM does not
say it may be called from two threads. So an interruption waits for the call under way, and is always the
very next one made. Callers never wait: they only queue. `tests/screen_reader_tests.cpp` checks both on a
stand-in for PRISM.

## What the log says

Every phrase is logged as it arrives, `[speech] interrupts: ...` or `[speech] queued: ...`, news with its
kind (`[speech] queued, quest: ...`). These lines follow when something becomes of it, once each:

| Line | Meaning |
|---|---|
| `[speech] after <n> ms, <kind>: ...` | news that waited is being said now |
| `[speech] silent, interrupted, <kind>: ...` | an answer or follow-on dropped by a newer interruption |
| `[speech] silent, stopped, <kind>: ...` | the same, by `Stop` |
| `[speech] silent, replaced, <kind>: ...` | news replaced by newer news about the same |
| `[speech] silent, stale, <kind>: ...` | news that expired |
| `[speech] silent, game left, <kind>: ...` | news of a game that is over |
| `[speech] silent, switched off, <kind>: ...` | news the player's settings, or a quiet default, leave unsaid |
| `[speech] silent, game voice, dialogue: ...` | townsfolk's words left to the game's own voice ([native UI](native-ui.md)); never queued |
| `[speech] slow speak call: <n> ms, <n> bytes, interrupt=<0 or 1>` | one PRISM speak call that kept the speech thread 100 ms or more |
| `[speech] speak calls: 25, median <n> ms, maximum <n> ms` | the last 25 such calls, slow or not (`call_timing.h`) |

A follow-on the screen reader already has is out of the plugin's hands: the next `interrupts` line cuts it
off, and no line says how much of it was heard.

## Levels

| Level | Delivery |
|---|---|
| waits its turn | waits for the reader to finish |
| cuts in when urgent | interrupts only when the caller marks the phrase urgent (life as danger, a place asked for by a key); otherwise waits |
| cuts in | always interrupts, unless a title or a notice holds; a later interruption can still cut it off |

A fourth, "cuts in and cannot be cut off", went on 2026-12-30: a key always cuts in. Whoever had chosen it gets "cuts in"
(`settings_persist.cpp`).

## Kinds and defaults

Almost everything waits its turn, as [the speech design](speech-design.md#25-tiers-and-interrupt-budget)
decides. A level the player has chosen in the settings is kept.

| Kind | Where it is spoken | Default |
|---|---|---|
| Status effects beginning | `vitals_status.cpp` `AnnounceEffects` | waits |
| Status effects ending (and the shrine's end) | same, and the shrine check; harmful effects' only with `status-end-alerts` on | waits |
| Life and mana alerts (mercenary and party life, the mercenary's level) | `vitals_orbs.cpp` `Announce` | when urgent |
| Boss life | `boss_life_service.cpp` | waits |
| Enemy names (the HUD target plate) | `world_label_reader.cpp`, said by `interaction_reader.cpp` | waits |
| Game messages ("X was slain", level-up and other notices), and the level you gained | `game_text_reader.cpp` notices, `progress_service.cpp` | waits |
| Quest updates | `quest_service.cpp` | waits |
| Places | `place_service.cpp` `Announce` | when urgent |
| Items on the ground | `ground_item_service.cpp`: drops, gold and nearby items | waits |
| Tutorial | `tutorial_player.cpp` | waits |
| Arrivals at a target ("Arrived, X") | nowhere: an arrival is an outcome (`ScreenReader::Outcome`) and waits, whatever this says | cuts in |
| Durability alerts (low or broken equipment) | `vitals_equipment.cpp` `Sweep` | waits |

Menus, focus and window changes are not in the list: they interrupt because they are context
changes (§9 of the playbook).

News outside the list goes straight to `ScreenReader::Tell`: a new area's name, trades, the nearest townsperson, places found,
the way on after a detour, gold and items moved, a secret door's draught, a quest seal, low ammunition,
stamina and gait, potions, charges lost, the fight's current target, an item left in the hand, key changes
not applied, and hints said only once.

Each entry is saved as `priority-<kind>` in `settings.txt`. A status effect's end is said
`StatusEffects::EndHoldMs` (500 ms, was 1 s) after the state goes, the window in which a re-applied
chill or poison still counts as the same effect.

**The eclipse waits for a pause.** On reaching the Lost City the area's name and the Tainted Sun's own news come with "An unnatural darkness
blankets the land", and a tester could not tell whether it was said. It is held back until speech has paused `SpeechPriority::QuietMs`,
10 s at most (`PatienceMs`), then goes in line as Quest updates do. Log: `[quest] eclipse said`.
