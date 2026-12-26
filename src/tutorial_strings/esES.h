#pragma once
#include "tutorial_text.h"

// Spanish, Spain's and Mexico's (esES): the tutorial's words.
namespace D2RAccess::TutorialText::Tables {
inline constexpr Texts esES{
	.keyNames = {.shift = "Shift plus {}", .control = "Control plus {}", .alt = "Alt plus {}", .tab = "Tab", .semicolon = "semicolon", .apostrophe = "apostrophe", .home = "Home", .end = "End", .pageUp = "Page Up", .pageDown = "Page Down", .escape = "Escape", .enter = "Enter", .backspace = "Backspace"},
	.welcome = {
		"Tutorial de D2R Access. Te enseñaré a orientarte con el mod hasta completar la primera misión. Cada paso te "
		"pide algo; al hacerlo sonará un aviso de paso completado y llegará el siguiente. {view} y {rs} a la izquierda o "
		"a la derecha recorren estos mensajes; {view} y {up} vuelven al primero. Puedes apagar el tutorial en la lista "
		"de ajustes, con {view} y {rb}.",
		"D2R Access tutorial. Each lesson teaches a few keys and waits until you use them; then a sound plays and the "
		"next one comes. {msgprev} and {msgnext} go back and forth through these messages, and {msgfirst} goes to the "
		"first. On the newest message, {msgnext} leaves the lesson and starts the next one. {settings} opens the "
		"settings list, where you can turn the tutorial off."},
	.steps = {
		// Vitals
		{
			"Primer paso: tu estado. Pulsa {view} y {x} para oír tu vida y tu maná.",
			"Your state. {life} says your life, and {mana} your mana. Press either one."},
		// Radar
		{
			"El radar suena en cuatro direcciones cuando cambia lo que te rodea; hacia la parte de abajo de la pantalla, más "
			"grave. Ahora te reproduzco sus sonidos, cada uno después de su nombre y de lo que significa.",
			""},
		// Sounds
		{
			"[Además del radar, lo que|Lo que] hay cerca suena desde donde está, más fuerte cuanto más cerca: personas, "
			"lugares y lo que hay en el suelo, los objetos con los sonidos que elegiste en la lista de ajustes. [Hasta ahora "
			"lo tenía callado para que oyeras el radar solo. |]Te reproduzco cada sonido después de su nombre.",
			""},
		// Scanner
		{
			"El escáner. Lista lo que hay en el mapa por categorías: salidas, PNJ, puntos de viaje y más, del más cercano al "
			"más lejano, con su distancia y dirección. Con {rs}, arriba y abajo cambian de categoría, e izquierda y derecha "
			"la recorren. Busca a Warriv en la categoría PNJ: es el que tienes más cerca.",
			""},
		// Choose
		{
			"",
			"Choosing. {town} names the nearest person in the camp, then the direction and the distance in yards. The "
			"direction is the arrow key that walks there, or two arrow keys held together. Press {town} again for the next "
			"person, and {townback} to go back one. Choosing never moves you. Press {town} until you hear Warriv."},
		// MeetWarriv
		{
			"Habla con Warriv. Las direcciones del escáner son las flechas del teclado: con {ls}, empuja un octavo de vuelta "
			"en sentido horario desde ellas, así que su arriba es arriba a la derecha. Está a pocos pasos: acércate con {ls} "
			"hacia donde dijo el escáner, pulsa {a} a su lado y escucha lo que tiene que decirte. Cuando termine, cierra el "
			"diálogo con {b}.",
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
			"Ahora Akara, la sanadora del campamento: tiene la primera misión. Está más lejos; búscala en la categoría PNJ "
			"del escáner.",
			""},
		// Route
		{
			"La ruta. Te dice el camino hasta lo que nombró el escáner, en direcciones y distancias, como se planea con el "
			"minimapa; no camina por ti. Con Akara nombrada, pulsa {route}.",
			""},
		// Beacon
		{
			"La baliza. Pita hacia lo que nombró el escáner y te guía por el camino, pero andas tú. Pulsa {view} y {lb} para "
			"seguir a Akara y camina hacia los pitidos hasta llegar a ella; otra pulsación la suelta.",
			""},
		// Talk
		{
			"Habla con Akara: a su lado, pulsa {a}. Tiene una misión para ti. Cuando termine, cierra el diálogo con {b}.",
			"Now Akara, the camp's healer: she has the first quest. Press {town} until you hear her, then {act}. You walk "
			"the whole way, however far, and if you cannot get there, you hear why. {stop} or any arrow key stops you. When "
			"she has finished, {escape} closes the dialogue."},
		// LeaveTown
		{
			"Fuera del campamento hay monstruos, y cada clase suena a su manera desde donde está. Antes de salir, te los "
			"reproduzco, cada uno después de su nombre.",
			"Outside the camp there are monsters, and each kind has its own sound. Before you go, I will play them, each "
			"after its name."},
		// Surroundings
		{
			"Estás en la zona {moor}. Al aire libre, dos consultas te sitúan: {view} y {b} dan un resumen del terreno, y "
			"{view} y {rs} hacia arriba, la descripción del área. Prueba el resumen.",
			""},
		// Explore
		{
			"",
			"You are in {moor}. {explore} chooses the nearest ground you have not explored, and {act} walks there. Repeat "
			"the two to find your way in a new place. Press {explore}, then {act}."},
		// Fight
		{
			"Aquí hay monstruos: suenan como los oíste en el campamento, y el escáner los lista en su propia categoría. "
			"Ataca con {a}; tus otras habilidades van en los botones que les diste. El doble pitido de la mira dice que tu "
			"ataque apunta a un monstruo: ataca cuando lo oigas, y si calla, gira hacia el gruñido hasta que pite, para no "
			"gastar ningún ataque en una pared o un barril. Si la vida baja, bebe una poción con {dpad}. Lo que suelten "
			"suena desde donde cae: acércate y pulsa {a} para recogerlo; el oro se recoge al pasar por encima. Mata algún "
			"monstruo.",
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
			"Busca {den}. El mapa se genera de nuevo en cada partida, así que su entrada puede estar cerca o lejos. [Guíate "
			"por los sonidos del radar, o por los tonos de las paredes si los tienes activados: los pasajes y el suelo sin "
			"explorar llevan a terreno nuevo, y el radar avisa cuando registra una salida nueva, que el escáner lista "
			"después entre sus salidas. Busca ahí {den}|Busca {den} entre las salidas del escáner]: en cuanto aparezca, la "
			"ruta y la baliza te llevan a su entrada. Si te pierdes, la categoría zona sin explorar del escáner te dice "
			"adónde ir.",
			"Find {den}. Explore with {explore} and {act}, and press {exit} now and then to hear the ways out you have "
			"found. When it names {den}, {act} takes you in. The map is new in every game, so it may be near or far. "
			"{questlog} opens the quest log."},
		// DenRooms
		{
			"Estás en {den}. En cuevas y mazmorras el mod conoce las salas: {view} y {y} dicen las salidas de la sala donde "
			"estás. Pruébalo ahora.",
			""},
		// ClearDen
		{
			"Al entrar en cada sala oirás si le quedan partes sin explorar. Mata a todos los monstruos de {den}; el juego "
			"dice cuántos quedan. La categoría zona sin explorar del escáner te ayuda a no dejarte ninguno.",
			"You are in {den}. Kill every monster in it. {enemy} finds those on screen, and {explore} with {act} takes you "
			"to the rest. The game says how many are left."},
		// ReturnToTown
		{
			"Ya no quedan monstruos en {den}. Vuelve al campamento: abre el inventario, usa el pergamino de portal y entra "
			"en el portal con {a}. También puedes volver andando con la ruta y la baliza.",
			"{den} is clear. Go back to the camp. {inventory} opens your inventory; on the town portal scroll, press "
			"{rightclick}, then close the inventory with {escape}. Press {exit} until you hear the portal, then {act}. "
			"Without a scroll, walk back the same way, exit by exit."},
		// Reward
		{
			"Habla con Akara para recibir tu recompensa, un punto de habilidad: a su lado, pulsa {a}.",
			"Akara has your reward, a skill point. Press {town} until you hear her, then {act}."},
		// Shop
		{
			"Akara también vende tomos, que te ahorran sitio en el inventario. En su menú, elige {trade} con {dpad} y pulsa "
			"{a}; si lo has cerrado, habla con ella otra vez. Dentro te explico cómo comprar.",
			"Akara also sells tomes, which save room in your inventory. In her menu, go to {trade} with the arrow keys and "
			"press {click}. If you closed the menu, talk to her again with {act}. Inside, I will tell you how to buy."},
		// SpendSkill
		{
			"Ahora gasta tu punto de habilidad: abre el árbol de habilidades con {menu}. LT y RT cambian de rama, {dpad} "
			"recorre sus habilidades y, manteniendo {a}, gastas el punto en la que estés. Cuando acabes, ciérralo con {b}.",
			"Spend your skill point. {skilltree} opens the skill tree. {tabprev} and {tabnext} change the branch, the arrow "
			"keys go through its skills, and {click} spends the point on the one you are on. {escape} closes the tree."},
		// Waypoint
		{
			"Una cosa más que el juego no te cuenta: los puntos de viaje guardan tu camino. Cada vez que vuelves a jugar "
			"empiezas en el campamento, y a una zona lejana se llega por su punto de viaje, que solo es tuyo cuando lo has "
			"tocado. El campamento tiene el suyo: búscalo en la categoría de puntos de viaje del escáner, pide la ruta, "
			"sigue la baliza y pulsa {a} a su lado para abrir su menú.",
			"Waypoints. Every game starts in the camp, and a waypoint you have touched takes you back to its area. {exit} "
			"names them too. Press {exit} until you hear the camp's waypoint, then {act} to open its menu."},
		// Finished
		{
			"Tutorial completado. [Ya sabes orientarte: escáner, ruta, baliza y radar. |]En la mayoría de los menús, {rs} "
			"hacia abajo te dice qué hacen allí los botones: pruébalo en cada menú nuevo para ti, como el alijo. En la lista "
			"de ajustes, con {view} y {rb}, eliges qué dice y qué suena el mod. Desde aquí, el juego es tuyo.",
			"Tutorial complete. {settings} opens the settings list, where you choose what the mod says and plays; its sound "
			"glossary plays each sound after its name. {run} switches between running and walking, for {act} and the arrow "
			"keys. With friends in the game, {player} names them, and {act} walks to the one you chose."}},
	.radarTask = {
		"Ahora camina con {ls} hasta oír una pared.",
		""},
	.cues = {"Pasaje: un hueco que lleva a otra sala o a una salida",
		"Pasaje sin explorar: el pasaje con dos pitidos al final; lleva a terreno que aún no has visto",
		"Suelo: por ahí puedes andar; más adelante puede haber de todo, también un pasaje",
		"Suelo sin explorar: el suelo con los dos pitidos; por ahí hay terreno que aún no has visto",
		"Pared: te corta el paso",
		"Puerta: se abre para pasar",
		"Obstáculo pequeño: algo pequeño que te corta el paso y que puedes rodear"},
	.worldCues = {"PNJ, alguien con quien hablar",
		"PNJ con una exclamación: tiene algo para ti",
		"Alijo, el cofre donde guardas tus objetos",
		"Escaleras, entrada o portal",
		"Borde de zona, el paso a otra zona",
		"Zona sin explorar",
		"Oro en el suelo",
		"Una poción en el suelo",
		"Un objeto en el suelo que te puedes poner, como un arma"},
	.worldTask = {
		"Ahora sonarán los que tienes alrededor. Si no sabes qué es un sonido, el escáner te dice lo que hay, y cada "
		"sonido se puede apagar en la lista de ajustes.",
		""},
	.enemyCues = {"Monster: the nearest ones growl, louder the closer they are",
		"Monstruo que ataca de lejos, como un arquero",
		"Chamán que devuelve la vida a los monstruos muertos: mátalo primero",
		"Élite: un campeón, un monstruo único o un jefe",
		"A tu alcance: un monstruo ha entrado en el alcance de tu ataque",
		"Mira: tu ataque apunta a un monstruo que ves"},
	.leaveTask = {
		"Ahora sal del campamento tú solo, con lo aprendido: entre las salidas del escáner, busca {moor}, pide la ruta, "
		"sigue la baliza y cruza la salida.",
		"Now the way out. {exit} names each exit by where it leads. Press {exit} until you hear {moor}, then {act}."},
	.auditionAgain = {
		"Van uno tras otro; no tienes que pulsar nada. Para oír un sonido otra vez, pulsa {view} y {rs} a la izquierda: "
		"el siguiente espera entonces hasta {view} y {rs} a la derecha. Más tarde, al recorrer estos mensajes hacia "
		"atrás, cada sonido vuelve a sonar.",
		"They play one after another. {msgprev} plays the last one again and waits, and {msgnext} goes on."},
	.auditionWait = {
		"Después de cada sonido, {view} y {rs} a la izquierda lo repiten, y {view} y {rs} a la derecha pasan al "
		"siguiente. Más tarde, al recorrer estos mensajes hacia atrás, cada sonido vuelve a sonar.",
		"After each sound, {msgprev} plays it again, and {msgnext} goes on to the next."},
	.portalButton = {
		"Más rápido: {portal} abre un portal al momento, sin pasar por el inventario, mientras lleves un pergamino o un "
		"tomo de portal.",
		""},
	.gold = {
		"Has recogido oro; se recoge al pasar por encima. Al morir pierdes parte del oro que llevas encima, pero el del "
		"alijo está a salvo. De vuelta en el campamento, abre el alijo y deposita el que no necesites.",
		"You picked up gold. When you die, you lose part of the gold you carry, but gold in the stash is safe. Back in "
		"the camp, open the stash with {object} and {act}, and deposit what you do not need."},
	.shop = {
		"Una tienda. Lo que vende está a un lado, en pestañas que cambias con LT y RT, y tu inventario al otro. Con "
		"{dpad} vas de casilla en casilla, y {rs} arriba lee la descripción del objeto. Busca un {portaltome} y un "
		"{idtome}, que vende Akara; sobre uno, pulsa {a} y confirma para comprarlo, si te llega el oro. Cada tomo guarda "
		"hasta 20 pergaminos en un hueco de una columna de ancho y dos filas de alto, y los pergaminos de su clase que "
		"compres después van dentro; los sueltos ocupan una casilla cada uno y enseguida llenan el inventario. Un "
		"pergamino de identificación muestra qué es un objeto sin identificar: úsalo y elige el objeto. Cierra la tienda "
		"con {b}. Aunque no compres nada, el tutorial sigue; los tomos pueden esperar.",
		"A shop. Its goods are on one side, in tabs that {tabprev} and {tabnext} change, and your inventory is on the "
		"other. The arrow keys go from cell to cell, and {describe} reads an item's description. Look for a {portaltome} "
		"and a {idtome}, which Akara sells; {rightclick} buys the one you are on, if you have the gold. A tome holds 20 "
		"scrolls in two cells, while loose scrolls take a cell each. {escape} closes the shop. You need not buy "
		"anything: the tutorial goes on."},
	.levelUp = {
		"Has subido de nivel: tienes puntos de atributo y un punto de habilidad para gastar. Pulsa {menu}: se abre tu "
		"ficha o tu árbol de habilidades, y te guío dentro.",
		"You have gone up a level: you have attribute points and a skill point to spend. {character} opens your "
		"character screen, and {skilltree} the skill tree. I will guide you inside."},
	.levelUpSheet = {
		"Tu ficha. Estás en el más de Fuerza: con {dpad} arriba y abajo pasas por los cuatro atributos, y manteniendo {a} "
		"gastas un punto en el que estés; manteniendo {x}, cinco de golpe. Con {rs} arriba y abajo lees tus estadísticas "
		"línea a línea, y a la derecha, los puntos que te quedan.",
		"Your character screen. The arrow keys go to each attribute's plus, and {click} spends a point on it. {describe} "
		"reads the description of the line you are on."},
	.levelUpSwitch = {
		"Ya has repartido los atributos. Ahora tu punto de habilidad: pulsa {rb} hasta llegar al árbol de habilidades; "
		"cada menú dice su nombre.",
		"Your attribute points are spent. Now your skill point: {skilltree} opens the skill tree."},
	.levelUpTree = {
		"El árbol de habilidades. LT y RT cambian de rama, {dpad} recorre sus habilidades y {rs} arriba lee la que "
		"tienes. Manteniendo {a} gastas el punto en ella, y {rs} a la derecha dice los puntos que te quedan. Cuando "
		"acabes, ciérralo con {b}.",
		"The skill tree. {tabprev} and {tabnext} change the branch, and the arrow keys go through its skills. {describe} "
		"reads the one you are on, and {click} spends the point on it. {pointsleft} says the points you have left. "
		"{escape} closes the tree."},
	.levelUpTreeLater = {
		"Aún te queda el punto de habilidad. Pulsa {menu}: con los atributos repartidos, abre el árbol de habilidades.",
		"You still have your skill point. {skilltree} opens the skill tree."},
	.levelUpToSheet = {
		"Ya has gastado el punto de habilidad. Te quedan puntos de atributo: pulsa {lb} hasta llegar a tu ficha; cada "
		"menú dice su nombre.",
		"Your skill point is spent. Attribute points are left: {character} opens your character screen."},
	.levelUpSheetLater = {
		"Aún te quedan puntos de atributo. Pulsa {menu} y ve con {lb} o {rb} hasta tu ficha; cada menú dice su nombre.",
		"You still have attribute points. {character} opens your character screen."},
	.levelUpBind = {
		"Para usar una habilidad, ponla en un botón: en el árbol de habilidades, sobre ella, pulsa {x} y después el "
		"botón en el que la quieras. La lectura de cada habilidad dice en qué botón está. Las habilidades pasivas, como "
		"las maestrías, actúan solas: no necesitan botón ni pueden tenerlo. Con LT y RT, pasadas las ramas de tu clase, "
		"la página {general} tiene lo que tiene todo personaje, como el portal y la identificación; los pones en botones "
		"del mismo modo.",
		"To use a skill, close the tree and put it on a key: {skills}. {rightskills} opens the skills of your right "
		"hand, and {leftskills} those of your left. {assign1} puts the skill you are on under {skill1}, and the other "
		"skill keys work the same way. Passive skills, such as the masteries, work on their own and are not in the lists."},
	.kit = {
		"Has recogido algo que te puedes poner. Pulsa {menu} para abrir los menús; se abren en tu inventario, y te guío "
		"dentro.",
		"You have picked up something to wear. {inventory} opens your inventory. I will guide you inside."},
	.kitOpen = {
		"Tu inventario. Con {dpad} vas de casilla en casilla, por tu mochila y por lo que llevas puesto, y el mod dice "
		"qué hay en cada una. En un objeto, {rs} arriba lee su descripción, y {rs} abajo, los botones que puedes usar "
		"con él, entre ellos el de equiparlo. Un objeto que dice sin identificar no se puede equipar hasta "
		"identificarlo, con un pergamino de identificación, que vende Akara.",
		"Your inventory. The arrow keys go from cell to cell, through your backpack and what you have on. {describe} "
		"reads an item's description, and {equip} puts it on. An unidentified item cannot be worn until it is "
		"identified, with a scroll of identify, which Akara sells."},
	.kitWorn = {
		"Ya lo llevas puesto. Cierra el inventario con {b} cuando acabes.",
		"You have it on. {escape} closes the inventory."},
	.kitDone = {
		"Hecho. Lo que recojas, en el inventario te lo pones. Volvemos a lo que estabas haciendo:",
		"Whatever you pick up, you put it on in the inventory. Back to what you were doing:"},
	.levelUpDone = {
		"Hecho. Prueba ahora tu nueva habilidad una vez: pulsa el botón en el que la pusiste y escucha cómo suena. Cada "
		"vez que subas de nivel, {menu} abre tu ficha. Volvemos a lo que estabas haciendo:",
		"To use your new skill, choose an enemy with {enemy} and press the key you put it on. Back to what you were "
		"doing:"},
	.waypointMenu = {
		"El menú del punto de viaje. Con {dpad} arriba y abajo recorres las zonas del acto que tienen uno: las que dicen "
		"sin descubrir aún no las has tocado, y la que dice estás aquí es esta. Sobre una zona descubierta, {a} te lleva "
		"allí al momento; LT y RT cambian de acto. Por ahora solo tienes este; el siguiente está en {plains}, pasada la "
		"zona {moor}: tócalo y desde entonces irás de uno a otro en un instante. Cierra el menú con {b}.",
		"The waypoint menu. The up and down arrow keys go through the act's areas that have one. Undiscovered means you "
		"have not touched it yet, and you are here marks this one. {click} takes you to a discovered area, and {tabprev} "
		"and {tabnext} change the act. The next waypoint is in {plains}, past {moor}. {escape} closes the menu."},
	.routeStick = "{view} y {rs} hacia abajo",
	.routeButton = "{view} y {a}",
	.firstMessage = "Primer mensaje",
	.lastMessage = "Último mensaje",
	.den = "Cubil del Mal",
	.moor = "Landa de Sangre",
	.plains = "Llanuras Frías",
	.portalTome = "Tomo del portal de la ciudad",
	.identifyTome = "Tomo de identificación",
	.generalSkills = "Habilidades generales",
	.trade = "Comerciar",
	.offer = {
		"¿Quieres hacer el tutorial de D2R Access, que te enseña a usar el mod? Pulsa dos veces {a} (la X en "
		"PlayStation) para empezarlo, dos veces {b} (círculo) para no hacerlo ahora, o dos veces {y} (triángulo) para "
		"que no vuelva a preguntar. Hasta que respondas, el juego no recibe nada.",
		"Do you want the D2R Access tutorial, which teaches you how to use the mod? Press {enter} twice to start it, "
		"{escape} twice for not now, or {backspace} twice to never be asked again. Until you answer, the game takes no "
		"input."},
	.offerLater = {
		"Sin tutorial por ahora. Te lo volveré a preguntar en otra partida.",
		"Sin tutorial por ahora. Te lo volveré a preguntar en otra partida."},
	.offerNever = {
		"No volveré a preguntar. Para recuperar el tutorial, actívalo en la lista de ajustes, con {view} y {rb}.",
		"I will not ask again. To have the tutorial back, turn it on in the settings list, with {settings}."},
};
}
