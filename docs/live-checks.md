# Live checks

What is likely to need more work and can't be settled without you. That nobody has heard something is no reason for it to be here, and what a script can prove is a [job for assistants](background/checks-to-write.md).

The costliest and likeliest faults come first. Just play, with a character you can spare, and say what was off. An item goes once it has been tried; a failure becomes a [bug](live-bugs.md).

When something is wrong, keep `<game>\d2rloader\logs\d2r-access.log` before you start the game again.

## Alone

1. **Ctrl+A and Shift+A in the bag,** at the stash and in a shop: tap each twice quickly, then hold it. Wrong: an item goes that wasn't the last one named, a held key acts twice, or a press gets no word.
2. **Backing away with S,** in the open, in a passage, ringed, and with Teleport if you have it. Its numbers are guesses. Wrong: it runs you too close past monsters, turns to and fro, or you miss "Surrounded" in the noise.
3. **Spending a skill point:** Enter, hush NVDA with Ctrl, Enter again. Wrong: the first press spends it, or the second only asks again.
4. **Deleting a character** made for it: on Yes, tap Enter, then let go early, then hold it to the end. Wrong: anything but the full hold deletes.
5. **F in a crowd,** or at an enemy behind something. Wrong: you go to and fro in silence, hear "Out of reach" where there was a way, or F mashed after a kill walks you off to loot.
6. **Skill keys in a fight:** tapped, held, two as a quick pair, and another while you still walk up. Wrong: a cast missing or too many, "Refused" while you have mana, or a Paladin's aura back too late.
7. **What a fight says.** Wrong: life at 25 and 10 cuts in too often, news waits too long or floods you, NVDA swallows a line, or "Dead" and "Killed" leave you unsure who died.
8. **Pace.** You called play sluggish, and most of our waits are gone since. Wrong: a key that still answers late or never, or a character that walks on with every key up.
9. **The sounds, with one ear:** enemies, loot, the heartbeat at low life. Wrong: two you can't tell apart. That left and right are lost is known.
10. **Dying,** once with a skill key held. Wrong: the gap before "Press ESC to continue." feels like a fault, or Escape needs a second press.
11. **The multiplayer window,** before a friend waits. Host with a password used nowhere else, typed fast. Wrong: its count is off, "Typing stopped", or some of it is in the game's name or the log. Then Direct Join where nobody hosts. Wrong: silence.
12. **Exploring a whole level with H and F.** Wrong: it sends you back and forth, or to ground nobody can reach. Does "No known way" get in your way? If so, turn on "Walk over unexplored ground" under Navigation, and say whether you miss the limit.
13. **B and Ctrl+B in a real fight,** then hold an attack. Wrong: B sends a melee character past too many to reach the middle, which you expect it may, the aim runs to and
    fro, somebody goes on hitting you, groups are too big or too small, or the line is too long.
14. **Townsfolk with their voices on.** Wrong: NVDA talks over them, or you hear neither. Some lines may have no recording: note who and which topic.

## With a friend

15. **Trading** things neither of you would miss. Wrong: you get something other than you heard offered, or the offer changes without a word.
16. **Hosting and joining,** both ways round, also with a wrong password. Wrong: another character goes in than the one named, or a failure is silent.
17. **An hour as the guest,** doing all you do alone. Wrong: "Refused" and then it happens after all, loot that falls unsaid, "Gone" for something you got, or a walk that runs on after you let go.
18. **Keeping together:** semicolon and F to your friend, also from another level, and chat in a fight. Wrong: you can't get to them, you hear too much of them, or H leads to rooms they have explored.

## With a controller

19. **Menus.** In every window, dropdowns above all, it is wrong if A presses something other than what was named. A on a skill that can take a
    point now asks first: wrong if holding A no longer puts such a skill on a button. No script has a pad to try it with.
20. **The stick and the tutorial.** Push the stick the way a direction says, and begin the tutorial with the pad. Wrong: you go another way, or a lesson names a key. That the pad can't act on what it scanned is known.
