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
- Let life fall to 10 percent. The warning cuts in at once, whatever is being said.
- Listen for the gap between two pieces of news in a row. It should be about half a second.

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
