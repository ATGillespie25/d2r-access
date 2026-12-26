#pragma once
#include "tutorial_text.h"

// English (enUS): the tutorial's words.
namespace D2RAccess::TutorialText::Tables {
inline constexpr Texts enUS{
	.keyNames = {.shift = "Shift plus {}", .control = "Control plus {}", .alt = "Alt plus {}", .tab = "Tab", .semicolon = "semicolon", .apostrophe = "apostrophe", .home = "Home", .end = "End", .pageUp = "Page Up", .pageDown = "Page Down", .escape = "Escape", .enter = "Enter", .backspace = "Backspace"},
	.welcome = {
		"D2R Access tutorial. I will show you how to find your way with the mod until the first quest is done. Each step "
		"asks you to do something; when you do it, a step-done sound plays and the next one comes. {view} and {rs} left "
		"or right go through these messages; {view} and {up} go back to the first. On the newest message, {view} and {rs} "
		"right leaves the step and starts the next one. You can turn the tutorial off in the settings list, with {view} "
		"and {rb}.",
		"D2R Access tutorial. Each lesson teaches a few keys and waits until you use them; then a sound plays and the "
		"next one comes. {msgprev} and {msgnext} go back and forth through these messages, and {msgfirst} goes to the "
		"first. On the newest message, {msgnext} leaves the lesson and starts the next one. {settings} opens the "
		"settings list, where you can turn the tutorial off."},
	.steps = {
		// Vitals
		{
			"First step: your state. Press {view} and {x} to hear your life and mana.",
			"Your state. {life} says your life, and {mana} your mana. Press either one."},
		// Radar
		{
			"The radar sounds in four directions as your surroundings change; the ones toward the bottom of the screen sound "
			"lower. I will now play its sounds, each after its name and what it means.",
			""},
		// Sounds
		{
			"[Besides the radar, things|Things] nearby make sounds, louder the closer they are: people, places and what lies "
			"on the ground, the items in the sounds you chose in the settings list. [Until now I kept them quiet so you "
			"could hear the radar alone. |]I will play each one after its name.",
			""},
		// Scanner
		{
			"The scanner. It lists what is on the map by category: exits, NPCs, waypoints and more, nearest first, with how "
			"far and which way. With {rs}, up and down change the category, and left and right go through it. Find Warriv in "
			"the NPC category: he is the one nearest you.",
			""},
		// Choose
		{
			"",
			"Choosing. {town} names the nearest person in the camp, then the direction and the distance in yards. The "
			"direction is the arrow key that walks there, or two arrow keys held together. Press {town} again for the next "
			"person, and {townback} to go back one. Choosing never moves you. Press {town} until you hear Warriv."},
		// MeetWarriv
		{
			"Talk to Warriv. The scanner's directions are the keyboard's arrows: with {ls}, push an eighth of a turn "
			"clockwise from them, so its up is up and to the right. He is a few steps away: walk up to him with {ls} the way "
			"the scanner said, press {a} beside him and listen to what he has to tell you. When he is done, close the "
			"dialogue with {b}.",
			"Acting. {act} walks to what you chose and uses it: it talks, opens, picks up or strikes. With Warriv chosen, "
			"press {act}. When he has finished, {escape} closes the dialogue."},
		// Objects
		{
			"",
			"Objects. {object} names chests, shrines, doors and your stash, the chest that keeps your items. {objectback} "
			"goes back one, and {objectnear} always takes the nearest. The other choosing keys work the same way. {act} uses "
			"the object, and you hear what came of it: used, for example, or refused when the game did not do it. Press "
			"{object} now."},
		// FindAkara
		{
			"Now Akara, the camp's healer: she has the first quest. She is farther away; find her in the scanner's NPC "
			"category.",
			""},
		// Route
		{
			"The route. It tells you the way to what the scanner named, in directions and distances, as you would plan it on "
			"the minimap; it does not walk for you. With Akara named, press {route}.",
			""},
		// Beacon
		{
			"The beacon. It pings toward what the scanner named and leads you along the way, but you do the walking. Press "
			"{view} and {lb} to follow Akara, and walk toward the pings until you reach her; another press lets go.",
			""},
		// Talk
		{
			"Talk to Akara: beside her, press {a}. She has a quest for you. When she is done, close the dialogue with {b}.",
			"Now Akara, the camp's healer: she has the first quest. Press {town} until you hear her, then {act}. You walk "
			"the whole way, however far, and if you cannot get there, you hear why. {stop} or any arrow key stops you. When "
			"she has finished, {escape} closes the dialogue."},
		// LeaveTown
		{
			"Outside the camp there are monsters, and each kind has its own sound. Before you go, I will play them, each "
			"after its name.",
			"Outside the camp there are monsters, and each kind has its own sound. Before you go, I will play them, each "
			"after its name."},
		// Surroundings
		{
			"You are in {moor}. Outdoors, two questions place you: {view} and {b} give an overview of the terrain, and {view} "
			"and {rs} up the area's description. Try the overview.",
			""},
		// Explore
		{
			"",
			"You are in {moor}. {explore} chooses the nearest ground you have not explored, and {act} walks there. Repeat "
			"the two to find your way in a new place. Press {explore}, then {act}."},
		// Fight
		{
			"There are monsters here: they sound as you heard in the camp, and the scanner lists them in their own category. "
			"Attack with {a}; your other skills are on the buttons you gave them. The crosshair's double beep says your "
			"attack is aimed at a monster: attack when you hear it, and if it stays quiet, turn the way the scanner says the "
			"monster is until it beeps, so no attack is spent on a wall or a barrel. If your life drops, drink a potion with "
			"{dpad}. What they drop has a sound too: walk up to it and press {a} to pick it up; gold is picked up as you "
			"walk over it. Kill a monster.",
			"Fighting. {enemy} names the next enemy on screen, and {enemynear} always takes the nearest. {act} walks up to "
			"it and strikes once; press it again for each blow. When your life is low, {potion1} to {potion4} drink the "
			"potions in your belt. With no enemies here, explore further with {explore} and {act}. Kill a monster."},
		// Loot
		{
			"",
			"Loot. {loot} names what lies on the ground, nearest first, and {act} picks it up. Gold is picked up as you walk "
			"over it. Press {loot} now; with nothing on the ground, it tells you."},
		// AssignSkill
		{
			"",
			"Skills. Eight keys cast them: {skills}. First, put a skill on one, with no monster near. {rightskills} opens "
			"the list for your right hand, and {leftskills} the one for your left. The arrow keys go through it. {assign1} "
			"puts the skill you are on under {skill1}, and the other skill keys work the same way. {escape} closes the list."},
		// CastSkill
		{
			"",
			"Casting. Choose an enemy with {enemy}, then press the key of your skill. It casts at the enemy, and walks "
			"closer first if it must. With Shift it casts from where you stand: {still1} for the skill on {skill1}. Cast a "
			"skill now."},
		// Steer
		{
			"",
			"Distance. Hold {toward} to walk to your target. You stop beside it, and {act} does the rest. Hold {away} to "
			"back away from the enemies around you. Let go of the key to stop. {where} says where your target is now. Hold "
			"{toward} or {away} for a moment."},
		// FindDen
		{
			"Find {den}. The map is made anew for each game, so its entrance may be near or far. [Follow the radar's sounds, "
			"or the wall tones if you have them on: unexplored passages and floor lead to new ground, and the radar tells "
			"you when it logs a new exit, which the scanner then lists among its exits. Look there for {den}|Look for {den} "
			"among the scanner's exits]: once it is listed, the route and the beacon take you to its entrance. If you get "
			"lost, the scanner's unexplored area category shows you where to go.",
			"Find {den}. Explore with {explore} and {act}, and press {exit} now and then to hear the ways out you have "
			"found. When it names {den}, {act} takes you in. The map is new in every game, so it may be near or far. "
			"{questlog} opens the quest log."},
		// DenRooms
		{
			"You are in {den}. In caves and dungeons the mod knows the rooms: {view} and {y} say the ways out of the room "
			"you are in. Try it now.",
			""},
		// ClearDen
		{
			"As you enter each room you will hear whether parts of it are still unexplored. Kill every monster in {den}; the "
			"game says how many are left. The scanner's unexplored area category helps you miss none.",
			"You are in {den}. Kill every monster in it. {enemy} finds those on screen, and {explore} with {act} takes you "
			"to the rest. The game says how many are left."},
		// ReturnToTown
		{
			"{den} is clear. Go back to the camp: open the inventory, use the town portal scroll, and step into the portal "
			"with {a}. You can also walk back with the route and the beacon.",
			"{den} is clear. Go back to the camp. {inventory} opens your inventory; on the town portal scroll, press "
			"{rightclick}, then close the inventory with {escape}. Press {exit} until you hear the portal, then {act}. "
			"Without a scroll, walk back the same way, exit by exit."},
		// Reward
		{
			"Talk to Akara for your reward, a skill point: beside her, press {a}.",
			"Akara has your reward, a skill point. Press {town} until you hear her, then {act}."},
		// Shop
		{
			"Akara also sells tomes, which save room in your inventory. In her menu, choose {trade} with {dpad} and press {a}; "
			"if you closed it, talk to her again. Inside, I will tell you how to buy.",
			"Akara also sells tomes, which save room in your inventory. In her menu, go to {trade} with the arrow keys and "
			"press {click}. If you closed the menu, talk to her again with {act}. Inside, I will tell you how to buy."},
		// SpendSkill
		{
			"Now spend your skill point: open the skill tree with {menu}. LT and RT change the branch, {dpad} goes through "
			"its skills, and holding {a} spends the point on the one you are on. When you are done, close it with {b}.",
			"Spend your skill point. {skilltree} opens the skill tree. {tabprev} and {tabnext} change the branch, the arrow "
			"keys go through its skills, and {click} spends the point on the one you are on. {escape} closes the tree."},
		// Waypoint
		{
			"One more thing the game does not tell you: waypoints keep your way. Each time you come back to play you start "
			"in the camp, and a far area is reached through its waypoint, which is yours only once you have touched it. The "
			"camp has its own: find it in the scanner's waypoint category, ask for the route, follow the beacon and press {a} "
			"beside it to open its menu.",
			"Waypoints. Every game starts in the camp, and a waypoint you have touched takes you back to its area. {exit} "
			"names them too. Press {exit} until you hear the camp's waypoint, then {act} to open its menu."},
		// Finished
		{
			"Tutorial complete. [You know how to find your way: scanner, route, beacon and radar. |]In most menus, {rs} down "
			"tells you what the buttons do there: try it in every menu new to you, such as the stash. In the settings list, "
			"with {view} and {rb}, you choose what the mod says and plays. From here on, the game is yours.",
			"Tutorial complete. {settings} opens the settings list, where you choose what the mod says and plays; its sound "
			"glossary plays each sound after its name. {run} switches between running and walking, for {act} and the arrow "
			"keys. With friends in the game, {player} names them, and {act} walks to the one you chose."}},
	.radarTask = {
		"Now walk with {ls} until you hear a wall.",
		""},
	.cues = {"Passage: an opening that leads to another room or to an exit",
		"Unexplored passage: the passage with two pips at the end; it leads to ground you have not seen yet",
		"Floor: you can walk that way; further on there may be anything, a passage too",
		"Unexplored floor: the floor with the two pips; ground you have not seen yet lies that way",
		"Wall: it blocks your way",
		"Door: it opens to let you through",
		"Small obstacle: something small in your way that you can walk around"},
	.worldCues = {"NPC, someone to talk to",
		"NPC with an exclamation mark: they have something for you",
		"Stash, the chest where you keep your items",
		"Stairs, entrance or portal",
		"Area border, the way into another area",
		"Unexplored area",
		"Gold on the ground",
		"A potion on the ground",
		"An item on the ground that you can wear, such as a weapon"},
	.worldTask = {
		"Now the ones around you will sound. If you do not know what a sound is, the scanner tells you what is there, "
		"and each sound can be turned off in the settings list.",
		""},
	.enemyCues = {"Monster: the nearest ones growl, louder the closer they are",
		"Monster that attacks from afar, such as an archer",
		"Shaman that brings dead monsters back to life: kill it first",
		"Elite: a champion, a unique monster or a boss",
		"In reach: a monster has come within reach of your attack",
		"Crosshair: your attack is aimed at a monster you can see"},
	.leaveTask = {
		"Now leave the camp on your own, with what you have learned: among the scanner's exits, find {moor}, ask for the "
		"route, follow the beacon and cross the exit.",
		"Now the way out. {exit} names each exit by where it leads. Press {exit} until you hear {moor}, then {act}."},
	.auditionAgain = {
		"They come one after another; you do not need to press anything. To hear a sound again, press {view} and {rs} "
		"left: the next one then waits until {view} and {rs} right. Later, going back through these messages plays each "
		"sound again.",
		"They play one after another. {msgprev} plays the last one again and waits, and {msgnext} goes on."},
	.auditionWait = {
		"After each sound, {view} and {rs} left plays it again, and {view} and {rs} right goes on to the next. Later, "
		"going back through these messages plays each sound again.",
		"After each sound, {msgprev} plays it again, and {msgnext} goes on to the next."},
	.portalButton = {
		"Quicker: {portal} opens a town portal at once, without the inventory, while you carry a town portal scroll or "
		"tome.",
		""},
	.gold = {
		"You picked up gold; it is picked up as you walk over it. When you die, you lose part of the gold you carry, but "
		"gold in the stash is safe. Back in the camp, open the stash and deposit what you do not need.",
		"You picked up gold. When you die, you lose part of the gold you carry, but gold in the stash is safe. Back in "
		"the camp, open the stash with {object} and {act}, and deposit what you do not need."},
	.shop = {
		"A shop. What it sells is on one side, in tabs that LT and RT change, and your inventory on the other. {dpad} "
		"moves from cell to cell, and {rs} up reads the item's description. Look for a {portaltome} and a {idtome}, "
		"which Akara sells; on one, press {a} and confirm to buy it, if you have the gold. Each tome holds up to 20 "
		"scrolls in a space one column wide and two rows high, and the scrolls of its kind you buy later go inside; "
		"loose scrolls take a cell each and soon fill the inventory. A scroll of identify shows what an unidentified "
		"item is: use it and choose the item. Close the shop with {b}. Even if you buy nothing, the tutorial goes on; "
		"the tomes can wait.",
		"A shop. Its goods are on one side, in tabs that {tabprev} and {tabnext} change, and your inventory is on the "
		"other. The arrow keys go from cell to cell, and {describe} reads an item's description. Look for a {portaltome} "
		"and a {idtome}, which Akara sells; {rightclick} buys the one you are on, if you have the gold. A tome holds 20 "
		"scrolls in two cells, while loose scrolls take a cell each. {escape} closes the shop. You need not buy "
		"anything: the tutorial goes on."},
	.levelUp = {
		"You have gone up a level: you have attribute points and a skill point to spend. Press {menu}: your character "
		"sheet or your skill tree opens, and I will guide you inside.",
		"You have gone up a level: you have attribute points and a skill point to spend. {character} opens your "
		"character screen, and {skilltree} the skill tree. I will guide you inside."},
	.levelUpSheet = {
		"Your character sheet. You are on Strength's plus: {dpad} up and down go through the four attributes, and "
		"holding {a} spends a point on the one you are on; holding {x} spends five at once. {rs} up and down read your "
		"statistics line by line, and right says the points you have left.",
		"Your character screen. The arrow keys go to each attribute's plus, and {click} spends a point on it. {describe} "
		"reads the description of the line you are on."},
	.levelUpSwitch = {
		"Your attribute points are spent. Now your skill point: press {rb} until you reach the skill tree; each menu "
		"says its name.",
		"Your attribute points are spent. Now your skill point: {skilltree} opens the skill tree."},
	.levelUpTree = {
		"The skill tree. LT and RT change the branch, {dpad} goes through its skills, and {rs} up reads the one you are "
		"on. Holding {a} spends the point on it, and {rs} right says the points you have left. When you are done, close "
		"it with {b}.",
		"The skill tree. {tabprev} and {tabnext} change the branch, and the arrow keys go through its skills. {describe} "
		"reads the one you are on, and {click} spends the point on it. {pointsleft} says the points you have left. "
		"{escape} closes the tree."},
	.levelUpTreeLater = {
		"You still have your skill point. Press {menu}: with the attributes spent, it opens the skill tree.",
		"You still have your skill point. {skilltree} opens the skill tree."},
	.levelUpToSheet = {
		"Your skill point is spent. Attribute points are left: press {lb} until you reach your character sheet; each "
		"menu says its name.",
		"Your skill point is spent. Attribute points are left: {character} opens your character screen."},
	.levelUpSheetLater = {
		"You still have attribute points. Press {menu} and go with {lb} or {rb} to your character sheet; each menu says "
		"its name.",
		"You still have attribute points. {character} opens your character screen."},
	.levelUpBind = {
		"To use a skill, put it on a button: in the skill tree, on the skill, press {x} and then the button you want it "
		"on. Each skill's reading says which button it is on. Passive skills, such as the masteries, work on their own: "
		"they need no button and cannot have one. With LT and RT, past your class's branches, the {general} page holds "
		"what every character has, such as Town Portal and Identify; you put them on buttons the same way.",
		"To use a skill, close the tree and put it on a key: {skills}. {rightskills} opens the skills of your right "
		"hand, and {leftskills} those of your left. {assign1} puts the skill you are on under {skill1}, and the other "
		"skill keys work the same way. Passive skills, such as the masteries, work on their own and are not in the lists."},
	.kit = {
		"You have picked up something to wear. Press {menu} to open the menus; they open on your inventory, and I will "
		"guide you inside.",
		"You have picked up something to wear. {inventory} opens your inventory. I will guide you inside."},
	.kitOpen = {
		"Your inventory. {dpad} goes from cell to cell, through your backpack and what you have on, and the mod says "
		"what each holds. On an item, {rs} up reads its description, and {rs} down the buttons you can use with it, the "
		"one that equips it among them. An item that says unidentified cannot be worn until it is identified, with a "
		"scroll of identify, which Akara sells.",
		"Your inventory. The arrow keys go from cell to cell, through your backpack and what you have on. {describe} "
		"reads an item's description, and {equip} puts it on. An unidentified item cannot be worn until it is "
		"identified, with a scroll of identify, which Akara sells."},
	.kitWorn = {
		"You have it on. Close the inventory with {b} when you are done.",
		"You have it on. {escape} closes the inventory."},
	.kitDone = {
		"Done. Whatever you pick up, the inventory is where you put it on. Back to what you were doing:",
		"Whatever you pick up, you put it on in the inventory. Back to what you were doing:"},
	.levelUpDone = {
		"Done. Try your new skill once now: press the button you put it on, and hear how it sounds. Whenever you go up a "
		"level, {menu} opens your character sheet. Back to what you were doing:",
		"To use your new skill, choose an enemy with {enemy} and press the key you put it on. Back to what you were "
		"doing:"},
	.waypointMenu = {
		"The waypoint menu. {dpad} up and down goes through the act's areas that have one: those that say undiscovered "
		"you have not touched yet, and the one that says you are here is this one. On a discovered area, {a} takes you "
		"there at once; LT and RT change the act. For now you only have this one; the next is in {plains}, past {moor}: "
		"touch it, and from then on you can travel between the two in an instant. Close the menu with {b}.",
		"The waypoint menu. The up and down arrow keys go through the act's areas that have one. Undiscovered means you "
		"have not touched it yet, and you are here marks this one. {click} takes you to a discovered area, and {tabprev} "
		"and {tabnext} change the act. The next waypoint is in {plains}, past {moor}. {escape} closes the menu."},
	.routeStick = "{view} and {rs} down",
	.routeButton = "{view} and {a}",
	.firstMessage = "First message",
	.lastMessage = "Last message",
	.den = "Den of Evil",
	.moor = "Blood Moor",
	.plains = "Cold Plains",
	.portalTome = "Tome of Town Portal",
	.identifyTome = "Tome of Identify",
	.generalSkills = "General Skills",
	.trade = "trade",
	.offer = {
		"Do you want the D2R Access tutorial, which teaches you how to use the mod? Press {a} twice (cross on "
		"PlayStation) to start it, {b} twice (circle) for not now, or {y} twice (triangle) to never be asked again. "
		"Until you answer, the game takes no input.",
		"Do you want the D2R Access tutorial, which teaches you how to use the mod? Press {enter} twice to start it, "
		"{escape} twice for not now, or {backspace} twice to never be asked again. Until you answer, the game takes no "
		"input."},
	.offerLater = {
		"No tutorial for now. I will ask again in a later game.",
		"No tutorial for now. I will ask again in a later game."},
	.offerNever = {
		"I will not ask again. To have the tutorial back, turn it on in the settings list, with {view} and {rb}.",
		"I will not ask again. To have the tutorial back, turn it on in the settings list, with {settings}."},
};
}
