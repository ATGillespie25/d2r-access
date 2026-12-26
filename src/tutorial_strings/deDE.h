#pragma once
#include "tutorial_text.h"

// German (deDE): the tutorial's words.
namespace D2RAccess::TutorialText::Tables {
inline constexpr Texts deDE{
	.keyNames = {.shift = "Shift plus {}", .control = "Control plus {}", .alt = "Alt plus {}", .tab = "Tab", .semicolon = "semicolon", .apostrophe = "apostrophe", .home = "Home", .end = "End", .pageUp = "Page Up", .pageDown = "Page Down", .escape = "Escape", .enter = "Enter", .backspace = "Backspace"},
	.welcome = {
		"D2R-Access-Tutorial. Ich zeige dir, wie du dich mit der Mod zurechtfindest, bis die erste Quest erledigt ist. "
		"Jeder Schritt bittet dich, etwas zu tun; wenn du es getan hast, ertönt der Erledigt-Klang und der nächste "
		"Schritt folgt. {view} und {rs} nach links oder rechts gehen durch diese Meldungen; {view} und {up} springen zur "
		"ersten zurück. Du kannst das Tutorial in der Einstellungsliste ausschalten, mit {view} und {rb}.",
		"D2R Access tutorial. Each lesson teaches a few keys and waits until you use them; then a sound plays and the "
		"next one comes. {msgprev} and {msgnext} go back and forth through these messages, and {msgfirst} goes to the "
		"first. On the newest message, {msgnext} leaves the lesson and starts the next one. {settings} opens the "
		"settings list, where you can turn the tutorial off."},
	.steps = {
		// Vitals
		{
			"Erster Schritt: dein Zustand. Drücke {view} und {x}, um dein Leben und dein Mana zu hören.",
			"Your state. {life} says your life, and {mana} your mana. Press either one."},
		// Radar
		{
			"Das Radar klingt in vier Richtungen, während sich deine Umgebung ändert; zum unteren Bildschirmrand hin klingt "
			"es tiefer. Ich spiele jetzt seine Klänge ab, jeden nach seinem Namen und seiner Bedeutung.",
			""},
		// Sounds
		{
			"[Neben dem Radar klingen Dinge in deiner Nähe|Dinge in deiner Nähe klingen] von dort, wo sie sind, und zwar "
			"lauter, je näher sie sind: Personen, Orte und was am Boden liegt, die Gegenstände mit den Klängen, die du in "
			"der Einstellungsliste gewählt hast. [Bisher habe ich sie leise gehalten, damit du das Radar allein hören "
			"konntest. |]Ich spiele jeden nach seinem Namen ab.",
			""},
		// Scanner
		{
			"Der Scanner. Er listet auf, was auf der Karte ist, nach Kategorien: Ausgänge, NPCs, Wegpunkte und mehr, das "
			"Nächste zuerst, mit Entfernung und Richtung. Mit {rs} ändern oben und unten die Kategorie, und links und rechts "
			"gehen durch die Liste. Finde Warriv in der Kategorie NPCs: Er ist der, der dir am nächsten ist.",
			""},
		// Choose
		{
			"",
			"Choosing. {town} names the nearest person in the camp, then the direction and the distance in yards. The "
			"direction is the arrow key that walks there, or two arrow keys held together. Press {town} again for the next "
			"person, and {townback} to go back one. Choosing never moves you. Press {town} until you hear Warriv."},
		// MeetWarriv
		{
			"Sprich mit Warriv. Die Richtungen des Scanners sind die Pfeiltasten der Tastatur: Drücke mit {ls} eine "
			"Achteldrehung im Uhrzeigersinn weiter, sein Oben ist also oben rechts. Er ist ein paar Schritte entfernt: Geh "
			"mit {ls} zu ihm, so wie der Scanner es gesagt hat, drücke {a} neben ihm und hör dir an, was er dir zu sagen "
			"hat. Wenn er fertig ist, schließe den Dialog mit {b}.",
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
			"Jetzt Akara, die Heilerin des Lagers: Sie hat die erste Quest. Sie ist weiter entfernt; finde sie in der "
			"Kategorie NPCs des Scanners.",
			""},
		// Route
		{
			"Der Weg. Er beschreibt dir den Weg zu dem, was der Scanner genannt hat, in Richtungen und Entfernungen, so wie "
			"du ihn auf der Minikarte planen würdest; er läuft nicht für dich. Drücke {route}, wenn Akara genannt ist.",
			""},
		// Beacon
		{
			"Die Zielführung. Sie sendet Signale in Richtung dessen, was der Scanner genannt hat, und führt dich den Weg "
			"entlang, aber du läufst selbst. Drücke {view} und {lb}, um Akara zu folgen, und lauf auf die Signale zu, bis du "
			"sie erreichst; ein weiterer Druck lässt los.",
			""},
		// Talk
		{
			"Sprich mit Akara: Drücke neben ihr {a}. Sie hat eine Quest für dich. Wenn sie fertig ist, schließe den Dialog "
			"mit {b}.",
			"Now Akara, the camp's healer: she has the first quest. Press {town} until you hear her, then {act}. You walk "
			"the whole way, however far, and if you cannot get there, you hear why. {stop} or any arrow key stops you. When "
			"she has finished, {escape} closes the dialogue."},
		// LeaveTown
		{
			"Außerhalb des Lagers gibt es Monster, und jede Art klingt auf ihre eigene Weise von dort, wo sie ist. Bevor du "
			"gehst, spiele ich sie ab, jedes nach seinem Namen.",
			"Outside the camp there are monsters, and each kind has its own sound. Before you go, I will play them, each "
			"after its name."},
		// Surroundings
		{
			"Du bist in {moor}. Im Freien verorten dich zwei Fragen: {view} und {b} geben einen Überblick über das Gelände, "
			"und {view} und {rs} nach oben die Beschreibung des Gebiets. Probiere den Überblick aus.",
			""},
		// Explore
		{
			"",
			"You are in {moor}. {explore} chooses the nearest ground you have not explored, and {act} walks there. Repeat "
			"the two to find your way in a new place. Press {explore}, then {act}."},
		// Fight
		{
			"Hier gibt es Monster: Sie klingen so, wie du es im Lager gehört hast, und der Scanner listet sie in einer "
			"eigenen Kategorie auf. Greife mit {a} an; deine anderen Fertigkeiten liegen auf den Tasten, die du ihnen "
			"gegeben hast. Der Doppelton des Zielsignals sagt dir, dass dein Angriff auf ein Monster gerichtet ist: Greife "
			"an, wenn du ihn hörst, und wenn es still bleibt, dreh dich zum Knurren, bis es piept, damit kein Angriff an "
			"eine Wand oder ein Fass verschwendet wird. Wenn dein Leben sinkt, trinke einen Trank mit {dpad}. Was sie fallen "
			"lassen, klingt von dort, wo es liegt: Geh hin und drücke {a}, um es aufzuheben; Gold wird beim Darüberlaufen "
			"aufgehoben. Töte ein Monster.",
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
			"Finde {den}. Die Karte wird für jedes Spiel neu erzeugt, also kann ihr Eingang nah oder fern sein. [Folge den "
			"Klängen des Radars oder den Wandtönen, wenn du sie an hast: Unerkundete Durchgänge und unerkundeter Boden "
			"führen zu neuem Gebiet, und das Radar sagt dir, wenn es einen neuen Ausgang verzeichnet, den der Scanner dann "
			"unter seinen Ausgängen listet. Suche dort nach {den}|Suche unter den Ausgängen des Scanners nach {den}]: Sobald "
			"sie gelistet ist, bringen dich der Weg und die Zielführung zu ihrem Eingang. Wenn du dich verirrst, zeigt dir "
			"die Kategorie unerkundetes Gebiet des Scanners, wohin du gehen sollst.",
			"Find {den}. Explore with {explore} and {act}, and press {exit} now and then to hear the ways out you have "
			"found. When it names {den}, {act} takes you in. The map is new in every game, so it may be near or far. "
			"{questlog} opens the quest log."},
		// DenRooms
		{
			"Du bist in {den}. In Höhlen und Verliesen kennt die Mod die Räume: {view} und {y} nennen die Wege aus dem Raum, "
			"in dem du bist. Probiere es jetzt aus.",
			""},
		// ClearDen
		{
			"Wenn du einen Raum betrittst, hörst du, ob Teile davon noch unerkundet sind. Töte jedes Monster in {den}; das "
			"Spiel sagt, wie viele noch übrig sind. Die Kategorie unerkundetes Gebiet des Scanners hilft dir, keines zu "
			"übersehen.",
			"You are in {den}. Kill every monster in it. {enemy} finds those on screen, and {explore} with {act} takes you "
			"to the rest. The game says how many are left."},
		// ReturnToTown
		{
			"{den} ist leer. Geh zurück ins Lager: Öffne das Inventar, benutze die Schriftrolle des Stadtportals und tritt "
			"mit {a} in das Portal. Du kannst auch mit dem Weg und der Zielführung zurücklaufen.",
			"{den} is clear. Go back to the camp. {inventory} opens your inventory; on the town portal scroll, press "
			"{rightclick}, then close the inventory with {escape}. Press {exit} until you hear the portal, then {act}. "
			"Without a scroll, walk back the same way, exit by exit."},
		// Reward
		{
			"Sprich mit Akara für deine Belohnung, einen Fertigkeitspunkt: Drücke neben ihr {a}.",
			"Akara has your reward, a skill point. Press {town} until you hear her, then {act}."},
		// Shop
		{
			"Akara verkauft auch Bücher, die Platz im Inventar sparen. Wähle in ihrem Menü {trade} mit {dpad} und drücke {a}; "
			"wenn du es geschlossen hast, sprich noch einmal mit ihr. Drinnen sage ich dir, wie du kaufst.",
			"Akara also sells tomes, which save room in your inventory. In her menu, go to {trade} with the arrow keys and "
			"press {click}. If you closed the menu, talk to her again with {act}. Inside, I will tell you how to buy."},
		// SpendSkill
		{
			"Gib jetzt deinen Fertigkeitspunkt aus: Öffne den Fertigkeitsbaum mit {menu}. LT und RT wechseln den Zweig, "
			"{dpad} geht durch seine Fertigkeiten, und {a} gedrückt halten gibt den Punkt für die aus, auf der du bist. Wenn "
			"du fertig bist, schließe ihn mit {b}.",
			"Spend your skill point. {skilltree} opens the skill tree. {tabprev} and {tabnext} change the branch, the arrow "
			"keys go through its skills, and {click} spends the point on the one you are on. {escape} closes the tree."},
		// Waypoint
		{
			"Noch etwas, das dir das Spiel nicht sagt: Wegpunkte bewahren deinen Weg. Jedes Mal, wenn du zurückkommst, "
			"beginnst du im Lager, und ein fernes Gebiet erreichst du über seinen Wegpunkt, der erst dir gehört, wenn du ihn "
			"berührt hast. Das Lager hat seinen eigenen: Finde ihn in der Kategorie Wegpunkte des Scanners, lass dir den Weg "
			"beschreiben, folge der Zielführung und drücke {a} neben ihm, um sein Menü zu öffnen.",
			"Waypoints. Every game starts in the camp, and a waypoint you have touched takes you back to its area. {exit} "
			"names them too. Press {exit} until you hear the camp's waypoint, then {act} to open its menu."},
		// Finished
		{
			"Tutorial abgeschlossen. [Du weißt, wie du dich zurechtfindest: Scanner, Weg, Zielführung und Radar. |]In den "
			"meisten Menüs sagt dir {rs} nach unten, was die Tasten dort tun: Probiere es in jedem Menü, das dir neu ist, "
			"etwa in der Persönlichen Truhe. In der Einstellungsliste, mit {view} und {rb}, wählst du, was die Mod sagt und "
			"abspielt. Ab jetzt gehört das Spiel dir.",
			"Tutorial complete. {settings} opens the settings list, where you choose what the mod says and plays; its sound "
			"glossary plays each sound after its name. {run} switches between running and walking, for {act} and the arrow "
			"keys. With friends in the game, {player} names them, and {act} walks to the one you chose."}},
	.radarTask = {
		"Geh jetzt mit {ls}, bis du eine Wand hörst.",
		""},
	.cues = {"Durchgang: eine Öffnung, die zu einem anderen Raum oder zu einem Ausgang führt",
		"Unerkundeter Durchgang: der Durchgang mit zwei Pieptönen am Ende; er führt zu Gebiet, das du noch nicht gesehen "
		"hast",
		"Freier Boden: Du kannst in diese Richtung gehen; weiter vorn kann alles sein, auch ein Durchgang",
		"Unerkundeter freier Boden: der Boden mit den zwei Pieptönen; in dieser Richtung liegt Gebiet, das du noch nicht "
		"gesehen hast",
		"Wand: Sie versperrt dir den Weg",
		"Tür: Sie öffnet sich, um dich durchzulassen",
		"Kleines Hindernis: etwas Kleines in deinem Weg, um das du herumgehen kannst"},
	.worldCues = {"NPC, jemand zum Reden",
		"NPC mit Ausrufezeichen: Er hat etwas für dich",
		"Persönliche Truhe, die Truhe, in der du deine Gegenstände aufbewahrst",
		"Treppe, Eingang oder Portal",
		"Gebietsgrenze, der Weg in ein anderes Gebiet",
		"Unerkundetes Gebiet",
		"Gold am Boden",
		"Ein Trank am Boden",
		"Ein Gegenstand am Boden, den du anlegen kannst, etwa eine Waffe"},
	.worldTask = {
		"Jetzt klingen die Dinge um dich herum. Wenn du nicht weißt, was ein Klang ist, sagt dir der Scanner, was dort "
		"ist, und jeder Klang lässt sich in der Einstellungsliste ausschalten.",
		""},
	.enemyCues = {"Monster: the nearest ones growl, louder the closer they are",
		"Monster, das aus der Ferne angreift, etwa ein Bogenschütze",
		"Schamane, der tote Monster wieder zum Leben erweckt: Töte ihn zuerst",
		"Elite: ein Champion, ein einzigartiges Monster oder ein Boss",
		"In Reichweite: Ein Monster ist in die Reichweite deines Angriffs gekommen",
		"Zielsignal: Dein Angriff ist auf ein Monster gerichtet, das du siehst"},
	.leaveTask = {
		"Verlasse jetzt das Lager allein, mit dem, was du gelernt hast: Finde unter den Ausgängen des Scanners {moor}, "
		"frag nach dem Weg, folge der Zielführung und überquere den Ausgang.",
		"Now the way out. {exit} names each exit by where it leads. Press {exit} until you hear {moor}, then {act}."},
	.auditionAgain = {
		"Sie kommen nacheinander; du musst nichts drücken. Um einen Klang noch einmal zu hören, drücke {view} und {rs} "
		"nach links: Der nächste wartet dann, bis {view} und {rs} nach rechts. Später spielt das Zurückgehen durch diese "
		"Meldungen jeden Klang noch einmal ab.",
		"They play one after another. {msgprev} plays the last one again and waits, and {msgnext} goes on."},
	.auditionWait = {
		"Nach jedem Klang spielen {view} und {rs} nach links ihn noch einmal ab, und {view} und {rs} nach rechts geht "
		"zum nächsten weiter. Später spielt das Zurückgehen durch diese Meldungen jeden Klang noch einmal ab.",
		"After each sound, {msgprev} plays it again, and {msgnext} goes on to the next."},
	.portalButton = {
		"Schneller: {portal} öffnet sofort ein Stadtportal, ohne das Inventar, solange du eine Schriftrolle oder einen "
		"Foliant des Stadtportals bei dir hast.",
		""},
	.gold = {
		"Du hast Gold aufgehoben; es wird beim Darüberlaufen aufgehoben. Wenn du stirbst, verlierst du einen Teil des "
		"Goldes, das du bei dir trägst, aber Gold in der Persönlichen Truhe ist sicher. Zurück im Lager öffne die "
		"Persönliche Truhe und zahle ein, was du nicht brauchst.",
		"You picked up gold. When you die, you lose part of the gold you carry, but gold in the stash is safe. Back in "
		"the camp, open the stash with {object} and {act}, and deposit what you do not need."},
	.shop = {
		"Ein Laden. Was er verkauft, steht auf einer Seite, in Reitern, die du mit LT und RT wechselst, und dein "
		"Inventar auf der anderen. {dpad} geht von Feld zu Feld, und {rs} nach oben liest die Beschreibung des "
		"Gegenstands. Suche einen {portaltome} und einen {idtome}, die Akara verkauft; drücke auf einem davon {a} und "
		"bestätige, um ihn zu kaufen, wenn du das Gold hast. Jeder fasst bis zu 20 Schriftrollen auf einem Platz von "
		"einer Spalte Breite und zwei Zeilen Höhe, und die Schriftrollen seiner Art, die du danach kaufst, kommen "
		"hinein; einzelne Schriftrollen belegen je ein Feld und füllen das Inventar schnell. Eine Schriftrolle der "
		"Identifikation zeigt, was ein nicht identifizierter Gegenstand ist: Benutze sie und wähle dann den Gegenstand. "
		"Schließe den Laden mit {b}. Auch wenn du nichts kaufst, geht das Tutorial weiter; die Bücher können warten.",
		"A shop. Its goods are on one side, in tabs that {tabprev} and {tabnext} change, and your inventory is on the "
		"other. The arrow keys go from cell to cell, and {describe} reads an item's description. Look for a {portaltome} "
		"and a {idtome}, which Akara sells; {rightclick} buys the one you are on, if you have the gold. A tome holds 20 "
		"scrolls in two cells, while loose scrolls take a cell each. {escape} closes the shop. You need not buy "
		"anything: the tutorial goes on."},
	.levelUp = {
		"Du bist eine Stufe aufgestiegen: Du hast Wertpunkte und einen Fertigkeitspunkt auszugeben. Drücke {menu}: Dein "
		"Charakterbildschirm oder dein Fertigkeitsbaum öffnet sich; ich führe dich darin.",
		"You have gone up a level: you have attribute points and a skill point to spend. {character} opens your "
		"character screen, and {skilltree} the skill tree. I will guide you inside."},
	.levelUpSheet = {
		"Dein Charakterbildschirm. Du bist auf dem Plus von Stärke: {dpad} nach oben und unten gehen durch die vier "
		"Attribute, und {a} gedrückt halten gibt einen Punkt für das aus, auf dem du bist; {x} gedrückt halten gibt fünf "
		"auf einmal aus. {rs} nach oben und unten lesen deine Werte Zeile für Zeile, und nach rechts nennt die Punkte, "
		"die dir bleiben.",
		"Your character screen. The arrow keys go to each attribute's plus, and {click} spends a point on it. {describe} "
		"reads the description of the line you are on."},
	.levelUpSwitch = {
		"Deine Wertpunkte sind ausgegeben. Jetzt dein Fertigkeitspunkt: Drücke {rb}, bis du beim Fertigkeitsbaum bist; "
		"jedes Menü nennt seinen Namen.",
		"Your attribute points are spent. Now your skill point: {skilltree} opens the skill tree."},
	.levelUpTree = {
		"Der Fertigkeitsbaum. LT und RT wechseln den Zweig, {dpad} geht durch seine Fertigkeiten, und {rs} nach oben "
		"liest die, auf der du bist. {a} gedrückt halten gibt den Punkt dafür aus, und {rs} nach rechts nennt die "
		"Punkte, die dir bleiben. Wenn du fertig bist, schließe ihn mit {b}.",
		"The skill tree. {tabprev} and {tabnext} change the branch, and the arrow keys go through its skills. {describe} "
		"reads the one you are on, and {click} spends the point on it. {pointsleft} says the points you have left. "
		"{escape} closes the tree."},
	.levelUpTreeLater = {
		"Du hast noch deinen Fertigkeitspunkt. Drücke {menu}: Wenn die Wertpunkte ausgegeben sind, öffnet es den "
		"Fertigkeitsbaum.",
		"You still have your skill point. {skilltree} opens the skill tree."},
	.levelUpToSheet = {
		"Dein Fertigkeitspunkt ist ausgegeben. Es bleiben Wertpunkte: Drücke {lb}, bis du bei deinem Charakterbildschirm "
		"bist; jedes Menü nennt seinen Namen.",
		"Your skill point is spent. Attribute points are left: {character} opens your character screen."},
	.levelUpSheetLater = {
		"Du hast noch Wertpunkte. Drücke {menu} und gehe mit {lb} oder {rb} zu deinem Charakterbildschirm; jedes Menü "
		"nennt seinen Namen.",
		"You still have attribute points. {character} opens your character screen."},
	.levelUpBind = {
		"Um eine Fertigkeit zu benutzen, lege sie auf eine Taste: Drücke im Fertigkeitsbaum auf der Fertigkeit {x} und "
		"dann die Taste, auf die du sie legen willst. Die Ansage jeder Fertigkeit nennt, auf welcher Taste sie liegt. "
		"Passive Fertigkeiten, etwa die Meisterschaften, wirken von selbst: Sie brauchen keine Taste und können auch "
		"keine haben. Mit LT und RT findest du hinter den Zweigen deiner Klasse die Seite {general}; sie enthält, was "
		"jeder Charakter hat, etwa Stadtportal und Identifizieren; du legst sie auf dieselbe Weise auf Tasten.",
		"To use a skill, close the tree and put it on a key: {skills}. {rightskills} opens the skills of your right "
		"hand, and {leftskills} those of your left. {assign1} puts the skill you are on under {skill1}, and the other "
		"skill keys work the same way. Passive skills, such as the masteries, work on their own and are not in the lists."},
	.kit = {
		"Du hast etwas zum Anziehen aufgehoben. Drücke {menu}, um die Menüs zu öffnen; sie öffnen sich auf deinem "
		"Inventar, und ich führe dich darin.",
		"You have picked up something to wear. {inventory} opens your inventory. I will guide you inside."},
	.kitOpen = {
		"Dein Inventar. {dpad} geht von Feld zu Feld, durch deinen Rucksack und das, was du anhast, und die Mod sagt, "
		"was jedes enthält. Auf einem Gegenstand liest {rs} nach oben seine Beschreibung und {rs} nach unten die Tasten, "
		"die du damit benutzen kannst, darunter die, die ihn anlegt. Ein Gegenstand, der \"nicht identifiziert\" sagt, "
		"kann erst getragen werden, wenn er identifiziert ist, mit einer Schriftrolle der Identifikation, die Akara "
		"verkauft.",
		"Your inventory. The arrow keys go from cell to cell, through your backpack and what you have on. {describe} "
		"reads an item's description, and {equip} puts it on. An unidentified item cannot be worn until it is "
		"identified, with a scroll of identify, which Akara sells."},
	.kitWorn = {
		"Du trägst ihn. Schließe das Inventar mit {b}, wenn du fertig bist.",
		"You have it on. {escape} closes the inventory."},
	.kitDone = {
		"Fertig. Was du auch aufhebst, im Inventar ziehst du es an. Zurück zu dem, was du getan hast:",
		"Whatever you pick up, you put it on in the inventory. Back to what you were doing:"},
	.levelUpDone = {
		"Fertig. Probiere jetzt einmal deine neue Fertigkeit aus: Drücke die Taste, auf die du sie gelegt hast, und "
		"höre, wie sie klingt. Immer wenn du eine Stufe aufsteigst, öffnet {menu} deinen Charakterbildschirm. Zurück zu "
		"dem, was du getan hast:",
		"To use your new skill, choose an enemy with {enemy} and press the key you put it on. Back to what you were "
		"doing:"},
	.waypointMenu = {
		"Das Wegpunktmenü. {dpad} nach oben und unten geht durch die Gebiete des Akts, die einen Wegpunkt haben: Bei "
		"denen, die unentdeckt sagen, hast du ihn noch nicht berührt, und das Gebiet, das du bist hier sagt, ist dieses. "
		"Auf einem entdeckten Gebiet bringt dich {a} sofort dorthin; LT und RT wechseln den Akt. Im Moment hast du nur "
		"diesen; der nächste ist in {plains}, hinter {moor}: Berühre ihn, und von da an reist du in einem Augenblick "
		"zwischen beiden. Schließe das Menü mit {b}.",
		"The waypoint menu. The up and down arrow keys go through the act's areas that have one. Undiscovered means you "
		"have not touched it yet, and you are here marks this one. {click} takes you to a discovered area, and {tabprev} "
		"and {tabnext} change the act. The next waypoint is in {plains}, past {moor}. {escape} closes the menu."},
	.routeStick = "{view} und {rs} nach unten",
	.routeButton = "{view} und {a}",
	.firstMessage = "Erste Meldung",
	.lastMessage = "Letzte Meldung",
	.den = "Höhle des Bösen",
	.moor = "Blutmoor",
	.plains = "Kalte Ebene",
	.portalTome = "Foliant des Stadtportals",
	.identifyTome = "Foliant der Identifikation",
	.generalSkills = "Allgemeine Fertigkeiten",
	.trade = "Handeln",
	.offer = {
		"Möchtest du das Tutorial von D2R Access, das dir zeigt, wie du die Mod benutzt? Drücke zweimal {a} (Kreuz auf "
		"PlayStation), um es zu beginnen, zweimal {b} (Kreis) für jetzt nicht oder zweimal {y} (Dreieck), damit ich nie "
		"wieder frage. Bis du antwortest, nimmt das Spiel keine Eingabe an.",
		"Do you want the D2R Access tutorial, which teaches you how to use the mod? Press {enter} twice to start it, "
		"{escape} twice for not now, or {backspace} twice to never be asked again. Until you answer, the game takes no "
		"input."},
	.offerLater = {
		"Vorerst kein Tutorial. Ich frage in einem späteren Spiel noch einmal.",
		"Vorerst kein Tutorial. Ich frage in einem späteren Spiel noch einmal."},
	.offerNever = {
		"Ich frage nicht mehr. Um das Tutorial zurückzuholen, schalte es in der Einstellungsliste ein, mit {view} und "
		"{rb}.",
		"I will not ask again. To have the tutorial back, turn it on in the settings list, with {settings}."},
};
}
