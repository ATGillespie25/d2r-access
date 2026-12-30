# Speech priority (2026-10-19)

A tester asked how the mod weighs announcements in fast combat; the user asked for a menu where the
player chooses what may cut in. Code: `src/speech_priority.*`; the settings list builds one entry
per kind in `settings_rows.cpp` (`Priority`), group **Speech priority**.

## How speech is delivered

All speech goes through `ScreenReader`, whose own thread makes the PRISM calls. What is said next, and
what an interruption drops, is decided by `SpeechQueue` (`src/speech_queue.*`), which is pure and tested.
There are three sorts of phrase:

- **Answers** cut in: the reply to a key, a new screen (`Speak(text, true)`).
- **Follow-ons** line up behind an answer: a tooltip, a hint (`Speak(text, false)`). They are handed to the
  screen reader at once, and the next interruption drops what is left of them, or menus would never catch up.
- **News** is something that happened, unasked: everything said through `SpeechPriority`, and what direct
  callers pass to `ScreenReader::Tell`. It waits until the reader has finished, one phrase at a time. That
  wait is what saves it: a phrase already handed to a screen reader dies with its next interruption.

What happens to news that waits:

- **An interruption leaves it waiting.** News that cut in but was overtaken before the reader had it goes
  back to wait too, as does news cut off within `BegunMs` (250 ms) of its handing over, before it can have
  begun. News cut off half said is not repeated, unless it was held (below).
- **Newer news replaces it** only if it is of the same kind and about all the same things (`News::about`).
  Newer life replaces life, but not a waiting mana figure; one boss's life replaces that boss's; the newest
  enemy name, place, nearest townsperson and fight target replace the last. An enemy's death is of the fight target's kind,
  so a newer one, or the next target's name, replaces it. Quests, items, trades and game messages (a friend's death among them)
  never replace each other.
- **It expires** after `NewsExpiryMs` (60 s), or a life of its own: an enemy's death has 3 s (`KillWatch::DeathLifeMs`), counted from
  when it first waited, however often it is cut off. Leaving the game drops it as well (`ForgetNews`).
- **`Stop`** silences the reader and drops follow-ons, not news.

The reader's silence comes from PRISM's `is_speaking`. For a reader that cannot tell, the end of each
phrase is guessed at 60 ms a character. One that never stops talking (it is reading something else) is
waited for `OverrunMs` (5 s) past that guess.

**An answer that takes over news.** `SpeakOver` is for an answer about an enemy, said after a kill: a jump or Tab to an enemy, the name an
order for one says, the first words of an attack, "No enemies" and "Out of reach". It cuts in at once, like any answer, so no key waits for
a death. A death of the kind it names that has not been heard is not said behind it, where it would seem to be the new target's: the newest
follows in the same phrase, "Zombie, left, 4. Last one dead" (`News::overtaken`). Heard means the reader has had it for `BegunMs`; a death
being said is cut off and not repeated, and older waiting news of the kind is dropped. If the answer is itself overtaken before it was heard,
the death waits again, and the next such answer takes it. Any other answer cuts in and the death waits its turn, as "Dead, Fallen".
The death itself is worded in one place, `KillNotice::Died`: once, whoever notices first, and noticed only after the player went on to another
enemy it is "Last one dead". A key asking about an enemy told a second or more ago gets "Dead, Fallen" again.

**Held phrases.** Some phrases keep later interruptions lined up behind them for a time: the level "cannot
be cut off", `SayWhole`, `ScreenReader::Lead` and `Urge`. The reader's silence ends the hold early. A held
phrase that comes while another holds waits its turn, and its own hold starts when it is said.

**Danger** is the player's own life falling through 25 or 10 percent (`Vitals::DangerPercent`,
`SpeechPriority::Danger`). It cuts in
on everything at once, held phrases and the tutorial's included. An answer that comes before the reader
has begun it follows it, and other news, the tutorial too, lets it finish. Mana and mercenary life are
plain news. Only the player's own setting, life alerts "waits its turn",
makes danger wait.

