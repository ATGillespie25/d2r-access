# Live checks: camp and shops

Townsfolk, voiced dialogue, the quest log, waypoints, chests, shops and hiring.

## First

1. Hiring: each row says name and level; Right goes over skills and price; Shift or Ctrl with an arrow reads a skill's lines; Shift+PageUp and Shift+PageDown compare. A hires, and the question before a mercenary is replaced is said and answered. Log: `[hire] record`.
2. Buying something dear from a trader: go to the refusal and press Enter, and it refuses. Log: `[menu-keys] Enter over a menu`.
3. Sell something unidentified: its name without that word, and the gold. D on an empty cell: "Empty".
4. Text with neither a voice nor a reading: note who and which topic. The mod can't yet tell that a single line has no recording.
5. Touch a waypoint not lit before. Does its panel open by itself? If not, you hear "Arrived, Waypoint".

## Townsfolk and voices

1. Game's NPC Speech on audio and text: talk to a townsperson, hear the choices, choose one that makes them speak. Only their voice is heard. Log: one `[speech] silent, game voice, dialogue:` line with the text.
2. While they speak, backslash: the screen reader reads the whole text. Close the dialogue: the choices are read again.
3. Ctrl+S, Items and menus, voiced dialogue reading on: the text is read over the voice. Turn it off after.
4. NPC Speech on text only: the text is read at once, and there is no voice.
5. NPC Speech on audio only: repeat the two checks above. If backslash reads nothing, the game leaves the text out on this option: keep the log.
6. Journal: move to a quest and its objective is read. Play its dialogue: only the voice.
7. While Warriv talks, Down: his words again from the start. With recorded dialogue that isn't read out, what does the arrow say?
8. Talk to Akara: "Akara. talk", and "talk" is not said again.
9. Townsfolk announcer on (Ctrl+N), join a game in camp: the area's name first, then the nearest townsperson.

## Waypoints, chests and doors

1. A waypoint opens with "Act 1". Its other tabs are named once each, by the act.
2. Open a chest, a door and a shrine: "Used". A locked chest without a key: "Refused".
3. Talk to a townsperson, open the stash, take stairs: no outcome, only the conversation, the panel, the area.
4. Use a well and a lever: "Arrived" and the name, unless something changed.
5. F on a friend, a waypoint, a townsperson, an item and stairs, each chosen first: you go to each and use it.
6. A shop, the cube alone, trade and the mercenary's screen are as before, also the classic game's panels.

## Quest log

1. Q: move down to a quest not given: "Empty".
2. Alt+Q in play: the quest log opens and is read; Alt+Q or Escape shuts it. The same with Alt+C and the character screen. Held for two seconds it opens once. If you hear "Unavailable", send the log's `[cursor] screen:` line.

## Keys in a shop

The question before buying is heard as one line, such as "Buy. Tome of Town Portal. Gold: 350". Ctrl+Tab says where the cursor is again. I, T, O, Alt+C and Alt+Q are "Unavailable" there and among a townsperson's choices, and at the stash all but I, which shuts it. P and M too, which no test presses: if one of them opens something
and you hear "Unavailable" all the same, send the log. The gold in the bag is "0 gold" when there is none.
