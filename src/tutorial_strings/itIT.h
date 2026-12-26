#pragma once
#include "tutorial_text.h"

// Italian (itIT): the tutorial's words.
namespace D2RAccess::TutorialText::Tables {
inline constexpr Texts itIT{
	.keyNames = {.shift = "Maiusc più {}", .control = "Ctrl più {}", .alt = "Alt più {}", .tab = "Tab", .semicolon = "punto e virgola", .apostrophe = "apostrofo", .home = "Home", .end = "Fine", .pageUp = "Pagina su", .pageDown = "Pagina giù", .escape = "Esc", .enter = "Invio", .backspace = "Backspace"},
	.welcome = {
		"Tutorial di D2R Access. Ti mostrerò come orientarti con la mod fino al completamento della prima missione. Ogni "
		"passo ti chiede di fare qualcosa; quando lo fai, si sente il suono di passo completato e arriva il successivo. "
		"{view} e {rs} a sinistra o a destra scorrono questi messaggi; {view} e {up} tornano al primo. Sul messaggio più "
		"recente, {view} e {rs} a destra lasciano il passo e cominciano il successivo. Puoi disattivare il tutorial "
		"nell'elenco delle impostazioni, con {view} e {rb}.",
		"Tutorial di D2R Access. Ogni lezione insegna alcuni tasti e aspetta che tu li usi; poi si sente un suono e "
		"arriva la successiva. {msgprev} e {msgnext} scorrono questi messaggi indietro e avanti, e {msgfirst} va al "
		"primo. Sul messaggio più recente, {msgnext} lascia la lezione e comincia la successiva. {settings} apre "
		"l'elenco delle impostazioni, dove puoi disattivare il tutorial."},
	.steps = {
		// Vitals
		{
			"Primo passo: il tuo stato. Premi {view} e {x} per sentire la tua vita e il tuo mana.",
			"Il tuo stato. {life} dice la tua vita, e {mana} il tuo mana. Premi uno dei due."},
		// Radar
		{
			"Il radar suona in quattro direzioni mentre cambia ciò che ti circonda; verso il basso dello schermo suona più "
			"grave. Ora riprodurrò i suoi suoni, ciascuno dopo il suo nome e il suo significato.",
			""},
		// Sounds
		{
			"[Oltre al radar, le cose|Le cose] vicine emettono suoni, più forte quanto più sono vicine: persone, luoghi e "
			"ciò che c'è a terra, gli oggetti con i suoni che hai scelto nell'elenco delle impostazioni. [Finora le ho "
			"tenute basse perché potessi sentire il radar da solo. |]Riprodurrò ciascuna dopo il suo nome.",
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
			"Scegliere. {town} nomina la persona più vicina nel campo, poi la direzione e la distanza in metri. La direzione "
			"è il tasto freccia che ti porta lì, o due tasti freccia tenuti insieme. Premi di nuovo {town} per la persona "
			"successiva, e {townback} per tornare alla precedente. Scegliere non ti sposta mai. Premi {town} finché non "
			"senti Warriv."},
		// MeetWarriv
		{
			"Parla con Warriv. Le direzioni dello scanner sono le frecce della tastiera: con {ls}, spingi un ottavo di giro "
			"più avanti in senso orario, quindi il suo su è in alto a destra. È a pochi passi: avvicinati con {ls} nel modo "
			"indicato dallo scanner, premi {a} accanto a lui e ascolta ciò che ha da dirti. Quando ha finito, chiudi il "
			"dialogo con {b}.",
			"Agire. {act} cammina fino a ciò che hai scelto e lo usa: parla, apre, raccoglie o colpisce. Con Warriv scelto, "
			"premi {act}. Quando ha finito, {escape} chiude il dialogo."},
		// Objects
		{
			"",
			"Oggetti da usare. {object} nomina forzieri, santuari, porte e il tuo scrigno personale, dove tieni i tuoi "
			"oggetti. {objectback} torna al precedente, e {objectnear} prende sempre il più vicino. Gli altri tasti di "
			"scelta funzionano allo stesso modo. {act} usa l'oggetto, e senti che cosa ne è stato: usato, per esempio, o "
			"rifiutato se il gioco non l'ha fatto. Premi ora {object}."},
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
			"Ora Akara, la guaritrice del campo: ha la prima missione. Premi {town} finché non la senti, poi {act}. Percorri "
			"tutta la strada, per quanto lontana, e se non puoi arrivarci, senti il perché. {stop} o qualsiasi tasto freccia "
			"ti ferma. Quando ha finito, {escape} chiude il dialogo."},
		// LeaveTown
		{
			"Fuori dal campo ci sono dei mostri, e ogni tipo ha il suo suono. Prima che tu parta, li riprodurrò, ciascuno "
			"dopo il suo nome.",
			"Fuori dal campo ci sono dei mostri, e ogni tipo ha il suo suono. Prima che tu parta, li riprodurrò, ciascuno "
			"dopo il suo nome."},
		// Surroundings
		{
			"Sei in {moor}. All'aperto due domande ti collocano: {view} e {b} danno una panoramica del terreno, e {view} e "
			"{rs} in su la descrizione dell'area. Prova la panoramica.",
			""},
		// Explore
		{
			"",
			"Sei qui: {moor}. {explore} sceglie la zona inesplorata più vicina, e {act} ci cammina. Ripeti i due tasti per "
			"orientarti in un posto nuovo. Premi {explore}, poi {act}."},
		// Fight
		{
			"Qui ci sono dei mostri: suonano come li hai sentiti al campo, e lo scanner li elenca in una categoria a parte. "
			"Attacca con {a}; le tue altre abilità sono sui pulsanti che hai assegnato loro. Il doppio segnale di mira dice "
			"che il tuo attacco è puntato su un mostro: attacca quando lo senti, e se tace, girati nella direzione che lo "
			"scanner dà per il mostro finché non suona, così non sprechi nessun attacco su un muro o un barile. Se la tua "
			"vita cala, bevi una pozione con {dpad}. Anche ciò che lasciano cadere ha un suono: avvicinati e premi {a} per "
			"raccoglierlo; l'oro si raccoglie passandoci sopra. Uccidi un mostro.",
			"Combattere. {enemy} nomina il nemico successivo sullo schermo, e {enemynear} prende sempre il più vicino. {act} "
			"lo raggiunge e colpisce una volta; premilo di nuovo per ogni colpo. Quando la tua vita è bassa, i tasti da "
			"{potion1} a {potion4} bevono le pozioni nella cintura. Se qui non ci sono nemici, esplora ancora con {explore} "
			"e {act}. Uccidi un mostro."},
		// Loot
		{
			"",
			"Bottino. {loot} nomina ciò che c'è a terra, dal più vicino, e {act} lo raccoglie. L'oro si raccoglie passandoci "
			"sopra. Premi ora {loot}; se a terra non c'è nulla, te lo dice."},
		// AssignSkill
		{
			"",
			"Abilità. Otto tasti le lanciano: {skills}. Per prima cosa metti un'abilità su un tasto, senza mostri vicini. "
			"{rightskills} apre l'elenco per la mano destra, e {leftskills} quello per la sinistra. I tasti freccia lo "
			"scorrono. {assign1} mette l'abilità su cui ti trovi su {skill1}, e gli altri tasti delle abilità funzionano "
			"allo stesso modo. {escape} chiude l'elenco."},
		// CastSkill
		{
			"",
			"Lanciare. Scegli un nemico con {enemy}, poi premi il tasto della tua abilità. L'abilità è lanciata sul nemico, "
			"e prima ti avvicini se serve. Con Maiusc la lanci da dove sei: {still1} per l'abilità su {skill1}. Lancia ora "
			"un'abilità."},
		// Steer
		{
			"",
			"Distanza. Tieni premuto {toward} per camminare fino al tuo bersaglio. Ti fermi accanto, e {act} fa il resto. "
			"Tieni premuto {away} per allontanarti dai nemici intorno a te. Rilascia il tasto per fermarti. {where} dice "
			"dov'è ora il tuo bersaglio. Tieni premuto {toward} o {away} per un momento."},
		// FindDen
		{
			"Trova {den}. La mappa viene rifatta a ogni partita, quindi il suo ingresso può essere vicino o lontano. [Segui "
			"i suoni del radar, o i toni dei muri se li hai attivi: i passaggi inesplorati e il pavimento inesplorato "
			"portano a terreno nuovo, e il radar ti avvisa quando registra una nuova uscita, che lo scanner poi elenca tra "
			"le sue uscite. Cerca lì {den}|Cerca {den} tra le uscite dello scanner]: una volta in elenco, il percorso e la "
			"guida ti portano al suo ingresso. Se ti perdi, la categoria area inesplorata dello scanner ti mostra dove "
			"andare.",
			"Trova {den}. Esplora con {explore} e {act}, e premi {exit} di tanto in tanto per sentire le uscite che hai "
			"trovato. Quando nomina {den}, {act} ti porta dentro. La mappa è nuova in ogni partita, quindi può essere vicina "
			"o lontana. {questlog} apre il registro delle missioni."},
		// DenRooms
		{
			"Sei in {den}. Nelle caverne e nei sotterranei la mod conosce le stanze: {view} e {y} dicono le vie d'uscita "
			"della stanza in cui ti trovi. Provalo ora.",
			""},
		// ClearDen
		{
			"Entrando in ogni stanza sentirai se parti di essa sono ancora inesplorate. Uccidi tutti i mostri in {den}; il "
			"gioco dice quanti ne restano. La categoria area inesplorata dello scanner ti aiuta a non perderne nessuno.",
			"Sei qui: {den}. Uccidi tutti i mostri che ci sono. {enemy} trova quelli sullo schermo, e {explore} con {act} ti "
			"porta agli altri. Il gioco dice quanti ne restano."},
		// ReturnToTown
		{
			"Non ci sono più mostri in {den}. Torna al campo: apri l'inventario, usa la pergamena del Portale Cittadino ed "
			"entra nel portale con {a}. Puoi anche tornare a piedi con il percorso e la guida.",
			"Non ci sono più mostri in {den}. Torna al campo. {inventory} apre il tuo inventario; sulla pergamena del "
			"Portale Cittadino premi {rightclick}, poi chiudi l'inventario con {escape}. Premi {exit} finché non senti il "
			"portale, poi {act}. Senza pergamena, torna a piedi per la stessa strada, uscita dopo uscita."},
		// Reward
		{
			"Parla con Akara per la tua ricompensa, un punto abilità: accanto a lei, premi {a}.",
			"Akara ha la tua ricompensa, un punto abilità. Premi {town} finché non la senti, poi {act}."},
		// Shop
		{
			"Akara vende anche libri, che fanno risparmiare spazio nell'inventario. Nel suo menu, scegli {trade} con {dpad} "
			"e premi {a}; se l'hai chiuso, parlale di nuovo. Dentro ti spiego come comprare.",
			"Akara vende anche libri, che fanno risparmiare spazio nell'inventario. Nel suo menu, vai a {trade} con i tasti "
			"freccia e premi {click}. Se hai chiuso il menu, parlale di nuovo con {act}. Dentro ti dico come comprare."},
		// SpendSkill
		{
			"Ora spendi il tuo punto abilità: apri l'albero delle abilità con {menu}. LT e RT cambiano ramo, {dpad} scorre "
			"le sue abilità, e tenere premuto {a} spende il punto su quella in cui ti trovi. Quando hai finito, chiudilo con "
			"{b}.",
			"Spendi il tuo punto abilità. {skilltree} apre l'albero delle abilità. {tabprev} e {tabnext} cambiano ramo, i "
			"tasti freccia scorrono le sue abilità, e {click} spende il punto su quella su cui ti trovi. {escape} chiude "
			"l'albero."},
		// Waypoint
		{
			"Un'ultima cosa che il gioco non ti dice: i waypoint custodiscono la tua strada. Ogni volta che torni a giocare "
			"cominci al campo, e un'area lontana si raggiunge attraverso il suo waypoint, che è tuo solo dopo averlo "
			"toccato. Il campo ha il suo: trovalo nella categoria waypoint dello scanner, chiedi il percorso, segui la guida "
			"e premi {a} accanto ad esso per aprirne il menu.",
			"Waypoint. Ogni partita comincia al campo, e un waypoint che hai toccato ti riporta nella sua area. Anche questi "
			"li nomina {exit}. Premi {exit} finché non senti il waypoint del campo, poi {act} per aprirne il menu."},
		// Finished
		{
			"Tutorial completato. [Sai come orientarti: scanner, percorso, guida e radar. |]Nella maggior parte dei menu, "
			"{rs} in giù dice cosa fanno lì i pulsanti: provalo in ogni menu nuovo per te, come lo scrigno personale. "
			"Nell'elenco delle impostazioni, con {view} e {rb}, scegli cosa dice e riproduce la mod. Da qui in poi il gioco "
			"è tuo.",
			"Tutorial completato. {settings} apre l'elenco delle impostazioni, dove scegli cosa dice e riproduce la mod; il "
			"suo glossario dei suoni riproduce ogni suono dopo il suo nome. {run} passa dalla corsa al passo e viceversa, "
			"per {act} e i tasti freccia. Con amici nella partita, {player} li nomina, e {act} cammina fino a quello che hai "
			"scelto."}},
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
	.enemyCues = {"Mostro: i più vicini ringhiano, più forte quanto più sono vicini",
		"Mostro che attacca da lontano, come un arciere",
		"Sciamano che riporta in vita i mostri morti: uccidilo per primo",
		"Élite: un campione, un mostro unico o un boss",
		"A portata: un mostro è entrato nella portata del tuo attacco",
		"Mira: il tuo attacco è puntato su un mostro che vedi"},
	.leaveTask = {
		"Ora lascia il campo da solo, con ciò che hai imparato: tra le uscite dello scanner, trova {moor}, chiedi il "
		"percorso, segui la guida e attraversa l'uscita.",
		"Ora l'uscita. {exit} nomina ogni uscita dal luogo in cui porta. Premi {exit} finché non senti {moor}, poi {act}."},
	.auditionAgain = {
		"Arrivano uno dopo l'altro; non devi premere nulla. Per sentire di nuovo un suono, premi {view} e {rs} a "
		"sinistra: il successivo aspetta allora fino a {view} e {rs} a destra. Più tardi, tornando indietro tra questi "
		"messaggi, ogni suono viene riprodotto di nuovo.",
		"Arrivano uno dopo l'altro. {msgprev} riproduce di nuovo l'ultimo e aspetta, e {msgnext} prosegue."},
	.auditionWait = {
		"Dopo ogni suono, {view} e {rs} a sinistra lo riproducono di nuovo, e {view} e {rs} a destra passano al "
		"successivo. Più tardi, tornando indietro tra questi messaggi, ogni suono viene riprodotto di nuovo.",
		"Dopo ogni suono, {msgprev} lo riproduce di nuovo, e {msgnext} passa al successivo."},
	.portalButton = {
		"Più veloce: {portal} apre subito un Portale Cittadino, senza passare dall'inventario, finché porti con te una "
		"pergamena o un tomo del Portale Cittadino.",
		""},
	.gold = {
		"Hai raccolto dell'oro; si raccoglie passandoci sopra. Quando muori, perdi parte dell'oro che porti con te, ma "
		"l'oro nello scrigno è al sicuro. Di ritorno al campo, apri lo scrigno personale e deposita ciò che non ti serve.",
		"Hai raccolto dell'oro. Quando muori, perdi parte dell'oro che porti con te, ma l'oro nello scrigno personale è "
		"al sicuro. Di ritorno al campo, apri lo scrigno personale con {object} e {act}, e deposita ciò che non ti serve."},
	.shop = {
		"Un negozio. Ciò che vende è da un lato, in schede che LT e RT cambiano, e il tuo inventario dall'altro. {dpad} "
		"va da casella a casella, e {rs} in su legge la descrizione dell'oggetto. Cerca un {portaltome} e un {idtome}, "
		"che vende Akara; su uno dei due premi {a} e conferma per comprarlo, se hai l'oro. Ciascuno contiene fino a 20 "
		"pergamene in uno spazio largo una colonna e alto due righe, e le pergamene del suo tipo che compri dopo ci "
		"finiscono dentro; le pergamene sciolte occupano una casella ciascuna e riempiono presto l'inventario. Una "
		"pergamena dell'Identificazione mostra cos'è un oggetto non identificato: usala, poi scegli l'oggetto. Chiudi il "
		"negozio con {b}. Anche se non compri nulla, il tutorial va avanti; i tomi possono aspettare.",
		"Un negozio. La sua merce è da un lato, in schede che {tabprev} e {tabnext} cambiano, e il tuo inventario è "
		"dall'altro. I tasti freccia vanno da casella a casella, e {describe} legge la descrizione di un oggetto. Cerca "
		"un {portaltome} e un {idtome}, che vende Akara; {rightclick} compra quello su cui ti trovi, se hai l'oro. Un "
		"tomo contiene 20 pergamene in due caselle, mentre le pergamene sciolte occupano una casella ciascuna. {escape} "
		"chiude il negozio. Non devi comprare nulla: il tutorial va avanti."},
	.levelUp = {
		"Hai raggiunto un nuovo livello: hai punti caratteristica e un punto abilità da spendere. Premi {menu}: si apre "
		"la schermata del personaggio o l'albero delle abilità, e ti guiderò al suo interno.",
		"Hai raggiunto un nuovo livello: hai punti caratteristica e un punto abilità da spendere. {character} apre la "
		"schermata del personaggio, e {skilltree} l'albero delle abilità. Ti guiderò al suo interno."},
	.levelUpSheet = {
		"La schermata del personaggio. Sei sul più della Forza: {dpad} su e giù scorrono le quattro caratteristiche, e "
		"tenere premuto {a} spende un punto su quella in cui ti trovi; tenere premuto {x} ne spende cinque in una volta. "
		"{rs} su e giù leggono le tue statistiche riga per riga, e a destra dice i punti che ti restano.",
		"La schermata del personaggio. I tasti freccia vanno al più di ogni caratteristica, e {click} vi spende un "
		"punto. {describe} legge la descrizione della riga in cui ti trovi."},
	.levelUpSwitch = {
		"I tuoi punti caratteristica sono spesi. Ora il tuo punto abilità: premi {rb} finché non arrivi all'albero delle "
		"abilità; ogni menu dice il suo nome.",
		"I tuoi punti caratteristica sono spesi. Ora il tuo punto abilità: {skilltree} apre l'albero delle abilità."},
	.levelUpTree = {
		"L'albero delle abilità. LT e RT cambiano ramo, {dpad} scorre le sue abilità, e {rs} in su legge quella in cui "
		"ti trovi. Tenere premuto {a} vi spende il punto, e {rs} a destra dice i punti che ti restano. Quando hai "
		"finito, chiudilo con {b}.",
		"L'albero delle abilità. {tabprev} e {tabnext} cambiano ramo, e i tasti freccia scorrono le sue abilità. "
		"{describe} legge quella su cui ti trovi, e {click} vi spende il punto. {pointsleft} dice i punti che ti "
		"restano. {escape} chiude l'albero."},
	.levelUpTreeLater = {
		"Hai ancora il tuo punto abilità. Premi {menu}: con le caratteristiche spese, apre l'albero delle abilità.",
		"Hai ancora il tuo punto abilità. {skilltree} apre l'albero delle abilità."},
	.levelUpToSheet = {
		"Il tuo punto abilità è speso. Ti restano punti caratteristica: premi {lb} finché non arrivi alla schermata del "
		"personaggio; ogni menu dice il suo nome.",
		"Il tuo punto abilità è speso. Ti restano punti caratteristica: {character} apre la schermata del personaggio."},
	.levelUpSheetLater = {
		"Hai ancora punti caratteristica. Premi {menu} e vai con {lb} o {rb} alla schermata del personaggio; ogni menu "
		"dice il suo nome.",
		"Hai ancora punti caratteristica. {character} apre la schermata del personaggio."},
	.levelUpBind = {
		"Per usare un'abilità, mettila su un pulsante: nell'albero delle abilità, sull'abilità, premi {x} e poi il "
		"pulsante che vuoi. La lettura di ogni abilità dice su quale pulsante si trova. Le abilità passive, come le "
		"maestrie, funzionano da sole: non hanno bisogno di un pulsante e non possono averne uno. Con LT e RT, dopo i "
		"rami della tua classe, la pagina {general} contiene ciò che ha ogni personaggio, come Portale Cittadino e "
		"Identificazione; li metti sui pulsanti allo stesso modo.",
		"Per usare un'abilità, chiudi l'albero e mettila su un tasto: {skills}. {rightskills} apre le abilità della mano "
		"destra, e {leftskills} quelle della sinistra. {assign1} mette l'abilità su cui ti trovi su {skill1}, e gli "
		"altri tasti delle abilità funzionano allo stesso modo. Le abilità passive, come le maestrie, funzionano da sole "
		"e non sono negli elenchi."},
	.kit = {
		"Hai raccolto qualcosa da indossare. Premi {menu} per aprire i menu; si aprono sul tuo inventario, e ti guiderò "
		"al suo interno.",
		"Hai raccolto qualcosa da indossare. {inventory} apre il tuo inventario. Ti guiderò al suo interno."},
	.kitOpen = {
		"Il tuo inventario. {dpad} va da casella a casella, nello zaino e su ciò che indossi, e la mod dice cosa "
		"contiene ognuna. Su un oggetto, {rs} in su legge la sua descrizione, e {rs} in giù i pulsanti che puoi usare "
		"con esso, tra cui quello che lo equipaggia. Un oggetto che dice non identificato non può essere indossato "
		"finché non viene identificato, con una pergamena dell'Identificazione, che Akara vende.",
		"Il tuo inventario. I tasti freccia vanno da casella a casella, nello zaino e su ciò che indossi. {describe} "
		"legge la descrizione di un oggetto, e {equip} lo equipaggia. Un oggetto non identificato non può essere "
		"indossato finché non viene identificato, con una pergamena dell'Identificazione, che Akara vende."},
	.kitWorn = {
		"Lo indossi. Chiudi l'inventario con {b} quando hai finito.",
		"Lo indossi. {escape} chiude l'inventario."},
	.kitDone = {
		"Fatto. Qualunque cosa raccolga, l'inventario è il posto dove la indossi. Torniamo a ciò che stavi facendo:",
		"Qualunque cosa raccolga, la indossi nell'inventario. Torniamo a ciò che stavi facendo:"},
	.levelUpDone = {
		"Fatto. Prova ora una volta la tua nuova abilità: premi il pulsante su cui l'hai messa e ascolta come suona. "
		"Ogni volta che sali di livello, {menu} apre la schermata del personaggio. Torniamo a ciò che stavi facendo:",
		"Per usare la tua nuova abilità, scegli un nemico con {enemy} e premi il tasto su cui l'hai messa. Torniamo a "
		"ciò che stavi facendo:"},
	.waypointMenu = {
		"Il menu del waypoint. {dpad} su e giù scorre le aree dell'atto che ne hanno uno: quelle che dicono non scoperto "
		"non le hai ancora toccate, e quella che dice sei qui è questa. Su un'area scoperta, {a} ti porta lì subito; LT "
		"e RT cambiano atto. Per ora hai solo questo; il prossimo è in {plains}, oltre {moor}: toccalo, e da allora "
		"andrai dall'uno all'altro in un istante. Chiudi il menu con {b}.",
		"Il menu del waypoint. I tasti freccia su e giù scorrono le aree dell'atto che ne hanno uno. Non scoperto vuol "
		"dire che non l'hai ancora toccato, e sei qui indica questo. {click} ti porta in un'area scoperta, e {tabprev} e "
		"{tabnext} cambiano atto. Il prossimo waypoint è in {plains}, oltre {moor}. {escape} chiude il menu."},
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
		"Vuoi fare il tutorial di D2R Access, che ti insegna a usare la mod? Premi due volte {enter} per iniziarlo, due "
		"volte {escape} per non ora, o due volte {backspace} per non sentirtelo più chiedere. Finché non rispondi, il "
		"gioco non riceve comandi."},
	.offerLater = {
		"Niente tutorial per ora. Te lo chiederò di nuovo in un'altra partita.",
		"Niente tutorial per ora. Te lo chiederò di nuovo in un'altra partita."},
	.offerNever = {
		"Non te lo chiederò più. Per riavere il tutorial, attivalo nell'elenco delle impostazioni, con {view} e {rb}.",
		"Non te lo chiederò più. Per riavere il tutorial, attivalo nell'elenco delle impostazioni, con {settings}."},
};
}
