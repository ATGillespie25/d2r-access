#pragma once
#include "tutorial_text.h"

// French (frFR): the tutorial's words.
namespace D2RAccess::TutorialText::Tables {
inline constexpr Texts frFR{
	.keyNames = {.shift = "Shift plus {}", .control = "Control plus {}", .alt = "Alt plus {}", .tab = "Tab", .semicolon = "semicolon", .apostrophe = "apostrophe", .home = "Home", .end = "End", .pageUp = "Page Up", .pageDown = "Page Down", .escape = "Escape", .enter = "Enter", .backspace = "Backspace"},
	.welcome = {
		"Tutoriel de D2R Access. Je vais vous montrer comment vous repérer avec le mod jusqu'à la fin de la première "
		"quête. Chaque étape vous demande de faire quelque chose ; quand c'est fait, le son d'étape terminée retentit et "
		"la suivante arrive. {view} et {rs} à gauche ou à droite parcourent ces messages ; {view} et {up} reviennent au "
		"premier. Vous pouvez désactiver le tutoriel dans la liste des réglages, avec {view} et {rb}.",
		"D2R Access tutorial. Each lesson teaches a few keys and waits until you use them; then a sound plays and the "
		"next one comes. {msgprev} and {msgnext} go back and forth through these messages, and {msgfirst} goes to the "
		"first. On the newest message, {msgnext} leaves the lesson and starts the next one. {settings} opens the "
		"settings list, where you can turn the tutorial off."},
	.steps = {
		// Vitals
		{
			"Première étape : votre état. Appuyez sur {view} et {x} pour entendre votre vie et votre mana.",
			"Your state. {life} says your life, and {mana} your mana. Press either one."},
		// Radar
		{
			"Le radar sonne dans quatre directions quand votre environnement change ; vers le bas de l'écran, il sonne plus "
			"grave. Je vais maintenant jouer ses sons, chacun après son nom et sa signification.",
			""},
		// Sounds
		{
			"[En plus du radar, les éléments|Les éléments] proches sonnent depuis l'endroit où ils se trouvent, plus fort "
			"quand ils sont plus près : les personnes, les lieux et ce qui se trouve au sol, les objets avec les sons que "
			"vous avez choisis dans la liste des réglages. [Jusqu'ici je les ai gardés discrets pour que vous entendiez le "
			"radar seul. |]Je vais jouer chacun après son nom.",
			""},
		// Scanner
		{
			"Le scanner. Il liste ce qui se trouve sur la carte par catégorie : sorties, PNJ, points de passage et plus, le "
			"plus proche en premier, avec la distance et la direction. Avec {rs}, haut et bas changent la catégorie, et "
			"gauche et droite la parcourent. Trouvez Warriv dans la catégorie des PNJ : c'est le plus proche de vous.",
			""},
		// Choose
		{
			"",
			"Choosing. {town} names the nearest person in the camp, then the direction and the distance in yards. The "
			"direction is the arrow key that walks there, or two arrow keys held together. Press {town} again for the next "
			"person, and {townback} to go back one. Choosing never moves you. Press {town} until you hear Warriv."},
		// MeetWarriv
		{
			"Parlez à Warriv. Les directions du scanner sont les touches fléchées du clavier : avec {ls}, poussez un "
			"huitième de tour plus loin dans le sens horaire ; son haut est donc en haut à droite. Il est à quelques pas : "
			"avancez vers lui avec {ls} comme l'a dit le scanner, appuyez sur {a} à côté de lui et écoutez ce qu'il a à vous "
			"dire. Quand il a fini, fermez le dialogue avec {b}.",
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
			"Maintenant Akara, la guérisseuse du camp : elle a la première quête. Elle est plus loin ; trouvez-la dans la "
			"catégorie des PNJ du scanner.",
			""},
		// Route
		{
			"L'itinéraire. Il vous indique le chemin vers ce que le scanner a nommé, en directions et en distances, comme "
			"vous le planifieriez sur la minicarte ; il ne marche pas à votre place. Une fois Akara nommée, appuyez sur "
			"{route}.",
			""},
		// Beacon
		{
			"Le guidage. Il émet des signaux vers ce que le scanner a nommé et vous conduit sur le chemin, mais c'est vous "
			"qui marchez. Appuyez sur {view} et {lb} pour suivre Akara, et marchez vers les signaux jusqu'à l'atteindre ; un "
			"nouvel appui le relâche.",
			""},
		// Talk
		{
			"Parlez à Akara : à côté d'elle, appuyez sur {a}. Elle a une quête pour vous. Quand elle a fini, fermez le "
			"dialogue avec {b}.",
			"Now Akara, the camp's healer: she has the first quest. Press {town} until you hear her, then {act}. You walk "
			"the whole way, however far, and if you cannot get there, you hear why. {stop} or any arrow key stops you. When "
			"she has finished, {escape} closes the dialogue."},
		// LeaveTown
		{
			"Hors du camp, il y a des monstres, et chaque espèce sonne à sa manière depuis l'endroit où elle se trouve. "
			"Avant de partir, je vais les jouer, chacun après son nom.",
			"Outside the camp there are monsters, and each kind has its own sound. Before you go, I will play them, each "
			"after its name."},
		// Surroundings
		{
			"Zone actuelle : {moor}. En extérieur, deux questions vous situent : {view} et {b} donnent un aperçu du terrain, "
			"et {view} et {rs} vers le haut, la description de la zone. Essayez l'aperçu.",
			""},
		// Explore
		{
			"",
			"You are in {moor}. {explore} chooses the nearest ground you have not explored, and {act} walks there. Repeat "
			"the two to find your way in a new place. Press {explore}, then {act}."},
		// Fight
		{
			"Il y a des monstres ici : ils sonnent comme vous les avez entendus au camp, et le scanner les liste dans leur "
			"propre catégorie. Attaquez avec {a} ; vos autres compétences sont sur les boutons que vous leur avez donnés. Le "
			"double bip de visée indique que votre attaque est dirigée vers un monstre : attaquez quand vous l'entendez, et "
			"s'il reste silencieux, tournez-vous vers le grognement jusqu'à ce qu'il retentisse, pour ne gaspiller aucune "
			"attaque sur un mur ou un tonneau. Si votre vie baisse, buvez une potion avec {dpad}. Ce qu'ils laissent tomber "
			"sonne depuis l'endroit où cela se trouve : approchez-vous et appuyez sur {a} pour le ramasser ; l'or se ramasse "
			"en marchant dessus. Tuez un monstre.",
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
			"Distance. Hold {toward} to walk toward your target, or {away} to back away. Let go to stop. {where} says where "
			"your target is now. Hold {toward} or {away} for a moment."},
		// FindDen
		{
			"Trouvez {den}. La carte est refaite à chaque partie, donc son entrée peut être proche ou lointaine. [Suivez les "
			"sons du radar, ou les tons des murs si vous les avez activés : les passages inexplorés et le sol inexploré "
			"mènent à du terrain nouveau, et le radar vous prévient quand il note une nouvelle sortie, que le scanner liste "
			"alors parmi ses sorties. Cherchez-y {den}|Cherchez {den} parmi les sorties du scanner] : une fois dans la "
			"liste, l'itinéraire et le guidage vous mènent à son entrée. Si vous vous perdez, la catégorie des zones "
			"inexplorées du scanner vous montre où aller.",
			"Find {den}. Explore with {explore} and {act}, and press {exit} now and then to hear the ways out you have "
			"found. When it names {den}, {act} takes you in. The map is new in every game, so it may be near or far. "
			"{questlog} opens the quest log."},
		// DenRooms
		{
			"Zone actuelle : {den}. Dans les grottes et les donjons, le mod connaît les salles : {view} et {y} disent les "
			"issues de la salle où vous êtes. Essayez maintenant.",
			""},
		// ClearDen
		{
			"En entrant dans chaque salle, vous entendrez si des parties en sont encore inexplorées. Tuez tous les monstres "
			"dans {den} ; le jeu dit combien il en reste. La catégorie des zones inexplorées du scanner vous aide à n'en "
			"oublier aucun.",
			"You are in {den}. Kill every monster in it. {enemy} finds those on screen, and {explore} with {act} takes you "
			"to the rest. The game says how many are left."},
		// ReturnToTown
		{
			"Plus aucun monstre dans {den}. Retournez au camp : ouvrez l'inventaire, utilisez le parchemin de portail de "
			"retour en ville, et entrez dans le portail avec {a}. Vous pouvez aussi revenir à pied avec l'itinéraire et le "
			"guidage.",
			"{den} is clear. Go back to the camp. {inventory} opens your inventory; on the town portal scroll, press "
			"{rightclick}, then close the inventory with {escape}. Press {exit} until you hear the portal, then {act}. "
			"Without a scroll, walk back the same way, exit by exit."},
		// Reward
		{
			"Parlez à Akara pour votre récompense, un point de compétence : à côté d'elle, appuyez sur {a}.",
			"Akara has your reward, a skill point. Press {town} until you hear her, then {act}."},
		// Shop
		{
			"Akara vend aussi des livres, qui économisent de la place dans l'inventaire. Dans son menu, choisissez {trade} "
			"avec {dpad} puis appuyez sur {a} ; si vous l'avez fermé, parlez-lui de nouveau. À l'intérieur, je vous explique "
			"comment acheter.",
			"Akara also sells tomes, which save room in your inventory. In her menu, go to {trade} with the arrow keys and "
			"press {click}. If you closed the menu, talk to her again with {act}. Inside, I will tell you how to buy."},
		// SpendSkill
		{
			"Dépensez maintenant votre point de compétence : ouvrez l'arbre de compétences avec {menu}. LT et RT changent de "
			"branche, {dpad} parcourt ses compétences, et maintenir {a} dépense le point sur celle où vous êtes. Quand vous "
			"avez fini, fermez-le avec {b}.",
			"Spend your skill point. {skilltree} opens the skill tree. {tabprev} and {tabnext} change the branch, the arrow "
			"keys go through its skills, and {click} spends the point on the one you are on. {escape} closes the tree."},
		// Waypoint
		{
			"Encore une chose que le jeu ne vous dit pas : les points de passage gardent votre chemin. Chaque fois que vous "
			"revenez jouer, vous commencez au camp, et une zone lointaine s'atteint par son point de passage, qui n'est à "
			"vous qu'une fois touché. Le camp a le sien : trouvez-le dans la catégorie des points de passage du scanner, "
			"demandez l'itinéraire, suivez le guidage et appuyez sur {a} à côté pour ouvrir son menu.",
			"Waypoints. Every game starts in the camp, and a waypoint you have touched takes you back to its area. {exit} "
			"names them too. Press {exit} until you hear the camp's waypoint, then {act} to open its menu."},
		// Finished
		{
			"Tutoriel terminé. [Vous savez vous repérer : scanner, itinéraire, guidage et radar. |]Dans la plupart des "
			"menus, {rs} vers le bas dit ce que font les boutons : essayez-le dans chaque menu nouveau pour vous, comme le "
			"coffre personnel. Dans la liste des réglages, avec {view} et {rb}, vous choisissez ce que le mod dit et joue. À "
			"partir de maintenant, le jeu est à vous.",
			"Tutorial complete. {settings} opens the settings list, where you choose what the mod says and plays; its sound "
			"glossary plays each sound after its name. {run} switches between running and walking, for {act} and the arrow "
			"keys. With friends in the game, {player} names them, and {act} walks to the one you chose."}},
	.radarTask = {
		"Marchez maintenant avec {ls} jusqu'à entendre un mur.",
		""},
	.cues = {"Passage : une ouverture qui mène à une autre salle ou à une sortie",
		"Passage inexploré : le passage avec deux bips à la fin ; il mène à un terrain que vous n'avez pas encore vu",
		"Sol libre : vous pouvez marcher dans cette direction ; plus loin il peut y avoir n'importe quoi, un passage "
		"aussi",
		"Sol inexploré : le sol avec les deux bips ; un terrain que vous n'avez pas encore vu se trouve dans cette "
		"direction",
		"Mur : il vous barre la route",
		"Porte : elle s'ouvre pour vous laisser passer",
		"Petit obstacle : quelque chose de petit sur votre chemin que vous pouvez contourner"},
	.worldCues = {"PNJ, quelqu'un à qui parler",
		"PNJ avec un point d'exclamation : il a quelque chose pour vous",
		"Coffre personnel, le coffre où vous gardez vos objets",
		"Escalier, entrée ou portail",
		"Bord de la zone, le passage vers une autre zone",
		"Zone inexplorée",
		"De l'or au sol",
		"Une potion au sol",
		"Un objet au sol que vous pouvez porter, comme une arme"},
	.worldTask = {
		"Maintenant, ceux qui vous entourent vont sonner. Si vous ne savez pas ce qu'est un son, le scanner vous dit ce "
		"qui se trouve là, et chaque son peut être désactivé dans la liste des réglages.",
		""},
	.enemyCues = {"Monster: the nearest ones growl, louder the closer they are",
		"Monstre qui attaque de loin, comme un archer",
		"Chaman qui ressuscite les monstres morts : tuez-le en premier",
		"Élite : un champion, un monstre unique ou un boss",
		"À portée : un monstre est à portée de votre attaque",
		"Visée : votre attaque est dirigée vers un monstre que vous voyez"},
	.leaveTask = {
		"Maintenant quittez le camp par vous-même, avec ce que vous avez appris : parmi les sorties du scanner, trouvez "
		"{moor}, demandez l'itinéraire, suivez le guidage et franchissez la sortie.",
		"Now the way out. {exit} names each exit by where it leads. Press {exit} until you hear {moor}, then {act}."},
	.auditionAgain = {
		"Ils se suivent ; vous n'avez aucune touche à presser. Pour réentendre un son, appuyez sur {view} et {rs} à "
		"gauche : le suivant attend alors jusqu'à {view} et {rs} à droite. Plus tard, en revenant en arrière dans ces "
		"messages, chaque son est rejoué.",
		"They play one after another. {msgprev} plays the last one again and waits, and {msgnext} goes on."},
	.auditionWait = {
		"Après chaque son, {view} et {rs} à gauche le rejouent, et {view} et {rs} à droite passent au suivant. Plus "
		"tard, en revenant en arrière dans ces messages, chaque son est rejoué.",
		"After each sound, {msgprev} plays it again, and {msgnext} goes on to the next."},
	.portalButton = {
		"Plus rapide : {portal} ouvre aussitôt un portail de retour en ville, sans passer par l'inventaire, tant que "
		"vous portez un parchemin ou un tome de portail de retour en ville.",
		""},
	.gold = {
		"Vous avez ramassé de l'or ; il se ramasse en marchant dessus. Si vous mourez, vous perdez une partie de l'or "
		"que vous portez, mais l'or du coffre est à l'abri. De retour au camp, ouvrez le coffre personnel et déposez ce "
		"dont vous n'avez pas besoin.",
		"You picked up gold. When you die, you lose part of the gold you carry, but gold in the stash is safe. Back in "
		"the camp, open the stash with {object} and {act}, and deposit what you do not need."},
	.shop = {
		"Une boutique. Ce qu'elle vend est d'un côté, dans des onglets que LT et RT changent, et votre inventaire de "
		"l'autre. {dpad} va de case en case, et {rs} vers le haut lit la description de l'objet. Cherchez un {portaltome} "
		"et un {idtome}, qu'Akara vend ; sur l'un d'eux, appuyez sur {a} et confirmez pour l'acheter, si vous avez l'or. "
		"Chacun contient jusqu'à 20 parchemins sur un emplacement d'une colonne de large et deux rangées de haut, et les "
		"parchemins de son type que vous achetez ensuite y vont ; les parchemins isolés prennent une case chacun et "
		"remplissent vite l'inventaire. Un parchemin d'identification montre ce qu'est un objet non identifié : "
		"utilisez-le, puis choisissez l'objet. Fermez la boutique avec {b}. Même si vous n'achetez rien, le tutoriel "
		"continue ; les tomes peuvent attendre.",
		"A shop. Its goods are on one side, in tabs that {tabprev} and {tabnext} change, and your inventory is on the "
		"other. The arrow keys go from cell to cell, and {describe} reads an item's description. Look for a {portaltome} "
		"and a {idtome}, which Akara sells; {rightclick} buys the one you are on, if you have the gold. A tome holds 20 "
		"scrolls in two cells, while loose scrolls take a cell each. {escape} closes the shop. You need not buy "
		"anything: the tutorial goes on."},
	.levelUp = {
		"Vous avez gagné un niveau : vous avez des points de caractéristiques et un point de compétence à dépenser. "
		"Appuyez sur {menu} : votre écran de personnage ou votre arbre de compétences s'ouvre, et je vous guiderai à "
		"l'intérieur.",
		"You have gone up a level: you have attribute points and a skill point to spend. {character} opens your "
		"character screen, and {skilltree} the skill tree. I will guide you inside."},
	.levelUpSheet = {
		"Votre écran de personnage. Vous êtes sur le plus de la Force : {dpad} haut et bas parcourent les quatre "
		"caractéristiques, et maintenir {a} dépense un point sur celle où vous êtes ; maintenir {x} en dépense cinq d'un "
		"coup. {rs} haut et bas lisent vos statistiques ligne par ligne, et droite dit les points qu'il vous reste.",
		"Your character screen. The arrow keys go to each attribute's plus, and {click} spends a point on it. {describe} "
		"reads the description of the line you are on."},
	.levelUpSwitch = {
		"Vos points de caractéristiques sont dépensés. Maintenant votre point de compétence : appuyez sur {rb} jusqu'à "
		"atteindre l'arbre de compétences ; chaque menu dit son nom.",
		"Your attribute points are spent. Now your skill point: {skilltree} opens the skill tree."},
	.levelUpTree = {
		"L'arbre de compétences. LT et RT changent de branche, {dpad} parcourt ses compétences, et {rs} vers le haut lit "
		"celle où vous êtes. Maintenir {a} y dépense le point, et {rs} vers la droite dit les points qu'il vous reste. "
		"Quand vous avez fini, fermez-le avec {b}.",
		"The skill tree. {tabprev} and {tabnext} change the branch, and the arrow keys go through its skills. {describe} "
		"reads the one you are on, and {click} spends the point on it. {pointsleft} says the points you have left. "
		"{escape} closes the tree."},
	.levelUpTreeLater = {
		"Vous avez encore votre point de compétence. Appuyez sur {menu} : une fois les caractéristiques dépensées, il "
		"ouvre l'arbre de compétences.",
		"You still have your skill point. {skilltree} opens the skill tree."},
	.levelUpToSheet = {
		"Votre point de compétence est dépensé. Il vous reste des points de caractéristiques : appuyez sur {lb} jusqu'à "
		"atteindre votre écran de personnage ; chaque menu dit son nom.",
		"Your skill point is spent. Attribute points are left: {character} opens your character screen."},
	.levelUpSheetLater = {
		"Il vous reste des points de caractéristiques. Appuyez sur {menu} et allez avec {lb} ou {rb} jusqu'à votre écran "
		"de personnage ; chaque menu dit son nom.",
		"You still have attribute points. {character} opens your character screen."},
	.levelUpBind = {
		"Pour utiliser une compétence, placez-la sur un bouton : dans l'arbre de compétences, sur la compétence, appuyez "
		"sur {x} puis sur le bouton voulu. La lecture de chaque compétence dit sur quel bouton elle se trouve. Les "
		"compétences passives, comme les maîtrises, agissent d'elles-mêmes : elles n'ont besoin d'aucun bouton et ne "
		"peuvent pas en avoir. Avec LT et RT, après les branches de votre classe, la page {general} contient ce que tout "
		"personnage possède, comme Portail retour et Identifier ; vous les placez sur des boutons de la même façon.",
		"To use a skill, close the tree and put it on a key: {skills}. {rightskills} opens the skills of your right "
		"hand, and {leftskills} those of your left. {assign1} puts the skill you are on under {skill1}, and the other "
		"skill keys work the same way. Passive skills, such as the masteries, work on their own and are not in the lists."},
	.kit = {
		"Vous avez ramassé quelque chose à porter. Appuyez sur {menu} pour ouvrir les menus ; ils s'ouvrent sur votre "
		"inventaire, et je vous guiderai à l'intérieur.",
		"You have picked up something to wear. {inventory} opens your inventory. I will guide you inside."},
	.kitOpen = {
		"Votre inventaire. {dpad} va de case en case, dans votre sac à dos et sur ce que vous portez, et le mod dit ce "
		"que contient chacune. Sur un objet, {rs} vers le haut lit sa description, et {rs} vers le bas les boutons que "
		"vous pouvez utiliser avec lui, dont celui qui l'équipe. Un objet qui dit non identifié ne peut pas être porté "
		"tant qu'il n'est pas identifié, avec un parchemin d'identification, qu'Akara vend.",
		"Your inventory. The arrow keys go from cell to cell, through your backpack and what you have on. {describe} "
		"reads an item's description, and {equip} puts it on. An unidentified item cannot be worn until it is "
		"identified, with a scroll of identify, which Akara sells."},
	.kitWorn = {
		"Vous le portez. Fermez l'inventaire avec {b} quand vous avez fini.",
		"You have it on. {escape} closes the inventory."},
	.kitDone = {
		"Terminé. Quoi que vous ramassiez, l'inventaire est l'endroit où vous l'équipez. Retour à ce que vous faisiez :",
		"Whatever you pick up, you put it on in the inventory. Back to what you were doing:"},
	.levelUpDone = {
		"Terminé. Essayez maintenant votre nouvelle compétence une fois : appuyez sur le bouton où vous l'avez placée et "
		"écoutez comment elle sonne. Chaque fois que vous gagnez un niveau, {menu} ouvre votre écran de personnage. "
		"Retour à ce que vous faisiez :",
		"To use your new skill, choose an enemy with {enemy} and press the key you put it on. Back to what you were "
		"doing:"},
	.waypointMenu = {
		"Le menu du point de passage. {dpad} haut et bas parcourent les zones de l'acte qui en ont un : celles qui "
		"disent non découvert, vous ne les avez pas encore touchées, et celle qui dit vous êtes ici est celle-ci. Sur "
		"une zone découverte, {a} vous y emmène aussitôt ; LT et RT changent d'acte. Pour l'instant vous n'avez que "
		"celui-ci ; le suivant est dans {plains}, après {moor} : touchez-le, et dès lors vous irez de l'un à l'autre en "
		"un instant. Fermez le menu avec {b}.",
		"The waypoint menu. The up and down arrow keys go through the act's areas that have one. Undiscovered means you "
		"have not touched it yet, and you are here marks this one. {click} takes you to a discovered area, and {tabprev} "
		"and {tabnext} change the act. The next waypoint is in {plains}, past {moor}. {escape} closes the menu."},
	.routeStick = "{view} et {rs} vers le bas",
	.routeButton = "{view} et {a}",
	.firstMessage = "Premier message",
	.lastMessage = "Dernier message",
	.den = "Le Repaire du Mal",
	.moor = "La Lande sanglante",
	.plains = "Les Plaines gelées",
	.portalTome = "Tome de portail de retour en ville",
	.identifyTome = "Tome d’identification",
	.generalSkills = "Compétences générales",
	.trade = "acheter/vendre",
	.offer = {
		"Voulez-vous suivre le tutoriel de D2R Access, qui vous apprend à utiliser le mod ? Appuyez deux fois sur {a} "
		"(croix sur PlayStation) pour le commencer, deux fois sur {b} (rond) pour pas maintenant, ou deux fois sur {y} "
		"(triangle) pour ne plus jamais être sollicité. Tant que vous n'avez pas répondu, le jeu ne reçoit aucune "
		"commande.",
		"Do you want the D2R Access tutorial, which teaches you how to use the mod? Press {enter} twice to start it, "
		"{escape} twice for not now, or {backspace} twice to never be asked again. Until you answer, the game takes no "
		"input."},
	.offerLater = {
		"Pas de tutoriel pour l'instant. Je vous le proposerai dans une prochaine partie.",
		"Pas de tutoriel pour l'instant. Je vous le proposerai dans une prochaine partie."},
	.offerNever = {
		"Je ne vous le proposerai plus. Pour retrouver le tutoriel, activez-le dans la liste des réglages, avec {view} "
		"et {rb}.",
		"I will not ask again. To have the tutorial back, turn it on in the settings list, with {settings}."},
};
}
