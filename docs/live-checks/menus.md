# Live checks: menus

The character screen, skill tree, lists of skills, settings and what menus say in general.

## First

1. T with a point: points, tab, a skill that can take one. Enter without moving: "Level N? Press again" and the next level's lines. Is the question ever cancelled by itself? Spending can't be undone: use a character you can spare.
2. Ask, then Ctrl (NVDA's hush) and Enter: the point is spent. Ask, then each of an arrow, J, backslash, Escape and T: the next Enter asks again. Held Enter or A spends nothing.
3. A skill the character is too low for, or missing a required one: "Needs: ...". Does the game's off state match what it lets you buy, on several skills? Is one off for another reason?
4. A skill not learned says 0. One raised by gear: which number is said?
5. Bag, empty slot, Enter: "Text chat". Type "aujd", Ctrl+A: each letter echoed, nothing happens in the bag. Escape: silence, and arrows work again. Log: `[typing] the keys are the text's: chat open=1 shown=1 box=1`.

## Skill tree and lists of skills

1. T with no points: the tab's name and one skill, "Name, level, key", nothing about "selected". Log: `[cursor] the menu goes in a set order`; `in no part's list` names a control to look at.
2. Left, Right, Page Up and Down: every tab in the drawn order with all its skills, closed tabs too, each level right after switching. Down from each tab is a skill of row 1.
3. A does the same as the second Enter: one point spent, "Name, level 1" for a new skill and the choices left. If the level is missing, the log's `skill 39 shows 0` says the icon's number wasn't found.
4. A on a skill too high for you: "unavailable" within half a second.
5. Shift+A, Ctrl+A, D: "unavailable", nothing happens. Alt+A asks first.
6. U and Shift+U go through the tabs; with no points "0 Skill Choices Remaining".
7. Character screen open too (C, then T): a press on a skill still asks twice.
8. J on a skill: "Needs:" and "Leads to:" at the end. With autodetail on, is the description read once?
9. Switch "A second press spends a skill point" off and on in Ctrl+S.
10. With a point, Enter on a skill twice, holding the second two seconds: "Name, level N" after you let go, no "unavailable".
11. Alt+S then Alt+A: each hand's skills, named by hand; the same key shuts the list. Alt+A clicks nothing in it. A on a skill: its name and the hand. Log: `[skill-choice] skill N: in the hand`.
12. In the inventory Alt+S still sorts and Alt+A still clicks with Alt.

## Windows, tabs and titles

1. C: "Character", the name and the points, "Character" once. A on "Defense": "Not on a button".
2. Alt+C with points to spend: "Character", the name, "10 Stat Points Remaining".
3. Inventory, skill tree, shop, turning tabs with Page Up and Down: the title or tab whole then the first place, no annoying pause, nothing cut off. An arrow at once: its cell straight away.
4. Ctrl+Tab and Ctrl+Shift+Tab move between panels: do they reach us, does the game do anything of its own? In play Ctrl+Tab still takes the nearest monster, also just as a panel closes.
5. Ctrl+Tab and Home between windows with the pointer left on the bar below: no "Inventory (I) (B)".
6. Shut the skill tree with T and the bag with I: no "closed". A trade the other player ends: "closed".
7. J on an item: a pause between the hints, with keys in them, "Hold Shift to Compare. Ctrl + A to Drop. Shift + A to Equip". On a skill, no "0" by itself.
8. In the inventory Enter does what it did before; in play it opens chat, also right after a menu was shut with Enter.
9. Drop gold box: Enter says "Typing", a number, Enter goes on to the next control; only Enter on the button drops.
10. In a game, a dialog other than cube or stash gold: the arrows of the main menu's dialogs, and Tab does not reach the game.
11. As before: arrows in the bag, stash, skill tree and waypoints, a dropdown and the key list scrolled past their edge, the hire list, a quest, "+" on the last attribute point, a belt put on or off.
12. With `menu-arrow-guard` on, a bounced arrow does nothing. An item says its cell and size.

## Settings

1. Ctrl+S, leave it a minute: the list is still open.
2. Ctrl+S on the main menu: Up and Down step the list, the characters stay put; Enter opens a group, Left and Right change a volume; held Down stops at the end silently. Shut it: the menu's cursor is where it was. The same over the bag, the name box, and in play, where arrows walk.
3. Settings, News, Space on an entry: "Status effects ending, off", then "... on".
4. Ctrl+S: the same settings in the same order; log has no "did not take" after `[settings] N saved, M to put back`.

## For the log

1. Keyboard, panels and focus against the game. Not opened yet: cube, Chronicle, loot filter, a cinematic; open each. An open dropdown says each row once. Quest log, waypoint, character, inventory, skill tree, trade, stash and options never differed (2026-12-29); the next step deletes old code on the strength of these lines.
