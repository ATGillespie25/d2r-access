# Every key, in one place

A new or changed key goes here, and in the players' guide, [GUIDE.md](../GUIDE.md), if it is one of the keys to start with.

In the code the keys of keyboard play are the table in `src/key_bindings.cpp`, with what each does in play and in a
menu, and the other services' are in `src/service_keys.h`; `key-bindings-tests` fails when two share a key. At the start
the log says how many the loader took: `[keyboard] 73 of 73 keys registered`, the first table alone. How the menus work is
in [keyboard play](keyboard-play.md).

The layout is the owner's, decided in [the target design](target-design.md). An action whose key or meaning changes gets a new id, so a binding saved for the
old one lapses; the player sets it again in Options. "The user" in the rows below is the previous maintainer: read it as
history, not as a decision.

The mod's keys were read from the code. The game's own were read from one character's `.key` file; what their actions are
called comes from the order of the game's key binding screen and was not checked against it.

## In play

| key | what |
|---|---|
| arrows, held | walk: up toward the top right corner of the screen, along the game's grid; a wall is "Blocked, up", said once; each direction the mod says is the arrow or pair of arrows that walks it ([spoken directions](speech-design.md#spoken-directions)) |
| Q, E, R, A, D, G, C, V | the skills of the game's slots F1 to F8, cast at the [current target](current-target.md), else the nearest enemy, which is named; walks into range if it must. A tap casts once, held it goes on. An aura is switched to and stays ([skill keys](skill-hotkeys.md)) |
| W, held | walk toward the [current target](current-target.md), whatever it is, and stop beside it; nothing is used or crossed. Released, the character stops ([toward and away](back-away.md)) |
| S, held | back away from the enemies on screen, or from the target when there are none; silent while it runs, through a gap between them too; with no way out says whom to cut through, or "Blocked" ([how it chooses](back-away.md#s)) |
| Shift+W, Shift+S | the same, so that Shift for a skill never lets the key through to the game |
| Shift with a skill key | the same from where you stand, with no walking |
| Y | swap weapons |
| Tab, Shift+Tab | the next monster on screen as the target, back one. After "Surrounded, Fallen" or "Blocked, Fallen" from S, Tab names that one first |
| B, Shift+B | the next [pack of enemies](current-target.md#packs) on screen as the target, back one: its boss, else its middle |
| Ctrl+B | the nearest pack, by its nearest member, and it stays on the nearest |
| H, Shift+H | the next unexplored ground as the target, back one; it no longer walks there: F or Shift+Home does |
| J, Shift+J | the next item on the ground as the target, back one |
| K, Shift+K | the next object as the target, back one: chests, urns, shrines, levers, doors, the stash, seals, bodies. Your own corpse, or the way to where you died, comes first |
| L, Shift+L | the next way out as the target, back one: stairs, area borders, waypoints, portals, by where it leads |
| semicolon, Shift+semicolon | the next player as the target, back one |
| apostrophe, Shift+apostrophe | the next townsperson as the target, back one |
| comma | describe the [current target](current-target.md): its name, then its details, without where it is ([what is said](speech-design.md#109-what-comma-describes)). Shift+comma the same |
| comma held with a skill key | what that skill does, in the game's words and with its numbers at your level; nothing is cast, with Shift or without. Press comma first. The number keys still drink from the belt while comma is held |
| F | act on the [current target](current-target.md#what-f-does-with-it), however far, walking there first: open it, pick it up, talk to it, take it, walk to a friend or an unexplored place. An enemy is struck once with the left-hand skill. With no target, the nearest enemy on screen is struck; with no enemy, the nearest loot or chest is taken, but not what you dropped yourself |
| Shift+F | the same, but an enemy is struck from where you stand, with no walking |
| Alt+Q | the quest log: open or shut |
| Alt+C | the character screen: open or shut |
| Alt+S | the list of skills for the right hand: open or shut |
| Alt+A | the list of skills for the left hand: open or shut |
| Alt+R | run or walk, for every walk the mod makes and the arrows; also in the Ctrl+S list. The game's own switch, which its R turns in a menu, is another: it is for the mouse and the pad |
| Shift+Home | walk to the current target. An exit is taken: stairs are used, an area border is walked on across (`9269536`) |
| Ctrl+R | retreat: walk back to the way you came into the level -- the stairs, waypoint, portal or area border you arrived by, or the place you first stood if none stands there -- and stop beside it (the user, 2026-10-02: "collapse retreat to control+r"). Shift+R and Alt+R retreat no more |
| End | stop; with nothing under way, let go of the target |
| Z, X | life, mana |
| PageUp, PageDown | scanner: previous object, next object |
| Ctrl+PageUp, Ctrl+PageDown | scanner: previous category, next category |
| Home, backslash | say the current target again and where it is now, or that it is lost; with none, the scanner's nearest |
| Ctrl+E | the way to the current target, said leg by leg ([route description](route-description.md)) |
| Ctrl+Y | the ways out of this room |
| Shift+Y | the description of the area you are in, as BACK + right stick up ([descriptions](descriptions.md); the user, 2026-11-01) |
| Shift+Z | the next companion -- summons, mercenary, party -- with its life, one per press, as BACK+RT (the user, 2026-11-01) |
| Ctrl+O | the terrain overview |
| Shift+O | forget what you explored in this area: press twice, with no other key between; its exits and waypoints stay known ([exploration](exploration.md#forgetting-an-area-2026-11-21)) |
| Ctrl with Tab, H, J, K, L, semicolon or apostrophe | the nearest of that key's kind as the target, wherever you were in the list; the plain key goes on from it |
| Alt+K, Alt+L | the tutorial: previous message, next message ([tutorial](tutorial.md)) |
| Alt+J | the tutorial: its first message |

"On screen" is a 16:9 view around the character, inferred from a
1920x1080 screen and not measured (`CombatTarget::OnScreen`). The scanner lists
items on the ground and every chest as well since 2026-09-28.

The seven jumps, Tab to apostrophe, go nearest first over the whole level but for the monsters; how they step and what they
leave out is in [the current target](current-target.md#the-jump-keys).

A key held down does its work once: only the skill keys, W, S and the arrows go on while they are held, and the reading keys
step again and again. A key first pressed out of play (in a menu, a dialogue, a chat or a cinematic) does nothing
in play until it has come up and is pressed again. An arrow held since before play was left walks on when it is back.

Full stop, comma, the brackets and Shift with the first two chose items, objects and townspeople on screen until
2026-12-26. J, K and apostrophe replace them, and the mod leaves full stop and the brackets to the game; comma is the describe key since 2027-01-01. The setting
`items-apart` went with them; a saved value is ignored.

## In a menu

| key | what |
|---|---|
| arrows | on the main menu and in dialogs, move [in a set order](keyboard-play.md#menus-in-a-set-order): Up and Down through a list, Left and Right between lists. Elsewhere, to the nearest thing that way, by item inside a grid. A held arrow repeats |
| Tab, Shift+Tab | on the main menu and in dialogs, the next and the previous list. Elsewhere the next, the previous item or skill of the menu, as a list ([Tab's list](keyboard-play.md#held-arrows-tabs-list-and-the-way-back)), and with `menu-tab-list` off in Ctrl+S, the game's |
| left, right, on a slider or an option that steps | change its value; the cursor stays |
| A | left click: choose, pick up, put down. On a skill of the tree: asks first, and the second press spends the point ([asking first](menus.md#asking-first)). On an option that steps: its next state. On a slider: its value is said. On a character of character select: two clicks, which begin the game |
| Enter | what was just said: on a button, tab, checkbox, option, class or row of a list it clicks as A does, and the game doesn't get it; on a character it begins the game. On a text the arrows went to, on anything that is no button in the inventory, stash and trade windows, and on the like in a dialog, in D2RLoader's first-start box or among a townsperson's choices, it does nothing and says "Not on a button" ([why](keyboard-play.md#enter-answers-with-the-button-the-cursor-is-on)). The game's own on a button, tab or skill in a game's menu nothing has been touched in since it opened |
| D | right click: use, read, open, buy, drink |
| Shift+A | left click with Shift: equip, unequip, a potion to the belt; not in the list of skills, and in the skill tree "unavailable" |
| Ctrl+A | left click with Ctrl: sell, drop, move to the stash or the cube (on a skill of the tree "unavailable", as D is). However short the press, Ctrl is held down for the game until the click is over ([below](#a-short-ctrla)) |
| Alt+A | left click with Alt: the game's offline stat/skill reset shortcut when enabled with `-enablerespec` (bladestorm360, 32eb755) |
| Shift+D | right click with Shift; not in the list of skills |
| Alt+D | right click with Alt |
| Ctrl+D | right click with Ctrl. Until 2026-09-28 it was autodetail's switch, which is now only in the Ctrl+S list (the user's choice) |
| W | nothing: it is kept from the game, whose W swaps weapons |
| Y | swap weapons |
| Alt+Q, Alt+C | the quest log, the character screen: open, or shut when open. Escape shuts them too. Beside a shop, the stash or a townsperson's choices they don't open: "unavailable" |
| backslash | say it again; where the menu is in lists, with the place in the list: "NO, button, 2/2", over a question the question first, and of an item in a grid its row, column and size |
| comma, Shift+comma | what J does |
| J | the description of what the cursor is on, as the pad's right stick up does: for play with autodetail off (in the Ctrl+S list). **On the character screen it reads the game's tooltip of the stat line the cursor is on, and never moves the lines** (the pad cannot reach that tooltip at all). In play J is loot |
| Ctrl+Up, Ctrl+Down | the line before, the line after, with the game's Ctrl view on: an item's ranges, "+(1-3) to Sacrifice" |
| Ctrl+Left, Ctrl+Right | the first line, the last line, the same way |
| Shift+Up, Shift+Down | the line before, the line after, as the game draws the tooltip with Shift held, which is the regular one: "+2 to Sacrifice" (the user, 2026-09-29; the game shows ranges only with Ctrl, the user, 2026-09-30). After the compare key reads the equipped item they walk that item's lines instead, until the compare key reads the highlighted one again or the cursor moves |
| Shift+Left, Shift+Right | the first line, the last line, the same way |
| PageUp, PageDown | the tab before, the tab after (in the skill tree, the tab's list, stopping at either end); an act not reached, in the quest log and at a waypoint, is named with "unavailable"; in a shop a category with no stock is disabled and skipped (bladestorm360, 97cb7c4; [skill targeting](battle-skill-targeting.md)) |
| Home, End | the first and the last of the list, where the menu is in lists (main menu, dialogs, multiplayer, bag, stash, cube, equipment, belt) and in the settings list over a menu; elsewhere the menu before and after |
| Ctrl+Tab, Ctrl+Shift+Tab | the menu after and before: character, inventory, skill tree, quest log, game menu; beside a shop none opens, and where you are is said again. In play Ctrl+Tab is the nearest monster |
| U, Shift+U | the next, the previous free place for the item in hand; with an empty hand, "Room for 3 by 4. Free: 12". In the skill tree, the next, the previous skill that can take a point, through the tabs |
| Delete | on a character of the list, the game's delete button: then A held on Yes ([delete](delete-character-modal.md)) |
| Ctrl+PageUp | a skill's lines, opened and closed |
| Ctrl+PageDown | an item's size; a skill's points left |
| Shift+PageUp, Shift+PageDown | compare: the previous, the next tooltip the game draws, the highlighted item first (in full), then each equipped one; stops at either end |
| Alt+PageUp, Alt+PageDown | the shared stash's page before, the page after, clamped at the ends ([stash pages](stash-pages.md)) |
| Ctrl+Shift+PageUp, Ctrl+Shift+PageDown | the same, ten pages at a time |
| Ctrl+R | repair all |
| Shift+R | repair; not in the list of skills |
| Alt+T | transmute |
| Alt+S | sort the grid the cursor is in; the player's inventory when it is in none |
| Shift with a skill key, in the list of skills | put the skill under the cursor on that key; the change is said ([assigning](skill-hotkeys.md#assigning)) |
| Alt+S, Alt+A, in the list of skills | the right hand's list, the left hand's; the one that is open is shut. They neither sort nor click there |
| Escape, in the list of skills | shuts the list, whichever hand's, and only that: it is kept from the game, which opened its pause menu over it ([why](skill-hotkeys.md#assigning)) |
| Alt+R | run or walk, as in play |
| Alt+F | fill the belt from the inventory (with an inventory open); says how many potions went in |

### With the cursor on a box of text

A name, a number of gold, a game's name, a password. **Coming to a box doesn't type in it.** On the box the keys are
the menu's, and letters are kept from the game.

| key | on the box | while typing in it |
|---|---|---|
| Enter, or A on the box | begins typing: "Typing" | Enter accepts, and goes on to the next control |
| Escape | the game's, as anywhere in the menu | leaves the box: "Out of the text box" |
| Up, Down, Tab, Shift+Tab | the menu's | leave the box, for the control before or after |
| Left, Right, Home, End, Backspace, Delete | the menu's; on an amount of gold Left and Right take or add one; the last two do nothing | the box's, and say what they reach: a character, "Blank" behind the last, "3/8" in a password |
| letters, digits, signs, alone or with Shift | the menu's keys, or nothing | text, echoed as typed |
| Ctrl+V | "Enter first, then paste" | pastes, and what was pasted is read back |
| Ctrl+A, Ctrl+C, Ctrl+X | the menu's | the game's: select all, copy, cut |

"Typing" is only said once the game says that the box takes keys. How that is found out, and what is said when it
doesn't: [typing in a box](keyboard-play.md#typing-in-a-box). A password is never spoken or logged; the echo is how many
characters it has. Letters kept from a box aren't logged, since they could be a password typed without Enter.

With a pad in use, a box the game has its focus on has the keys, and Enter or Escape gives them back to the menu, as
before.

On character creation the game's own keys are: **Enter creates the
character**, where it is the game's (before a key has moved the cursor), once a class is chosen and the name is allowed, and Esc puts the
chosen class back, or leaves the screen when none is chosen (READ in the
game's code, not pressed in a test).

## While a text is typed

Enter opens the game's chat in play. With the bag, the stash or a trade open it does not: shut the window first. While a
line is being typed there, every key that types is the text's: alone or with Shift, in every
part of the mod. Over a menu none of the menu's keys work then, Ctrl+A and the arrows neither. In play no key that acts on the world works, whatever it is pressed with, so Ctrl+R does not retreat and the Alt row opens nothing;
the arrows do not walk, and a fighting key, W or S that was held is let go. A walk already under way goes on. Keys with
Ctrl or Alt that only read or switch something, Ctrl+S among them, still work.

`typing_guard.cpp` decides, once an update. The player is typing when the game says it is editing a text, or when
all three signs of chat are there: the game's messages say `ChatPanel` is open, the panel is visible, and so is its
`InputBox`; over a menu only those three count. A sign that cannot be read counts as not typing, so the keys never go dead. The first
two are MEASURED over the bag (2026-12-30); the third, and chat in play, have not been seen in a live game. The SDK says that no plugin action runs while chat is up; the arrows are read directly and never
had that protection. The log settles both:

- `[typing] ... chat open=.. shown=.. box=.. editing=..` at each change of a sign. The first line of a game is the
  state with chat shut.
- `[typing] the loader passed on <id>; it did nothing`, for the first key of each text that reached the mod all the
  same. Without that line after a sentence was typed, the loader held them back itself.

## A short Ctrl+A

The click goes out an update or two after the key (it was some 90 ms until 2026-12-31), and the game asks for Ctrl as the mouse button goes down (READ in a grid's
mouse handler, 0x2C7540, which asks 0x120A100 for the key). SEEN 2026-12-27: held 80 ms, Ctrl+A was a plain click and took the item in hand; 120 ms worked. So
`click_modifiers.h` remembers what was held at the press, and `menu_mouse.cpp` presses Ctrl, Shift or Alt again for a player who has let go, until the game
has had the release. A key pressed for the player is down an update before the button. The same for every click with a modifier. Not run live.

## A press the loader swallows

SEEN 2026-12-27, six times out of six: a key still held as the level changed, or as a conversation opened, had its next press swallowed, with no word and no
line. So had one let go up to 35 ms before "Loading", three times out of sixteen, so a release within 150 ms or two updates before the change counts too. INFERRED: the loader misses the release, and takes the next press for a repeat. So `key_watch.cpp` looks at the keyboard itself once an
update, for the keys of `KeyBindings::Rows` as they are bound. A press after such a change that the loader has not reported within 50 ms is carried out as if it had:
`[keys] act went down and the loader reported nothing for 50 ms: taken all the same`. One that nothing explains is only logged, `left alone`, because it might be
typing we can't see; the line says how long before the key was let go, and how long ago the last change was. The keys of the services that answer their own (`service_keys.h`) are not watched.

**While an area loads,** which is as long as the loading screen is up, every key of play but End, the screens' Alt keys among them, is "Loading", and is kept from the game, whose H would open its
help. So it is on the loading screen that opens a game. What the player holds down goes on afterwards: W, S, the arrows.

**On the death screen** every key of the mod is "You are dead" and does nothing, but for those named in `KeyBindings::WorksDead`: A, Tab, J, comma, Home, End, the page keys alone
and with Ctrl, backslash, and Ctrl+S with the settings list's own. A key added later is "You are dead" too until it is put there. A service's key is stopped before the service has it
(`InputActions::SetPressHook`). The arrows, Enter and Escape are the menu's as anywhere. Of the game's own keys 1 to 4, F1 to F8, I, B, T, P, M and O have the same
answer; they are only looked at, by their default bindings, and still reach the game (`src/game_keys.*`).

**With the keyboard's menus switched off** by a check that failed at the start ([what is said then](speech-design.md#7-failure-and-silence)), the menu keys do nothing but
say "Mod: off, menus with the keyboard". Before a game starts that is the arrows, Page Up, Page Down, Home, End and Tab only: a letter may be typed into a box we can't see.

**Before a game starts** the loader reports no key at all, on the main menu for one, so the settings list's keys are taken from the keyboard there the same way, and
Space, Backspace, Page Up and Page Down are kept from the game while the list is open.

## Everywhere

| key | what |
|---|---|
| Ctrl+S | the list of the mod's switches, in groups, open and shut: Page Up/Down step, Space opens a group or changes, Shift+Space lowers, Backspace returns to the groups. Over a menu the arrows are the list's and not the menu's: up and down step, left and right lower and raise a value or turn a switch. Enter there does what Space does. The game gets none of them; in play Enter is the game's, and opens chat. The pad's is BACK+RB, then the right stick: up and down step, right opens or changes, left returns; LB and RB lower and raise, kept from the game while the list is open (2026-10-13) |
| PageUp, PageDown, Space | with that list open: previous, next, change. In play the arrows are not the list's: they still walk the character. The user, 2026-09-28, once told PageUp and PageDown step the list: no change wanted |
| Ctrl+U | the scanner's filter for what cannot be reached: on, it lists only what the player can get to on foot from where they stand (the user, 2026-10-02: Ctrl+F if free, else the first Ctrl key that makes sense; Ctrl+F was the footstep filter's then). Off until switched on; also in the Ctrl+S list |
| Ctrl+N | NPC announcer |
| Ctrl+M | room announcements |
| Ctrl+I | speech for items nearby |
| Ctrl+P | sounds for ways out |

Every switch that has no key of its own is in the Ctrl+S list, since 2026-12-26 also the controls read with autodetail, the
sounds for items and those for chests, which had Ctrl+H, L and K. The automap's diagnostic watch, once Ctrl+J, is the
console's `access-automap watch`.

## The game's own keys, from a character's key file

In a menu I, B, T, O, P, M, C, Q and H are "unavailable" where the game opens and shuts nothing for them ([how](menus.md#a-screen-that-does-not-open)). P and M are not pressed in tests, so for them that is untried.

| key | the game's action | reaches the game? |
|---|---|---|
| A, C | character screen | not in play: skill keys, Alt+C opens the screen. In a menu C does, and A is the mod's click |
| I | inventory | yes |
| B | inventory | in a menu, where it shuts the bag; not in play, where it chooses a pack |
| T | skill tree | yes |
| Q | quest log | not in play: a skill key, Alt+Q opens the log. In a menu yes |
| O | mercenary | yes |
| P | party | yes |
| M | message log | yes |
| Esc | game menu; shuts what is open | yes |
| Space | shuts every panel | yes, but not while the Ctrl+S list is open |
| S | the list of skills for the RIGHT hand (READ in the image); the mod says the hand as the list opens | no in play: back away; Alt+S opens the list. Yes in a menu |
| F1 to F8 | skills 1 to 8; with a list of skills open, binds the skill under the pointer. The mod says the skill when it changes ([skill hotkeys](skill-hotkeys.md)); with the game's Quick Cast Skills on they cast it, aimed ([quick cast](skill-hotkeys.md#quick-cast)) | yes |
| 1 to 4 | the belt's potions; the mod says "Empty" when there is none | yes |
| grave accent | show the belt | yes |
| R | run or walk | not in play: a skill key. In a menu yes; Alt+R is the mod's own switch in both |
| Ctrl, held | run | yes |
| Shift, held | stand still | yes |
| Alt, held | show items on the ground | yes |
| Enter | chat | yes |
| N | clear messages | yes |
| Numpad 0 to 7 | the spoken calls | yes |
| F9 to F12, V | automap options | F9 to F12 do. V not in play, where it is a skill key; in a menu yes |
| PrintScreen | screenshot | yes |
| **W** | **swap weapons** | **no: toward the target. Y swaps** |
| Tab | automap | no: next monster |
| H | help screen | no: unexplored ground |
| Z | portraits | no: life |
| F | not identified | no: act |
| G, E | two later actions, not identified | not in play: skill keys. In a menu yes |

## Changing a key

Every mod key is in the game's Options, Controls tab, under Accessibility, and can be changed
there. **Only the Apply button saves a change** (MEASURED 2026-11-26, D2RLoader 1.3.1-beta, D2R
3.4.95041): a key assigned and left with Escape works until the game closes and is gone on the
next start. Apply writes the loader's `d2rloader\config\input-bindings.toml`; Save and Exit and
closing the game write nothing. With the keyboard, the arrows go past the last row onto the
buttons under the list (Apply, Default, Discard).

The mod points it out (`InputActions`, `src/input_actions.cpp`): while Options is open, the first
change to any of its keys says "Press Apply to keep this key after the game closes"
(`[keys] a key changed in Options` in the log); closing Options with a change the file does not
hold says it was not saved (`[keys] Options closed with N key change(s) not applied`). Every
action the mod registers goes through `InputActions::Register`, so new keys are covered. Heard
in the log live, both lines, and no warning after Apply.

## What has no key

| what | why | what it would take |
|---|---|---|
| move, where an item has two places to go | it is Ctrl+Shift+left click, and the loader takes one modifier | INFERRED to work already through the key watch: Ctrl+Shift+A. Not measured |

Keys no one uses: U, Insert, full stop, the brackets, and most
keys with Alt.
