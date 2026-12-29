# Diablo II Resurrected Access

## Mod overview and control summary

### Mod by Alisson, documentation written by BFBeast666

### Starting the game

Start the game with `D2RAccess.exe` in the game folder. It starts the game with the mod and, when the last online
sign-in is about 20 days old, first renews the online license by itself (about half a minute, and it says so), so
Blizzard's 30-day offline limit never reaches you. It does not update the mod. When the mod is running it says
"Diablo 2 accessibility loaded".

If the loader warns that there was no sign-in for 30 days and starts without mods, that is a Blizzard check the loader
keeps on purpose. If `D2RAccess.exe` says it could not validate, check the internet connection and start it again.
`D2RLoader.exe` still works on its own.

### Conventions

Every table gives the button on a standard Xbox One/Series pad, the button on a PlayStation 4/5 pad,
and the key on the keyboard.

| Xbox | PlayStation | What it is |
|---|---|---|
| Directional pad | Directional buttons | the cross-shaped pad under the left thumb |
| Left stick/Right stick | Left stick/Right stick | The joysticks, abbreviated LS/RS |
| A, B, X, Y | Cross, Circle, Square, Triangle | the so-called "face buttons" on the right side of the controller |
| RB/LB | R1/L1 | the upper two shoulder buttons, used to tab through various menus |
| RT/LT | R2/L2 | the lower two, curved shoulder buttons, also used to tab through various menus |
| L3 | L3 | pressing in the left joystick |
| R3 | R3 | pressing in the right joystick |
| Menu | Options | The small button in the right half of the controller's center |
| View | Create (PS5), Share (PS4) | The small button in the left half of the controller's center |

"Press" means a normal, quick tap of the button.

"Long-press" means "hold until the game does something". Long-press actions are usually confirmed
with some audio feedback, like the clink of coins when selling an item for example.

The keyboard has no Mod key and no long presses. In play, each hand stays where it is: the left one fights, and
the right one chooses what to act on. In menus, A is the mouse's left click and D its right click, with Shift,
Ctrl or Alt where the game asks for a modified click. D on an empty cell or slot says "Empty". Every key, those of the menus
included, is listed in [keyboard keys](docs/keyboard-keys.md). The key names here are those of a US keyboard.

### Directions

Every direction the mod says is an arrow key, or two of them held together, and the number after it is the
distance in yards: "Akara, up right, 12" means that holding the up and right arrows walks toward her. The game's
skill descriptions use yards too, so you can compare the number with a skill's range. The edge of the screen is about
16 yards away. The arrows run along the game's
own grid, so rooms and corridors are square to them, and up is the top right corner of the screen.

A sighted friend sees the world turned an eighth of a turn from this. Their "top right" is your up,
their "bottom right" your right, and their "straight up" your up left. The left stick moves by the
screen too: push it an eighth of a turn clockwise from the direction you hear, so up is up and to the
right on the stick.

The settings list (Ctrl+S, Navigation) can say compass points instead, north being up, or clock hours,
twelve being up. It can also give distances in other measures than yards. The compass words in the game's own texts, and in quests, describe where things lie in
its story, not on your keys, so don't steer by them.

In the settings list (Navigation), "Distances in yards" turned off gives units, the game's smallest map cells, three
of which are two yards, and "Distances in steps" gives steps. Distances are straight lines from your character to
the thing's position, so a large object can be a few yards away while you stand at its edge.

### How the mod describes the map

A room counts as explored as soon as you step into it, and everything in it joins the scanner, as a sighted player
sees a whole room on arriving. A route to something across rooms you have not explored says "Part of it crosses
ground not seen yet".

The scanner lists a monster once it has been near you with nothing blocking the view, or once you are in its room.
It stays listed after it leaves the screen, follows the monster while the game has it loaded, and is dropped when it
dies. Monsters you never came near are not listed, unless the settings list is set to "Full assistance": then every
monster the game has loaded around you is listed, which helps to find the last ones when an area must be cleared.

Exits are the ways out of an area: stairs, cave entrances, area borders, portals. Passages are the openings between
rooms inside one area, such as doorways and cave necks.

### General menu navigation

