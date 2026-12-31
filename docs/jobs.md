# Jobs

What is being done and what comes next, in order. One line or two for each; the reasons and details are behind the links. A finished job leaves this page. Bugs are in [live bugs](live-bugs.md), and what waits for
a player's ear in [live checks](live-checks.md).

## Being done

- **One pool of test games,** number 1 below.

## Next

1. **One pool of test games** for every check, up to eight at once. After the games kept loaded, and before any other job that needs games. The owner, 2026-12-31: games are scarce, and an assistant can't judge how
   many it needs, since its own job always looks the most important. So nobody asks for a number:
   - A check hands in its scripts and its build, waits in that one process, and says how many are ahead of it. No loops that try again.
   - Every check that waits gets one game before any gets a second. What is left over is shared out evenly, and shared out anew after each script, so a newcomer waits for one script and not for a whole set.
   - All checks from one worktree count as one, so that more shells win nothing.
   - A game is held only while a script plays in it, and nobody holds one while waiting for another. So nothing can lock up. Windows drops the lock of a program that dies.
   - A check that measures times can ask to be alone. It waits its turn like the others, and gives the machine back after its scripts.
   - A game that has the right build loaded is preferred, but never at the cost of somebody's turn.
   - Games kept loaded belong to the pool, not to who started them.
   With it, two races of the test tools that showed once under load, 2026-12-31, in `background-front`: "All pipe instances are busy" on a second connection, and the guard's `over:` line missing from its log
   (perhaps two threads appending at once; not checked).
2. **The rest of the timers.** [The list of them](time-limits.md).
   - The voice: how long the queue waits before it takes the screen reader for silent. To be measured with NVDA itself: `BegunMs` 250
     and `SpeakingPollMs` 100. The 300 ms that test mode calls settled could shrink too.
   - What wasn't measured because nothing refused: the skills in the hands, chests, stairs, selling, dropping, gold.
   - Questions stand until another key: the forget key and the tutorial's.
   - News: loot, quests, places, the death's place.
   - Walking, last: the stops on a long way, which [the first try](answer-times.md#walking-up-and-acting-since-they-look-when-something-changed) did not take out, and [circling](live-bugs.md#circling-before-an-enemy-out-of-reach-2026-12-31); "can't read the world", a walk that gets nowhere, who stands in the way.
3. **Counts of updates out,** after the timers. [The list](time-limits.md#4-after-those-what-is-counted-in-updates). With it, the update rate goes in the log in normal play.
4. **More live checks as scripts,** now that one costs seconds. First give test mode what it can't send yet: Shift, Ctrl and Alt with a click, the game's own keys, held arrows, typed text.
5. **Hear the faster build** (637dd8df), by hand, since scripts can't:
   - "Cannot equip" or "Refused" just before the thing works after all: a wait was cut too short. And whether "Cannot equip" lands on the character's own "I can't use this yet".
   - Ctrl+A and Shift+A tapped quickly in the bag. A window opens as its key goes down now.
   - Yes held in the question whether to delete a character: only a held key may delete. On a character made for it.
6. **Split two files** that have passed 600 lines: `combat_service.cpp` (601) and `menu_cursor_service.cpp` (614).
7. **Split the big docs:** `live-checks.md` by subject, dropping what the scripts have proved; background testing out of `testing.md`, once the two jobs above have landed.

## Later

- **A debug menu** in a separate sandbox game, for fun: the set-ups of the check scripts behind a menu. Never in the owner's own game.
- **One-ear audio.** Left and right still rest on pan alone.
- **The rest of the [architecture rework](architecture-review.md#the-order-of-work).**
- **Our own packaging,** before any release.
- **Playing as a guest,** with a friend: everything over TCP/IP is untried by us.

## Waiting for the owner

- Merging `fork-foundation` into `main`.
- A look at decisions 73 to 83 of the [speech design](speech-design.md), which assistants made. They stand until they are turned down.
