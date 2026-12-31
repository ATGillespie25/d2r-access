# Live checks waiting for a listener

Things proven only by automated tests. Each says what to do and what should be heard. Delete an entry once it
has been heard in the game, and turn a failure into a [bug](live-bugs.md).

"script: <name>" means that [a check script](testing.md#check-scripts) passed for it in the background. It has not been heard.

Before the first one: close the game, run `.\build.ps1`, start the game as usual, and check that it speaks.

## Walking, 2026-12-31

Unit tested, and measured in the background as a host. Not heard, and nothing was tried as a guest.

1. F on an enemy that stands behind something, so that the game will not walk the way there: within a few seconds "Blocked, going round", or "Out of reach" and its
   name. The character does not walk to and fro in silence.
2. A long walk up to an enemy or a chest, round corners: the character goes on without halting on the way.
3. A crowd, a doorway with somebody in it, and an enemy that runs off: no "Blocked, going round" or "Out of reach" where there was a way.

## The faster build, 2026-12-31

Scripts have played it (637dd8df). By ear, or by hand where a script can't:

1. "Cannot equip" or "Refused" just before the thing works after all: a wait was cut too short. And whether "Cannot equip" lands on the character's own "I can't use this yet".
2. Ctrl+A and Shift+A tapped quickly in the bag. A window opens as its key goes down now.
3. Yes held in the question whether to delete a character: only a held key may delete. On a character made for it.
4. With a dozen characters or more, Up from the first: the last is named.

## In play, from the runs in the background, 2026-12-31

Unit tested only.

1. Die with a skill key going down over and over: "claudetest was slain by Carver. You have died.", a moment later "Press ESC to continue.", and then "Continue". A key pressed during those
   words is "You are dead" at once, over them, and "Continue" follows it.
2. The same, and wait: no enemy is named after the death, and no "Used", "Refused" or "No enemies".
3. On the death screen Z, X, Ctrl+E, Ctrl+O, Ctrl+N, Alt+K, U, D and Alt+R: "You are dead" each time and nothing else. Back in town Alt+R says "Walking" if you ran before, so it did not
   switch. Backslash still says the screen again, Ctrl+S opens the settings, and A presses "Continue". (script: 06-dead-keys, in part)
4. Press F as soon as the death screen speaks, for the first time since you died: "You are dead", at once.
5. F on a shrine: "Used, Mana Recharge Shrine" whole, then "Your spiritual force recovers quickly.", or only the second. Neither is cut off.
6. Tab to a minion: "Fallen, down, 2. Minion". Then backslash: "Fallen, down, 2. Demon, Minion".
7. Tab to a unique: "Unique, Grief Tongue the Cold, up, 12. Extra Strong". F with nothing chosen: "Unique, Grief Tongue the Cold, down right". Its death: "Killed Grief Tongue the Cold".
8. In the Arcane Sanctuary, a teleport pad: "Teleport Pad, left, 12. Leads somewhere new".
9. An item you can't wear, A on its slot: the character's voice, then "Cannot equip: Required Dexterity: 21", and no "claudetest says".
10. Run until you can't: "Out of stamina", once, and nothing about stamina before it.
11. In the Blood Moor, once the Den is found, Ctrl+O: "Den of Evil, down, 206", without "To The".
12. In the settings, News, Space on an entry: "Status effects ending, off", then "Status effects ending, on".
13. A superior item on the ground, J: "Superior Javelin, left, 5".
14. Kill the last enemy in sight as something new comes into view, such as the way into the Den: "No enemies" first, then "Found, Den of Evil".
15. If "Refused" comes for a thing that the next F uses, keep the log: the line `[act] refused id=`.

## What the bag refuses, 2026-12-31

An earlier build of that day was played by scripts, as a host. As a guest nothing of it was tried.

1. A on a worn item, or on a potion in the belt: "In hand", and nothing after it. (script: 09-off-and-in-hand)
2. An item you can't wear, A on its slot: "Cannot equip" and why, as soon as you let go of the key. The character's own "I can't use this
   yet" comes in the game's voice at the same moment: does the one get in the way of the other?
3. Y in the middle of a blow: "Refused", at once. Y with no weapon in either set: "Weapon set 2, no weapons", at once.
4. Alone in a game, D on a potion that the game won't let you drink, if you find one: "Refused" and its name, almost at once.
5. As a friend's guest, on a slow line if there is one: Y, A on a slot and D on a potion. If "Refused" is followed by the thing
   done after all, keep the log: we don't wait long enough for the host.

## Moving over characters, Enter on a text, and D with an item in hand, 2026-12-31

Played by scripts in test copies, but for 4 and 5, which no script can reach.

1. On the main menu, Up and Down over your characters as fast as you can: only their names, never "Loading". Then Enter: the one named last begins. (script: 10-rows-quickly)
2. The character sheet, down to a resistance, Enter: "Not on a button", and no "Text chat". (script: 11-enter-on-a-text)
3. An item in hand, D over another item, on an empty cell and on a worn slot: "Refused" and the name of what is in hand. (script: 12-right-click-in-hand)
4. Multiplayer, Browse, on a game's details, Extensions, then J: "Extension. Version / Role" once, then the extensions. Keep the log: `[multiplayer] extensions:` tells why it came twice.
5. In the list of games, the arrows over the games as fast as you can: only their names, and nothing is joined. The details are those of the game named last. The same in a mercenary seller's list: nobody is hired.

## The skill keys without their half second, 2026-12-31

Unit tested only.

1. At an enemy you have to walk up to, play two skill keys as a quick pair, ten times: both are cast each time, in order. If one is ever left out, a quarter of a second is too short for your hands.
2. The same, but change your mind as soon as you hear the walk: the second skill is named and goes at once, and the first is not cast.
3. While several enemies hit you, tap two skills: both come, in order, and no "Refused".
4. Hold a skill at an enemy out of reach, and after "Out of reach" tap a buff: it comes at once.
5. As a guest, 1 and 3 again. "Refused" for a skill that the hand gets a moment later means that we don't wait long enough for the host: keep the log.

## The menu faults of the background runs, 2026-12-30

Unit tested only.

1. **D settles which button the game's own event means.** The number was read in the code and never tried. In test mode, where the click goes in as that event, D on
   a Minor Healing Potion with some life missing: "Drunk, Minor Healing Potion", and the log has no `AutoMap` line of `[ui]`. The map opens or shuts: the number is
   wrong. By hand the same event is used only in a window under 1280x720, for a place outside it: try D on one there too. (script: 01-d-drinks, without the log line)
2. The quest log, Q: "Quest Log", then in one line "Act 1. Den of Evil. Kill all the monsters in the Den." Never "Empty" first. Backslash at once: the quest
   again, not "Empty". Down to a quest not given: "Empty". (script: 02-quest-log, up to the backslash)
3. Leave a game: "Main menu", then the character, however long the loading takes. No "Learn More". An arrow meanwhile lands on what there is: a link without
   words is "button". (script: 03-leave-game, without the arrow)
4. Escape from the choice of class, having moved there with the arrows: the character or "Create New, button", and no "PLAY".
5. Options from the main menu: "Options" whole, then "Video" with what the cursor is on. Create New: "Select Hero Class" whole, then the class.
6. C: "Character", then the name and the points, "Character" once. A on "Defense": "Not on a button". (script: 07-windows, the title alone)
7. The bag and stash: Tab onto an empty belt "Belt. Key 1, Empty" in one line, onto equipment "Equipment. Head. Empty".
8. Page Up or Down from the shared stash to Personal with the cursor on the gold: the new tab, and no gold of the old one.
9. A on an item: "In hand", with nothing of the place before it. A on an empty cell: "Placed in Row 1, column 3" and silence. Backslash there names the item. (script: 04-item-in-hand)
10. A on the gold with 7 in the bag: "Drop Gold", then "text field, 0" with its number each time. Enter, 2, Enter, Down, Enter: "Dropped, 2 gold", then the gold
    row with "5 gold". Never "7 gold" after the box. The same with 0: no "Dropped". Deposit 2 with the stash open: what went where, once.
11. The skill tree without points: "0 Skill Choices Remaining" once. (script: 07-windows)
12. Ctrl+Tab and Home between windows, and the pointer left on the bar below: no "Inventory (I) (B)". (script: 07-windows, in part)
13. A with arrows in hand on a belt key: "Refused, Arrows". (script: 06-arrows-on-belt)
14. Ctrl+S, then leave it alone for a minute: the list is still open.
15. Typing "Anna", Left twice, then "x": "x". Backspace: "x". The name is not read again.

## The menu bugs of the second live run, 2026-12-30

Unit tested only.

1. Multiplayer, Browse, with a game in the list: open PLAYERS, then Extensions, and go back to the list. The game's name each time, never "unavailable".
2. With a point to spend, Enter on a skill twice, holding the second for two seconds: "Name, level N" after you let go, and no "unavailable".
3. In the bag, on items with others about, each time without pressing anything else: Shift+A, "Equipped: Buckler", then the next item. Ctrl+A, "Dropped,
   Buckler", then the next. Shift+A on something worn: "Unequipped: Crude Club, Inventory". Nothing is cut off, and the outcome always leads. (No script: a test run leaves out a click with Shift or Ctrl.)
4. The same, and an arrow at once after the key: the arrow's item, then the outcome.
5. D on a potion: "Drunk, Minor Healing Potion", then the next item. On a scroll of town portal: "Used", and its name. On a buckler, almost at once:
   "unavailable". On a scroll or tome of identify, and the cube: nothing of ours.
6. Take an item in hand with A and lay it down with A: "Placed in Row 3, column 8", whole, and its name does not follow. (script: 04-item-in-hand)
7. With an item in hand, A over two others: "No room". A, Shift+A, Ctrl+A and D on an empty slot: "Empty". An item you can't wear, A on its slot:
   "Cannot equip" and why. (script: 05-empty-slot, the empty slot)
8. J on an item: a pause between the hints, and keys in them, "Hold Shift to Compare. Ctrl + A to Drop. Shift + A to Equip". On a skill, no "0" by itself.
9. The gold in the bag, A (Enter is the chat there, "Text chat"): "Drop Gold", then "text field, 0". Right: "1". Left twice: "0", and "0" again. Down, Down, Down: "ok", "Back", "text field,
   0". Home, End and Tab stay in it. Ctrl+Tab: "unavailable". Enter on the box, 5, Enter: "Typing", "5", "ok". The same with the stash open, "Deposit".
10. In the bag, on a slot with nothing in it, Enter: "Text chat". Type "aujd", then Ctrl+A: each letter is echoed and nothing happens in the bag. Escape:
   nothing is said, and the arrows work again. The log: `[typing] the keys are the text's: chat open=1 shown=1 box=1`.
11. Direct Join to an address where no game is: "Joining as", "Loading", "Failed to join game" once, then "Main menu". In the log, look for `[failure]`: without that
   line the words were the panel's own. The `[ui]` lines stop after two turns, with one line on how many there were.
12. From character creation, Escape: "Create New" or the character the cursor is on, once, and no other character before it. Enter on Multiplayer: the
    window's words whole, and no character among them. Is the name on the main menu later than it was?
13. Host: "Unlisted, checkbox" with one comma. Right on Max Player Count at 8: "8", not "unavailable"; Left: "7".
14. Browse, on a game: "Normal, Vanilla" with its row. On Refresh or Search: neither.
15. Shut the skill tree with T, the bag with I, any window with Escape: no "closed". A trade the other player ends: "closed" is said. (script: 07-windows, the skill tree and Escape)
16. Typing a character's name, "Anna": Left "a", Home "A", Left "A", Backspace "Blank", End "Blank", Delete "Blank". In a password of three: Left "2/3", and
    none of its characters. The log: `[field] a key moved, at 2`. If it says -1, the caret can't be read.
17. Character creation, not typing: Tab walks the classes, the name and the buttons one by one, round at the end, and Shift+Tab goes back the same way.
    Does the game do anything of its own with Tab there?
18. Ctrl+Down in the multiplayer window, on something without lines: "Nothing more".
19. While Warriv talks, Down: his words again from the start. With recorded dialogue that isn't read out, what does the arrow say?

## Bugs of the second live run, 2026-12-30

Unit tested only.

1. Fill the bag, J to an item, F: "Refused, Short Bow", and the item still lies there. Make room and press F again: "Picked up". (script: 01-bag-full, with a chipped diamond)
2. Kill one of two while the other, chosen with Tab, runs off the screen: no "No enemies" while it lives.
3. Run over gold without stopping, then J: the pile isn't listed.
4. Drop an item and some gold in an empty place, close the bag, F: "Nothing near". J to the item, F: "Picked up".
5. Let a blow take you below a quarter life and press Z in the same moment: the life once.
6. J to a townsperson, then hold W: "Arrived", without the name.
7. Explore till H says "No unexplored ground", then Ctrl+O: "100 percent explored".
8. Press 1 to 4 on a slot with a potion: nothing from the mod. On an empty one: "Empty", also with Shift. Carry a potion in the bag as you do: if the
   game then drinks that one, "Empty" is wrong. The log's `[belt]` lines tell what was read.
9. Die: "claudetest was slain by Carver. You have died.", then "Press ESC to continue." and "Continue". Escape pressed as soon as you hear that goes to town at the first press. Is there a gap before
   "Press ESC", and does it bother you? Backslash afterwards: all of it again, with "Continue, 1/1"; at once, only what was said. (script: 08-death-words)
10. Enter an area explored in an earlier game, H and F to what is left. An edge of nothing but cliff may be offered once more, in the first game with this build, and in no later one. After each "No known way" send the
   log's `no way on foot` line.
11. On the death screen Q, F, W, H, I, 1 and Alt+C: "You are dead" each time. A or Escape goes on to town, where all of them work again. (script: 06-dead-keys, without I and 1)

## Answers cut in, the rest is kept as facts, 2026-12-30

Unit tested only, on stretches of the log from the owner's game.

1. Kill one of two and press Tab at once: the other's name, direction and number, whole, then "Killed Fallen". Does that still sound like the first one?
2. Kill one with others about and press nothing: "Dead" if its name was just said, else "Killed Fallen", once. The last one about: "No enemies" alone. (script: 03-kill-one-of-three)
3. Hit a pack with a spell that kills several at once: one line, "Killed 3".
4. J to a potion, F, then K while walking: the chest is read whole, and "Picked up" and the potion's name follow. With nothing else pressed: "Picked up" as you
   take it, with no wait worth noticing.
5. Tab to an enemy, X, then F: the mana, then the enemy's name again. Tab, then F alone: the name once.
6. Open the inventory with I: its title, then the first cell. I and an arrow at once: the arrow's cell cuts the title off.
7. Press any key during the tutorial's words, or during "Life 20": the key's answer comes at once, and the words don't come back.
8. Press X just as you cross into another area: the mana whole, then the area's name, before the game's banner is up, and nothing before it. In a terror zone
   "Terrorized" follows as the banner comes.
9. Drop below half life and drink at once, while something is being said: no "Life 48" afterwards.
10. Get "Life 48" to wait, and press the life key: the key's answer, and no "Life 48" after it.
11. Fight for a while with quests, gold and places about: none of them is said till no enemy is on screen, then one by one. Does an enemy you can't get at,
    behind a wall, keep them back for too long? Is "450 gold" for the whole fight welcome?
12. A friend writes during a fight: their line comes at the next silence. Is that too much in the middle of one?
13. Is the pause between two lines of news short enough? News goes out when the reader reports silence, one line at a time.
14. A skill key pressed in place of one not cast yet, at an enemy: the skill's name, then the enemy's, neither cut off.
15. Ctrl+S, Announcements: eleven rows, each on or off.

## No more arbitrary times in speech, 2026-12-30

Unit tested only; that NVDA tells when it falls silent was measured.

1. Tab to an enemy, wait ten seconds saying nothing else, kill it with others about: "Dead", without the name. Is the name missed after so long?
2. Poison an enemy, stay in sight and wait: "Killed Fallen" whenever it dies. Walk away from a poisoned one: nothing, and in the log "is gone: its death is
   not watched for any more".
3. Stand with the pad's target on two kinds of monster that trade places: each name once. Kill all of one kind and meet another: its name again.
4. Open the inventory, the skill tree and the shop, and turn tabs with Page Up and Page Down: the title or tab whole, then the first place, with no pause
   that annoys and nothing cut off. An arrow at once: its cell comes straight away.
5. Stand among a dozen things on the ground with Ctrl+I on: groups of up to four, one after the other without a pause between, and none of what you took meanwhile.
6. Press Tab through several enemies while running: each press goes on to another. Run a screen away and press it: the nearest again, unless that is your
   target already. The same with Page Down and with the companions' key. Kill the one just named and press Tab: the nearest again.
7. Take a detour to an unexplored area: across the border the area's name, then the way on, in the direction it has by then.
8. Arrive in a town and stand still: its exits are not said as found.

## F takes enemies first, 2026-12-30

Unit tested only.

1. With nothing chosen, an enemy on screen and a chest nearer than it, F: the enemy's name and direction, no number, and the walk or blow begins. (script: 04-f-takes-enemies-first, with an item for the chest)
2. Kill the last enemy beside a chest and press F at the same moment: "No enemies", and you stay where you are. The next F says the
   chest's name and goes to it, and so does the first one after "No enemies" was said by itself. Does mashing F walk you off too soon?
3. With nothing on screen to use and nothing chosen, F: "Nothing near". (script: 04-f-takes-enemies-first)
4. Hold a skill key through two kills of one kind of monster: "Fallen, left", then "Next, up", never "Killed" between. Hold it till none is
   left: "No enemies", without "Killed".
5. Unsummon with a chest or unexplored ground chosen, or nothing: "Refused, Unsummon".

## The multiplayer window, 2026-12-30

Unit tested only. **Do 1 to 4 first: the rest hangs on them.** Use a password that is used nowhere else, and search the log for it
afterwards: it must not be there.

1. **Does a box take the keyboard?** Main menu, Tab, Multiplayer, Page Up or Down to the Host tab. Down to the password box, Enter.
   "Typing. Enter accepts, Escape leaves", then type: "1 character", "2 characters".
   Log: `[text-box] typing in HostPasswordInput: the game says it takes keys`. If it is "Can't type in this box", the next words of
   that log line name what has the focus: send them.
2. **Does it keep it?** Type ten letters without a pause, then wait ten seconds and type ten more. "Typing stopped", or the line
   `keys waited for the box to have the focus back`, means the loader's form takes the focus away. Then look at the game's name: no
   letter of the password may be in it.
3. **Is a password counted right?** The number is what you typed. INFERRED: that a masked box keeps its text where others do.
   "Not accepted" after every letter means that it doesn't.
4. **Are the wait, the failure and the password panels what we think?** Their names come from the loader's file, not from a run.
   Direct Join to an address where nobody hosts: "Joining as" and the character, then the wait's text and its button, then the
   failure's text and its button. After each, `[cursor] in no part's list` or silence is a fault: keep the log.
5. Host: Enter on the name, a name, Enter: the password box, not typing in it. Down through the form: is each control called what the
   screen calls it? Left and Right on the player count: the new number alone. Is the chosen difficulty "selected"?
6. Backslash on Create Game: "Hosting as" and the character you chose. Enter: the same words, and that character is in the game.
7. Arrows, Tab, letters and Enter in every list of the window, then Escape: the main menu has the character you left it on.
8. Browse: "Direct Join" first. Tab: the games, if any. Enter on one: "Joining as" and the character. Page Up and Down turn the tab and
   the cursor goes to its first control.
9. Search: Enter, a name, Enter. Backslash on any control leaves the search text alone.
10. Direct Join: "Enter" opens it on the address, and nothing behind it can be reached with any key. Ctrl+V before Enter: "Enter first,
    then paste". After Enter, Ctrl+V reads the address back, and in the password box only the count. Escape in a box leaves the box,
    Escape again shuts the panel, and the cursor is on Direct Join.
11. A game with a password from the list, a wrong password, and Escape or Cancel while waiting.
12. The other boxes, which now want Enter first too: the name of a new character, and drop gold.
13. With a friend: 4 to 6 and 8 from both sides, to the end.

## The main menu and dialogs in a set order, 2026-12-30

Unit tested only. The log says `[cursor] the menu goes in a set order`, and `[cursor] order ...` for each key.

1. Start the game. "Title Screen", "Press Any Key to Begin", then the mod's lines, with no copyright or loader's name.
2. Main menu: the chosen character. Down through all of them, and once more: the first. Up: the last. No "Start" or "End".
3. Hold Down: it stops on the last character and says nothing more. Press Down again: the first.
4. Tab: "Multiplayer". Down through the whole list to "Exit" and round. Shift+Tab: the character you left. Right and
   Left do the same as Tab and Shift+Tab. Enter on the character begins that character's game.
5. Backslash: the name and "1/3". Home and End: first and last.
6. Does the game react by itself to Tab, Left, Right, Home or End on this screen? Nothing but the cursor should move.
7. Escape, then any of Left, Right, Up, Down or Tab: between "YES" and "NO". Enter on NO: back on what you left.
8. Come back from a game: the last played character, named once, and no "Reign of the Warlock".
9. A character with Nightmare open: the difficulty dialog opens on the highest open one, and a closed one says "unavailable".
10. In a game, open a dialog (Cube or stash gold aside): the same arrows, and Tab does not reach the game.
11. Delete a throwaway character: the cursor goes to the row the game chose, and Enter plays that one.
12. More characters than fit on screen: Down and the wrap scroll each into view before it is named.
13. Tab to a button in the second list, Escape, NO, then Shift+Tab and Tab: the character and that button, both as you left them.
14. The other menus moved to new files and should be as before: arrows in the bag, stash, skill tree and waypoints, a dropdown and the key list
    scrolled past their edge, the hire list, a quest, "+" on the last attribute point, and a belt put on or taken off.
15. Ctrl+S, "Menus stop at their ends": at the last character Down says it again. The settings list stops too, with a knock.
16. Ctrl+S on the main menu: Up and Down step through the list and the characters stay put. Enter opens a group, Left and Right change
    a volume. Hold Down: it stops at the end, silently. Shut it: the menu's cursor is where it was, and the arrows are its own again.
    The same over the bag, over the name box of character creation, and in play, where the arrows walk.

## The bag, stash, equipment and belt in lists, 2026-12-30

Unit tested only.

1. I: "Inventory, items: N", then the first item. Down and Up through the items, each once. Is the item named once?
2. Tab, Shift+Tab, Left, Right: equipment, belt, and with the stash open the stash and its tab. Each comes back to where
   you were.
3. Pick an item up. The arrows go by cell and say "Free" or "Over" with row and column. Is it clear what was picked up,
   and in what order with the cell? Put a 2 by 3 item down on the cell that was spoken: does it land there?
4. With a gem in hand, over a socketed item: are its free sockets said?
5. U with an empty hand, and with an item in hand, in a full bag too.
6. Alt+S: "Sorted" and the room, once, before the item. Also on an already sorted bag.
7. Shift+A to equip a sword over a weapon, and with a full bag on worn armour ("Refused, name. No room"). Ctrl+A on a worn
   item with the stash open.
8. Ctrl+Tab and Ctrl+Shift+Tab move between panels: do they reach us, and does the game do anything of its own? In play
   Ctrl+Tab still takes the nearest monster, also just as a panel closes.
9. Home and End: first and last, with the settings list over the bag too, and nothing else said.
10. Stash tabs with Page Up and Down, a gem tab with gems and with none, a shared page: what is said, and is the tab heard?
    Is the stash's tab heard on opening it, "Personal. Inventory, items: N", once and before the first item? And
    whether a cube can be used beside it (no longer said)?
11. Equipment: is each slot named, empty and filled ("Head. Empty")? Belt: "Key 1", upper rows, the count.
12. A shop, the cube alone, trade and the mercenary's screen are as before. The classic game's panels too.
13. As a guest in another's game: Alt+S, Shift+A and Ctrl+A answer as when hosting.

## Arriving in town, 2026-12-30

Unit tested only.

1. Turn the townsfolk announcer on (Ctrl+N), then join a game in camp: the area's name first, then the townsperson nearest you.
2. Say a line in the chat, and have a friend say one. The log's [notice] lines show how the game writes a chat line, which is what
   leaving your own character's voiced lines unread waits for.

## Why a key did nothing, 2026-12-30

Unit tested only.

1. Die, and press a skill key and F: "You are dead".
2. In the game's options turn the life orb's text off, and press Z: "Life unknown" at once, then what to turn on.
3. Swap weapons with Y in the middle of a cast, so that the game refuses: "Refused".
4. Any "Mod: can't read the world" or "Mod: off, ..." heard in play: keep the log.

## The skill tree in lists, 2026-12-30

Unit tested only. Spending can't be undone, so use a character you can spare.

1. T with no points: the tab's name and one skill, "Name, level, key". Nothing about "selected" or "not selected". Log:
   `[cursor] the menu goes in a set order`; a line `in no part's list` names a control to look at.
2. Left, Right and Page Up and Down: every tab in the order it is drawn, its skills all there. Do the tabs that are not
   open list their skills (their buttons must exist in the game's memory)? Is each tab's level right after switching?
3. A skill not learned says 0. One raised by gear: which number is said?
4. With a point, T: the points, the tab, and a skill that can take one. Without moving, Enter: "Level N? Press again" and
   then the next level's lines. Is the question ever cancelled by itself (a tooltip that counts as a panel, a rebuild)? (script: 07-spend-a-point, in part)
5. Enter again: one point spent, "Name, level N. ... Skill Choices Remaining". The same with A. (script: 07-spend-a-point, without A)
6. Ask, then Ctrl (NVDA's hush) and Enter: the point is spent. Ask, then each of: an arrow, J, backslash, Escape and T again. The next Enter asks again. Hold
   Enter or A down: nothing is spent.
7. A skill the character is too low for, and one whose required skill is missing: "Needs: ...". Is there a skill the game
   has off for another reason? Does the game's off flag agree with what it lets you buy, on several skills?
8. Shift+A, Ctrl+A, D: "unavailable", nothing happens. Alt+A: asks first.
9. U and Shift+U go through the tabs; with no points, "0 Skill Choices Remaining".
10. With the character screen open too (C, then T): a press on a skill still asks twice.
11. J on a skill: "Needs:" and "Leads to:" at the end. With autodetail on: is the description read once?
12. Switch "A second press spends a skill point" off and on in Ctrl+S.
13. With the controller, A on a skill is the game's and spends at once.

## The small fixes of 2026-12-29

Unit tested only. The first is best held for 200 ms, and then tapped: a tap that falls wholly into a stall of the loading may still be lost.

1. Alt+C, and H, on the loading screen that opens a game: "Loading".
2. Talk to Akara: "Akara. talk", and "talk" is not said again.
3. D on an empty cell: "Empty". Sell something unidentified: its name without that word, and the gold.
4. A waypoint opens with "Act 1". Its other tabs are named once each, by the act.
5. After a death, K beside the corpse lists it once, without the place of death.
6. Let a worn item break: "Broken" and its name, not the slot.

## What a game patch has switched off

The clean start is right in the log (2026-12-29): `[features] Every check passed; nothing is off.` The rest is unit tested only.

- In a local build change one digit of the hash at 0x880550 in `TooltipChecks` (`src/widget_layout.h`): "Mod: off, reading in menus" at the title, and J
   on an item in the bag says "unavailable". Then put it back.

## Open panels and focus, compared with the game, 2026-12-29

For the log, not the ear. The next step deletes old code, and these lines say whether it may go.

1. Keyboard, run 2026-12-29: quest log, waypoint, character, inventory, skill tree, trade, stash and options never differed. The main menu's four panels
   are now closed once, half a second or more after the loading screen, and nothing else was overruled in two games. Not opened yet: the cube, the Chronicle, the loot filter, a cinematic. An open dropdown says each row once.
2. Controller: the same, above all open dropdowns, the character list, the Chronicle, the loot filter and the belt. `[focus] geometry answered` names each
   place where the game's own focus was not enough.

## Routes round whoever stands still, 2026-12-29

Seen once in the log that day, on the way to Warriv; the rest of the walks in the camp had nobody in the way.

1. In the Rogue Encampment, F at the waypoint or the way to the Blood Moor with Kashya, Charsi or a scout in line: you arrive without "Blocked, going
   round". In the log: `[keyboard] walk: round who stands at X,Y`.
2. In the Den of Evil, F at something past a Fallen that stands still in a passage: the same, or `up to who stands at X,Y ... no way round`, and then the
   words of a stall.

## The large files split, 2026-12-29

Nothing should sound or read differently. Unit tested only. What would show a mistake:

1. Ctrl+S: the same settings in the same order, and in the log no "did not take" after `[settings] N saved, M to put back`.
2. The scanner lists every kind of thing it did: enemies, townsfolk, players, chests, doors, exits, portals and items, each once and by its right name.
3. Leave a level and come back: `[terrain] level=N ... loaded:` with counts above zero, and known places are not announced again.
4. Z, X and low life speak as before. In the tutorial, no message is repeated or skipped.

## One walk for F, W and the skill keys, 2026-12-29

Run live that day and right in the log: F at an enemy on and off the screen, a held key through several kills, W going on after a tap, an aura given back.
Not seen yet:

1. Hold a skill key at an enemy behind a barrel or in a crowd: "Blocked, going round" and you get there, or "Out of reach". You never run off the screen
   or change enemy while the chosen one lives.
2. Hold Attack with a spear or polearm, then with a short weapon: `[keyboard] fight: melee range N` changes with the weapon, and the blows land.
3. Tap Teleport at open ground: silence. Hold it where it can't land: "Refused, Teleport", once.
4. The hand gets its skill back about half a second after a cast. Is that too late for an aura?

## One owner of the game session, 2026-12-29

Run live that day and right in the log, but for a death; nobody has listened. In the log: `[services] 48 started or ready to end, 45 in each update.` at the start; `[session] joined`, `player ready`, `act` and `level`
on joining; one `[session] level 2 from 1` for each change; `resurrected` after a death; `left` on leaving; and the joining again with a higher number.
Never `[services] ... threw` or `[session] ... failed on`. By ear: enemies and loot fall silent while the inventory is open and come back after it.

## One owner of walking, 2026-12-29

Run live on 2026-12-29 and right in the log, but for 2; nobody has listened.

1. Hold an arrow, press F at something far off, let go of the arrow: the walk goes on. Hold and let go of an arrow, W and S in turn: each stops the
   character.
2. Hold a skill key at an enemy and let go right after the first blow: what became of the blow is still told. One that the game refuses says "Refused"
   once, about a second after the blow.
3. Ctrl+R some way into a level: `[keyboard] retreat to`. A border crossed on foot leaves no `[keyboard] stuck` line.

## One shared target

1. With several monsters on screen, press Tab until you hear a farther one, then hold A. That one is attacked and
   no other name is spoken.
2. Keep holding until it dies. The death is spoken, then the next enemy's name, and the attack goes on.
3. In Ctrl+S, Enemies, turn off going on after a kill, and repeat. Only the death is spoken, and the attack stops
   until you press again.
4. Scan to a chest across the level and press F. The character walks there and opens it. Press Tab on the way: the
   walk must not turn aside.
5. Choose a monster far off the screen and press F. You hear its name, the character walks up to it and strikes once.
6. Press F with nothing chosen and no enemy on screen. It names the nearest loot or chest and takes it. Beside an exit, a waypoint or a townsperson alone: "Nothing near".
7. Hold a bow or spell attack while monsters close in. You stay where you are.
8. Turn on the game's Quick Cast Skills. Choose a farther monster and press the key of a skill that flies. That
   monster is hit, and the log shows `aimed=1`. Nobody has ever confirmed this one.
9. With a friend as the target, change level and press Home. You hear their name and direction, or that they are out
   of reach.

## The jump keys

Turn the loot filter off (LB on the controller) unless a step says otherwise.

1. At load the log says `[keyboard] 73 of 73 keys registered`, and nothing about a key bound to something else.
2. In the Rogue Encampment, press apostrophe several times. Each townsperson is named once, nearest first, as "Akara,
   up, 12"; past the last, the nearest again. Shift+apostrophe goes back, and past the first gives the farthest, neither saying "Start" or "End". You never
   move.
3. In the Blood Moor, press L. Each way out is called after where it leads: "Den of Evil", not "To The Den of Evil". A
   direction never sounds like part of a name.
4. Drop three items and press J. Each is named once. Have the first one picked up, or pick it up, and press Shift+J until
   the list ends: it isn't named. Then turn the loot filter on: what makes no sound is not named either. (script: 02-jump-items, without the loot filter)
5. Press K near a chest, use it with F, and press K again. The opened chest is not named.
6. With several monsters moving, press Tab again and again. Each is named once before the first is named again. Attack without
   Tab, then press Tab at once: it names another monster than the one you're fighting.
7. Press H, then F. "Unexplored, up right, 30", then on arrival "Arrived". H
   alone must not move you. Compare with the automap or a sighted friend: is it the ground they would go to first?
8. In the Arcane Sanctuary, use H and F until nothing is left on foot. H then names ground past a teleport pad, F goes to
   the pad, and F there uses it.
9. In the Chaos Sanctuary, press K. Shut seals are "Seal 1" to "Seal 5". Open one and press K again: it is "Opened,
   Seal 3" where it stood, with the number of seals left. Repeat with a seal a friend opens.
10. With a friend in the same area, press semicolon. When they are alone, a second press names them again. With nobody there:
    "No players".
11. Press J in the inventory: it still reads the description. Alt+K, Alt+L and Alt+J go through the tutorial's messages.
12. Step a few monsters out with Tab, then press Ctrl+Tab: the nearest is named, and named again at each press. Tab then
    goes on to the second nearest, not twice at one press. Hold Ctrl+Tab: it is said once. The same with Ctrl and H, J, K,
    L, semicolon and apostrophe. In a menu and in chat none of them does anything.
13. Listen for a pause between a press of K, L or H and the voice in a large level such as the Flayer Jungle, and keep the
    log if there is one. These presses read the whole level afresh.

## The act key and the Alt row

1. Choose a monster on screen and press F once: one blow, walking up first if it is too far. Hold F: still one blow.
   Repeat with a bow in hand, and with Shift+F, which must not take a step.
2. Press F twice quickly at a monster. The second blow follows the first, or you hear why not.
3. Choose a friend and press F: you walk to them. Choose a waypoint, a townsperson, an item and stairs, and press F at each.
4. Press Alt+Q in play: the quest log opens and is read. Alt+Q again shuts it, and so does Escape. The same with Alt+C and
   the character screen. Hold each for two seconds: it opens once. If you hear "Unavailable", send the log's `[cursor] screen:`
   line: the game's small menu of buttons may be folded away.
5. Press Alt+S, then Alt+A: the right hand's skills, then the left hand's, each named by its hand. The same key again shuts
   the list. Nothing in the list is clicked by Alt+A.
6. In the inventory, Alt+S still sorts and Alt+A still clicks with Alt.
7. Press Alt+R and walk with the arrows and with F: "Walking" or "Running", and the steps match. Restart: the choice is kept.
8. Type a line of chat with F, Q and D in it. Nothing opens and nobody moves.
9. In the inventory press Q, F or J, keep it down and close the inventory. Nothing is cast, used or named until you let go and press
   again. The same with Ctrl+R after "repair all" at a smith, with an arrow first pressed in the inventory, and with a key held while
   a conversation or a chat closes.
10. Walk with F and hold End for two seconds: "Stopped", once, and Home still names the target. The same while you hold a skill key.
    Hold Y: the weapons are swapped once.

## What came of an order

The log's `[act]` line after each gives the sign that was read. Report every "Refused" for something that did happen.

1. Pick up a ring, a potion, a scroll while carrying its tome, a key onto a stack, and gold. "Picked up", with the name when something else was said since.
   Gold: the pile is "42 gold" with its direction, and taking it is "Picked up", never "Gone". Choose a pile, press something else, F: "42 gold".
   Then the same with a friend in the game: the scroll and the key are still "Picked up", not "Gone" or "Arrived". A "Gone" for one you got means the
   tome's count is not read as expected: keep the log.
2. Pick up an item with the inventory full: "Refused" and its name. Let a friend take an item you are walking to: "Gone". (script: 01-bag-full, the first sentence)
3. Open a chest, a door and a shrine: "Used". Try a locked chest without a key: "Refused".
4. Talk to a townsperson, open the stash and take stairs: no outcome is spoken, only the conversation, the panel, the area.
5. Touch a waypoint not lit before. Does its panel open by itself? If not, you hear "Arrived, Waypoint".
6. Walk across an area border with F: only the new area's name. Take a teleport pad: "Teleported" alone.
   Then stairs and back at once: F again as soon as the new area is named. "Waiting" and the name, and within 3 seconds you go, without another
   press. Again with an arrow, End or a portal that closes meanwhile. The log: `[way-out] ...: kept for N ms`, then `the wait is over`.
   Hold F down until the new area is named, let go, and press it again: it must work. The log should have `[keys] act went down and the loader
   reported nothing for 50 ms: taken all the same`. A press that does nothing and leaves no line is a bug. Is there ever such a line for a key you only typed?
   Walk with F at something behind a barrel or an animal that moves (one that stands still is now gone round): about two seconds after you stop you hear "Blocked, going round" or "Blocked" and the name.
7. Strike a monster with F: no "Refused" while blows land. Without mana for the skill: "Refused".
8. As a guest on a slow connection, repeat 1, 3 and 4. A "Refused" followed by "Used" or "Picked up" means that a second is
   too short there.
9. Press F on a chest and at once an arrow, End or another F: nothing is said of the first. Then hold an arrow and press F on a
   chest a few steps off, the arrow still held: you walk to the chest, "Used" is heard, and then you walk on by the arrow.
   The same with Ctrl+R and Shift+Home. Let go of the arrow on the way: you still get there.
10. Use a well and a lever: "Arrived" and the name, unless something changed.

## W and S

Numbers to change when something sounds wrong are listed in [toward and away](back-away.md#to-tune-by-ear). Keep the log's
`[steer]` lines.

1. Choose a townsperson and hold W. You hear the name only if it wasn't just said, then "Arrived". Nobody is talked to. Let
   go halfway another time: the character stops within a step or two, not at the old destination.
2. Choose a way out and hold W. You stop beside it, still in the same area.
3. Hold W at a monster that walks about, without attacking. After "Arrived" you stay with it and hear nothing more.
4. With no target, press W, then S. "No target", then "No enemies". The game's skill list must not open with S, nor with
   Shift+S, in play.
5. Hold S with a few monsters close by. One direction is said at once and the distance grows (press Tab after). It must not
   turn back and forth or stop and start. Hold it for ten seconds and count how often it speaks.
6. Repeat in the Den of Evil with monsters behind you in a passage: it follows the passage. In a dead end it runs to the end and
   says "Blocked" once.
7. Let yourself be surrounded and hold S: "Blocked", once. When one dies and a gap opens, it leaves by it.
8. Choose a champion or boss among its followers with Tab and hold S. It is the boss you get away from most.
9. Run from monsters until they are gone, still holding S: "No enemies" about three seconds after the last left the screen.
10. Hold S, press and hold an arrow, let the arrow go: S goes on. The same with W, and with S and then a skill key: when that comes up, S goes on. Hold a skill key, then S, then an arrow, and let go of S and
    then of the arrow: the attack goes on.
11. Hold S and then Shift, and let go of Shift: it goes on without a stop or a second announcement. Let go of S: it stops. Open the inventory while holding S, and close it: nothing moves until S is pressed again.
    The character stands still as soon as it opens, not a screen farther on. The same when you switch to another window.
12. Choose a way out and hold W. Beside it press F, W still held: only the new area's name is said, and you stand still. The
    same with S held: it goes on.
    Then hold W to a way out past a few monsters and tap a skill at them: each is named and struck, and you go on to the way out.
13. Hold W beside a chest and press F: "Used" is heard to its end, and nothing after it. Hold S near enemies and press F at a
    portal that is slow or refuses: about a second later you are backing away again.
14. Hold a skill key, then S in the middle of a blow, and hold S while monsters are hitting you. The direction is said at once, and you
    run as soon as the blow is over. You never stand for a second. The log has no `[steer] away: refused` line from it.
15. Die while holding S, and again while holding a skill key and then an arrow. Nothing is said after the death but the death screen,
    and back in town nothing moves or strikes until a key is pressed again; an arrow still held may walk.
16. Repeat 1, 5 and 10 as a guest in a friend's game. Does the release still stop you soon enough?
17. Is a monster that has not come on screen yet ever run into? Are 24 subtiles ahead enough, or too much?

## The skill keys

Use a character with an attack spell, and a Paladin with an aura for 5 to 7. Turn the game's Quick Cast off until 12. Keep the log: the lines
`[skill-key]` and `[skill-assign]` settle most of it. **Do 1 first:** everything else rests on it.

**Two questions the code can't answer.** Turn on `access-actions log on` and keep the log.

- **Does the hand change at once, or when the server answers?** Alone it is at once: `waited=15` and `16`, 2026-12-27. As a guest, tap Q for a skill no hand holds. In its `[skill-key]` line `waited=` is
  about one update, 16 ms, if at once, and about the connection's round trip if not. If a hand is seen to change, change back and change again
  ("the hand holds 99 instead of 36"), say so: that needs more work.
- **Is every order a cast?** The server takes none in the middle of one (2026-12-27). Hold Q at an enemy that lives for ten seconds, then tap Q twice, and Q then R, each about
  200 ms apart: the mana must fall for every order. In the log each has `[actions] skill order ... taken=1 count 7 -> 8 ... 520 ms long`, and held they are
  530 to 560 ms apart. If one costs no mana, the time is too short; if you hear a gap, too long. Then the same with other skills, with a blow, with a skill of several blows
  such as Zeal, and with gear that casts faster, which must shorten both the length and the gaps.

1. **Assigning,** with a new character, whose slots are empty. Press Alt+S: "Right Mouse-Button Skill", then the first skill's name alone, without its damage or
   anything about F1. Walk to a skill and press Shift+Q. You hear "Fire Bolt, Q", once. The log has `[skill-assign] slot=0 skill=36 had=0 taken=1` and
   `slot 0: 36 instead of -1`. Put another on Q: the new one, then "Replaced, Fire Bolt", heard to the end. If you hear "Refused", our way of assigning is
   wrong: say whether F1 works there. Then walk the list: "Assigned to Q". Assign once more and close the list with Q still down: nothing is cast.
   Restart the game: the key still casts it. The same for the left hand with Alt+A.
   Open the list again and press Escape, once tapped and once held: the list shuts, nothing is said, and the pause menu stays shut. The log has
   `[menu-keys] Escape: the list of skills is shut` and `ClosePanel SkillSelect`, and no `OpenPanel` of `PauseLayoutGarden`. Escape once more opens the pause menu.
2. **A tap.** Tab to an enemy, tap Q. One cast, and no word if you had chosen it. Tap as fast as you can: each tap is one cast. The cast goes out within
   30 ms alone (2026-12-27); is there a delay you would notice in a fight?
3. **Holding.** Hold Q: it goes on, as fast as the game's own quick cast, names the next enemy after a kill, and stops when let go. With after-kill-nearest off it stops at the kill. Hold Q, then E as
   well, then let go of E: Q goes on.
4. **Range.** Tap a melee skill at a far enemy: one walk up, one blow, the name heard once. With Shift it swings where you stand.
5. **The aura comes back.** With an aura on the right hand that is also on a key, cast with another right-hand skill. A second later the
   aura is on again, with no word. The log has `giving the right hand back skill 99 by slot 2: taken=1`. Do the same with the aura on no key, and with Attack in the right hand
   and assigned only in the left list: the same, with `by itself: taken=1`. "Off, Prayer", "Right skill, Fire Bolt" or `could not be given back` is a bug.
6. **An aura's key** switches to it, says it, and it stays.
7. Tap two skills quickly one after the other: both are cast, in that order, and the aura comes back, not the first skill. The same at an enemy you have to walk up to. Then tap one,
   wait a second while you walk, and tap the other: its name is said and only it is cast. Tap one key twice on such a walk: two casts, no pause in the walk.
   Do it as a guest too, as fast as you can. Swap weapons, or open the inventory, right after a cast: is the
   hand right afterwards?
8. **Teleport.** With an arrow held, with S held, at an exit chosen with L, and with no target: "No target". Hold it: hop after hop.
   Then the escape: hold S, tap Teleport and let go of both at once. You must land away from the enemies, never on your target. Hold both, and let go of
   S first: the hopping ends. Do it with a pack in the direction you flee, and say if you still land in one: the log has every aim. Is the
   side it lands on ever a surprise?
9. **Backing away.** Hold S and tap an attack: it casts and you go on backing away. How long do you stand? Tap Blizzard: it lands on the target.
10. **When it can't be.** Cast with no mana and in town: "Refused" once, within about a second. With nobody about: "No enemies".
    Tap an attack with nobody about while something else is being said: "No enemies" cuts in.
    Hold an attack until the mana is gone: "Refused" once, and the arrows walk again. The same with a corpse skill. "Refused" while mana is left is a bug.
    A cast the game won't take has `taken=0` in its `skill order` line.
11. **Under blows.** Let several enemies hit you and tap the key. The cast must still come. "Refused" here is a bug.
12. **Quick Cast on,** press F1 with nobody about: "No enemies", and no cast is heard. Kill with a quick cast, and with poison: "Dead" as it happens.
13. **Dying** with a skill key held: after coming back nothing is cast until you press again.
14. As a guest in a friend's game, repeat 2, 5 and 9. If "Refused" is said though the cast came, the connection is slower than our half second.
15. **Skills with a target of their own.** Telekinesis at a chest, a potion and an enemy chosen with the scanner; Taunt with nothing chosen; Iron Golem at a
    metal item on the ground; Enchant with a friend chosen, and with none. Each acts on what was chosen, or says why not.
    Telekinesis says "Picked up", "Used" or "Refused" with the thing's name; a kill by it is "Dead". A ring it can't take is "Refused".
    Telekinesis at a town portal and at stairs: "Refused" and the name, and nobody goes anywhere. At a waypoint its menu opens.
16. **An order after a tap.** Tap a skill and at once F at a chest; then Shift+Home; then Ctrl+R. The first two cast, then go. Ctrl+R goes at once. The log has
    `[keyboard] act: after the skill key before it`, or `[speech] silent, replaced, skill key: ...` for a tap that gave way.

## Directions are the arrow keys

1. In the Rogue Encampment, scan to someone 10 units or more away and hold the arrows it says. The distance falls and the
   direction stays the same until you are close. Try one that says a single word and one that says two.
2. In a maze level such as the Den of Evil, press Ctrl+Y. Every passage is up, right, down or left, never two words.
   Hold the arrow for one: the character walks toward that wall, not sliding along another.
3. Press Ctrl+E for a route and walk it by holding the arrows of each leg. Doorways are crossed on a single arrow.
4. Hold up. A sighted friend sees the character walk toward the top right corner of the screen. Hold up and left: straight
   up the screen.
5. Walk around something that sounds, such as an item. It still sounds lower when it is toward the bottom of the screen,
   as before: called right, down or down right, not only down.
6. In Ctrl+S, Navigation, step "Directions" through compass points and clock hours. The same thing goes from "up" to "north"
   to "12 o'clock". Restart the game: the choice is kept.
7. On the controller, push the stick up and to the right to walk toward something called "up".

## Walking over known ground

Keep the log: its `[known]` lines tell what was counted and why a walk was or wasn't limited.

1. Walk to an exit you have already heard, with only explored ground between: the same as before.
2. In a new level, choose a waypoint or exit listed past unexplored ground and press F. Nobody moves, and you hear "No known
   way" and its name, then an unexplored place with a direction and number. Press H: that same place. Press F: the
   character walks there. Go on until F on the exit works.
3. Turn on "Walk over unexplored ground" in Ctrl+S, Navigation, and repeat in a new level: it walks at once.
4. With a friend ahead and out of sight, choose them and press F. The character heads for them, or you hear "Blocked".
5. Let the friend explore a loop alone, more than two screens away, and come back. H no longer names those rooms, and a
   walk crosses them. Ctrl+O's share must not have jumped. Send the `[known] roster:` lines: they say how often a distant
   friend's place arrives, best as a guest.
6. The same with the friend on another level that you enter afterwards.
7. In the Arcane Sanctuary, H and F still get you through the teleport pads.
8. Walk about in the Flayer Jungle, then press H and F there. Listen for stutter or a pause, and compare the `ms=` of the
   `[known]` lines with the `[survey] slow pass` lines.
9. Press F within a second of entering a level: the walk may not be refused for want of reading the map.
10. Hold W toward the target of step 2: the same words as with F, once. Hold S among enemies at the edge of explored
    ground: you still back away over it.
11. Cast Teleport at the target of step 2 until it says "No open ground toward" it. Then hold an arrow and cast: you go on.
12. Choose an exit behind a shut door and press F: "Blocked", then the door and where it is. Press K, then F: it opens.
13. Swing or cast in place, and press Shift+Home or F on something far while still at it. You set off when the blow is over,
    and don't hear "Blocked" on open ground. The same while being hit.
14. In the Blood Moor, from far off, L until Cold Plains, then Shift+Home once: the character goes through the corridor and into the Cold Plains, with no
    "Blocked". In the log one `cross into Cold Plains: on to`, about 5 past the border's x, 5320 in the map of 2026-12-27. The same with W, and at the Monastery Gate.

## Changing screens

1. Create a character and join: "Loading" once, then "Entering The Rogue Encampment" to its end, and only then the tutorial's question. In the log
   the question's line comes after the area's by as long as your voice takes, not 1.5 seconds.
2. On character creation, go along the classes: each name once, then its description. Hardcore: "Hardcore, checkbox, unchecked", then what it
   means, without the word again.
3. Open the game menu with Escape: "Return to Game" once. Save and exit, then leave the main menu with Escape: "Main menu", "Title Screen", and never
   "going to" anything. If a change of screen is silent for longer than a second, say which.

## Speech queue

- In a busy fight, press Tab quickly several times. Waiting news, such as a quest update, is still spoken once it is calm.
- Let life fall through 25 and then 10 percent. "Life 23" cuts in at once, whatever is being said.

## The tightened speech

Settings that were never touched take the new defaults by themselves.

1. **Life:** take damage in a fight. "Life 48" waits its turn, 25 and 10 cut in, and healing says nothing. Is 25
   the right line, or does it cut in too often? Press the life key: "Life 23, 47 of 203", then any poison or curse.
2. **Mana:** cast until it is low. One "Mana 18", and nothing more until it has been well up again.
3. **Effects:** get poisoned and cursed. "Poisoned", the curse's name, and no word when they end.
4. **Drops:** kill a champion or open a good chest. Rares, sets, uniques and runes are said once as they land,
   with a direction, and white items are not. Teleport or change area: what lay there already is not said.
5. **Your own drop:** drop a rare from the bag. It must not be said as a drop. If it is, the game gives the item a new
   id on the ground: keep the log.
6. **Gold:** walk over several piles in a row. One "450 gold", once it is calm.
7. **Quiet places:** walk past townsfolk, items and named places. Nothing is said, and the area's own name still is. If
   items are still named as the controller's own target passes over them, say whether that helps.
8. **Bosses:** Rakanishu or Blood Raven. The life at 75, 50, 25 and 10 percent, then "Dead" and the name, once. Kill one with a held
   skill key, one with poison while walking up to it with W or Shift+Home, and let a friend kill one: once each time.
9. **Mercenary and friends:** let the mercenary fall under a quarter, then die: "Mercenary 22", "Dead, Mercenary". A
   friend under a quarter: their name and "life 22", once. Go through your companions: name, direction, distance, and life
   if below half.
10. **Items:** move through the bag. "rare, Ring", then what you can't meet. With a ring held, close the inventory:
    "Holding, rare, Ring".
11. **Finds and quests:** walk up to an unseen way out: "Found, Crypt". Kill in the Den of Evil with few left: only the
    count of monsters, without the quest's name.
12. **Trade:** a friend changes the offer, adds gold and accepts: "Offer changed", "1000 gold offered", "Accepted", each
    followed by the name.
13. **Quick cast:** with the game's option on, a cast says no skill name. Selecting a skill still does.

## Levels and points

1. Gain a level: "Level 3. Stat points to spend: 5, skill points: 1", once, and nothing like it on joining a game. The log has
   `[progress] level 3, 5 stat and 1 skill point(s) to spend`. If the numbers are short, the points came later than 300 ms.
2. Open the skill tree with a point to spend: "Skill Tree", the tab, then "1 Skill Choice Remaining", once.
3. Press A on a skill you can learn: its name, "level 1", "0 Skill Choices Remaining". If the level is missing, the log's
   `skill 39 shows 0` says the number wasn't found on the icon.
4. Press A on a skill that is too high for you: "unavailable" within half a second. With no points: "0 Skill Choices Remaining".

## Voiced dialogue

Set the game's NPC Speech option (Options, Sound) before each part.

1. On audio and text, talk to a townsperson. You hear the choices read. Choose one that makes them speak: only their
   voice is heard. The log has one `[speech] silent, game voice, dialogue:` line with the text.
2. While they speak, press backslash. The screen reader reads the whole text. Close the dialogue: the choices are
   read again.
3. In Ctrl+S, Items and menus, turn voiced dialogue reading on and talk again. The text is read over the voice.
   Turn it off after.
4. On text only, the text is read at once and there is no voice.
5. On audio only, repeat 1 and 2. If backslash reads nothing, the game leaves the text out on this option: keep
   the log.
6. In the journal, move to a quest: its objective is read. Play its dialogue: only the voice is heard.
7. If someone's text comes up with neither a voice nor a reading, note who and which topic. The mod can't tell yet
   that a single line has no recording.

## Multiplayer

- Repeat 1, 4 and 8 as a guest in a friend's game.
- Open chat and type a sentence with the letters a, d, w and h in it, then hold an arrow key. Nothing should attack
  or walk. Send or close the chat, and check that the arrows walk again. Keep the log: its `[typing]` lines settle
  how the mod can tell that chat is open ([what they mean](keyboard-keys.md#while-a-text-is-typed)). If something
  did walk, the last of them shows which sign was missing.

## Dialogs and menus with the keyboard

1 to 3, 9 and 10 were run live on 2026-12-29 and are right in the log; nobody has listened. The log lines to expect are after each step.

1. Main menu, Escape. The question once, then "YES, button", and no "Confirmation Modal". `[window] ConfirmationModal opens with its question`.
2. Right to NO, Enter. The question shuts and the game stays. `[menu-keys] Enter over ConfirmationModal, kept from the game: Dismiss, clicked`,
   then `[cursor] left click on Dismiss`, and no `FrontEndNavigation ToExit`.
3. The same with Enter on YES, last: the game exits.
4. Delete on a character to throw away, Enter held on YES: the count runs from five as with A. Let go early: nothing is deleted.
5. Drop gold: Enter on the box says "Typing", a number, Enter again goes on to the next control, and only Enter on the button drops it.
6. Buy something dear from a trader and go to the refusal: Enter refuses. `[menu-keys] Enter over a menu`.
7. Alt+S in play, A on a skill: its name and the hand. `[skill-choice] skill N: in the hand`. The same with Alt+A.
8. A on a class: "Paladin, checked" at once. Go to the name box: nothing cuts in. `[cursor] class Paladin chosen after` about 100 ms.
9. Back to the main menu: the character is named once.
10. Alt+C with points to spend: "Character", the name, "10 Stat Points Remaining".
11. The skill tree with no points: the tab, then "0 Skill Choices Remaining". Down from each tab is a skill of row 1.
12. Main menu, touching nothing, Enter: the game begins with the character chosen: `[menu-keys] Enter over a menu, kept from the game: ListItem0, clicked`. Again, with the
    arrows to another button first, Settings say: Enter opens it, and `[menu-keys] Enter over a menu, kept from the game:` ends with the button's layout name and `clicked`.
13. In the inventory Enter does what it did before, and in play it opens the chat, also right after a menu was shut with Enter.
14. The name box of a new character: "Character Name, text field", without "press Y". Enter: "Typing. Enter accepts, Escape leaves". A name, Enter: the next
    control. Letters typed without Enter first do not get into the name.

## The tutorial

Use a new level 1 character, alone in the game. For 1 to 9 touch only the keyboard.

1. Press Enter at the question: "Start the tutorial? Press again". Press it again within three seconds. The welcome is heard whole, after the area's name. It names Alt+K, Alt+L and Alt+J.
   Listen for whether the key names sound right in your screen reader, such as "Alt plus K" and "semicolon".
2. Press Z. The step-done sound, then the lesson on choosing. Press apostrophe until you hear Warriv: the lesson is passed on
   his name, and nobody has moved. Is he among the first?
3. Press F. You walk up to him, he speaks, and Escape closes the dialogue. The next lesson waits until it is shut.
4. Press K, then go to Akara with apostrophe and F. In the lesson on leaving the camp, the monsters' sounds play after their names;
   Alt+K plays the last one again and waits, Alt+L goes on.
5. Go to the Blood Moor with L and F. The area is loaded before the next words, and H and then F pass the lesson.
6. Kill a monster with Tab and F, then press J with nothing on the ground: "No loot", and the lesson is passed.
7. On the lesson about putting a skill on a key, press Alt+L while it is being said. It falls silent, the next lesson begins, and there is no
   step-done sound. Press Alt+L again twice quickly: each press brings the next message at once.
8. The lessons on assigning, on casting and on W and S: each is passed by doing what it says.
9. In the Den, clear it, take the town portal with L and F, and go on to the end. Every lesson after the reward can be done as it says:
   buy with D, spend the point with A, open the waypoint with L and F.
10. Leave the game in the middle and come back: the tutorial takes up the same lesson, and Alt+K reads the ones before it.
11. With the controller, on another new character: the lessons are the scanner's and the route's, and no key is
    named. BACK + right stick right on the newest message leaves the step.
12. Begin with the controller and touch the keyboard, then the other way round. The lesson under way stays on its device, and the
    next is for the one in use.

## Keyboard menus, carried over from upstream's notes

Upstream recorded these as built and not tried in the game, or not measured. How each works is in [keyboard play](keyboard-play.md).

1. The hire list: each row says the mercenary's name and level; Right goes over its skills and price; Shift or Ctrl
   with an arrow reads a skill's lines; Shift+PageUp and Shift+PageDown compare. A hires, and the question before a
   mercenary is replaced is said and answered. The log: `[hire] record` lines.
2. Alt+S sorts the inventory and a stash tab: the next readings show the new order. The log: `[sort] grid ... sorted`.
3. Alt+F fills the belt; then 1 drinks from it. A potion put above an empty bottom cell is warned of.
4. Shift+arrows on a jewel reads it without ranges; only Ctrl shows ranges.
5. Ctrl+A with Shift as well, where an item has two places to go: does the game take it? The log: `[menu-keys] left
   click came by watching the key`.
6. Tab and Shift+Tab go through the stash, a shop and a worn item.
7. With `menu-arrow-guard` on, a bounced arrow does nothing. An item says its cell and size. With the character screen open beside the skill
   tree, a branch tab says "selected" or not.

## Walking, carried over from upstream's notes

1. A held arrow into a wall: "Blocked" and the direction, once.
2. A walk past a barricade goes round it, and one the game refuses ends in "Blocked" and the name without circling.
3. In the Arcane Sanctuary, F on a pad at a walkway's end, from the walkway: it takes you across.
4. Use a townsperson with an item in hand: you hear "Holding" and its name.
5. Home on an unexplored target the list no longer has: its direction and distance. After you die, K elsewhere: "where you died, Blood
   Moor". With the loot filter hiding all that lies there, J: "No loot. Filtered: 3". The full report: life, mana, effects first.
6. A gray item, on the ground and in the inventory: "socketed", "ethereal" or both, never "silver".
7. Walk into areas, a terror zone too: the area's name alone, without "Entering", and never the area you just left. In a language
   other than English too.

