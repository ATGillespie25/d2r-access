# Live checks waiting for a listener

What is built and still has to be heard. Each check says what to do and what should be heard. Delete one once it has been heard in the game, and turn a
failure into a [bug](live-bugs.md).

Most of this has only automated tests behind it. What a [check script](background/check-scripts.md) has proved, the words and their order, is left out; how
they sound, how long they take, NVDA, another player and the controller are still yours.

Before the first one: close the game, run `.\build.ps1`, start the game as usual, and check that it speaks. When something is wrong, keep
`<game>\d2rloader\logs\d2r-access.log` before you start the game again.

## If you have one evening

These ten come first, for a fault in one of them costs the most. Use a throwaway character.

1. Deleting a character: a tap of the key does nothing, only holding it deletes.
2. Up and Down over the characters as fast as you can, then Enter: only names on the way, and the one named last begins.
3. F at an enemy behind something, and through a crowd: "Blocked, going round" or "Out of reach" only when it is true, and never a long silence.
4. The skill keys in a fight: each press is a cast, and there is no "Refused" while you have mana.
5. Life warnings in a real fight: 25 and 10 cut in, and not too often.
6. Dying with a skill key held: the death words come whole, and the wait before "Press ESC to continue." doesn't feel like a fault.
7. Shift+A and Ctrl+A in the bag: the outcome comes first and names the right item. Ctrl+A drops or sells. Tap it twice quickly: the second one acts, or says "Not yet". Hold it: it acts once. Scripts can't show how a real keyboard lets go of a key.
8. The gold box: the amount said is the amount dropped or stored.
9. Spending a skill point: Ctrl and then Enter spends it, and any other key between them makes it ask again.
10. The password box of a multiplayer game: it keeps the keyboard, and no letter of the password is spoken or lands in the game's name.

## By subject

One page for each subject, in the order they come up in play. Each begins with the checks where a fault would lose you something or mislead you.

- [Title and characters](live-checks/title-and-characters.md): the title, the main menu, making and deleting a character, loading and leaving.
- [The tutorial](live-checks/tutorial.md): the lessons of a new character.
- [Camp and shops](live-checks/camp-and-shops.md): townsfolk, voices, quests, waypoints, shops and hiring.
- [Walking and scanning](live-checks/walking-and-scanning.md): the jump keys, F at things, W and S, directions, unexplored ground.
- [Fighting](live-checks/fighting.md): F, the skill keys, life and mana, deaths and news.
- [Dying](live-checks/dying.md): the death screen and what comes after.
- [Loot and the bag](live-checks/loot-and-bag.md): drops, picking up, the bag, stash, belt and gold.
- [Menus](live-checks/menus.md): the character screen, skill tree, lists of skills, settings and typing.
- [Multiplayer](live-checks/multiplayer.md): the multiplayer window, friends, and playing as a guest.
- [The controller](live-checks/controller.md): what only the pad can show.