**What danger cuts off.** Held news that was not heard whole goes back to the front of the line and is said
again from the start, the tutorial's words included: they are news said once, held so as to be heard. The
tutorial's are also kept for reading back, and its lesson waits, as `Speaking()` stays true while news
waits. A window's name (`Urge`) is not repeated.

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
| `[speech] silent, merged, <kind>: ...` | a death an answer says after itself instead |
| `[speech] said with the news it took over: ...` | that answer as the screen reader was given it |
| `[speech] silent, game left, <kind>: ...` | news of a game that is over |
| `[speech] silent, switched off, <kind>: ...` | news the player's settings, or a quiet default, leave unsaid |
| `[speech] silent, game voice, dialogue: ...` | townsfolk's words left to the game's own voice ([native UI](native-ui.md)); never queued |
| `[speech] cut off, to be said again, <kind>: ...` | news that went back to wait |
| `[speech] slow speak call: <n> ms, <n> bytes, interrupt=<0 or 1>` | one PRISM speak call that kept the speech thread 100 ms or more |
| `[speech] speak calls: 25, median <n> ms, maximum <n> ms` | the last 25 such calls, slow or not (`call_timing.h`) |

A follow-on the screen reader already has is out of the plugin's hands: the next `interrupts` line cuts it
off, and no line says how much of it was heard.

## Levels

| Level | Delivery |
|---|---|
| waits its turn | waits for the reader to finish |
| cuts in when urgent | interrupts only when the caller marks the phrase urgent (life as danger, a place asked for by a key); otherwise waits |
| cuts in | always interrupts, unless a held phrase has the word; a later interruption can still cut it off |
| cuts in and cannot be cut off | interrupts and holds for `SpeechPriority::HoldMs` (1.5 s); only danger cuts it off, and then it is said again |

## Kinds and defaults

Almost everything waits its turn, as [the speech design](speech-design.md#25-tiers-and-interrupt-budget)
decides. Testers of upstream had asked for effects, endings, durability and the tutorial to cut in or not be cut
off; that was in the way of the one thing that is danger. A level the player has chosen in the settings is kept.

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
| Tutorial | `tutorial_player.cpp`, a message whole (`SayWhole`) | waits; once begun it is held, and the hold ends as the reader goes silent |
| Arrivals at a target ("Arrived, X") | `movement_service.cpp`, at a walk's end | cuts in |
| Durability alerts (low or broken equipment) | `vitals_equipment.cpp` `Sweep` | waits |

Menus, focus and window changes are not in the list: they interrupt because they are context
changes (§9 of the playbook).

News outside the list goes straight to `ScreenReader::Tell`: trades, the nearest townsperson, places found,
the way on after a detour, gold and items moved, a secret door's draught, a quest seal, low ammunition,
stamina and gait, potions, charges lost, the fight's current target, an item left in the hand, key changes
not applied, and hints said only once.

Each entry is saved as `priority-<kind>` in `settings.txt`. A status effect's end is said
`StatusEffects::EndHoldMs` (500 ms, was 1 s) after the state goes, the window in which a re-applied
chill or poison still counts as the same effect.

**The eclipse waits for a pause (2026-10-21).** On reaching the Lost City the area's name and the
Tainted Sun's own news came with "An unnatural darkness blankets the land" and the tester could not
tell whether it was said. It now waits until speech has paused `SpeechPriority::QuietMs` (10 s at
most, `PatienceMs`, the tutorial's wait, now shared as `SpeechPriority::Pause`), then is said as
Quest updates are. A player who wants quest news never cut off sets Quest updates to "cuts in and
cannot be cut off". Log: `[quest] eclipse said`.

**The eclipse is never cut off (2026-10-30).** In a fight speech never paused, the wait ran out and
the next enemy's name cut the eclipse off. Once due it is said by `SpeechPriority::SayWhole`: it
cuts in (waits, if Quest updates "waits its turn") and holds later speech for `SpokenMs` of its
text, 60 ms a character, `HoldMs` at least. By default quest updates wait, so it now waits and is then held.
