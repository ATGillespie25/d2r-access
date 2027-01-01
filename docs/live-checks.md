# Live checks waiting for a listener

What is built and still has to be heard. Each check says what to do and what should be heard. Delete one once it has been heard in the game, and turn a
failure into a [bug](live-bugs.md).

Most of this has only automated tests behind it. What a [check script](testing.md#check-scripts) has proved, the words and their order, is left out; how
they sound, how long they take, NVDA, another player and the controller are still yours.

Before the first one: close the game, run `.\build.ps1`, start the game as usual, and check that it speaks. When something is wrong, keep
`<game>\d2rloader\logs\d2r-access.log` before you start the game again.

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
