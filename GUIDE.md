# Player's guide

How to play Diablo II: Resurrected with this mod, a keyboard and a screen reader. [The README](README.md) says how to
install it. This guide explains the keys you start with, and [the key list](docs/keyboard-keys.md) has all of them. Key
names are those of a US keyboard.

You play by choosing: one key names something near you and says where it is, and another key acts on it. You don't need
to find your way by the sounds.

## Starting

Start NVDA, then `D2RAccess.exe` in the game folder. At the title screen you hear "Press Any Key to Begin", then "Diablo 2 accessibility loaded". If a
change to the game switched off part of the mod, you also hear which, such as "Mod: off, walking, fighting", and the
keys of that part answer the same way, "Mod: off, walking".

A new level 1 character playing alone is asked whether to take the tutorial, which teaches the keys in play. Press Enter
twice for yes, Escape twice for not now, or Backspace twice to never be asked again. Alt+K and Alt+L go to its previous
and next message, and Alt+J to its first. Alt+L also skips a lesson.

## Directions and distances

Every direction the mod says is an arrow key, or two of them together. The number after it is the distance in a straight
line, in yards. "Akara, up right, 12" means that holding the up and right arrows walks toward her.

Up is the top right corner of the screen, because rooms and corridors run that way. To a sighted friend everything is
turned by an eighth of a turn: their "top right" is your up, and their "straight up" is your up left.

Quests and the game's own texts use compass words for places in its story. Don't steer by those. The settings list can
say compass points or clock hours instead of arrows, and other measures than yards, under Navigation.

## Choosing: the right hand

Each of these keys names the nearest thing of its kind, and the next one at each further press. You stay where you are.