| Action | Xbox | PlayStation | Keyboard |
|---|---|---|---|
| Move cursor/focus | Directional pad | Directional buttons | Arrows |
| Accept | A button | Cross button | A |
| Cancel | B button | Circle button | Esc |
| Main mod function key (labeled "Mod" from now on) | View | Create/Share | — |
| Mod settings | Mod+RB | Mod+R1 | Ctrl+S |
| Move inside the mod settings menu | Right stick up/down | Right stick up/down | Page Up/Page Down |
| Enter sub-menu, switch setting | Right stick right | Right stick right | Space; over a menu Enter too |
| Adjust slider | LB/RB | L1/R1 | Shift+Space/Space |
| Leave a sub-menu | Right stick left | Right stick left | Backspace |

### Mod commands

| Action | Xbox | PlayStation | Keyboard | What it does |
|---|---|---|---|---|
| Vitals readout | Mod+X | Mod+Square | Z (life), X (mana) | Reads life, mana, experience to next level, active skills, ammo counts, worn-out equipment and usable corpses in range. On the keyboard Z says your life and any poison, chill or curse on you, and X says your mana. The setting "The life key says the experience too" (Alerts, off) adds the experience to Z |
| Party vitals | Mod+RT | Mod+R2 | Shift+Z | Each press cycles through your current party, announcing their life percentage or head count (for summons), and where they are. Party in this context refers to mercenaries, summons and human players (in multiplayer) |
| Read skill bar 1 | Mod+LT | Mod+L2 | — | Lists your currently equipped skills on your first skill bar by button |
| Read skill bar 2 | Hold LT | Hold L2 | — | Lists your currently equipped skills on your second skill bar by button |
| List passages | Mod+Y | Mod+Triangle | Ctrl+Y | Announces available passages from the current area (only in dungeons) |
| Area scanner | Mod+B | Mod+Circle | Ctrl+O | Gives a rough overview of your current location, reading explored areas in each direction as well as discovered exits and landmarks |
| Area descriptions | Mod+RS up | Mod+RS up | Shift+Y | Reads a short description of the current area |
| Forget explored areas | — | — | Shift+O, twice | Forgets what you explored in the current area, so every room is unexplored again; the exits and waypoints found stay known. Press twice within three seconds |
| Scanner | Right stick | Right stick | Page Up/Page Down, Ctrl+Page Up/Page Down | RS up/down (Ctrl+Page Up/Page Down) cycles categories (doors, items, enemies), RS left/right (Page Up/Page Down) cycles entries in each category. The scanner is updated with things you encounter. On the keyboard, F then acts on the entry, and Home says it again |
| Route finder | Mod+RS down | Mod+RS down | Ctrl+E | Speaks the way to the current target, leg by leg. Press it again on the way for the rest of it |
| Toggle audio loot filter | LB when not in a menu | L1 when not in a menu | Ctrl+S, then "Loot filter" in the Loot filter group | Engages/disengages the audio loot filter. It does not "hide" items, it just keeps them from repeating their drop sounds. See "The audio loot filter" below for a more detailed explanation and how to set it. |

### Playing with the keyboard

You choose something, hear its name, direction and distance, and then act on it. Choosing never moves you.

#### Choosing: the right hand

Each of these keys names the nearest thing of its kind, and the next one each time you press it again. This table lists
them; Tab, for enemies, is the left hand's.

| Key | What it chooses |
|---|---|
| Tab | an enemy on screen |
| H | ground you have not explored |
| J | loot: what lies on the ground |
| K | an object: chests, shrines, doors, levers, the stash |
| L | an exit: stairs, area borders, waypoints, portals |
| Semicolon | another player |
| Apostrophe | a townsperson |

- **Shift** with the key goes back one.
- **Ctrl** with the key always takes the nearest, wherever you are in the list.
- After the last one the list begins again, and you hear "Start". Going back past the first, you hear "End".
- If there is nothing of the kind, you hear that, for example "No loot", and what you chose before stays chosen.
- **Home** says again what you chose and where it is now.

The scanner's page keys choose too, by category.

#### Acting: the left hand

This table lists the keys that act on what you chose.

