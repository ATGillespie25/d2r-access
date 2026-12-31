# Speech delivery

How what the mod says reaches the screen reader. What it says, and in what order, is in
[the speech design](speech-design.md#29-what-is-said-now-and-what-waits).

## Two ways in

- **`ScreenReader::Speak`** is for the answer to a key, a new screen, and what follows on from either. With `true` it cuts in, with `false` it
  lines up behind. The line goes to the screen reader at once, and the next interruption drops what is left of it.
- **`News::Note`** (`src/news.h`) is for everything nobody asked for. It takes a fact: its kind, which one of that kind it is about, and a function
  that words it. That function runs on the UI thread at the moment the line can be said, reads the game then, and returns nothing when the fact is no
  longer true. Text that stays true, such as a friend's message, can be handed over as it is.

`News::Told` takes a fact away once the answer to a key has said it. `ScreenReader::Danger` is the one line that cuts in unasked: the player's own
life falling through 25 or 10 percent. It lets nothing of ours cut it off but the answer to a key pressed after it.

Once handed to the screen reader, a line is done with. If something cuts it off it is not said again.

## What comes next

`News::Tick` is last in each update. If `ScreenReader::Quiet`, it asks the board (`src/news_board.*`, pure and tested) for one line. The table `Rows` in
`news_board.h` gives each kind its question, what becomes of several that wait together, whether it belongs to the area, and its
switch in the settings. **A new kind of news is a new row there.** A kind should need no code of its own in the board.

- No fact has a time to live. It ends by being said, by a newer one, by its own words finding it no longer true, or with its area or game. So a fact
  that can stop being true needs words that ask.
- Leaving an area drops what was only of that area. The new one's name goes first. `game_text_reader.cpp` notes it at the event that tells the level, and
  `area_name.h` works out what the banner adds. Where the name can't be read, the banner's own words are said, and nothing waits for them.
- `News::Calm` is no living enemy on screen (`EnemiesAbout`), no window open, and no enemy that lies dead and whose death isn't noted yet (`KillNotice::Unnoted`): two parts look at the
  world, each a few times a second, and the one that finds nobody alive may be first. What is only new waits for it, and for the tutorial to finish its
  message. A world that can't be read counts as calm: a check of the game's code that failed must not silence levels and quests for good.

The reader's silence comes from PRISM's `is_speaking`. NVDA answers it, MEASURED 2026-12-30 with NVDA 2026.3 and PRISM 0.18.3; the log says at the
first line whether this one does. For a reader that cannot tell, the end of each line is guessed at 60 ms a character
(`speech_pace.h`). One that never stops talking is reading something of its own, and is waited for `OverrunMs` (5 s) past that guess.

## The speech thread

Speech has its own thread, which makes the PRISM calls, and callers only queue. PRISM does not say it may be called from two threads, so a call under
way can't be broken off, and an interruption is the very next one made. That costs nothing in practice: a call takes under 1 ms (MEASURED, NVDA,
2026-12-27). `tests/screen_reader_tests.cpp` checks this on a stand-in for PRISM.

**Holds are for menus alone.** A window's title comes with a reading of its first cell, which also cuts in; a notice that an item was moved comes with
a reading of the cell it left. The first of such a pair holds (`Urge`, `Lead`): until the reader is silent, our own
interruptions line up behind it. The player's next key ends it (`ScreenReader::Pressed`).

## Settings

Ctrl+S, Announcements: each `News::Topic` on or off, saved as `news-<topic>`. All are on at first. The levels saved before 2026-12-30 (`priority-<kind>`)
are erased, since none of them meant off. Life alerts off also silences danger. Kinds without a topic can't be switched off here.

## What the log says

This table lists the log lines of speech, to follow one event from what happened to what was heard.

| Line | Meaning |
|---|---|
| `[news] noted <kind> <about>` | a fact was handed over |
| `[news] <kind> after <n> ms` | it is worded and said now, in the `[speech]` line that follows |
| `[speech] interrupts: ...`, `[speech] queued: ...` | a line on its way to the reader |
| `[speech] silent, <reason>, <kind> ...` | a fact or line never said; the reasons are in [the speech design](speech-design.md#7-failure-and-silence) |
| `[speech] slow speak call: <n> ms, ...` | one PRISM call that kept the speech thread 100 ms or more |
| `[speech] speak calls: 25, median <n> ms, ...` | the last 25 calls, slow or not |

A line the screen reader already has is out of our hands: the next `interrupts` line cuts it off, and nothing says how much of it was heard.
