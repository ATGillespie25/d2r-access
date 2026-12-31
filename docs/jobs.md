# Jobs

What is being done and what comes next, in order. One line or two for each; the reasons and details are behind the links. A finished job leaves this page. Bugs are in [live bugs](live-bugs.md), and what waits for
a player's ear in [live checks](live-checks.md).

## Being done

- **Measure the answers.** How long each key takes to its words, and which part is a wait of ours; how the game answers each order, accepted and refused. The timer jobs rest on it. Branch `measure-answers`.
- **Games kept loaded between checks.** [Why](testing.md#still-wanted). Branch `warm-games`.

## Next

1. **One pool of test games** for every check, up to eight at once. After the games kept loaded. [What it is](testing.md#still-wanted).
2. **Timers out, by what the measuring finds.** [The list of them](time-limits.md). One job each, and each is played before the next that rests on it:
   - The bag and the weapon swap: "Refused", "Cannot equip" and "No room" come when the game has answered.
   - Then side by side: what is used and picked up; the skills in the hands; skill and stat points.
   - Questions stand until another key: the forget key and the tutorial's.
   - News: loot, quests, places, the death's place.
   - Walking, last: "can't read the world", a walk that gets nowhere, who stands in the way.
3. **Counts of updates out,** after the timers. [The list](time-limits.md#4-after-those-what-is-counted-in-updates). With it, the update rate goes in the log in normal play.
4. **More live checks as scripts,** now that one costs seconds. First give test mode what it can't send yet: Shift, Ctrl and Alt with a click, the game's own keys, held arrows, typed text.
5. **Split the big docs:** `live-checks.md` by subject, dropping what the scripts have proved; background testing out of `testing.md`, once the two jobs above have landed.

## Later

- **A debug menu** in a separate sandbox game, for fun: the set-ups of the check scripts behind a menu. Never in the owner's own game.
- **One-ear audio.** Left and right still rest on pan alone.
- **The rest of the [architecture rework](architecture-review.md#the-order-of-work).**
- **Our own packaging,** before any release.
- **Playing as a guest,** with a friend: everything over TCP/IP is untried by us.

## Waiting for the owner

- Merging `fork-foundation` into `main`.
- A look at decisions 73 to 83 of the [speech design](speech-design.md), which assistants made. They stand until they are turned down.
- The questions at the end of [live bugs](live-bugs.md).