| Key | What it does |
|---|---|
| F | walks to it and uses it: opens, picks up, talks, takes the exit, or strikes an enemy once. To a friend or unexplored ground it only walks. With nothing chosen, it takes the nearest usable thing |
| Shift+F | the same, but strikes an enemy from where you stand |
| Q, E, R, A, D, G, C, V | cast your eight skills at it, walking closer first if they must. Hold the key to go on casting |
| Shift with a skill key | casts without walking |
| W, held | walks toward it and stops beside it. It uses nothing. If your target walks off, you follow |
| S, held | backs away from the enemies around you, most of all from the one you chose. With no enemies about, it backs away from what you chose |
| 1 to 4 | drink the potions in your belt |
| Z, X | say your life and your mana |
| End | stops you. When you stand still, it lets go of what you chose |

Letting go of W or S stops you too. Pressing an arrow key also ends a walk. If you press F, Ctrl+R, Shift+Home or a skill key while you hold W, S
or an arrow, that is done first, and then the held key goes on.

You are only walked over ground that you or your party have explored, or that has been on your screen. If the way leads
through anything else, you stay put and hear "No known way", often with the unexplored place to try first. Press H to
choose that place and F to walk there. Teleporting toward your target keeps to the same ground. Walking to another
player isn't limited, and neither are the arrows or S. To be walked anywhere, turn on "Walk over unexplored ground" in
the settings list (Ctrl+S, Navigation).

If you chose no enemy, a skill key takes the nearest on screen and names it. A chest, an exit or a friend you chose stays chosen meanwhile, so
W goes on to it. A buff, a summon or any other skill that
needs no target is cast where you stand. A Paladin's aura stays on when its key is pressed; after any other skill, your hand gets back
what it held. Teleport and leaps go the way of the arrow key you hold, or away from the enemies while you hold S, or
toward what you chose. What you hold as you press counts, even if you let go at once. With S they land clear of the enemies
the mod knows of, if there is such a place.

Two skill keys tapped quickly are both cast, one after the other. If you press another one later, while you still walk up to an enemy for the first,
only the new one is cast, and you hear its name. F or Shift+Home pressed right after a skill key waits for the cast. If a key you hold stops casting, because your mana is gone
for example, you hear "Refused" once, and pressing it again tries again. Telekinesis is used on what you chose: an enemy, a
chest, an item or a waypoint. It is "Refused" on a portal or stairs; press F for those.

#### What you hear after acting

You hear one of these, usually followed by the name of the thing.

| Words | Meaning |
|---|---|
| Used, Picked up | it worked. Gold only says how much |
| Dropped, Sold | your item is on the ground, or the shop paid for it. Sold also says how much gold it brought, if that can be told |
| Arrived | you are there, and the mod can't tell more |
| Gone, Dead | someone else took it, it left, or it died |
| Blocked | something stands in the way |
| Blocked, going round | something stands in the way, and another way is being tried |
| Waiting | you have only just changed areas; the stairs or portal is taken in a moment, by itself |
| No known way | no way there leads over ground you know |
| Out of reach | it can't be reached from here |
| Refused | the game didn't do it, for example because your inventory is full or your mana is too low |
| No target | you have chosen nothing |

When a conversation, a panel or a new area opens, you hear that instead. Blows and spells that work say nothing, because the game's own
sounds tell you. S says the direction it takes you, and says it again when that changes; if there is nowhere to go, you
hear "Blocked".

#### Other keys in play

| Key | What it does |
|---|---|
| Arrows, held | walk that way |
| Alt+Q | the quest log |
| Alt+C | the character screen |
| Alt+S, Alt+A | the skill lists of the right and the left hand |
| Alt+R | run or walk, for F, W, S and the arrow keys. The game has a switch of its own for the mouse and the controller |
| Shift+Home | walk to what you chose without using it; an exit is taken |
| Ctrl+R | walk back to where you entered the level |
| Y | swap weapons |
| Alt+K, Alt+L, Alt+J | the tutorial's previous, next and first message |

### What the mod says by itself

The mod speaks when something changes that you may want to react to:

- Your life, as it falls through 50, 25 and 10 percent: "Life 23". Your mana once, at 20.
- "Poisoned", "Frozen" or a curse's name, when it begins. A setting adds the ending.
- Good drops as they land, with their direction: "unique, Ring, right. 3 more". Rare items and better count at first, and
  runes do too.
