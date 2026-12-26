#pragma once
#include "tutorial_text.h"

// French (frFR): the tutorial's words.
namespace D2RAccess::TutorialText::Tables {
inline constexpr Texts frFR{
	.keyNames = {.shift = "Maj plus {}", .control = "Ctrl plus {}", .alt = "Alt plus {}", .tab = "Tabulation", .semicolon = "point-virgule", .apostrophe = "apostrophe", .home = "Origine", .end = "Fin", .pageUp = "Page précédente", .pageDown = "Page suivante", .escape = "Échap", .enter = "Entrée", .backspace = "Retour arrière"},
	.welcome = {
		"Tutoriel de D2R Access. Je vais vous montrer comment vous repérer avec le mod jusqu'à la fin de la première "
		"quête. Chaque étape vous demande de faire quelque chose ; quand c'est fait, le son d'étape terminée retentit et "
		"la suivante arrive. {view} et {rs} à gauche ou à droite parcourent ces messages ; {view} et {up} reviennent au "
		"premier. Sur le message le plus récent, {view} et {rs} à droite quittent l'étape et commencent la suivante. "
		"Vous pouvez désactiver le tutoriel dans la liste des réglages, avec {view} et {rb}.",
		"Tutoriel de D2R Access. Chaque leçon vous apprend quelques touches et attend que vous les utilisiez ; un son "
		"retentit alors et la suivante arrive. {msgprev} et {msgnext} parcourent ces messages en arrière et en avant, et "
		"{msgfirst} revient au premier. Sur le message le plus récent, {msgnext} quitte la leçon et commence la "
		"suivante. {settings} ouvre la liste des réglages, où vous pouvez désactiver le tutoriel."},
	.steps = {
		// Vitals
		{
			"Première étape : votre état. Appuyez sur {view} et {x} pour entendre votre vie et votre mana.",
			"Votre état. {life} dit votre vie, et {mana} votre mana. Appuyez sur l'une des deux touches."},
		// Radar
		{
			"Le radar sonne dans quatre directions quand votre environnement change ; vers le bas de l'écran, il sonne plus "
			"grave. Je vais maintenant jouer ses sons, chacun après son nom et sa signification.",
			""},
		// Sounds
		{
			"[En plus du radar, les éléments|Les éléments] proches émettent des sons, plus fort quand ils sont plus près : "
			"les personnes, les lieux et ce qui se trouve au sol, les objets avec les sons que vous avez choisis dans la "
			"liste des réglages. [Jusqu'ici je les ai gardés discrets pour que vous entendiez le radar seul. |]Je vais jouer "
			"chacun après son nom.",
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
			"Choisir. {town} nomme la personne la plus proche dans le camp, puis la direction et la distance en mètres. La "
			"direction est la touche fléchée qui y mène, ou deux touches fléchées maintenues ensemble. Appuyez encore sur "
			"{town} pour la personne suivante, et sur {townback} pour revenir d'une personne. Choisir ne vous déplace "
			"jamais. Appuyez sur {town} jusqu'à entendre Warriv."},
		// MeetWarriv
		{
			"Parlez à Warriv. Les directions du scanner sont les touches fléchées du clavier : avec {ls}, poussez un "
			"huitième de tour plus loin dans le sens horaire ; son haut est donc en haut à droite. Il est à quelques pas : "
			"avancez vers lui avec {ls} comme l'a dit le scanner, appuyez sur {a} à côté de lui et écoutez ce qu'il a à vous "
			"dire. Quand il a fini, fermez le dialogue avec {b}.",
			"Agir. {act} marche jusqu'à ce que vous avez choisi et l'utilise : cette touche parle, ouvre, ramasse ou frappe. "
			"Une fois Warriv choisi, appuyez sur {act}. Quand il a fini, {escape} ferme le dialogue."},
		// Objects
		{
			"",
			"Objets à utiliser. {object} nomme les coffres, les sanctuaires, les portes et votre coffre personnel, où vous "
			"gardez vos objets. {objectback} revient d'un objet, et {objectnear} prend toujours le plus proche. Les autres "
			"touches de choix fonctionnent de la même façon. {act} utilise l'objet, et vous entendez le résultat : utilisé, "
			"par exemple, ou refusé si le jeu ne l'a pas fait. Appuyez maintenant sur {object}."},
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
			"Maintenant Akara, la guérisseuse du camp : elle a la première quête. Appuyez sur {town} jusqu'à l'entendre, "
			"puis sur {act}. Vous faites tout le chemin, quelle que soit la distance, et si vous ne pouvez pas y arriver, "
			"vous entendez pourquoi. {stop} ou n'importe quelle touche fléchée vous arrête. Quand elle a fini, {escape} "
			"ferme le dialogue."},
		// LeaveTown
		{
			"Hors du camp, il y a des monstres, et chaque espèce a son propre son. Avant de partir, je vais les jouer, "
			"chacun après son nom.",
			"Hors du camp, il y a des monstres, et chaque espèce a son propre son. Avant votre départ, je vais les jouer, "
			"chacun après son nom."},
		// Surroundings
		{
			"Zone actuelle : {moor}. En extérieur, deux questions vous situent : {view} et {b} donnent un aperçu du terrain, "
			"et {view} et {rs} vers le haut, la description de la zone. Essayez l'aperçu.",
			""},
		// Explore
		{
			"",
			"Vous êtes ici : {moor}. {explore} choisit la zone inexplorée la plus proche, et {act} y marche. Répétez les "
			"deux pour trouver votre chemin dans un lieu nouveau. Appuyez sur {explore}, puis sur {act}."},
		// Fight
		{
			"Il y a des monstres ici : ils sonnent comme vous les avez entendus au camp, et le scanner les liste dans leur "
			"propre catégorie. Attaquez avec {a} ; vos autres compétences sont sur les boutons que vous leur avez donnés. Le "
			"double bip de visée indique que votre attaque est dirigée vers un monstre : attaquez quand vous l'entendez, et "
			"s'il reste silencieux, tournez-vous dans la direction que le scanner donne pour le monstre jusqu'à ce qu'il "
			"retentisse, pour ne gaspiller aucune attaque sur un mur ou un tonneau. Si votre vie baisse, buvez une potion "
			"avec {dpad}. Ce qu'ils laissent tomber a aussi un son : approchez-vous et appuyez sur {a} pour le ramasser ; "
			"l'or se ramasse en marchant dessus. Tuez un monstre.",
			"Combattre. {enemy} nomme l'ennemi suivant à l'écran, et {enemynear} prend toujours le plus proche. {act} marche "
			"jusqu'à lui et frappe une fois ; appuyez de nouveau pour chaque coup. Quand votre vie est basse, les touches "
			"{potion1} à {potion4} boivent les potions de votre ceinture. S'il n'y a pas d'ennemi ici, explorez plus loin "
			"avec {explore} et {act}. Tuez un monstre."},
		// Loot
		{
			"",
			"Butin. {loot} nomme ce qui est au sol, en commençant par le plus proche, et {act} le ramasse. L'or se ramasse "
			"en marchant dessus. Appuyez maintenant sur {loot} ; s'il n'y a rien au sol, cette touche vous le dit."},
		// AssignSkill
		{
			"",
			"Compétences. Huit touches les lancent : {skills}. D'abord, placez une compétence sur une touche, sans monstre à "
			"proximité. {rightskills} ouvre la liste de la main droite, et {leftskills} celle de la main gauche. Les touches "
			"fléchées la parcourent. {assign1} place la compétence où vous êtes sur {skill1}, et les autres touches de "
			"compétence fonctionnent de la même façon. {escape} ferme la liste."},
		// CastSkill
		{
			"",
			"Lancer. Choisissez un ennemi avec {enemy}, puis appuyez sur la touche de votre compétence. Elle est lancée sur "
			"l'ennemi, et vous vous approchez d'abord s'il le faut. Avec Maj, vous la lancez de l'endroit où vous êtes : "
			"{still1} pour la compétence de {skill1}. Lancez maintenant une compétence."},
		// Steer
		{
			"",
			"Distance. Maintenez {toward} pour marcher jusqu'à votre cible. Vous vous arrêtez à côté d'elle, et {act} fait "
			"le reste. Maintenez {away} pour reculer loin des ennemis qui vous entourent. Relâchez la touche pour vous "
			"arrêter. {where} dit où est votre cible maintenant. Maintenez {toward} ou {away} un moment."},
		// FindDen
		{
			"Trouvez {den}. La carte est refaite à chaque partie, donc son entrée peut être proche ou lointaine. [Suivez les "
			"sons du radar, ou les tons des murs si vous les avez activés : les passages inexplorés et le sol inexploré "
			"mènent à du terrain nouveau, et le radar vous prévient quand il note une nouvelle sortie, que le scanner liste "
			"alors parmi ses sorties. Cherchez-y {den}|Cherchez {den} parmi les sorties du scanner] : une fois dans la "
			"liste, l'itinéraire et le guidage vous mènent à son entrée. Si vous vous perdez, la catégorie des zones "
			"inexplorées du scanner vous montre où aller.",
			"Trouvez {den}. Explorez avec {explore} et {act}, et appuyez de temps en temps sur {exit} pour entendre les "
			"sorties que vous avez trouvées. Quand vous entendez {den}, {act} vous y fait entrer. La carte est nouvelle à "
			"chaque partie, l'entrée peut donc être proche ou lointaine. {questlog} ouvre le journal de quêtes."},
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
			"Vous êtes ici : {den}. Tuez tous les monstres qui s'y trouvent. {enemy} trouve ceux qui sont à l'écran, et "
			"{explore} avec {act} vous mène aux autres. Le jeu dit combien il en reste."},
		// ReturnToTown
		{
			"Plus aucun monstre dans {den}. Retournez au camp : ouvrez l'inventaire, utilisez le parchemin de portail de "
			"retour en ville, et entrez dans le portail avec {a}. Vous pouvez aussi revenir à pied avec l'itinéraire et le "
			"guidage.",
			"Plus aucun monstre dans {den}. Retournez au camp. {inventory} ouvre votre inventaire ; sur le parchemin de "
			"portail de retour en ville, appuyez sur {rightclick}, puis fermez l'inventaire avec {escape}. Appuyez sur {exit} "
			"jusqu'à entendre le portail, puis sur {act}. Sans parchemin, revenez à pied par le même chemin, sortie après "
			"sortie."},
		// Reward
		{
			"Parlez à Akara pour votre récompense, un point de compétence : à côté d'elle, appuyez sur {a}.",
			"Akara a votre récompense, un point de compétence. Appuyez sur {town} jusqu'à l'entendre, puis sur {act}."},
		// Shop
		{
			"Akara vend aussi des livres, qui économisent de la place dans l'inventaire. Dans son menu, choisissez {trade} "
			"avec {dpad} puis appuyez sur {a} ; si vous l'avez fermé, parlez-lui de nouveau. À l'intérieur, je vous explique "
			"comment acheter.",
			"Akara vend aussi des livres, qui économisent de la place dans l'inventaire. Dans son menu, allez à {trade} avec "
			"les touches fléchées et appuyez sur {click}. Si vous avez fermé le menu, parlez-lui de nouveau avec {act}. À "
			"l'intérieur, je vous dirai comment acheter."},
		// SpendSkill
		{
			"Dépensez maintenant votre point de compétence : ouvrez l'arbre de compétences avec {menu}. LT et RT changent de "
			"branche, {dpad} parcourt ses compétences, et maintenir {a} dépense le point sur celle où vous êtes. Quand vous "
			"avez fini, fermez-le avec {b}.",
			"Dépensez votre point de compétence. {skilltree} ouvre l'arbre de compétences. {tabprev} et {tabnext} changent "
			"de branche, les touches fléchées parcourent ses compétences, et {click} dépense le point sur celle où vous "
			"êtes. {escape} ferme l'arbre."},
		// Waypoint
		{
			"Encore une chose que le jeu ne vous dit pas : les points de passage gardent votre chemin. Chaque fois que vous "
			"revenez jouer, vous commencez au camp, et une zone lointaine s'atteint par son point de passage, qui n'est à "
			"vous qu'une fois touché. Le camp a le sien : trouvez-le dans la catégorie des points de passage du scanner, "
			"demandez l'itinéraire, suivez le guidage et appuyez sur {a} à côté pour ouvrir son menu.",
			"Points de passage. Chaque partie commence au camp, et un point de passage que vous avez touché vous ramène dans "
			"sa zone. {exit} les nomme aussi. Appuyez sur {exit} jusqu'à entendre le point de passage du camp, puis sur {act} "
			"pour ouvrir son menu."},
		// Finished
		{
			"Tutoriel terminé. [Vous savez vous repérer : scanner, itinéraire, guidage et radar. |]Dans la plupart des "
			"menus, {rs} vers le bas dit ce que font les boutons : essayez-le dans chaque menu nouveau pour vous, comme le "
			"coffre personnel. Dans la liste des réglages, avec {view} et {rb}, vous choisissez ce que le mod dit et joue. À "
			"partir de maintenant, le jeu est à vous.",
			"Tutoriel terminé. {settings} ouvre la liste des réglages, où vous choisissez ce que le mod dit et joue ; son "
			"glossaire des sons joue chaque son après son nom. {run} passe de la course à la marche et inversement, pour "
			"{act} et les touches fléchées. Avec des amis dans la partie, {player} les nomme, et {act} marche jusqu'à celui "
			"que vous avez choisi."}},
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
	.enemyCues = {"Monstre : les plus proches grognent, plus fort quand ils sont plus près",
		"Monstre qui attaque de loin, comme un archer",
		"Chaman qui ressuscite les monstres morts : tuez-le en premier",
		"Élite : un champion, un monstre unique ou un boss",
		"À portée : un monstre est à portée de votre attaque",
		"Visée : votre attaque est dirigée vers un monstre que vous voyez"},
	.leaveTask = {
		"Maintenant quittez le camp par vous-même, avec ce que vous avez appris : parmi les sorties du scanner, trouvez "
		"{moor}, demandez l'itinéraire, suivez le guidage et franchissez la sortie.",
		"Maintenant la sortie. {exit} nomme chaque sortie par le lieu où elle mène. Appuyez sur {exit} jusqu'à entendre "
		"{moor}, puis sur {act}."},
	.auditionAgain = {
		"Ils se suivent ; vous n'avez aucune touche à presser. Pour réentendre un son, appuyez sur {view} et {rs} à "
		"gauche : le suivant attend alors jusqu'à {view} et {rs} à droite. Plus tard, en revenant en arrière dans ces "
		"messages, chaque son est rejoué.",
		"Ils se suivent. {msgprev} rejoue le dernier et attend, et {msgnext} continue."},
	.auditionWait = {
		"Après chaque son, {view} et {rs} à gauche le rejouent, et {view} et {rs} à droite passent au suivant. Plus "
		"tard, en revenant en arrière dans ces messages, chaque son est rejoué.",
		"Après chaque son, {msgprev} le rejoue, et {msgnext} passe au suivant."},
	.portalButton = {
		"Plus rapide : {portal} ouvre aussitôt un portail de retour en ville, sans passer par l'inventaire, tant que "
		"vous portez un parchemin ou un tome de portail de retour en ville.",
		""},
	.gold = {
		"Vous avez ramassé de l'or ; il se ramasse en marchant dessus. Si vous mourez, vous perdez une partie de l'or "
		"que vous portez, mais l'or du coffre est à l'abri. De retour au camp, ouvrez le coffre personnel et déposez ce "
		"dont vous n'avez pas besoin.",
		"Vous avez ramassé de l'or. Si vous mourez, vous perdez une partie de l'or que vous portez, mais l'or du coffre "
		"personnel est à l'abri. De retour au camp, ouvrez le coffre personnel avec {object} et {act}, et déposez ce "
		"dont vous n'avez pas besoin."},
	.shop = {
		"Une boutique. Ce qu'elle vend est d'un côté, dans des onglets que LT et RT changent, et votre inventaire de "
		"l'autre. {dpad} va de case en case, et {rs} vers le haut lit la description de l'objet. Cherchez un {portaltome} "
		"et un {idtome}, qu'Akara vend ; sur l'un d'eux, appuyez sur {a} et confirmez pour l'acheter, si vous avez l'or. "
		"Chacun contient jusqu'à 20 parchemins sur un emplacement d'une colonne de large et deux rangées de haut, et les "
		"parchemins de son type que vous achetez ensuite y vont ; les parchemins isolés prennent une case chacun et "
		"remplissent vite l'inventaire. Un parchemin d'identification montre ce qu'est un objet non identifié : "
		"utilisez-le, puis choisissez l'objet. Fermez la boutique avec {b}. Même si vous n'achetez rien, le tutoriel "
		"continue ; les tomes peuvent attendre.",
		"Une boutique. Ses marchandises sont d'un côté, dans des onglets que {tabprev} et {tabnext} changent, et votre "
		"inventaire est de l'autre. Les touches fléchées vont de case en case, et {describe} lit la description d'un "
		"objet. Cherchez un {portaltome} et un {idtome}, qu'Akara vend ; {rightclick} achète celui où vous êtes, si vous "
		"avez l'or. Un tome contient 20 parchemins dans deux cases, alors que les parchemins isolés prennent une case "
		"chacun. {escape} ferme la boutique. Vous n'êtes pas obligé d'acheter : le tutoriel continue."},
	.levelUp = {
		"Vous avez gagné un niveau : vous avez des points de caractéristiques et un point de compétence à dépenser. "
		"Appuyez sur {menu} : votre écran de personnage ou votre arbre de compétences s'ouvre, et je vous guiderai à "
		"l'intérieur.",
		"Vous avez gagné un niveau : vous avez des points de caractéristiques et un point de compétence à dépenser. "
		"{character} ouvre votre écran de personnage, et {skilltree} l'arbre de compétences. Je vous guiderai à "
		"l'intérieur."},
	.levelUpSheet = {
		"Votre écran de personnage. Vous êtes sur le plus de la Force : {dpad} haut et bas parcourent les quatre "
		"caractéristiques, et maintenir {a} dépense un point sur celle où vous êtes ; maintenir {x} en dépense cinq d'un "
		"coup. {rs} haut et bas lisent vos statistiques ligne par ligne, et droite dit les points qu'il vous reste.",
		"Votre écran de personnage. Les touches fléchées vont au plus de chaque caractéristique, et {click} y dépense un "
		"point. {describe} lit la description de la ligne où vous êtes."},
	.levelUpSwitch = {
		"Vos points de caractéristiques sont dépensés. Maintenant votre point de compétence : appuyez sur {rb} jusqu'à "
		"atteindre l'arbre de compétences ; chaque menu dit son nom.",
		"Vos points de caractéristiques sont dépensés. Maintenant votre point de compétence : {skilltree} ouvre l'arbre "
		"de compétences."},
	.levelUpTree = {
		"L'arbre de compétences. LT et RT changent de branche, {dpad} parcourt ses compétences, et {rs} vers le haut lit "
		"celle où vous êtes. Maintenir {a} y dépense le point, et {rs} vers la droite dit les points qu'il vous reste. "
		"Quand vous avez fini, fermez-le avec {b}.",
		"L'arbre de compétences. {tabprev} et {tabnext} changent de branche, et les touches fléchées parcourent ses "
		"compétences. {describe} lit celle où vous êtes, et {click} y dépense le point. {pointsleft} dit les points "
		"qu'il vous reste. {escape} ferme l'arbre."},
	.levelUpTreeLater = {
		"Vous avez encore votre point de compétence. Appuyez sur {menu} : une fois les caractéristiques dépensées, il "
		"ouvre l'arbre de compétences.",
		"Vous avez encore votre point de compétence. {skilltree} ouvre l'arbre de compétences."},
	.levelUpToSheet = {
		"Votre point de compétence est dépensé. Il vous reste des points de caractéristiques : appuyez sur {lb} jusqu'à "
		"atteindre votre écran de personnage ; chaque menu dit son nom.",
		"Votre point de compétence est dépensé. Il vous reste des points de caractéristiques : {character} ouvre votre "
		"écran de personnage."},
	.levelUpSheetLater = {
		"Il vous reste des points de caractéristiques. Appuyez sur {menu} et allez avec {lb} ou {rb} jusqu'à votre écran "
		"de personnage ; chaque menu dit son nom.",
		"Il vous reste des points de caractéristiques. {character} ouvre votre écran de personnage."},
	.levelUpBind = {
		"Pour utiliser une compétence, placez-la sur un bouton : dans l'arbre de compétences, sur la compétence, appuyez "
		"sur {x} puis sur le bouton voulu. La lecture de chaque compétence dit sur quel bouton elle se trouve. Les "
		"compétences passives, comme les maîtrises, agissent d'elles-mêmes : elles n'ont besoin d'aucun bouton et ne "
		"peuvent pas en avoir. Avec LT et RT, après les branches de votre classe, la page {general} contient ce que tout "
		"personnage possède, comme Portail retour et Identifier ; vous les placez sur des boutons de la même façon.",
		"Pour utiliser une compétence, fermez l'arbre et placez-la sur une touche : {skills}. {rightskills} ouvre les "
		"compétences de la main droite, et {leftskills} celles de la main gauche. {assign1} place la compétence où vous "
		"êtes sur {skill1}, et les autres touches de compétence fonctionnent de la même façon. Les compétences passives, "
		"comme les maîtrises, agissent d'elles-mêmes et ne figurent pas dans les listes."},
	.kit = {
		"Vous avez ramassé quelque chose à porter. Appuyez sur {menu} pour ouvrir les menus ; ils s'ouvrent sur votre "
		"inventaire, et je vous guiderai à l'intérieur.",
		"Vous avez ramassé quelque chose à porter. {inventory} ouvre votre inventaire. Je vous guiderai à l'intérieur."},
	.kitOpen = {
		"Votre inventaire. {dpad} va de case en case, dans votre sac à dos et sur ce que vous portez, et le mod dit ce "
		"que contient chacune. Sur un objet, {rs} vers le haut lit sa description, et {rs} vers le bas les boutons que "
		"vous pouvez utiliser avec lui, dont celui qui l'équipe. Un objet qui dit non identifié ne peut pas être porté "
		"tant qu'il n'est pas identifié, avec un parchemin d'identification, qu'Akara vend.",
		"Votre inventaire. Les touches fléchées vont de case en case, dans votre sac à dos et sur ce que vous portez. "
		"{describe} lit la description d'un objet, et {equip} l'équipe. Un objet non identifié ne peut pas être porté "
		"tant qu'il n'est pas identifié, avec un parchemin d'identification, qu'Akara vend."},
	.kitWorn = {
		"Vous le portez. Fermez l'inventaire avec {b} quand vous avez fini.",
		"Vous le portez. {escape} ferme l'inventaire."},
	.kitDone = {
		"Terminé. Quoi que vous ramassiez, l'inventaire est l'endroit où vous l'équipez. Retour à ce que vous faisiez :",
		"Quoi que vous ramassiez, c'est dans l'inventaire que vous l'équipez. Retour à ce que vous faisiez :"},
	.levelUpDone = {
		"Terminé. Essayez maintenant votre nouvelle compétence une fois : appuyez sur le bouton où vous l'avez placée et "
		"écoutez comment elle sonne. Chaque fois que vous gagnez un niveau, {menu} ouvre votre écran de personnage. "
		"Retour à ce que vous faisiez :",
		"Pour utiliser votre nouvelle compétence, choisissez un ennemi avec {enemy} et appuyez sur la touche où vous "
		"l'avez placée. Retour à ce que vous faisiez :"},
	.waypointMenu = {
		"Le menu du point de passage. {dpad} haut et bas parcourent les zones de l'acte qui en ont un : celles qui "
		"disent non découvert, vous ne les avez pas encore touchées, et celle qui dit vous êtes ici est celle-ci. Sur "
		"une zone découverte, {a} vous y emmène aussitôt ; LT et RT changent d'acte. Pour l'instant vous n'avez que "
		"celui-ci ; le suivant est dans {plains}, après {moor} : touchez-le, et dès lors vous irez de l'un à l'autre en "
		"un instant. Fermez le menu avec {b}.",
		"Le menu du point de passage. Les touches fléchées haut et bas parcourent les zones de l'acte qui en ont un. Non "
		"découvert signifie que vous ne l'avez pas encore touché, et vous êtes ici désigne celui-ci. {click} vous emmène "
		"dans une zone découverte, et {tabprev} et {tabnext} changent d'acte. Le point de passage suivant est dans "
		"{plains}, après {moor}. {escape} ferme le menu."},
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
		"Voulez-vous suivre le tutoriel de D2R Access, qui vous apprend à utiliser le mod ? Appuyez deux fois sur {enter} "
		"pour le commencer, deux fois sur {escape} pour pas maintenant, ou deux fois sur {backspace} pour ne plus jamais "
		"être sollicité. Tant que vous n'avez pas répondu, le jeu ne reçoit aucune commande."},
	.offerLater = {
		"Pas de tutoriel pour l'instant. Je vous le proposerai dans une prochaine partie.",
		"Pas de tutoriel pour l'instant. Je vous le proposerai dans une prochaine partie."},
	.offerNever = {
		"Je ne vous le proposerai plus. Pour retrouver le tutoriel, activez-le dans la liste des réglages, avec {view} "
		"et {rb}.",
		"Je ne vous le proposerai plus. Pour retrouver le tutoriel, activez-le dans la liste des réglages, avec "
		"{settings}."},
};
}
