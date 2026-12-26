# Live checks waiting for a listener

Things proven only by automated tests. Each says what to do and what should be heard. Delete an entry once it
has been heard in the game, and turn a failure into a known issue in [STATUS.md](../STATUS.md).

Before the first one: close the game, run `.\build.ps1`, start the game as usual, and check that it speaks.
An install that already existed keeps its old radar setting; turn it off with Ctrl+S, under Navigation.

## One shared target

1. With several monsters on screen, press Tab until you hear a farther one, then hold A. That one is attacked and
   no other name is spoken.
2. Keep holding until it dies. The death is spoken, then the next enemy's name, and the attack goes on.
3. In Ctrl+S, Enemies, turn off going on after a kill, and repeat. Only the death is spoken, and the attack stops
   until you press again.
4. Scan to a chest across the level and press D. The character walks there and opens it. Press Tab on the way: the
   walk must not turn aside.
5. Choose a monster and press D. The character walks up to it and doesn't strike.
6. Press D with nothing chosen. It names the nearest usable thing and uses it.
7. Hold a bow or spell attack while monsters close in. You stay where you are.
8. Turn on the game's Quick Cast Skills. Choose a farther monster and press the key of a skill that flies. That
   monster is hit, and the log shows `aimed=1`. Nobody has ever confirmed this one.
9. With a friend as the target, change level and press Home. You hear their name and direction, or that they are out
   of reach.

## The jump keys

Turn the loot filter off (LB on the controller) unless a step says otherwise.

1. At load the log says `[keyboard] 48 of 48 keys registered`, and nothing about a key bound to something else.
2. In the Rogue Encampment, press apostrophe several times. Each townsperson is named once, nearest first, as "Akara,
   up, 12"; past the last, "Start" and the nearest. Shift+apostrophe goes back, and past the first says "End". You never
   move.
3. In the Blood Moor, press L. Each way out is called after where it leads: "Den of Evil", not "To The Den of Evil". A
   direction never sounds like part of a name.
4. Drop three items and press J. Each is named once. Have the first one picked up, or pick it up, and press Shift+J until
   the list ends: it isn't named. Then turn the loot filter on: what makes no sound is not named either.
5. Press K near a chest, choose it with D, and press K again. The opened chest is not named.
6. With several monsters moving, press Tab again and again. Each is named once before you hear "Start". Attack without
   Tab, then press Tab at once: it names another monster than the one you're fighting.
7. Press H, then D. "Unexplored, up right, 30", then "Walking to unexplored ground" and "Unexplored ground reached". H
   alone must not move you. Compare with the automap or a sighted friend: is it the ground they would go to first?
8. In the Arcane Sanctuary, use H and D until nothing is left on foot. H then names ground past a teleport pad, D goes to
   the pad, and D there uses it.
9. In the Chaos Sanctuary, press K. Shut seals are "Seal 1" to "Seal 5". Open one and press K again: it is "Opened,
   Seal 3" where it stood, with the number of seals left. Repeat with a seal a friend opens.
10. With a friend in the same area, press semicolon. When they are alone, a second press says "Start". With nobody there:
    "No players".
11. Press J in the inventory: it still reads the description. Alt+K, Alt+L and Alt+J go through the tutorial's messages.
12. Listen for a pause between a press of K, L or H and the voice in a large level such as the Flayer Jungle, and keep the
    log if there is one. These presses read the whole level afresh.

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

## Speech queue

- In a busy fight, press Tab quickly several times. Waiting news, such as a quest update, is still spoken after.
- Let life fall through 25 and then 10 percent. "Life 23" cuts in at once, whatever is being said.
- Listen for the gap between two pieces of news in a row. It should be about half a second.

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
6. **Gold:** pick up several piles in a row. One "450 gold", about two seconds after the last.
7. **Quiet places:** walk past townsfolk, items and named places. Nothing is said, and the area's own name still is. If
   items are still named as the controller's own target passes over them, say whether that helps.
8. **Bosses:** Rakanishu or Blood Raven. The life at 75, 50, 25 and 10 percent, then "Dead" and the name.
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

## The tutorial with the radar off

- Start a new character and accept the tutorial. It skips the radar and carries on.