- Gold, added up for a moment: "450 gold".
- At the title screen, once, any part of the mod that a change to the game switched off: "Mod: off, walking, fighting". The keys of
  that part then answer "unavailable".
- A boss's life, the low life of your mercenary and friends, quest progress and new exits.

It doesn't name townsfolk, items or places as you walk past, nor the passages of each room. Each of these is a switch in
the settings list, off at first: the NPC announcer, item speech, place names and room passages. So is the tap that marks
the nearest townsperson or other player.

### Buff expiration

A short falling chime means a buff has worn off or a shield has broken. To hear which one,
open settings with Ctrl+S, Mod+RB on Xbox or Mod+R1 on PlayStation. In **Alerts**, find
**Buff expiration** and choose speech or chime and speech. You can also turn the alert off.
To learn the sound, open **Sound glossary** and find **Buff expired**.

Refreshing a buff or switching directly between alternatives such as Fade and Burst of Speed
stays quiet. When several buffs end together you hear one chime and, with speech on, their names.

### The audio loot filter:

By default, all items dropped by enemies or from chests loop their drop sound. Since loot is plentiful
in Diablo II, this can get very unwieldy very quickly. In the mod settings/Loot Filter options, you can
specify which kind of sounds are NOT looped when the filter is engaged. You can filter in broad
categories (potions, gems/runes and equipment) and further fine-tune dropped equipment loop sound
behavior based on the item's rarity. All filters are off by default and need to be manually
configured. A sensible configuration for people halfway through Act I would be "Potions: off,
equipment — magic". All rarity filters are "current rarity and everything above". Silver
(socketed/ethereal) items are never filtered. And to repeat — the "filtered" items are not hidden or
removed, you can still pick them up when walking over them. This is very useful knowledge when you're
running out of potions and can replenish your stock from the world.

### In-Game controls

| Action | Xbox | PlayStation | Keyboard | Notes |
|---|---|---|---|---|
| Move your character | Left stick | Left stick | Arrows, held | The arrows walk the directions the mod says, and say "Blocked" once when there is no step that way; the stick moves by the screen (see "Directions"). Many games allow you to use the left stick and directional pad interchangeably. Diablo II does not. It is good practice to think of the D-pad as reserved for menu navigation and potion use while the left stick is your movement input |
| Attack/use skills on skill bar 1 | A, B, X, Y, RB and RT | Cross, Circle, Square, Triangle, R1 and R2 | F strikes; Q, E, R, A, D, G, C and V cast | Can be freely rebound through the player menu/skills page, see below. On the keyboard, Shift with the key attacks from where you stand |
| Use skills on skill bar 2 | Hold LT+A, B, X, Y, RB and RT | Hold L2+Cross, Circle, Square, Triangle, R1 and R2 | — | Can be freely rebound through the player menu/skills page, see below |
| Interact | A button | Cross button | F | Use this outside of combat to talk to NPCs, pick up items, open chests or perform other interactions with the world |
| Walk to your target, like the mouse | Mod+RB, Controller group | Mod+R1, Controller group | Ctrl+S, Controller group | Off at first. A melee attack walks to its target, around walls too, and A walks up to an NPC anywhere on screen, the one you aim at first. Anything else at hand keeps its usual priority |
| Use belt slot 1 | Directional pad left | Left button | 1 | |
| Use belt slot 2 | Directional pad up | Up button | 2 | |
| Use belt slot 3 | Directional pad down | Down button | 3 | |
| Use belt slot 4 | Directional pad right | Right button | 4 | Uses potions from the respective belt slot. See "Potions and the belt" |
| Open player menu | Press Menu | Press Options | I, Alt+C, T, Alt+Q | Opens the player menu. Normally defaults to the inventory screen, but if pressed directly after leveling up or receiving a quest update, the game takes you to the menu it wants you to see (stats/skills/quest). On the keyboard each page has its key: I inventory, Alt+C character, T skills, Alt+Q quests |
| Page through player menu | LB/RB | L1/R1 | Home/End | Opens the various pages in the player menu. LB moves left, RB moves right and the menu wraps at the end |
| Page through sub-windows | LT/RT | L2/R2 | Page Up/Page Down | Several windows have more windows in them, most prominently the skills and options pages. LT/RT switches through them. In the quest log and at a waypoint they are the acts; Page Down names one you have not reached: "Act 2, unavailable". |
| Move cursor/focus | Directional pad | Directional buttons | Arrows | Your main way of interacting with menu screens, this lets you "see" what's in each. On the keyboard an arrow goes to the nearest thing that way; Ctrl+S `menu-arrow-return` (Items and menus, off) makes the opposite arrow go back to where you came from |
| Next / previous item or skill | | | Tab / Shift+Tab | On the keyboard, in the inventory, stash, shop and skill tree: the items (empty cells skipped) and skills one after another as a list, panel by panel from the left, each in reading order, going round at the end. Ctrl+S `menu-tab-list` (Items and menus, on) |
| Press buttons/adjust sliders in menus | A button and directional pad | Cross button and directional buttons | A, and Left/Right on a slider | |
| Read tool tips/info windows | Right stick up | Right stick up | J | Many things in Diablo II have more info than can be crammed into a quick focus window. RS up reads, for example, full item descriptions. On the keyboard, Shift+Up/Down read the tooltip line by line |
| Read character information | Right stick down | Right stick down | Shift+Down (Shift+Up goes back) | Works both on the "Character" and "Mercenary" pages of the player menu and will read your vital statistics line by line |

