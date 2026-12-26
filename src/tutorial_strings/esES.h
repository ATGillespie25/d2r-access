#pragma once
#include "tutorial_text.h"

// Spanish, Spain's and Mexico's (esES): the tutorial's words.
namespace D2RAccess::TutorialText::Tables {
inline constexpr Texts esES{
	.keyNames = {.shift = "Mayúsculas más {}", .control = "Control más {}", .alt = "Alt más {}", .tab = "Tabulador", .semicolon = "punto y coma", .apostrophe = "apóstrofo", .home = "Inicio", .end = "Fin", .pageUp = "Re Pág", .pageDown = "Av Pág", .escape = "Escape", .enter = "Intro", .backspace = "Retroceso"},
	.welcome = {
		"Tutorial de D2R Access. Te enseñaré a orientarte con el mod hasta completar la primera misión. Cada paso te "
		"pide algo; al hacerlo sonará un aviso de paso completado y llegará el siguiente. {view} y {rs} a la izquierda o "
		"a la derecha recorren estos mensajes; {view} y {up} vuelven al primero. En el mensaje más reciente, {view} y "
		"{rs} a la derecha dejan el paso y empiezan el siguiente. Puedes apagar el tutorial en la lista de ajustes, con "
		"{view} y {rb}.",
		"Tutorial de D2R Access. Cada lección enseña unas pocas teclas y espera a que las uses; entonces suena un aviso "
		"y llega la siguiente. {msgprev} y {msgnext} recorren estos mensajes hacia atrás y hacia delante, y {msgfirst} "
		"va al primero. En el mensaje más reciente, {msgnext} deja la lección y empieza la siguiente. {settings} abre la "
		"lista de ajustes, donde puedes apagar el tutorial."},
	.steps = {
		// Vitals
		{
			"Primer paso: tu estado. Pulsa {view} y {x} para oír tu vida y tu maná.",
			"Tu estado. {life} dice tu vida, y {mana} tu maná. Pulsa cualquiera de las dos."},
		// Radar
		{
			"El radar suena en cuatro direcciones cuando cambia lo que te rodea; hacia la parte de abajo de la pantalla, más "
			"grave. Ahora te reproduzco sus sonidos, cada uno después de su nombre y de lo que significa.",
			""},
		// Sounds
		{
			"[Además del radar, lo que|Lo que] hay cerca suena, más fuerte cuanto más cerca: personas, lugares y lo que hay "
			"en el suelo, los objetos con los sonidos que elegiste en la lista de ajustes. [Hasta ahora lo tenía callado "
			"para que oyeras el radar solo. |]Te reproduzco cada sonido después de su nombre.",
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
			"Elegir. {town} nombra a la persona más cercana del campamento, y después la dirección y la distancia en metros. "
			"La dirección es la flecha que te lleva hasta allí, o dos flechas a la vez. Pulsa {town} otra vez para la "
			"persona siguiente, y {townback} para volver a la anterior. Elegir nunca te mueve. Pulsa {town} hasta oír a "
			"Warriv."},
		// MeetWarriv
		{
			"Habla con Warriv. Las direcciones del escáner son las flechas del teclado: con {ls}, empuja un octavo de vuelta "
			"en sentido horario desde ellas, así que su arriba es arriba a la derecha. Está a pocos pasos: acércate con {ls} "
			"hacia donde dijo el escáner, pulsa {a} a su lado y escucha lo que tiene que decirte. Cuando termine, cierra el "
			"diálogo con {b}.",
			"Actuar. {act} camina hasta lo que elegiste y lo usa: habla, abre, recoge o golpea. Con Warriv elegido, pulsa "
			"{act}. Cuando termine, {escape} cierra el diálogo."},
		// Objects
		{
			"",
			"Objetos que usar. {object} nombra cofres, santuarios, puertas y tu alijo, el cofre que guarda tus objetos. "
			"{objectback} vuelve al anterior, y {objectnear} elige siempre el más cercano. Las demás teclas de elegir "
			"funcionan igual. {act} usa el objeto, y oyes qué ha pasado: usado, por ejemplo, o rechazado si el juego no lo "
			"hizo. Pulsa ahora {object}."},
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
			"Ahora Akara, la sanadora del campamento: tiene la primera misión. Pulsa {town} hasta oírla, y luego {act}. "
			"Recorres todo el camino, por lejos que esté, y si no puedes llegar, oyes por qué. {stop} o cualquier flecha te "
			"detiene. Cuando termine, {escape} cierra el diálogo."},
		// LeaveTown
		{
			"Fuera del campamento hay monstruos, y cada clase tiene su propio sonido. Antes de salir, te los reproduzco, "
			"cada uno después de su nombre.",
			"Fuera del campamento hay monstruos, y cada clase tiene su propio sonido. Antes de salir, te los reproduzco, "
			"cada uno después de su nombre."},
		// Surroundings
		{
			"Estás en la zona {moor}. Al aire libre, dos consultas te sitúan: {view} y {b} dan un resumen del terreno, y "
			"{view} y {rs} hacia arriba, la descripción del área. Prueba el resumen.",
			""},
		// Explore
		{
			"",
			"Estás aquí: {moor}. {explore} elige el terreno sin explorar más cercano, y {act} camina hasta él. Repite las "
			"dos para orientarte en un lugar nuevo. Pulsa {explore}, y luego {act}."},
		// Fight
		{
			"Aquí hay monstruos: suenan como los oíste en el campamento, y el escáner los lista en su propia categoría. "
			"Ataca con {a}; tus otras habilidades van en los botones que les diste. El doble pitido de la mira dice que tu "
			"ataque apunta a un monstruo: ataca cuando lo oigas, y si calla, gira hacia donde el escáner dice que está el "
			"monstruo hasta que pite, para no gastar ningún ataque en una pared o un barril. Si la vida baja, bebe una "
			"poción con {dpad}. Lo que suelten también suena: acércate y pulsa {a} para recogerlo; el oro se recoge al pasar "
			"por encima. Mata algún monstruo.",
			"Combatir. {enemy} nombra al enemigo siguiente en pantalla, y {enemynear} elige siempre el más cercano. {act} se "
			"acerca a él y golpea una vez; púlsala de nuevo para cada golpe. Cuando tengas poca vida, las teclas del "
			"{potion1} al {potion4} beben las pociones del cinturón. Si aquí no hay enemigos, sigue explorando con {explore} "
			"y {act}. Mata algún monstruo."},
		// Loot
		{
			"",
			"Botín. {loot} nombra lo que hay en el suelo, primero lo más cercano, y {act} lo recoge. El oro se recoge al "
			"pasar por encima. Pulsa ahora {loot}; si no hay nada en el suelo, te lo dice."},
		// AssignSkill
		{
			"",
			"Habilidades. Ocho teclas las lanzan: {skills}. Primero pon una habilidad en una tecla, sin monstruos cerca. "
			"{rightskills} abre la lista de la mano derecha, y {leftskills} la de la izquierda. Las flechas la recorren. "
			"{assign1} pone la habilidad en la que estás en {skill1}, y las demás teclas de habilidad funcionan igual. "
			"{escape} cierra la lista."},
		// CastSkill
		{
			"",
			"Lanzar. Elige un enemigo con {enemy}, y luego pulsa la tecla de tu habilidad. Se lanza contra el enemigo, y "
			"antes te acercas si hace falta. Con Mayúsculas la lanzas desde donde estás: {still1} para la habilidad de "
			"{skill1}. Lanza ahora una habilidad."},
		// Steer
		{
			"",
			"Distancia. Mantén {toward} para caminar hasta tu objetivo. Te paras a su lado, y {act} hace el resto. Mantén "
			"{away} para alejarte de los enemigos que te rodean. Suelta la tecla para parar. {where} dice dónde está ahora "
			"tu objetivo. Mantén {toward} o {away} un momento."},
		// FindDen
		{
			"Busca {den}. El mapa se genera de nuevo en cada partida, así que su entrada puede estar cerca o lejos. [Guíate "
			"por los sonidos del radar, o por los tonos de las paredes si los tienes activados: los pasajes y el suelo sin "
			"explorar llevan a terreno nuevo, y el radar avisa cuando registra una salida nueva, que el escáner lista "
			"después entre sus salidas. Busca ahí {den}|Busca {den} entre las salidas del escáner]: en cuanto aparezca, la "
			"ruta y la baliza te llevan a su entrada. Si te pierdes, la categoría zona sin explorar del escáner te dice "
			"adónde ir.",
			"Encuentra {den}. Explora con {explore} y {act}, y pulsa {exit} de vez en cuando para oír las salidas que has "
			"encontrado. Cuando nombre {den}, {act} te lleva dentro. El mapa es nuevo en cada partida, así que puede estar "
			"cerca o lejos. {questlog} abre el registro de misiones."},
		// DenRooms
		{
			"Estás en {den}. En cuevas y mazmorras el mod conoce las salas: {view} y {y} dicen las salidas de la sala donde "
			"estás. Pruébalo ahora.",
			""},
		// ClearDen
		{
			"Al entrar en cada sala oirás si le quedan partes sin explorar. Mata a todos los monstruos de {den}; el juego "
			"dice cuántos quedan. La categoría zona sin explorar del escáner te ayuda a no dejarte ninguno.",
			"Estás aquí: {den}. Mata a todos sus monstruos. {enemy} encuentra los que están en pantalla, y {explore} con "
			"{act} te lleva a los demás. El juego dice cuántos quedan."},
		// ReturnToTown
		{
			"Ya no quedan monstruos en {den}. Vuelve al campamento: abre el inventario, usa el pergamino de portal y entra "
			"en el portal con {a}. También puedes volver andando con la ruta y la baliza.",
			"Ya no quedan monstruos en {den}. Vuelve al campamento. {inventory} abre tu inventario; en el pergamino de "
			"portal, pulsa {rightclick}, y luego cierra el inventario con {escape}. Pulsa {exit} hasta oír el portal, y "
			"luego {act}. Sin pergamino, vuelve andando por el mismo camino, salida a salida."},
		// Reward
		{
			"Habla con Akara para recibir tu recompensa, un punto de habilidad: a su lado, pulsa {a}.",
			"Akara tiene tu recompensa, un punto de habilidad. Pulsa {town} hasta oírla, y luego {act}."},
		// Shop
		{
			"Akara también vende tomos, que te ahorran sitio en el inventario. En su menú, elige {trade} con {dpad} y pulsa "
			"{a}; si lo has cerrado, habla con ella otra vez. Dentro te explico cómo comprar.",
			"Akara también vende tomos, que te ahorran sitio en el inventario. En su menú, ve a {trade} con las flechas y "
			"pulsa {click}. Si has cerrado el menú, habla con ella otra vez con {act}. Dentro te digo cómo comprar."},
		// SpendSkill
		{
			"Ahora gasta tu punto de habilidad: abre el árbol de habilidades con {menu}. LT y RT cambian de rama, {dpad} "
			"recorre sus habilidades y, manteniendo {a}, gastas el punto en la que estés. Cuando acabes, ciérralo con {b}.",
			"Gasta tu punto de habilidad. {skilltree} abre el árbol de habilidades. {tabprev} y {tabnext} cambian de rama, "
			"las flechas recorren sus habilidades, y {click} gasta el punto en la que estás. {escape} cierra el árbol."},
		// Waypoint
		{
			"Una cosa más que el juego no te cuenta: los puntos de viaje guardan tu camino. Cada vez que vuelves a jugar "
			"empiezas en el campamento, y a una zona lejana se llega por su punto de viaje, que solo es tuyo cuando lo has "
			"tocado. El campamento tiene el suyo: búscalo en la categoría de puntos de viaje del escáner, pide la ruta, "
			"sigue la baliza y pulsa {a} a su lado para abrir su menú.",
			"Puntos de viaje. Cada partida empieza en el campamento, y un punto de viaje que has tocado te lleva de vuelta a "
			"su zona. {exit} también los nombra. Pulsa {exit} hasta oír el punto de viaje del campamento, y luego {act} para "
			"abrir su menú."},
		// Finished
		{
			"Tutorial completado. [Ya sabes orientarte: escáner, ruta, baliza y radar. |]En la mayoría de los menús, {rs} "
			"hacia abajo te dice qué hacen allí los botones: pruébalo en cada menú nuevo para ti, como el alijo. En la lista "
			"de ajustes, con {view} y {rb}, eliges qué dice y qué suena el mod. Desde aquí, el juego es tuyo.",
			"Tutorial completado. {settings} abre la lista de ajustes, donde eliges qué dice y qué suena el mod; su glosario "
			"de sonidos reproduce cada sonido después de su nombre. {run} cambia entre correr y caminar, para {act} y las "
			"flechas. Con amigos en la partida, {player} los nombra, y {act} camina hasta el que elegiste."}},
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
	.enemyCues = {"Monstruo: los más cercanos gruñen, más fuerte cuanto más cerca",
		"Monstruo que ataca de lejos, como un arquero",
		"Chamán que devuelve la vida a los monstruos muertos: mátalo primero",
		"Élite: un campeón, un monstruo único o un jefe",
		"A tu alcance: un monstruo ha entrado en el alcance de tu ataque",
		"Mira: tu ataque apunta a un monstruo que ves"},
	.leaveTask = {
		"Ahora sal del campamento tú solo, con lo aprendido: entre las salidas del escáner, busca {moor}, pide la ruta, "
		"sigue la baliza y cruza la salida.",
		"Ahora la salida. {exit} nombra cada salida por el lugar al que lleva. Pulsa {exit} hasta oír {moor}, y luego "
		"{act}."},
	.auditionAgain = {
		"Van uno tras otro; no tienes que pulsar nada. Para oír un sonido otra vez, pulsa {view} y {rs} a la izquierda: "
		"el siguiente espera entonces hasta {view} y {rs} a la derecha. Más tarde, al recorrer estos mensajes hacia "
		"atrás, cada sonido vuelve a sonar.",
		"Van uno tras otro. {msgprev} repite el último y espera, y {msgnext} continúa."},
	.auditionWait = {
		"Después de cada sonido, {view} y {rs} a la izquierda lo repiten, y {view} y {rs} a la derecha pasan al "
		"siguiente. Más tarde, al recorrer estos mensajes hacia atrás, cada sonido vuelve a sonar.",
		"Después de cada sonido, {msgprev} lo repite, y {msgnext} pasa al siguiente."},
	.portalButton = {
		"Más rápido: {portal} abre un portal al momento, sin pasar por el inventario, mientras lleves un pergamino o un "
		"tomo de portal.",
		""},
	.gold = {
		"Has recogido oro; se recoge al pasar por encima. Al morir pierdes parte del oro que llevas encima, pero el del "
		"alijo está a salvo. De vuelta en el campamento, abre el alijo y deposita el que no necesites.",
		"Has recogido oro. Al morir pierdes parte del oro que llevas encima, pero el del alijo está a salvo. De vuelta "
		"en el campamento, abre el alijo con {object} y {act}, y deposita el que no necesites."},
	.shop = {
		"Una tienda. Lo que vende está a un lado, en pestañas que cambias con LT y RT, y tu inventario al otro. Con "
		"{dpad} vas de casilla en casilla, y {rs} arriba lee la descripción del objeto. Busca un {portaltome} y un "
		"{idtome}, que vende Akara; sobre uno, pulsa {a} y confirma para comprarlo, si te llega el oro. Cada tomo guarda "
		"hasta 20 pergaminos en un hueco de una columna de ancho y dos filas de alto, y los pergaminos de su clase que "
		"compres después van dentro; los sueltos ocupan una casilla cada uno y enseguida llenan el inventario. Un "
		"pergamino de identificación muestra qué es un objeto sin identificar: úsalo y elige el objeto. Cierra la tienda "
		"con {b}. Aunque no compres nada, el tutorial sigue; los tomos pueden esperar.",
		"Una tienda. Lo que vende está a un lado, en pestañas que cambian {tabprev} y {tabnext}, y tu inventario al "
		"otro. Las flechas van de casilla en casilla, y {describe} lee la descripción de un objeto. Busca un {portaltome} "
		"y un {idtome}, que vende Akara; {rightclick} compra aquel en el que estás, si te llega el oro. Un tomo guarda "
		"20 pergaminos en dos casillas, y los sueltos ocupan una casilla cada uno. {escape} cierra la tienda. No tienes "
		"que comprar nada: el tutorial sigue."},
	.levelUp = {
		"Has subido de nivel: tienes puntos de atributo y un punto de habilidad para gastar. Pulsa {menu}: se abre tu "
		"ficha o tu árbol de habilidades, y te guío dentro.",
		"Has subido de nivel: tienes puntos de atributo y un punto de habilidad para gastar. {character} abre tu ficha, "
		"y {skilltree} el árbol de habilidades. Te guío dentro."},
	.levelUpSheet = {
		"Tu ficha. Estás en el más de Fuerza: con {dpad} arriba y abajo pasas por los cuatro atributos, y manteniendo {a} "
		"gastas un punto en el que estés; manteniendo {x}, cinco de golpe. Con {rs} arriba y abajo lees tus estadísticas "
		"línea a línea, y a la derecha, los puntos que te quedan.",
		"Tu ficha. Las flechas van al más de cada atributo, y {click} gasta un punto en él. {describe} lee la "
		"descripción de la línea en la que estás."},
	.levelUpSwitch = {
		"Ya has repartido los atributos. Ahora tu punto de habilidad: pulsa {rb} hasta llegar al árbol de habilidades; "
		"cada menú dice su nombre.",
		"Ya has repartido los atributos. Ahora tu punto de habilidad: {skilltree} abre el árbol de habilidades."},
	.levelUpTree = {
		"El árbol de habilidades. LT y RT cambian de rama, {dpad} recorre sus habilidades y {rs} arriba lee la que "
		"tienes. Manteniendo {a} gastas el punto en ella, y {rs} a la derecha dice los puntos que te quedan. Cuando "
		"acabes, ciérralo con {b}.",
		"El árbol de habilidades. {tabprev} y {tabnext} cambian de rama, y las flechas recorren sus habilidades. "
		"{describe} lee la habilidad en la que estás, y {click} gasta el punto en ella. {pointsleft} dice los puntos que "
		"te quedan. {escape} cierra el árbol."},
	.levelUpTreeLater = {
		"Aún te queda el punto de habilidad. Pulsa {menu}: con los atributos repartidos, abre el árbol de habilidades.",
		"Aún te queda el punto de habilidad. {skilltree} abre el árbol de habilidades."},
	.levelUpToSheet = {
		"Ya has gastado el punto de habilidad. Te quedan puntos de atributo: pulsa {lb} hasta llegar a tu ficha; cada "
		"menú dice su nombre.",
		"Ya has gastado el punto de habilidad. Te quedan puntos de atributo: {character} abre tu ficha."},
	.levelUpSheetLater = {
		"Aún te quedan puntos de atributo. Pulsa {menu} y ve con {lb} o {rb} hasta tu ficha; cada menú dice su nombre.",
		"Aún te quedan puntos de atributo. {character} abre tu ficha."},
	.levelUpBind = {
		"Para usar una habilidad, ponla en un botón: en el árbol de habilidades, sobre ella, pulsa {x} y después el "
		"botón en el que la quieras. La lectura de cada habilidad dice en qué botón está. Las habilidades pasivas, como "
		"las maestrías, actúan solas: no necesitan botón ni pueden tenerlo. Con LT y RT, pasadas las ramas de tu clase, "
		"la página {general} tiene lo que tiene todo personaje, como el portal y la identificación; los pones en botones "
		"del mismo modo.",
		"Para usar una habilidad, cierra el árbol y ponla en una tecla: {skills}. {rightskills} abre las habilidades de "
		"la mano derecha, y {leftskills} las de la izquierda. {assign1} pone la habilidad en la que estás en {skill1}, y "
		"las demás teclas de habilidad funcionan igual. Las habilidades pasivas, como las maestrías, actúan solas y no "
		"están en las listas."},
	.kit = {
		"Has recogido algo que te puedes poner. Pulsa {menu} para abrir los menús; se abren en tu inventario, y te guío "
		"dentro.",
		"Has recogido algo que te puedes poner. {inventory} abre tu inventario. Te guío dentro."},
	.kitOpen = {
		"Tu inventario. Con {dpad} vas de casilla en casilla, por tu mochila y por lo que llevas puesto, y el mod dice "
		"qué hay en cada una. En un objeto, {rs} arriba lee su descripción, y {rs} abajo, los botones que puedes usar "
		"con él, entre ellos el de equiparlo. Un objeto que dice sin identificar no se puede equipar hasta "
		"identificarlo, con un pergamino de identificación, que vende Akara.",
		"Tu inventario. Las flechas van de casilla en casilla, por tu mochila y por lo que llevas puesto. {describe} lee "
		"la descripción de un objeto, y {equip} lo equipa. Un objeto sin identificar no se puede equipar hasta "
		"identificarlo, con un pergamino de identificación, que vende Akara."},
	.kitWorn = {
		"Ya lo llevas puesto. Cierra el inventario con {b} cuando acabes.",
		"Ya lo llevas puesto. {escape} cierra el inventario."},
	.kitDone = {
		"Hecho. Lo que recojas, en el inventario te lo pones. Volvemos a lo que estabas haciendo:",
		"Lo que recojas, en el inventario te lo pones. Volvemos a lo que estabas haciendo:"},
	.levelUpDone = {
		"Hecho. Prueba ahora tu nueva habilidad una vez: pulsa el botón en el que la pusiste y escucha cómo suena. Cada "
		"vez que subas de nivel, {menu} abre tu ficha. Volvemos a lo que estabas haciendo:",
		"Para usar tu nueva habilidad, elige un enemigo con {enemy} y pulsa la tecla en la que la pusiste. Volvemos a lo "
		"que estabas haciendo:"},
	.waypointMenu = {
		"El menú del punto de viaje. Con {dpad} arriba y abajo recorres las zonas del acto que tienen uno: las que dicen "
		"sin descubrir aún no las has tocado, y la que dice estás aquí es esta. Sobre una zona descubierta, {a} te lleva "
		"allí al momento; LT y RT cambian de acto. Por ahora solo tienes este; el siguiente está en {plains}, pasada la "
		"zona {moor}: tócalo y desde entonces irás de uno a otro en un instante. Cierra el menú con {b}.",
		"El menú del punto de viaje. Las flechas arriba y abajo recorren las zonas del acto que tienen uno. Sin "
		"descubrir significa que aún no lo has tocado, y estás aquí señala este. {click} te lleva a una zona "
		"descubierta, y {tabprev} y {tabnext} cambian de acto. El punto de viaje siguiente está en {plains}, pasada la "
		"zona {moor}. {escape} cierra el menú."},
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
		"¿Quieres hacer el tutorial de D2R Access, que te enseña a usar el mod? Pulsa dos veces {enter} para empezarlo, "
		"dos veces {escape} para no hacerlo ahora, o dos veces {backspace} para que no vuelva a preguntar. Hasta que "
		"respondas, el juego no recibe nada."},
	.offerLater = {
		"Sin tutorial por ahora. Te lo volveré a preguntar en otra partida.",
		"Sin tutorial por ahora. Te lo volveré a preguntar en otra partida."},
	.offerNever = {
		"No volveré a preguntar. Para recuperar el tutorial, actívalo en la lista de ajustes, con {view} y {rb}.",
		"No volveré a preguntar. Para recuperar el tutorial, actívalo en la lista de ajustes, con {settings}."},
};
}
