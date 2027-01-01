# Live checks: multiplayer

The multiplayer window, friends, and playing as a guest, where almost nothing has been tried. Use a password used nowhere else, search the log for it afterwards: it must not be there.

## First: the window. The rest of it hangs on the first four

1. Does a box take the keyboard? Main menu, Tab, Multiplayer, Page Up or Down to Host. Down to the password box, Enter: "Typing. Enter accepts, Escape leaves"; type: "1 character", "2 characters". Log: `[text-box] typing in HostPasswordInput: the game says it takes keys`. On "Can't type in this box", send the next words of that line.
2. Does it keep it? Type ten letters without pause, wait ten seconds, type ten more. "Typing stopped" or log `keys waited for the box to have the focus back` means the loader's form takes the focus. Then check no letter of the password is in the game's name.
3. Is a password counted right? The number is what you typed. "Not accepted" after every letter means a masked box keeps its text elsewhere.
4. Are the wait, failure and password panels right? Direct Join to an address where nobody hosts: "Joining as" and the character, the wait's text and button, the failure's. `[cursor] in no part's list` or silence is a fault: keep the log.
5. As a guest, on a slow line if possible: Y, A on a slot, D on a potion, two skill keys as a pair and under blows, a tapped cast, the aura coming back, attacking while backing away, F on items, chests and townsfolk. "Refused" followed by the thing done after all means we don't wait long enough for the host: keep the log.

## Hosting and joining

1. Host: Enter on the name, type, Enter: the password box, not typing. Down the form: is each control called what the screen calls it? Left and Right on player count: the number alone. Is the chosen difficulty "selected"?
2. Host: "Unlisted, checkbox" with one comma. Right on Max Player Count at 8: "8", not "unavailable"; Left "7".
3. Backslash on Create Game: "Hosting as" and your character. Enter: the same words, and that character is in the game.
4. Arrows, Tab, letters and Enter in every list of the window, then Escape: the main menu has the character you left it on.
5. Browse: "Direct Join" first. Tab: the games. Enter on one: "Joining as". Page Up and Down turn the tab, cursor on its first control.
6. Search: Enter, a name, Enter. Backslash on any control leaves the search text alone.
7. Direct Join: Enter opens it on the address, nothing behind it reachable. Ctrl+V before Enter: "Enter first, then paste". After Enter, Ctrl+V reads the address back, in the password box only the count. Escape leaves the box, again shuts the panel, cursor on Direct Join.
8. A game with a password from the list, a wrong password, and Escape or Cancel while waiting.
9. Direct Join where no game is: "Joining as", "Loading", "Failed to join game" once, "Main menu". Log: without a `[failure]` line the words were the panel's own; `[ui]` lines stop after two turns with a count.
10. Browse with a game listed: open PLAYERS, then Extensions, go back: the game's name each time, never "unavailable".
11. Browse, on a game: "Normal, Vanilla" with its row; on Refresh or Search, neither.
12. A game's details, Extensions, J: "Extension. Version / Role" once, then the extensions. Keep the log: `[multiplayer] extensions:`.
13. Arrows fast over the list of games: only names, nothing is joined, details are of the last named. The same in a mercenary seller's list: nobody is hired.
14. Ctrl+Down in this window on something without lines: "Nothing more".
15. With a friend: hosting and Browse from both sides, to the end.

## As a guest

1. As a guest repeat the dialog checks: Escape on a question, a held Delete, choosing a class.
2. As a guest Alt+S, Shift+A and Ctrl+A answer as when hosting.
3. As a guest, W to a townsperson, S with monsters, S with an arrow: does release still stop you soon enough?

## With a friend

1. Chat: type a sentence with a, d, w, h, then hold an arrow: nothing attacks or walks. Send or close: arrows walk. Keep the `[typing]` lines ([what they mean](../keyboard-keys.md#while-a-text-is-typed)).
2. Say a line in chat and have a friend say one: the log's `[notice]` lines show how the game writes a chat line.
3. A friend writes during a fight: the line comes at the next silence. Too much mid fight?
4. Mercenary under a quarter then dead: "Mercenary 22", "Dead, Mercenary". A friend under a quarter: name and "life 22" once. Companions key: name, direction, distance, life if below half.
5. Trade: a friend changes the offer, adds gold, accepts: "Offer changed", "1000 gold offered", "Accepted", each with the name.
6. Friend as target, change level, Home: their name and direction, or out of reach.
7. Friend in the area, semicolon; alone, a second press names them again. Nobody there: "No players".
8. Friend ahead out of sight, choose them, F: you head for them, or "Blocked".
9. Friend explores a loop alone, over two screens off, and returns: H no longer names those rooms, a walk crosses them, Ctrl+O's share has not jumped. Send the `[known] roster:` lines, best from a guest: they say how often a distant friend's place arrives.
10. The same with the friend on another level that you enter afterwards.