### Potions and the belt

The keyboard cursor enters the belt on row 1, the bottom row. Keys 1 through 4 drink from that
row. Press Up to reach the reserve rows. With hand speech on, placing a potion above an empty
bottom slot triggers a warning on both keyboard and controller. Move it to row 1 to use it.

The belt initially holds 4 potions of any kind and items for the "Belt" equipment slot bought from
vendors can add more rows. That means you still only have four belt slots, but each slot can have up
to four total uses. The game groups similar potions together per slot. So if you have a health potion
in slot 1 and room for more, the game will put the next healing potion you decide to pick up into slot
one as well. The game fills empty belt slots with the next potion you pick up, no matter if it's an
antidote, a stamina potion or a precious Full Rejuvenation potion.

### Player menu/Skill trees:

| Action | Xbox | PlayStation | Keyboard |
|---|---|---|---|
| Move through skill nodes | Directional pad | Directional buttons | Arrows |
| Select a skill to learn | Long-press the A button | Long-press the Cross button | A |
| Assign to skill bar | Long-press the X button | Long-press the Square button | In play, Alt+S or Alt+A opens the right or left skill list. On the skill, press Shift with a skill key |

When you gain a level you hear it with the points to spend. The tree says how many choices are left when it opens, and
a point you spend says the skill, its new level and what is left. "Unavailable" means the skill can't take one yet; J reads what it needs.

Diablo II Resurrected has a very flexible controller layout — you can freely decide which of your
buttons fire off which skills. After learning a new active skill, you NEED to assign it to one of the
available skill bar buttons. Long-pressing X (Square) on an active skill opens a new window and by
pressing any of the A, B, X, Y, RB or RT buttons (Cross, Circle, Square, Triangle, R1 or R2) you will
assign the skill to that button which represent your first skill bar. Some builds, especially those
using summons, often need more buttons. D2R has a second skill bar, accessible when holding LT (L2).
Skills on Bar 2 are used by holding LT and pressing the A, B, X, Y, RB and RT buttons.

To identify a summon before dismissing it, put **Unsummon** from page 4 (General Skills)
on either bar and aim at your summon. You hear its name as the target changes. Two of
the same kind can sound like “Goatman 1” and “Goatman 2”. The numbers follow your
current group and can change when a summon joins or leaves. A Warlock with **Bind Demon**
on either bar can also hear the bound demon's own name when the game provides it.

On the keyboard there are no skill bars. A on a skill in the tree learns it. To put it on a key, close the tree
and open a skill list, with Alt+S for the right hand or Alt+A for the left. Go to the skill with the arrows, and press Shift with one
of the skill keys: Q, E, R, A, D, G, C or V. Shift+Q puts it on Q, and the mod says so. These are the game's own eight
skill slots, the ones it calls F1 to F8. Escape shuts the list.

