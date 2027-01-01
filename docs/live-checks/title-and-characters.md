# Live checks: title and characters

Main menu, character creation, loading screens and leaving a game.

## First

1. Delete a character made for it. Only a held key may delete: a tap or a held Enter let go early on Yes deletes nothing, held long enough the count runs from five as with A. Afterwards the cursor is on the row the game chose, and Enter plays that one.
2. Enter after moving fast over your characters: the one named last begins. Touching nothing, Enter on the main menu begins the chosen one. Arrow to another button, such as Settings, and Enter opens that. Log: `[menu-keys] Enter over a menu, kept from the game: ... clicked`.
3. Quit question. Main menu, Escape: the question once, then "YES, button", no "Confirmation Modal". Arrows and Tab move between "YES" and "NO". Enter on NO: the game stays and you are back on what you left. Enter on YES: the game exits. Log: `[window] ConfirmationModal opens with its question`, and on NO no `FrontEndNavigation ToExit`.
4. Difficulty dialog, on a character with Nightmare open: it opens on the highest open one, and a closed one says "unavailable".
5. New character's name box: "Character Name, text field", without "press Y". Letters typed before Enter do not get into the name. Enter: "Typing. Enter accepts, Escape leaves". A name, Enter: the next control.

## Main menu

1. Start the game: "Title Screen", "Press Any Key to Begin", then the mod's lines, with no copyright or loader's name. Log: `[cursor] the menu goes in a set order`, and `[cursor] order ...` for each key.
2. Down through all your characters and once more: the first. Up from the first: the last, also with a dozen or more. No "Start" or "End".
3. Hold Down: it stops on the last character and says nothing more. Press again: the first. With "Menus stop at their ends" on in Ctrl+S, Down at the last says it again, and the settings list stops with a knock.
4. Tab: "Multiplayer". Down through that list to "Exit" and round. Shift+Tab: the character you left. Right and Left do the same as Tab and Shift+Tab. Backslash: the name and "1/3". Home and End: first and last.
5. Tab, Left, Right, Home and End: does the game react to any by itself? Only the cursor should move.
6. More characters than fit on screen: Down and the wrap scroll each into view before it is named.
7. Tab to a button in the second list, Escape, NO, then Shift+Tab and Tab: the character and that button, both as you left them.
8. Options: "Options" whole, then "Video" with what the cursor is on. Create New: "Select Hero Class" whole, then the class.
9. Come back from a game, with several characters: the last one played, named once, and no "Reign of the Warlock".

## Making a character

1. Along the classes: each name once, then its description. A on a class: "Paladin, checked" at once, and going to the name box nothing cuts in. Hardcore: "Hardcore, checkbox, unchecked", then what it means, without the word again. Log: `[cursor] class Paladin chosen after`, about 100 ms.
2. Escape from the choice of class, also after moving there with arrows: "Create New, button" or the character the cursor is on, once, no other character first, and no "PLAY". Enter on Multiplayer: the window's words whole, no character among them. Is the name on the main menu later than it was?
3. Editing a name, "Anna": Left "a", Home "A", Left "A", Backspace "Blank", End "Blank", Delete "Blank". Left twice then x: "x", Backspace "x", and the name is not read again. In a password of three: Left "2/3", none of its characters. Log: `[field] a key moved, at 2`; -1 means the caret can't be read.
4. Creation, not typing: Tab walks the classes, the name and the buttons one by one, round at the end, and Shift+Tab goes back the same way. Does the game do anything of its own with Tab there?

## Loading and leaving

1. Alt+C, and H, on the loading screen that opens a game: "Loading". Hold the key for 200 ms first, then try a tap: one that falls wholly into a stall may still be lost.
2. Create a character and join: "Loading" once, then "Rogue Encampment" to its end, and only then the tutorial's question. Log: the question's line comes after the area's by as long as your voice takes.
3. Leave a game and press an arrow while the menu loads: it lands on what there is, a link without words is "button", and no "Learn More".
4. Escape opens the game menu: "Return to Game" once. Save and exit, then Escape on the main menu: "Main menu", "Title Screen", never "going to" anything. If a change of screen is silent for over a second, say which.

## For the log, or a local build

1. Join, change level, die, leave, join again. Log: `[services] 48 started or ready to end, 45 in each update.`, then `[session] joined`, `player ready`, `act`, `level`, one `[session] level 2 from 1` for each change, `resurrected`, `left`. Never `[services] ... threw` or `[session] ... failed on`. By ear: enemies and loot fall silent while the inventory is open and come back after it.
2. A patched game, in a local build: change one digit of the hash at 0x880550 in `TooltipChecks` (`src/widget_layout.h`). "Mod: off, reading in menus" at the title, and J on an item in the bag says "unavailable". Then put it back. The clean start reads `[features] Every check passed; nothing is off.`