| Key | What it chooses |
|---|---|
| Tab | an enemy on screen (this one is the left hand's) |
| B | enemies that stand together, as one (also the left hand's) |
| H | ground you haven't explored |
| J | loot on the ground |
| K | an object: chests, shrines, doors, levers, the stash, bodies |
| L | a way out: stairs, area borders, waypoints, portals |
| Semicolon | another player |
| Apostrophe | a townsperson |

- With Shift, the key goes back one. With Ctrl, it takes the nearest again.
- After the last one comes the nearest again. Going back past the first gives the farthest.
- If there is nothing of the kind, you hear that, such as "No loot", and your earlier choice stays.
- Home says again what you chose and where it is now.

### Packs

B takes a whole group: "Bishibosh, Fallen: 7, up right, 15" is a boss and seven Fallen, and you are aimed at the boss, or with no boss at the middle of the
crowd. Press again for the next group, Shift+B to go back. Ctrl+B takes the nearest group by its nearest monster and stays on the nearest, for fighting at the
front: "Fallen: 7, up, 5. Bishibosh".

Then attack as usual and hold the key. When one falls you are on the next without a word. Only a boss's death is told. At the end you hear "Pack dead" if other
enemies are about, else "No enemies", and the attack stops. A skill over an area, such as Blizzard, is cast where it catches the most of them. Choosing
anything else ends the pack.

The scanner lists the same things by category: Page Up and Page Down go through the things, and Ctrl with them through
the categories. What it lands on is chosen too.

## Acting: the left hand

These keys act on what you chose, however far away it is on the level.

| Key | What it does |
|---|---|
| F | walks there and uses it: opens, picks up, talks, takes the way out. Strikes an enemy once |
| Comma | says what you chose, without where it is: an enemy's life and what stands out about it, a player's life and area, where a way out leads |
| Comma held with a skill key | says what that skill does, and casts nothing |
| Q, E, R, A, D, G, C, V | cast your eight skills at it, walking into range first. Hold the key to go on |
| Shift with F or a skill key | the same, but an enemy is fought from where you stand |
| W, held | walks toward it and stops beside it, using nothing |
| S, held | backs away from the enemies on screen, or from what you chose if there are none. Runs without a word, out between them too if there is room; "Surrounded" or "Blocked" means you are stuck |
| 1 to 4 | drink from your belt; "Empty" when that slot has nothing |
| Z, X | say your life and your mana |
| End | stops you. When nothing is under way, lets go of what you chose |

What stands out about an enemy comes first and the rest behind the number: "Unique, Bishibosh, up, 8. Magic Resistant", or
"Fallen, down, 2. Minion".

With nothing chosen, F takes the nearest enemy on screen, says its name and direction, and strikes it. With no enemy it
takes the nearest loot or chest and names it, and with nothing there it says "Nothing near". Exits, waypoints, townspeople, shrines
and what you dropped yourself it takes only when you chose them. Right after the last kill it only says "No enemies", so that
hammering the key doesn't walk you off to the loot. To a friend or to unexplored ground it
only walks. The arrows walk too, one step after another while you hold them.

Letting go of W, S or an arrow stops you. If you press F or a skill key while you hold one, that is done first, and then
the held key goes on. An arrow always ends a walk that F began.

### Your skills

The eight skill keys are the game's own slots F1 to F8. To put a skill on one:

1. Press Alt+S for the skills of the right hand, or Alt+A for those of the left.
2. Go to the skill with the arrows.
3. Press Shift with the skill key. Shift with Q puts it on Q, and the mod says so.
4. Press Escape to shut the list.

If you chose no enemy, a skill key takes the nearest on screen and says its name and direction. Held through a kill,
it goes on to the next and names it, or says "Next" when it has the same name. A chest or a friend you chose stays chosen
meanwhile. Buffs and summons are cast where you stand, and skills that need a corpse take the nearest usable one on
screen. An aura stays on once its key is pressed. After any other skill your hand gets back the skill it held.

Teleport and leaps go the way of the arrow you hold, or away from the enemies while you hold S, or else toward what you
chose. [Skill keys](docs/skill-hotkeys.md) has the finer points.

To hear what a skill on a key does, hold comma and then press the key: you hear its name and the game's description, with its
numbers at your level, and nothing is cast. Press comma first, or the skill is cast. What the next level would give is in the skill tree.
The number keys 1 to 4 still drink from your belt while comma is held.

### What you hear back

The mod tells you what came of it, usually with the name of the thing.

| Words | Meaning |
|---|---|
| Used, Picked up, Dropped, Sold | it worked |
| Arrived | you are there; for some objects the mod can't tell more |
| Gone, Dead | it left, someone else took it, or it died |
| Killed | an enemy has died, and you did not ask. "Killed 3" when there were several |
| Pack dead | the group you chose with B is down, and other enemies are on screen |
| Blocked | something is in the way |
| Blocked, going round | something is in the way, and another way is being tried |
| Surrounded, Fallen | S found no gap: fight your way through that one. Tab picks it |
| Blocked, Fallen | the same, with walls on the other sides |
| Waiting | you have only just changed areas, and the way out is taken in a moment by itself |
| No known way | no way leads there over ground you know |
| Out of reach | it can't be reached from here |
| Refused | the game didn't do it, for example because your mana is low or your inventory is full |
| Locked | the chest needs a key, and you carry none |
| Holding | an item is in your hand. Open the inventory and put it down first |
| No target | the key needs something chosen, and nothing is |
| Nothing near | F found nothing on screen to use |
| You are dead | the key does nothing until Enter has taken you back to town |

When a conversation, a panel or a new area opens, you hear that instead. Blows and spells that work say nothing, because
the game's sounds tell you.

## Exploring

Press H for the nearest place you haven't explored, then F to walk there. A room counts as explored once you step into
it, and what is in it then joins the lists. L names the ways out found so far, and F takes one.

You are walked only over ground that you or your party have explored or that has been on your screen. When the way leads
through anything else, you stay put and hear "No known way", often with the unexplored place to try first. H chooses
that place. Walking to another player or back with Ctrl+R isn't limited, and neither are the arrows or S.

| Key | What it does |
|---|---|
| Ctrl+R | walks back to where you came into the level |
| Ctrl+E | says the way to what you chose, leg by leg |
| Ctrl+Y | says the ways out of the room you are in |
| Ctrl+O | gives an overview of the area: how far it reaches, and what is explored |
| Shift+Y | describes the area in a few words |
| Shift+O, twice | forgets what you explored here, so that you can search the area again |
| Alt+R | switches between running and walking |

## Danger

You hear your life as it falls through 50, 25 and 10 percent, and your mana once at 20. Below 25 percent a heartbeat
sounds as well. Poison, chill and curses are named as they begin, and a boss's life is said at 75, 50, 25 and 10
percent. Shift+Z names your mercenary, summons and party one by one, with their life.

After you die and return, K names your corpse, or the way to where you died, before anything else. F walks there and
picks it up.

Potions are drunk from the bottom row of the belt, by the keys 1 to 4. A potion you put above an empty cell of that row
can't be drunk, and the mod warns you.

## Menus

On the main menu, Up and Down go through your characters, and Tab, Left or Right takes you to the other list: Multiplayer,
Create New, Options and the rest. Tab again brings you back to the same character, and Enter on it begins the game. In a
yes or no question, any arrow or Tab moves between the two. Lists go round at their ends; "Menus stop at their ends" in
the settings list changes that. Backslash says where you are, such as "1/3".

Your inventory, stash, cube, equipment and belt work the same way. Up and Down go through the items in one of them, one
stop an item, and Tab, Left or Right goes to the next: stash, cube, inventory, equipment, belt. With an item in your hand
the arrows move it cell by cell and say what it would cover. U jumps to the next place it fits. With nothing in your hand,
U says the largest free space and how many cells are free. Backslash gives the row, column and size.

The skill tree is a list for each of its tabs. Up and Down go through a tab's skills, Left, Right or Page Up and Down
change tabs, and U jumps to the next skill that can take a point. Each skill says its name, its level and its key.

In the other menus, shops and trade among them, the arrows go to the nearest thing in their direction, and the readers say what it is. A is the mouse's left click and D
its right click. With Shift, Ctrl or Alt they are the clicks the game asks for with those keys.

| Key | What it does |
|---|---|
| I, T, Alt+C, Alt+Q | open the inventory, the skill tree, the character screen, the quest log; "unavailable" where they can't open, as in a shop |
| A | chooses, presses, picks up, puts down |
| D | uses an item, opens the cube, buys |
| Enter | presses the button or row you just heard, but not an item in a grid; with no window open, opens the chat |
| Tab, Shift+Tab | on the main menu, the other list; elsewhere the next and the previous item or skill, as one list, or every control where there are none |
| J or comma | reads the full description of what you are on |
| Shift+Up, Shift+Down | read that description line by line |
| Shift+Page Up, Shift+Page Down | compare the item with the one you wear |
| Page Up, Page Down | the previous and the next tab: skill pages, acts, stash tabs, shop pages |
| Home, End | the first and last of a list; in the other menus, the previous and the next menu of your character |
| Ctrl+Tab, Ctrl+Shift+Tab | the next and the previous menu of your character; in a shop no other one opens, and you hear where you are again |
| U, Shift+U | the next, the previous free place; with an empty hand, the room left; in the skill tree, a skill that can take a point |
| Backslash | says it again |
| Escape | shuts the menu |

On a box of text, press Enter to type. You hear "Typing", and then every key types. The arrows Left and Right, Home and End say the character they come to. Enter accepts and goes on to the next
control, and Escape leaves the box. Ctrl+V pastes and reads back what it pasted. Of a password you only hear how many
characters it has.

### Items

| Key | What it does |
|---|---|
| Shift+A | equips or unequips an item, or puts a potion in the belt |
| Ctrl+A | sells it in a shop, moves it to or from the stash or the cube, else drops it |
| Shift+D | in a shop, buys as many as fit, for potions, scrolls and keys |
| Ctrl+R | repairs everything, at a smith |
| Alt+S | sorts the grid you are in, and says the room that leaves |
| Alt+F | fills the belt from the inventory, and says how many went in |
| Alt+T | transmutes, with the cube open |
| Alt+Page Up, Alt+Page Down | the pages of the shared stash |

A key held down clicks once. If you press again before the game has answered, you may hear "Not yet": nothing was done, so wait for the outcome and press again.

To drop gold, press A on the gold, type how much, leave the box with Enter, then go to the button and press Enter. You hear how much was
dropped.

### Levels and points

When you gain a level, you hear how many points you have to spend. In the skill tree, A or Enter on a skill says what
the next level gives; press it again to spend the point. Anything else you press cancels. The controller's A asks the same way. If you'd rather spend with one
press, say so in the Ctrl+S settings. A skill you can't take yet says what it needs. On the character screen, press A on the plus button of an attribute. A
point spent stays spent, so listen first.

Enter on a mercenary in the hire list hires at once, and you hear "Hired", the name and the price. Where you already
have one, the game asks first.

To write to a friend, close whatever window is open and press Enter. Over the bag, the stash and a trade Enter says
"Not on a button" and opens no chat.

## Sounds

Sounds point out what is worth reacting to. Left and right are told by stereo alone, so with one ear trust the spoken
direction instead. A sound repeats faster, or gets louder, as you come nearer.

The sound glossary, at the end of the settings list, names each sound and plays it. These are the main ones:

- **Enemies** growl once they are on screen with nothing between you, at most six at a time. A buzz on top marks a
  champion or elite, a metallic ring a boss, a wail one that raises the dead, and a thin whistle one that shoots.
- **Two rising notes** mean that an enemy is within reach of your weapon.
- **Two short blips** mean that the game's own aim is on an enemy.
- **Loot** repeats the sound it makes when it lands, within about 20 yards.
- **Chests, shut doors, shrines, wells, the stash, ways out and quest objects** each have a sound of their own.
- **A bell** marks your own corpse, and a rattle a corpse that a Necromancer can use.
- **A small chime over a townsperson** means that they have something new to say.
- **A falling chime** means that a buff has worn off.

"You feel a cool draft." is spoken near a hidden door.

### The loot filter

With much on the ground, you can keep some of it quiet. In the settings list, the Loot filter group chooses potions, gems
and runes, and equipment by its quality, and turns the filter on. What is filtered makes no repeating sound and J passes
it over, but it is still there to pick up. Everything is let through at first.

## What the mod says by itself

It speaks when something changes that you may want to react to: your life and mana, a level, an item worth having as it
drops ("unique, Ring, right"), gold you pick up, a new way out, quest progress, worn equipment, and a trade someone
offers.

It can also name a townsperson as you come near them (Ctrl+N), items on the ground (Ctrl+I) and the ways out of each room
(Ctrl+M). All three are off at first.

The answer to a key comes at once, and only low life cuts in on it. The rest waits until nothing is being said. Quests, gold, new
places and the like wait until no enemy is on screen and no window is open.

## Settings

Ctrl+S opens the mod's settings list and shuts it. Page Up and Page Down step through it. Space opens a group, turns a
switch or raises a value; Shift+Space lowers a value; Backspace goes back to the groups. In a menu the arrows work too:
up and down step, left and right change what you are on. In play they still walk. Your choices are kept.

Some that are off at first and may suit you:

- **Walk over unexplored ground**, under Navigation, lets F and the other walks go anywhere.
- **Voiced dialogue reading**, under Items and menus, reads what townspeople say while their voice speaks it. Without it,
  backslash reads the text during the conversation.
- **Full assistance**, under Navigation, lists every monster loaded around you, seen or not. It helps to find the last
  ones when an area must be cleared.
- **Speech for buffs that end**, under Alerts, says which buff the falling chime was for.

The Announcements group turns off what you don't want to be told unasked, one kind at a time.

Ctrl+U leaves out of the scanner what you can't reach on foot.

Every key of the mod can be changed in the game's Options, on the Controls tab. Press the Apply button before you leave,
or the change is lost when the game closes ([changing a key](docs/keyboard-keys.md#changing-a-key)).

## Playing with friends

You play together through D2RLoader's own multiplayer, not Battle.net. You both need the same version of D2RLoader, but
your friend doesn't need this mod. We have not tried any of this yet.

1. On the main menu, go to the character you want to play. Then press Tab, and Enter on Multiplayer. If it isn't there,
   turn on "Show TCP/IP Button" in the D2RLoader settings, under General. Page Up and Page Down change between hosting
   and browsing.
2. One of you hosts. Up and Down go through the form, and Left and Right change a number. "Unlisted" keeps the game off
   the public list, and "LAN Only" must be off to play over the internet. Create Game says which character goes in.
3. The host finds the Game ID in the party panel, which P opens in the game, and sends it to the other.
4. The other browses, and presses Enter on Direct Join, then Enter on the address box and Ctrl+V. Enter goes on to the
   password. Then Down to the button that joins, and Enter. You hear which character goes in, and whether it worked.

To join a game from the public list, Tab to the games and press Enter on one. J reads what is told of it. Escape goes
back a step.

The host's router has to let in TCP port 4000. The loader tries to arrange that by itself.
[More on multiplayer](docs/multiplayer.md).

In the game, semicolon chooses a player, and F walks to them, over ground you don't know too. Join one party, so that you
can find each other from afar and share the ground each of you explores.

## With a controller

The controller reads the menus and plays with the game's own buttons, but this fork is made for the keyboard. The
controller can't act on what the scanner chose: you walk there by hand. We have not tested it.

"Back" is the View button, or Create on a PlayStation controller.

- Right stick in play: the scanner. Up and down change the category, left and right the thing.
- Right stick in a menu: up reads the full description, down the buttons the screen offers.
- Back with X or Square: life and mana. With RT or R2: your companions.
- Back with the right stick down: the way to what you chose. Up: the area's description.
- Back with Y or Triangle: the ways out of the room. With B or Circle: the overview of the area.
- Back with LT or L2: the skills on the first bar. LT or L2 held: those on the second.
- Back with RB or R1: the settings list. The right stick steps through it, right opens or changes, left goes back.
- LB or L1 in play: the loot filter.

## If something goes wrong

If keys answer "Mod: off" and a part's name, a change to the game switched that part off; the title screen says the same.
If they answer "Mod: can't read the world", press again, and if it goes on, keep the log. If you hear nothing at all, check that NVDA
was running before the game started.

Copy `d2rloader\logs\d2r-access.log` right after the problem, before you start the game again.
[The README](README.md#reporting-a-problem) says what to send.