Skills that need a corpse (Raise Skeleton, Corpse Explosion, Revive, the Barbarian's Find Potion and
Find Item and others) go on the nearest usable corpse on screen. If there is none the mod says so.

Besides each character's three skill trees, D2R also has a fourth page where you can find so-called
"general" skills like Basic Attack and Open Town Portal. These general skills can be rebound at any
time. Some only work with particular pieces of equipment — setting "Throw" to a button and not having
a throwable weapon equipped does nothing, also "Loot to Cube" only works when you have a Horadric
Cube in your inventory.

### Player menu/Character screen

| Action | Xbox | PlayStation | Keyboard |
|---|---|---|---|
| Read player info/attributes/attack data/resistances | Right stick down, one line at a time | Right stick down, one line at a time | Shift+Down, one line at a time |
| Read advanced stats | Press View, then right stick down as above | Press Create/Share, then right stick down as above | A on the Advanced Stats button, then Shift+Down as above |

With stat points remaining:

| Action | Xbox | PlayStation | Keyboard |
|---|---|---|---|
| Select attribute to increase | Directional pad up/down | Up/down buttons | Up/Down arrows |
| Add one stat point | Long-press A button on attribute | Long-press Cross button on attribute | A on the attribute's plus button |
| Add five stat points | Long-press X button on attribute | Long-press Square button on attribute | — |
| Add all remaining stat points | Long-press R3 (right stick button) | Long-press R3 (right stick button) | — |

Careful! Stat point allocation is permanent, there is no "subtract stat point" command and you only
get three respec offers for each character (after clearing a certain quest early on in each of the
three difficulties).

### Player menu/inventory, shop and stash management

The player inventory contains two sections — the equipment portion which holds equipment slots
(weapons, armor, head gear, belt, boots, two rings and one amulet) and a 4 rows by 10 columns sized
inventory which holds unequipped items, charms and certain consumables.

Shopkeepers and the stash have several pages of windows, use RT and LT (R2 and L2; Page Up and Page
Down on the keyboard) when paging through their stock or the different stash tabs. These windows
behave exactly like the player inventory, only they are substantially larger at 10 rows by 10
columns.

#### In player inventory:

| Action | Xbox | PlayStation | Keyboard |
|---|---|---|---|
| Move focus | Directional pad | Directional buttons | Arrows |
| Pick up, put down item | Press A button on item/another item/inventory/stash/vendor cell | Press Cross button on item/another item/inventory/stash/vendor cell | A |

Putting down an item in an equipment slot equips it, removing it unequips. Putting down an item in an
occupied equipment slot or inventory slot exchanges what you are currently "holding" with the item
you're hovering over. You can manually place potions of any kind in any belt slot. Picking up an item
in your inventory and moving into a shop window and putting it down will sell it. Picking up a gem,
jewel or rune and placing it in an item with open sockets will socket it. THIS IS IRREVERSIBLE (short
of a very expensive late-game recipe which only leaves the base item, BUT NOT THE SOCKETABLES behind).

| Action | Xbox | PlayStation | Keyboard |
|---|---|---|---|
| Quick Equip (in inventory)/Quick Unequip (in Equipment) | Long-press A button | Long-press Cross button | Shift+A |
| Drop gold | Press A on the gold field, type in the amount you want to drop and confirm with A | Press Cross on the gold field, type in the amount you want to drop and confirm with Cross | A on the gold field, type in the amount, Enter to leave the box, then go to the confirming button and press A or Enter |
| Drop item | Press X button | Press Square button | Ctrl+A |
| Compare currently focused with equipped, similar item | Press and hold Y button | Press and hold Triangle button | Shift+Page Up (the whole item), Shift+Page Down (the equipped one) |
| Use consumable (potion, activate scroll/tome, some quest items) | Long-press A button | Long-press Cross button | D |

While holding Y (Triangle), move the left stick: left reads the focused item, right the equipped one
it compares with. To hear the equipped item as soon as you hold Y, turn on mod settings/Items and
menus/Equipped item comparison read aloud.

