# Updates and time, and keys for screens that don't open

Decided by an assistant on 2026-12-31. Checked by unit tests and in test copies, not played.

**A key for a screen that doesn't open.** Beside a shop, the stash and a townsperson's choices Alt+C, Alt+Q, T, O, C, Q and H did nothing in silence, and I in the first and the last. They are answered "Unavailable", as every key for something that
can't be done here. Saying the cursor's place again, as Ctrl+Tab does in a shop, was turned down: that key is about going from menu to menu, and the place is where one stays, while I or T asks for one screen. A list of which key works
beside which window was turned down for the game's own keys, since I shuts the stash and any key ends a townsperson's speech: what the game did is the better judge. In some 900 presses its message about a panel came within 28 ms, so 100 ms and three
updates are ample.

**A window that shut for a key.** The count of 15 updates was a tenth of a second at 144 updates a second and two seconds at 7, in which a window that shut by itself went unsaid. Nothing in the message tells what shut the window. In the logs of
the test games over a thousand windows shut for a key, all in the same update or the next: within 57 ms, or 144 on an overloaded computer. Now it is three updates and 250 ms, which is what the count was at 60 a second. For a click of the mod's own there is a fact:
the closing comes before the click is over.

**A key in a text.** The caret tells that the game has had an arrow key, and the text that it has had Backspace. Only at an end of the text does nothing move, and there two updates and 30 ms decide, as for a click. Waiting for a held key to
stop was turned down: whether it was heard to stop depended on how long an update takes.

**Times shorter than an update.** At 7 updates a second, or 266 ms for the slowest seen, these ended before the game or a reader had an update to answer in: a line step or a comparison was dropped and answered "Nothing more", a tooltip that was up counted as gone,
a key that the loader delivered early in a long update clicked twice, a title was read before the game had set it, a box was said to refuse typing or a letter, a shop's old refusal was said again before the new answer, and a page of a game's details was "Empty". Each now waits for
updates too. At 60 and 144 a second nothing changes. What was left, and why, is in [time limits](../time-limits.md#4-updates-and-time).

**The pace in the log.** The line every five seconds was in the log of normal play too, unasked, some 700 in an hour. It is now a test's alone, and play has a line when there is news.
