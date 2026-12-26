#pragma once
#include "tutorial_text.h"

// Italian (itIT): the tutorial's words.
namespace D2RAccess::TutorialText::Tables {
inline constexpr Texts itIT{
	.keyNames = {.shift = "Shift plus {}", .control = "Control plus {}", .alt = "Alt plus {}", .tab = "Tab", .semicolon = "semicolon", .apostrophe = "apostrophe", .home = "Home", .end = "End", .pageUp = "Page Up", .pageDown = "Page Down", .escape = "Escape", .enter = "Enter", .backspace = "Backspace"},
	.welcome = {
		"Tutorial di D2R Access. Ti mostrerò come orientarti con la mod fino al completamento della prima missione. Ogni "
		"passo ti chiede di fare qualcosa; quando lo fai, si sente il suono di passo completato e arriva il successivo. "
		"{view} e {rs} a sinistra o a destra scorrono questi messaggi; {view} e {up} tornano al primo. Puoi disattivare "
		"il tutorial nell'elenco delle impostazioni, con {view} e {rb}.",
		"D2R Access tutorial. Each lesson teaches a few keys and waits until you use them; then a sound plays and the "
		"next one comes. {msgprev} and {msgnext} go back and forth through these messages, and {msgfirst} goes to the "
		"first. On the newest message, {msgnext} leaves the lesson and starts the next one. {settings} opens the "
		"settings list, where you can turn the tutorial off."},
	.steps = {
		// Vitals
		{
			"Primo passo: il tuo stato. Premi {view} e {x} per sentire la tua vita e il tuo mana.",
			"Your state. {life} says your life, and {mana} your mana. Press either one."},
		// Radar
		{
			"Il radar suona in quattro direzioni mentre cambia ciò che ti circonda; verso il basso dello schermo suona più "
			"grave. Ora riprodurrò i suoi suoni, ciascuno dopo il suo nome e il suo significato.",
			""},
		// Sounds
		{
			"[Oltre al radar, le cose|Le cose] vicine suonano dal punto in cui si trovano, più forte quanto più sono vicine: "
			"persone, luoghi e ciò che c'è a terra, gli oggetti con i suoni che hai scelto nell'elenco delle impostazioni. "
			"[Finora le ho tenute basse perché potessi sentire il radar da solo. |]Riprodurrò ciascuna dopo il suo nome.",
			""},
		// Scanner
		{
			"Lo scanner. Elenca ciò che c'è sulla mappa per categoria: uscite, PNG, waypoint e altro, dal più vicino, con "
			"distanza e direzione. Con {rs}, su e giù cambiano la categoria, e sinistra e destra la scorrono. Trova Warriv "
			"nella categoria dei PNG: è il più vicino a te.",
			""},
		// Choose
		{
			"",
			"Choosing. {town} names the nearest person in the camp, then the direction and the distance in yards. The "
			"direction is the arrow key that walks there, or two arrow keys held together. Press {town} again for the next "
			"person, and {townback} to go back one. Choosing never moves you. Press {town} until you hear Warriv."},
		// MeetWarriv
		{
			"Parla con Warriv. Le direzioni dello scanner sono le frecce della tastiera: con {ls}, spingi un ottavo di giro "
			"più avanti in senso orario, quindi il suo su è in alto a destra. È a pochi passi: avvicinati con {ls} nel modo "
			"indicato dallo scanner, premi {a} accanto a lui e ascolta ciò che ha da dirti. Quando ha finito, chiudi il "
			"dialogo con {b}.",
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
			"Ora Akara, la guaritrice del campo: ha la prima missione. È più lontana; trovala nella categoria dei PNG dello "
			"scanner.",
			""},
		// Route
		{
			"Il percorso. Ti dice la strada verso ciò che lo scanner ha nominato, con direzioni e distanze, come la "
			"pianificheresti sulla minimappa; non cammina al posto tuo. Con Akara nominata, premi {route}.",
			""},
		// Beacon
		{
			"La guida. Emette segnali verso ciò che lo scanner ha nominato e ti accompagna lungo la strada, ma sei tu a "
			"camminare. Premi {view} e {lb} per seguire Akara, e cammina verso i segnali finché non la raggiungi; un'altra "
			"pressione la lascia andare.",
			""},
		// Talk
		{
			"Parla con Akara: accanto a lei, premi {a}. Ha una missione per te. Quando ha finito, chiudi il dialogo con {b}.",
			"Now Akara, the camp's healer: she has the first quest. Press {town} until you hear her, then {act}. You walk "
			"the whole way, however far, and if you cannot get there, you hear why. {stop} or any arrow key stops you. When "
			"she has finished, {escape} closes the dialogue."},
		// LeaveTown
		{
			"Fuori dal campo ci sono dei mostri, e ogni tipo suona a modo suo dal punto in cui si trova. Prima che tu parta, "
			"li riprodurrò, ciascuno dopo il suo nome.",
			"Outside the camp there are monsters, and each kind has its own sound. Before you go, I will play them, each "
			"after its name."},
		// Surroundings
		{
			"Sei in {moor}. All'aperto due domande ti collocano: {view} e {b} danno una panoramica del terreno, e {view} e "
			"{rs} in su la descrizione dell'area. Prova la panoramica.",
			""},
		// Explore
		{
			"",
			"You are in {moor}. {explore} chooses the nearest ground you have not explored, and {act} walks there. Repeat "
			"the two to find your way in a new place. Press {explore}, then {act}."},
		// Fight
		{
			"Qui ci sono dei mostri: suonano come li hai sentiti al campo, e lo scanner li elenca in una categoria a parte. "
			"Attacca con {a}; le tue altre abilità sono sui pulsanti che hai assegnato loro. Il doppio segnale di mira dice "
			"che il tuo attacco è puntato su un mostro: attacca quando lo senti, e se tace, girati verso il ringhio finché "
			"non suona, così non sprechi nessun attacco su un muro o un barile. Se la tua vita cala, bevi una pozione con "
			"{dpad}. Ciò che lasciano cadere suona dal punto in cui si trova: avvicinati e premi {a} per raccoglierlo; l'oro "
			"si raccoglie passandoci sopra. Uccidi un mostro.",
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
			"Trova {den}. La mappa viene rifatta a ogni partita, quindi il suo ingresso può essere vicino o lontano. [Segui "
			"i suoni del radar, o i toni dei muri se li hai attivi: i passaggi inesplorati e il pavimento inesplorato "
			"portano a terreno nuovo, e il radar ti avvisa quando registra una nuova uscita, che lo scanner poi elenca tra "
			"le sue uscite. Cerca lì {den}|Cerca {den} tra le uscite dello scanner]: una volta in elenco, il percorso e la "
			"guida ti portano al suo ingresso. Se ti perdi, la categoria area inesplorata dello scanner ti mostra dove "
			"andare.",
			"Find {den}. Explore with {explore} and {act}, and press {exit} now and then to hear the ways out you have "
			"found. When it names {den}, {act} takes you in. The map is new in every game, so it may be near or far. "
			"{questlog} opens the quest log."},
		// DenRooms
		{
			"Sei in {den}. Nelle caverne e nei sotterranei la mod conosce le stanze: {view} e {y} dicono le vie d'uscita "
			"della stanza in cui ti trovi. Provalo ora.",
			""},
		// ClearDen
		{
			"Entrando in ogni stanza sentirai se parti di essa sono ancora inesplorate. Uccidi tutti i mostri in {den}; il "
			"gioco dice quanti ne restano. La categoria area inesplorata dello scanner ti aiuta a non perderne nessuno.",
			"You are in {den}. Kill every monster in it. {enemy} finds those on screen, and {explore} with {act} takes you "
			"to the rest. The game says how many are left."},
		// ReturnToTown
		{
			"Non ci sono più mostri in {den}. Torna al campo: apri l'inventario, usa la pergamena del Portale Cittadino ed "
			"entra nel portale con {a}. Puoi anche tornare a piedi con il percorso e la guida.",
			"{den} is clear. Go back to the camp. {inventory} opens your inventory; on the town portal scroll, press "
			"{rightclick}, then close the inventory with {escape}. Press {exit} until you hear the portal, then {act}. "
			"Without a scroll, walk back the same way, exit by exit."},
		// Reward
		{
			"Parla con Akara per la tua ricompensa, un punto abilità: accanto a lei, premi {a}.",
			"Akara has your reward, a skill point. Press {town} until you hear her, then {act}."},
		// Shop
		{
			"Akara vende anche libri, che fanno risparmiare spazio nell'inventario. Nel suo menu, scegli {trade} con {dpad} "
			"e premi {a}; se l'hai chiuso, parlale di nuovo. Dentro ti spiego come comprare.",
			"Akara also sells tomes, which save room in your inventory. In her menu, go to {trade} with the arrow keys and "
			"press {click}. If you closed the menu, talk to her again with {act}. Inside, I will tell you how to buy."},
		// SpendSkill
		{
			"Ora spendi il tuo punto abilità: apri l'albero delle abilità con {menu}. LT e RT cambiano ramo, {dpad} scorre "
			"le sue abilità, e tenere premuto {a} spende il punto su quella in cui ti trovi. Quando hai finito, chiudilo con "
			"{b}.",
			"Spend your skill point. {skilltree} opens the skill tree. {tabprev} and {tabnext} change the branch, the arrow "
			"keys go through its skills, and {click} spends the point on the one you are on. {escape} closes the tree."},
		// Waypoint
		{
			"Un'ultima cosa che il gioco non ti dice: i waypoint custodiscono la tua strada. Ogni volta che torni a giocare "
			"cominci al campo, e un'area lontana si raggiunge attraverso il suo waypoint, che è tuo solo dopo averlo "
			"toccato. Il campo ha il suo: trovalo nella categoria waypoint dello scanner, chiedi il percorso, segui la guida "
			"e premi {a} accanto ad esso per aprirne il menu.",
			"Waypoints. Every game starts in the camp, and a waypoint you have touched takes you back to its area. {exit} "
			"names them too. Press {exit} until you hear the camp's waypoint, then {act} to open its menu."},
		// Finished
		{
			"Tutorial completato. [Sai come orientarti: scanner, percorso, guida e radar. |]Nella maggior parte dei menu, "
			"{rs} in giù dice cosa fanno lì i pulsanti: provalo in ogni menu nuovo per te, come lo scrigno personale. "
			"Nell'elenco delle impostazioni, con {view} e {rb}, scegli cosa dice e riproduce la mod. Da qui in poi il gioco "
			"è tuo.",
			"Tutorial complete. {settings} opens the settings list, where you choose what the mod says and plays; its sound "
			"glossary plays each sound after its name. {run} switches between running and walking, for {act} and the arrow "
			"keys. With friends in the game, {player} names them, and {act} walks to the one you chose."}},
	.radarTask = {
		"Ora cammina con {ls} finché non senti un muro.",
		""},
	.cues = {"Passaggio: un'apertura che porta a un'altra stanza o a un'uscita",
		"Passaggio inesplorato: il passaggio con due beep alla fine; porta a terreno che non hai ancora visto",
		"Pavimento libero: puoi camminare in quella direzione; più avanti può esserci di tutto, anche un passaggio",
		"Pavimento inesplorato: il pavimento con i due beep; in quella direzione c'è terreno che non hai ancora visto",
		"Muro: ti blocca la strada",
		"Porta: si apre per lasciarti passare",
		"Piccolo ostacolo: qualcosa di piccolo sulla tua strada che puoi aggirare"},
	.worldCues = {"PNG, qualcuno con cui parlare",
		"PNG con punto esclamativo: ha qualcosa per te",
		"Scrigno personale, il forziere dove tieni i tuoi oggetti",
		"Scale, ingresso o portale",
		"Bordo dell'area, la via verso un'altra area",
		"Area inesplorata",
		"Oro a terra",
		"Una pozione a terra",
		"Un oggetto a terra che puoi indossare, come un'arma"},
	.worldTask = {
		"Ora suoneranno quelli intorno a te. Se non sai cos'è un suono, lo scanner ti dice cosa c'è lì, e ogni suono può "
		"essere disattivato nell'elenco delle impostazioni.",
		""},
	.enemyCues = {"Monster: the nearest ones growl, louder the closer they are",
		"Mostro che attacca da lontano, come un arciere",
		"Sciamano che riporta in vita i mostri morti: uccidilo per primo",
		"Élite: un campione, un mostro unico o un boss",
		"A portata: un mostro è entrato nella portata del tuo attacco",
		"Mira: il tuo attacco è puntato su un mostro che vedi"},
	.leaveTask = {
		"Ora lascia il campo da solo, con ciò che hai imparato: tra le uscite dello scanner, trova {moor}, chiedi il "
		"percorso, segui la guida e attraversa l'uscita.",
		"Now the way out. {exit} names each exit by where it leads. Press {exit} until you hear {moor}, then {act}."},
	.auditionAgain = {
		"Arrivano uno dopo l'altro; non devi premere nulla. Per sentire di nuovo un suono, premi {view} e {rs} a "
		"sinistra: il successivo aspetta allora fino a {view} e {rs} a destra. Più tardi, tornando indietro tra questi "
		"messaggi, ogni suono viene riprodotto di nuovo.",
		"They play one after another. {msgprev} plays the last one again and waits, and {msgnext} goes on."},
	.auditionWait = {
		"Dopo ogni suono, {view} e {rs} a sinistra lo riproducono di nuovo, e {view} e {rs} a destra passano al "
		"successivo. Più tardi, tornando indietro tra questi messaggi, ogni suono viene riprodotto di nuovo.",
		"After each sound, {msgprev} plays it again, and {msgnext} goes on to the next."},
	.portalButton = {
		"Più veloce: {portal} apre subito un Portale Cittadino, senza passare dall'inventario, finché porti con te una "
		"pergamena o un tomo del Portale Cittadino.",
		""},
	.gold = {
		"Hai raccolto dell'oro; si raccoglie passandoci sopra. Quando muori, perdi parte dell'oro che porti con te, ma "
		"l'oro nello scrigno è al sicuro. Di ritorno al campo, apri lo scrigno personale e deposita ciò che non ti serve.",
		"You picked up gold. When you die, you lose part of the gold you carry, but gold in the stash is safe. Back in "
		"the camp, open the stash with {object} and {act}, and deposit what you do not need."},
	.shop = {
		"Un negozio. Ciò che vende è da un lato, in schede che LT e RT cambiano, e il tuo inventario dall'altro. {dpad} "
		"va da casella a casella, e {rs} in su legge la descrizione dell'oggetto. Cerca un {portaltome} e un {idtome}, "
		"che vende Akara; su uno dei due premi {a} e conferma per comprarlo, se hai l'oro. Ciascuno contiene fino a 20 "
		"pergamene in uno spazio largo una colonna e alto due righe, e le pergamene del suo tipo che compri dopo ci "
		"finiscono dentro; le pergamene sciolte occupano una casella ciascuna e riempiono presto l'inventario. Una "
		"pergamena dell'Identificazione mostra cos'è un oggetto non identificato: usala, poi scegli l'oggetto. Chiudi il "
		"negozio con {b}. Anche se non compri nulla, il tutorial va avanti; i tomi possono aspettare.",
		"A shop. Its goods are on one side, in tabs that {tabprev} and {tabnext} change, and your inventory is on the "
		"other. The arrow keys go from cell to cell, and {describe} reads an item's description. Look for a {portaltome} "
		"and a {idtome}, which Akara sells; {rightclick} buys the one you are on, if you have the gold. A tome holds 20 "
		"scrolls in two cells, while loose scrolls take a cell each. {escape} closes the shop. You need not buy "
		"anything: the tutorial goes on."},
	.levelUp = {
		"Hai raggiunto un nuovo livello: hai punti caratteristica e un punto abilità da spendere. Premi {menu}: si apre "
		"la schermata del personaggio o l'albero delle abilità, e ti guiderò al suo interno.",
		"You have gone up a level: you have attribute points and a skill point to spend. {character} opens your "
		"character screen, and {skilltree} the skill tree. I will guide you inside."},
	.levelUpSheet = {
		"La schermata del personaggio. Sei sul più della Forza: {dpad} su e giù scorrono le quattro caratteristiche, e "
		"tenere premuto {a} spende un punto su quella in cui ti trovi; tenere premuto {x} ne spende cinque in una volta. "
		"{rs} su e giù leggono le tue statistiche riga per riga, e a destra dice i punti che ti restano.",
		"Your character screen. The arrow keys go to each attribute's plus, and {click} spends a point on it. {describe} "
		"reads the description of the line you are on."},
	.levelUpSwitch = {
		"I tuoi punti caratteristica sono spesi. Ora il tuo punto abilità: premi {rb} finché non arrivi all'albero delle "
		"abilità; ogni menu dice il suo nome.",
		"Your attribute points are spent. Now your skill point: {skilltree} opens the skill tree."},
	.levelUpTree = {
		"L'albero delle abilità. LT e RT cambiano ramo, {dpad} scorre le sue abilità, e {rs} in su legge quella in cui "
		"ti trovi. Tenere premuto {a} vi spende il punto, e {rs} a destra dice i punti che ti restano. Quando hai "
		"finito, chiudilo con {b}.",
		"The skill tree. {tabprev} and {tabnext} change the branch, and the arrow keys go through its skills. {describe} "
		"reads the one you are on, and {click} spends the point on it. {pointsleft} says the points you have left. "
		"{escape} closes the tree."},
	.levelUpTreeLater = {
		"Hai ancora il tuo punto abilità. Premi {menu}: con le caratteristiche spese, apre l'albero delle abilità.",
		"You still have your skill point. {skilltree} opens the skill tree."},
	.levelUpToSheet = {
		"Il tuo punto abilità è speso. Ti restano punti caratteristica: premi {lb} finché non arrivi alla schermata del "
		"personaggio; ogni menu dice il suo nome.",
		"Your skill point is spent. Attribute points are left: {character} opens your character screen."},
	.levelUpSheetLater = {
		"Hai ancora punti caratteristica. Premi {menu} e vai con {lb} o {rb} alla schermata del personaggio; ogni menu "
		"dice il suo nome.",
		"You still have attribute points. {character} opens your character screen."},
	.levelUpBind = {
		"Per usare un'abilità, mettila su un pulsante: nell'albero delle abilità, sull'abilità, premi {x} e poi il "
		"pulsante che vuoi. La lettura di ogni abilità dice su quale pulsante si trova. Le abilità passive, come le "
		"maestrie, funzionano da sole: non hanno bisogno di un pulsante e non possono averne uno. Con LT e RT, dopo i "
		"rami della tua classe, la pagina {general} contiene ciò che ha ogni personaggio, come Portale Cittadino e "
		"Identificazione; li metti sui pulsanti allo stesso modo.",
		"To use a skill, close the tree and put it on a key: {skills}. {rightskills} opens the skills of your right "
		"hand, and {leftskills} those of your left. {assign1} puts the skill you are on under {skill1}, and the other "
		"skill keys work the same way. Passive skills, such as the masteries, work on their own and are not in the lists."},
	.kit = {
		"Hai raccolto qualcosa da indossare. Premi {menu} per aprire i menu; si aprono sul tuo inventario, e ti guiderò "
		"al suo interno.",
		"You have picked up something to wear. {inventory} opens your inventory. I will guide you inside."},
	.kitOpen = {
		"Il tuo inventario. {dpad} va da casella a casella, nello zaino e su ciò che indossi, e la mod dice cosa "
		"contiene ognuna. Su un oggetto, {rs} in su legge la sua descrizione, e {rs} in giù i pulsanti che puoi usare "
		"con esso, tra cui quello che lo equipaggia. Un oggetto che dice non identificato non può essere indossato "
		"finché non viene identificato, con una pergamena dell'Identificazione, che Akara vende.",
		"Your inventory. The arrow keys go from cell to cell, through your backpack and what you have on. {describe} "
		"reads an item's description, and {equip} puts it on. An unidentified item cannot be worn until it is "
		"identified, with a scroll of identify, which Akara sells."},
	.kitWorn = {
		"Lo indossi. Chiudi l'inventario con {b} quando hai finito.",
		"You have it on. {escape} closes the inventory."},
	.kitDone = {
		"Fatto. Qualunque cosa raccolga, l'inventario è il posto dove la indossi. Torniamo a ciò che stavi facendo:",
		"Whatever you pick up, you put it on in the inventory. Back to what you were doing:"},
	.levelUpDone = {
		"Fatto. Prova ora una volta la tua nuova abilità: premi il pulsante su cui l'hai messa e ascolta come suona. "
		"Ogni volta che sali di livello, {menu} apre la schermata del personaggio. Torniamo a ciò che stavi facendo:",
		"To use your new skill, choose an enemy with {enemy} and press the key you put it on. Back to what you were "
		"doing:"},
	.waypointMenu = {
		"Il menu del waypoint. {dpad} su e giù scorre le aree dell'atto che ne hanno uno: quelle che dicono non scoperto "
		"non le hai ancora toccate, e quella che dice sei qui è questa. Su un'area scoperta, {a} ti porta lì subito; LT "
		"e RT cambiano atto. Per ora hai solo questo; il prossimo è in {plains}, oltre {moor}: toccalo, e da allora "
		"andrai dall'uno all'altro in un istante. Chiudi il menu con {b}.",
		"The waypoint menu. The up and down arrow keys go through the act's areas that have one. Undiscovered means you "
		"have not touched it yet, and you are here marks this one. {click} takes you to a discovered area, and {tabprev} "
		"and {tabnext} change the act. The next waypoint is in {plains}, past {moor}. {escape} closes the menu."},
	.routeStick = "{view} e {rs} in giù",
	.routeButton = "{view} e {a}",
	.firstMessage = "Primo messaggio",
	.lastMessage = "Ultimo messaggio",
	.den = "Antro del Male",
	.moor = "Lande Insanguinate",
	.plains = "Pianure Gelate",
	.portalTome = "Tomo del Portale Cittadino",
	.identifyTome = "Tomo dell'Identificazione",
	.generalSkills = "Abilità generali",
	.trade = "Commercia",
	.offer = {
		"Vuoi fare il tutorial di D2R Access, che ti insegna a usare la mod? Premi due volte {a} (croce su PlayStation) "
		"per iniziarlo, due volte {b} (cerchio) per non ora, o due volte {y} (triangolo) per non sentirtelo più "
		"chiedere. Finché non rispondi, il gioco non riceve comandi.",
		"Do you want the D2R Access tutorial, which teaches you how to use the mod? Press {enter} twice to start it, "
		"{escape} twice for not now, or {backspace} twice to never be asked again. Until you answer, the game takes no "
		"input."},
	.offerLater = {
		"Niente tutorial per ora. Te lo chiederò di nuovo in un'altra partita.",
		"Niente tutorial per ora. Te lo chiederò di nuovo in un'altra partita."},
	.offerNever = {
		"Non te lo chiederò più. Per riavere il tutorial, attivalo nell'elenco delle impostazioni, con {view} e {rb}.",
		"I will not ask again. To have the tutorial back, turn it on in the settings list, with {settings}."},
};
}