An activated Identify scroll requires you to move the cursor over an unidentified item. Press A
(Cross; A on the keyboard) to identify.
<!-- The original text continues "Pressing A" and stops there: to be finished by BFBeast666. -->

#### In shop windows:

| Action | Xbox | PlayStation | Keyboard |
|---|---|---|---|
| Buy items | Press A button, then confirm with A button | Press Cross button, then confirm with Cross button | D |
| Bulk buy (potions, scrolls, keys etc.), will fill applicable containers (scrolls go in tomes in stacks of 20 max, potions fill belt slots) | Long-press X on consumable | Long-press Square on consumable | Shift+D |
| Quick sell (from player inventory with shop open) | Long-press X on item | Long-press Square on item | Ctrl+A |
| Refresh available items in a "Gambling" window | Press L3 | Press L3 | — |

Careful! You can sell any item to any vendor but there is no guarantee you can buy it back if they
don't have a fitting shop window. For example, selling any item to Gheed when his Gambling window is
open is irreversibly lost.

Only at Blacksmiths (Charsi, Fara, Hratli, Halbu & Larzuk):

| Action | Xbox | PlayStation | Keyboard |
|---|---|---|---|
| Repair all equipment | Press L3 on any player equipment or inventory cell | Press L3 on any player equipment or inventory cell | Ctrl+R |

Item receptacles in the world (Charsi's Imbue window, the socket for the Horadric Staff, the Hellforge
etc.):

| Action | Xbox | PlayStation | Keyboard |
|---|---|---|---|
| Quick move item to/from window | Long-press X | Long-press Square | Ctrl+A |

#### Stash operations:

| Action | Xbox | PlayStation | Keyboard |
|---|---|---|---|
| Page through stash tabs | RT/LT | R2/L2 | Page Down/Page Up |
| Page through shared stash sub-pages | RB/LB | R1/L1 | Alt+Page Down/Alt+Page Up (Ctrl+Shift+Page Down/Up: ten pages) |
| Move focus | Directional pad | Directional buttons | Arrows |
| Pick up, drop | Press A button | Press Cross button | A |
| Quick-move item between inventory and the currently open stash window | Long-press X button | Long-press Square button | Ctrl+A |
| Quick-sort gems, runes and materials into stash | Press Y button with any open stash window | Press Triangle button with any open stash window | — |

Quick-sorted items go into their fitting tabs (gems, runes, materials, which also includes
Rejuvenation potions).

The stash is split into five distinct tabs with unique functionality. The leftmost one is the Personal
tab. Any item and gold placed in it are accessible ONLY to the character that put them there. The
Personal tab is the only one in which you can store quest items like the parts of the Horadric Staff,
Khalim's Organs or Wirt's Leg. No other stash tab will accept these items. Also, gold placed in this
stash tab (and this stash tab ONLY) will be used when buying items from shops in town. It also will be
used when a character dies and Death claims a portion of that character's wealth.

The Shared stash tab has five pages and its own, separate gold receptacle. These five pages can be
accessed from any character on the same account and it is good practice to dedicate each page to a
particular use case (one page as an item transfer space where useful items for your other chars can
be moved to and from, one page for rings, amulets and jewels, one for set items, one for other
valuable loot and so forth). Gold placed here will not be used to pay vendors in town when player gold
runs out, but it ALSO will not be taxed by Death if a character dies.

The gem, material and rune tabs hold their respective items, sorted by quality or rune type. Be aware
that there is a cap of 99 for each stack in these tabs. So you can only stash a maximum of 99 chipped
topazes, 99 minor rejuvenation potions or 99 Ral runes. Given the way D2's economy works with runes
and gems, you will rarely hit that cap aside from Rejuvenation potions, which you will amass quite
quickly if you're frugal with them. Besides allowing for quick-sorting, these three stash tabs have
built-in Horadric Cube functionality if the player has one in their inventory.

### The Horadric Cube

During the events of Act II you will receive an item called the Horadric Cube. It is one of the most
useful things a character will get their hands on. Cain will give you a basic run-down on what you
can do with it, but the crafting rabbit hole goes much, much deeper.

In general, operating the cube works much like handling the stash or a vendor window, with some
added comfort features.

#### General operations

| Action | Xbox | PlayStation | Keyboard | Notes |
|---|---|---|---|---|
| Open the cube | Long-press A button on the cube | Long-press Cross button on the cube | D on the cube | Opens the cube when it's in the player inventory |
| Move cursor | Directional pad | Directional buttons | Arrows | |
| Transmute items | Press A button on the Transmute button | Press Cross button on the Transmute button | A on the Transmute button, or Alt+T | Executes the current recipe |
| Pick up, drop | Press A button | Press Cross button | A | Just like normal inventory operation |
| Move item | Long-press X button | Long-press Square button | Ctrl+A | Moves any item to or from the cube |

#### The cube in the stash

When accessing the stash with the cube in the inventory, the gem, material and rune stash tabs will
have the cube open right on their page, facilitating quick transmutation of gems, materials and
runes.

| Action | Xbox | PlayStation | Keyboard | Notes |
|---|---|---|---|---|
| Quick-move one | Press Y button | Press Triangle button | — | Moves a gem, material or rune into or out of the cube; out of the cube, it is sorted back into its tab |
| Quick-move three | Long-press Y button | Long-press Triangle button | — | Moves three of the same gem, material or rune into the cube only |

### Settings

The mod's switches are in the settings list (Ctrl+S, or Mod+RB), in groups such as Sounds, Volumes, Navigation,
Items and menus and Alerts, and they are remembered between sessions. Its last group, the sound glossary, names and
plays each of the mod's sounds. The ones worth knowing that are not covered above:

- **Item sounds** (Sounds): Diablo II drop sounds (the default), where every item on the ground repeats the sound the
  game makes when it lands, or one of two other sets, Diablo IV or Last Epoch. The drop sound speed sets how often
  they repeat.
- **Health and mana potions after other loot** (Sounds): when more items lie near than can sound at once, the potions
  sound only once the rest of the loot has.
- **Opened door sounds** (Sounds, off): doors keep their sound after you open them.
- **Walked distance clicks** (Sounds, off): a click every so many units you walk; its volume is in Volumes.
- **Volumes:** each kind of enemy, items and places, doors, the low life heartbeat and the charge chord.
- **NPC exclamation mark chime** (Enemies and NPCs): a small bell when the "!" appears over a townsperson.
- **Usable corpse rattle** (Enemies and NPCs, Necromancer only): a bone rattle toward the nearest corpse you can raise
  or explode.
- **Walk over unexplored ground** (Navigation, off): walks cross ground nobody has explored yet.
- **Town NPCs and exits listed from anywhere in town** (Navigation): they can be chosen before you have seen them.
- **Quest bosses** (Navigation): quest bosses are in the scanner from anywhere in their level until their quest is done.
- **Drops spoken** (Items and menus): magic and better, rare and better (the default), set and unique, or off.
- **Items in grids say their cell and size** (Items and menus): "Grand Charm of Strength, Row 1, column 3, 1 column
  by 3 rows".
- **Items moved to the stash named** and **Zero points** (Items and menus): an item sent to the stash is named, and
  the character and skill screens say when there is nothing to spend.
- **Held arrow keys repeat in menus** and **Accidental arrow presses in menus ignored** (Items and menus): the second,
  off at first, is for a hand that bounces on a key or brushes the next one.
- **Minions** and **mercenary in the life report** (Alerts, off): the life report also lists them.
- **Settings list ends** and **opens at its first entry** (Settings list): wrap with a click or stop with a knock, and
  where the list opens.

D2RLoader has options of its own for items on the ground: with Show Ground Sockets and Display Item Levels on (the gear
below Play, the Game tab), an item says its sockets and level after its name.

The numbers behind the sounds are in `d2rloader\config\d2r-access.toml`. Edit it with Notepad; changes apply the next
time you start the game, and a pan or pitch strength changed in the settings list wins over the file.

### Playing online with someone else

Both players need the same version of D2RLoader and of the mod.

### If something goes wrong

Copy `d2rloader\logs\d2r-access.log` right after the problem happens, before starting the game again, and send it with
what you were doing. If the game closed by itself, also send what is in the `d2rloader\crashes` folder. The launcher's
own log is `d2rloader\logs\d2r-access-launcher.log`.
