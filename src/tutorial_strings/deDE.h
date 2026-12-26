#pragma once
#include "tutorial_text.h"

// German (deDE): the tutorial's words.
namespace D2RAccess::TutorialText::Tables {
inline constexpr Texts deDE{
	.keyNames = {.shift = "Umschalt plus {}", .control = "Strg plus {}", .alt = "Alt plus {}", .tab = "Tab", .semicolon = "Semikolon", .apostrophe = "Apostroph", .home = "Pos1", .end = "Ende", .pageUp = "Bild auf", .pageDown = "Bild ab", .escape = "Esc", .enter = "Eingabe", .backspace = "Rücktaste"},
	.welcome = {
		"D2R-Access-Tutorial. Ich zeige dir, wie du dich mit der Mod zurechtfindest, bis die erste Quest erledigt ist. "
		"Jeder Schritt bittet dich, etwas zu tun; wenn du es getan hast, ertönt der Erledigt-Klang und der nächste "
		"Schritt folgt. {view} und {rs} nach links oder rechts gehen durch diese Meldungen; {view} und {up} springen zur "
		"ersten zurück. Bei der neuesten Meldung verlassen {view} und {rs} nach rechts den Schritt und beginnen den "
		"nächsten. Du kannst das Tutorial in der Einstellungsliste ausschalten, mit {view} und {rb}.",
		"D2R-Access-Tutorial. Jede Lektion zeigt dir ein paar Tasten und wartet, bis du sie benutzt; dann ertönt ein "
		"Klang und die nächste folgt. {msgprev} und {msgnext} gehen durch diese Meldungen zurück und vor, und {msgfirst} "
		"springt zur ersten. Bei der neuesten Meldung verlässt {msgnext} die Lektion und beginnt die nächste. {settings} "
		"öffnet die Einstellungsliste, in der du das Tutorial ausschalten kannst."},
	.steps = {
		// Vitals
		{
			"Erster Schritt: dein Zustand. Drücke {view} und {x}, um dein Leben und dein Mana zu hören.",
			"Dein Zustand. {life} sagt dein Leben an und {mana} dein Mana. Drücke eine der beiden Tasten."},
		// Radar
		{
			"Das Radar klingt in vier Richtungen, während sich deine Umgebung ändert; zum unteren Bildschirmrand hin klingt "
			"es tiefer. Ich spiele jetzt seine Klänge ab, jeden nach seinem Namen und seiner Bedeutung.",
			""},
		// Sounds
		{
			"[Neben dem Radar klingen Dinge in deiner Nähe|Dinge in deiner Nähe klingen], und zwar lauter, je näher sie "
			"sind: Personen, Orte und was am Boden liegt, die Gegenstände mit den Klängen, die du in der Einstellungsliste "
			"gewählt hast. [Bisher habe ich sie leise gehalten, damit du das Radar allein hören konntest. |]Ich spiele jeden "
			"nach seinem Namen ab.",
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
			"Auswählen. {town} nennt die nächste Person im Lager, dann die Richtung und die Entfernung in Metern. Die "
			"Richtung ist die Pfeiltaste, mit der du dorthin läufst, oder zwei Pfeiltasten zugleich. Drücke {town} noch "
			"einmal für die nächste Person, und {townback}, um eine zurückzugehen. Das Auswählen bewegt dich nie. Drücke "
			"{town}, bis du Warriv hörst."},
		// MeetWarriv
		{
			"Sprich mit Warriv. Die Richtungen des Scanners sind die Pfeiltasten der Tastatur: Drücke mit {ls} eine "
			"Achteldrehung im Uhrzeigersinn weiter, sein Oben ist also oben rechts. Er ist ein paar Schritte entfernt: Geh "
			"mit {ls} zu ihm, so wie der Scanner es gesagt hat, drücke {a} neben ihm und hör dir an, was er dir zu sagen "
			"hat. Wenn er fertig ist, schließe den Dialog mit {b}.",
			"Handeln. {act} geht zu dem, was du ausgewählt hast, und benutzt es: Es spricht an, öffnet, hebt auf oder "
			"schlägt zu. Wenn Warriv ausgewählt ist, drücke {act}. Wenn er fertig ist, schließt {escape} den Dialog."},
		// Objects
		{
			"",
			"Objekte. {object} nennt Truhen, Schreine, Türen und die Persönliche Truhe, in der du deine Gegenstände "
			"aufbewahrst. {objectback} geht eins zurück, und {objectnear} nimmt immer das nächstgelegene. Die anderen "
			"Auswahltasten funktionieren genauso. {act} benutzt das Objekt, und du hörst, was daraus wurde: zum Beispiel "
			"benutzt, oder abgelehnt, wenn das Spiel es nicht getan hat. Drücke jetzt {object}."},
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
			"Jetzt Akara, die Heilerin des Lagers: Sie hat die erste Quest. Drücke {town}, bis du sie hörst, dann {act}. Du "
			"läufst den ganzen Weg, egal wie weit, und wenn du nicht hinkommst, hörst du, warum. {stop} oder eine Pfeiltaste "
			"hält dich an. Wenn sie fertig ist, schließt {escape} den Dialog."},
		// LeaveTown
		{
			"Außerhalb des Lagers gibt es Monster, und jede Art hat ihren eigenen Klang. Bevor du gehst, spiele ich sie ab, "
			"jedes nach seinem Namen.",
			"Außerhalb des Lagers gibt es Monster, und jede Art hat ihren eigenen Klang. Bevor du gehst, spiele ich sie ab, "
			"jeden nach seinem Namen."},
		// Surroundings
		{
			"Du bist in {moor}. Im Freien verorten dich zwei Fragen: {view} und {b} geben einen Überblick über das Gelände, "
			"und {view} und {rs} nach oben die Beschreibung des Gebiets. Probiere den Überblick aus.",
			""},
		// Explore
		{
			"",
			"Du bist hier: {moor}. {explore} wählt das nächste unerkundete Gebiet, und {act} geht dorthin. Wiederhole "
			"beides, um dich an einem neuen Ort zurechtzufinden. Drücke {explore}, dann {act}."},
		// Fight
		{
			"Hier gibt es Monster: Sie klingen so, wie du es im Lager gehört hast, und der Scanner listet sie in einer "
			"eigenen Kategorie auf. Greife mit {a} an; deine anderen Fertigkeiten liegen auf den Tasten, die du ihnen "
			"gegeben hast. Der Doppelton des Zielsignals sagt dir, dass dein Angriff auf ein Monster gerichtet ist: Greife "
			"an, wenn du ihn hörst, und wenn es still bleibt, dreh dich in die Richtung, die der Scanner für das Monster "
			"nennt, bis es piept, damit kein Angriff an eine Wand oder ein Fass verschwendet wird. Wenn dein Leben sinkt, "
			"trinke einen Trank mit {dpad}. Auch was sie fallen lassen, klingt: Geh hin und drücke {a}, um es aufzuheben; "
			"Gold wird beim Darüberlaufen aufgehoben. Töte ein Monster.",
			"Kämpfen. {enemy} nennt den nächsten Gegner auf dem Bildschirm, und {enemynear} nimmt immer den nächstgelegenen. "
			"{act} geht zu ihm und schlägt einmal zu; drücke für jeden Schlag erneut. Wenn dein Leben niedrig ist, trinken "
			"{potion1} bis {potion4} die Tränke in deinem Gürtel. Sind hier keine Gegner, erkunde weiter mit {explore} und "
			"{act}. Töte ein Monster."},
		// Loot
		{
			"",
			"Beute. {loot} nennt, was am Boden liegt, das Nächste zuerst, und {act} hebt es auf. Gold wird beim "
			"Darüberlaufen aufgehoben. Drücke jetzt {loot}; liegt nichts am Boden, sagt es dir das."},
		// AssignSkill
		{
			"",
			"Fertigkeiten. Acht Tasten wirken sie: {skills}. Lege zuerst eine Fertigkeit auf eine Taste, wenn kein Monster "
			"in der Nähe ist. {rightskills} öffnet die Liste für die rechte Hand und {leftskills} die für die linke. Die "
			"Pfeiltasten gehen durch die Liste. {assign1} legt die Fertigkeit, auf der du bist, auf {skill1}, und mit den "
			"anderen Fertigkeitstasten geht es genauso. {escape} schließt die Liste."},
		// CastSkill
		{
			"",
			"Wirken. Wähle mit {enemy} einen Gegner und drücke dann die Taste deiner Fertigkeit. Sie wirkt auf den Gegner, "
			"und du gehst vorher näher heran, wenn es nötig ist. Mit Umschalt wirkst du von dort, wo du stehst: {still1} für "
			"die Fertigkeit auf {skill1}. Wirke jetzt eine Fertigkeit."},
		// Steer
		{
			"",
			"Abstand. Halte {toward}, um zu deinem Ziel zu gehen. Du bleibst daneben stehen, und {act} macht den Rest. Halte "
			"{away}, um vor den Gegnern um dich herum zurückzuweichen. Lass die Taste los, um stehen zu bleiben. {where} "
			"sagt, wo dein Ziel jetzt ist. Halte {toward} oder {away} einen Moment lang."},
		// FindDen
		{
			"Finde {den}. Die Karte wird für jedes Spiel neu erzeugt, also kann ihr Eingang nah oder fern sein. [Folge den "
			"Klängen des Radars oder den Wandtönen, wenn du sie an hast: Unerkundete Durchgänge und unerkundeter Boden "
			"führen zu neuem Gebiet, und das Radar sagt dir, wenn es einen neuen Ausgang verzeichnet, den der Scanner dann "
			"unter seinen Ausgängen listet. Suche dort nach {den}|Suche unter den Ausgängen des Scanners nach {den}]: Sobald "
			"sie gelistet ist, bringen dich der Weg und die Zielführung zu ihrem Eingang. Wenn du dich verirrst, zeigt dir "
			"die Kategorie unerkundetes Gebiet des Scanners, wohin du gehen sollst.",
			"Finde {den}. Erkunde mit {explore} und {act}, und drücke ab und zu {exit}, um die Ausgänge zu hören, die du "
			"gefunden hast. Wird dabei {den} genannt, bringt dich {act} hinein. Die Karte ist in jedem Spiel neu, also kann "
			"es nah oder weit sein. {questlog} öffnet das Questlog."},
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
			"Du bist hier: {den}. Töte jedes Monster darin. {enemy} findet die auf dem Bildschirm, und {explore} mit {act} "
			"bringt dich zu den übrigen. Das Spiel sagt, wie viele noch übrig sind."},
		// ReturnToTown
		{
			"{den} ist leer. Geh zurück ins Lager: Öffne das Inventar, benutze die Schriftrolle des Stadtportals und tritt "
			"mit {a} in das Portal. Du kannst auch mit dem Weg und der Zielführung zurücklaufen.",
			"{den} ist leer. Geh zurück ins Lager. {inventory} öffnet dein Inventar; drücke auf der Schriftrolle des "
			"Stadtportals {rightclick} und schließe dann das Inventar mit {escape}. Drücke {exit}, bis du das Portal hörst, "
			"dann {act}. Ohne Schriftrolle lauf denselben Weg zurück, Ausgang für Ausgang."},
		// Reward
		{
			"Sprich mit Akara für deine Belohnung, einen Fertigkeitspunkt: Drücke neben ihr {a}.",
			"Akara hat deine Belohnung, einen Fertigkeitspunkt. Drücke {town}, bis du sie hörst, dann {act}."},
		// Shop
		{
			"Akara verkauft auch Bücher, die Platz im Inventar sparen. Wähle in ihrem Menü {trade} mit {dpad} und drücke {a}; "
			"wenn du es geschlossen hast, sprich noch einmal mit ihr. Drinnen sage ich dir, wie du kaufst.",
			"Akara verkauft auch Bücher, die Platz im Inventar sparen. Geh in ihrem Menü mit den Pfeiltasten zu {trade} und "
			"drücke {click}. Wenn du das Menü geschlossen hast, sprich noch einmal mit ihr, mit {act}. Drinnen sage ich dir, "
			"wie du kaufst."},
		// SpendSkill
		{
			"Gib jetzt deinen Fertigkeitspunkt aus: Öffne den Fertigkeitsbaum mit {menu}. LT und RT wechseln den Zweig, "
			"{dpad} geht durch seine Fertigkeiten, und {a} gedrückt halten gibt den Punkt für die aus, auf der du bist. Wenn "
			"du fertig bist, schließe ihn mit {b}.",
			"Gib deinen Fertigkeitspunkt aus. {skilltree} öffnet den Fertigkeitsbaum. {tabprev} und {tabnext} wechseln den "
			"Zweig, die Pfeiltasten gehen durch seine Fertigkeiten, und {click} gibt den Punkt für die aus, auf der du bist. "
			"{escape} schließt den Baum."},
		// Waypoint
		{
			"Noch etwas, das dir das Spiel nicht sagt: Wegpunkte bewahren deinen Weg. Jedes Mal, wenn du zurückkommst, "
			"beginnst du im Lager, und ein fernes Gebiet erreichst du über seinen Wegpunkt, der erst dir gehört, wenn du ihn "
			"berührt hast. Das Lager hat seinen eigenen: Finde ihn in der Kategorie Wegpunkte des Scanners, lass dir den Weg "
			"beschreiben, folge der Zielführung und drücke {a} neben ihm, um sein Menü zu öffnen.",
			"Wegpunkte. Jedes Spiel beginnt im Lager, und ein Wegpunkt, den du berührt hast, bringt dich zurück in sein "
			"Gebiet. Auch sie nennt {exit}. Drücke {exit}, bis du den Wegpunkt des Lagers hörst, dann {act}, um sein Menü zu "
			"öffnen."},
		// Finished
		{
			"Tutorial abgeschlossen. [Du weißt, wie du dich zurechtfindest: Scanner, Weg, Zielführung und Radar. |]In den "
			"meisten Menüs sagt dir {rs} nach unten, was die Tasten dort tun: Probiere es in jedem Menü, das dir neu ist, "
			"etwa in der Persönlichen Truhe. In der Einstellungsliste, mit {view} und {rb}, wählst du, was die Mod sagt und "
			"abspielt. Ab jetzt gehört das Spiel dir.",
			"Tutorial abgeschlossen. {settings} öffnet die Einstellungsliste, in der du wählst, was die Mod sagt und "
			"abspielt; ihr Klangglossar spielt jeden Klang nach seinem Namen ab. {run} wechselt zwischen Laufen und Gehen, "
			"für {act} und die Pfeiltasten. Sind Freunde im Spiel, nennt sie {player}, und {act} geht zu dem, den du "
			"ausgewählt hast."}},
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
	.enemyCues = {"Monster: Die nächsten knurren, lauter, je näher sie sind",
		"Monster, das aus der Ferne angreift, etwa ein Bogenschütze",
		"Schamane, der tote Monster wieder zum Leben erweckt: Töte ihn zuerst",
		"Elite: ein Champion, ein einzigartiges Monster oder ein Boss",
		"In Reichweite: Ein Monster ist in die Reichweite deines Angriffs gekommen",
		"Zielsignal: Dein Angriff ist auf ein Monster gerichtet, das du siehst"},
	.leaveTask = {
		"Verlasse jetzt das Lager allein, mit dem, was du gelernt hast: Finde unter den Ausgängen des Scanners {moor}, "
		"frag nach dem Weg, folge der Zielführung und überquere den Ausgang.",
		"Jetzt der Weg hinaus. {exit} nennt jeden Ausgang danach, wohin er führt. Drücke {exit}, bis du {moor} hörst, "
		"dann {act}."},
	.auditionAgain = {
		"Sie kommen nacheinander; du musst nichts drücken. Um einen Klang noch einmal zu hören, drücke {view} und {rs} "
		"nach links: Der nächste wartet dann, bis {view} und {rs} nach rechts. Später spielt das Zurückgehen durch diese "
		"Meldungen jeden Klang noch einmal ab.",
		"Sie kommen nacheinander. {msgprev} spielt den letzten noch einmal ab und wartet, und {msgnext} macht weiter."},
	.auditionWait = {
		"Nach jedem Klang spielen {view} und {rs} nach links ihn noch einmal ab, und {view} und {rs} nach rechts geht "
		"zum nächsten weiter. Später spielt das Zurückgehen durch diese Meldungen jeden Klang noch einmal ab.",
		"Nach jedem Klang spielt {msgprev} ihn noch einmal ab, und {msgnext} geht zum nächsten weiter."},
	.portalButton = {
		"Schneller: {portal} öffnet sofort ein Stadtportal, ohne das Inventar, solange du eine Schriftrolle oder einen "
		"Foliant des Stadtportals bei dir hast.",
		""},
	.gold = {
		"Du hast Gold aufgehoben; es wird beim Darüberlaufen aufgehoben. Wenn du stirbst, verlierst du einen Teil des "
		"Goldes, das du bei dir trägst, aber Gold in der Persönlichen Truhe ist sicher. Zurück im Lager öffne die "
		"Persönliche Truhe und zahle ein, was du nicht brauchst.",
		"Du hast Gold aufgehoben. Wenn du stirbst, verlierst du einen Teil des Goldes, das du bei dir trägst, aber Gold "
		"in der Persönlichen Truhe ist sicher. Zurück im Lager öffne die Persönliche Truhe mit {object} und {act} und "
		"zahle ein, was du nicht brauchst."},
	.shop = {
		"Ein Laden. Was er verkauft, steht auf einer Seite, in Reitern, die du mit LT und RT wechselst, und dein "
		"Inventar auf der anderen. {dpad} geht von Feld zu Feld, und {rs} nach oben liest die Beschreibung des "
		"Gegenstands. Suche einen {portaltome} und einen {idtome}, die Akara verkauft; drücke auf einem davon {a} und "
		"bestätige, um ihn zu kaufen, wenn du das Gold hast. Jeder fasst bis zu 20 Schriftrollen auf einem Platz von "
		"einer Spalte Breite und zwei Zeilen Höhe, und die Schriftrollen seiner Art, die du danach kaufst, kommen "
		"hinein; einzelne Schriftrollen belegen je ein Feld und füllen das Inventar schnell. Eine Schriftrolle der "
		"Identifikation zeigt, was ein nicht identifizierter Gegenstand ist: Benutze sie und wähle dann den Gegenstand. "
		"Schließe den Laden mit {b}. Auch wenn du nichts kaufst, geht das Tutorial weiter; die Bücher können warten.",
		"Ein Laden. Seine Waren stehen auf einer Seite, in Reitern, die du mit {tabprev} und {tabnext} wechselst, und "
		"dein Inventar auf der anderen. Die Pfeiltasten gehen von Feld zu Feld, und {describe} liest die Beschreibung "
		"eines Gegenstands. Suche einen {portaltome} und einen {idtome}, die Akara verkauft; {rightclick} kauft das, "
		"worauf du bist, wenn du das Gold hast. Ein Buch fasst 20 Schriftrollen auf zwei Feldern, einzelne Schriftrollen "
		"belegen je ein Feld. {escape} schließt den Laden. Du musst nichts kaufen: Das Tutorial geht weiter."},
	.levelUp = {
		"Du bist eine Stufe aufgestiegen: Du hast Wertpunkte und einen Fertigkeitspunkt auszugeben. Drücke {menu}: Dein "
		"Charakterbildschirm oder dein Fertigkeitsbaum öffnet sich; ich führe dich darin.",
		"Du bist eine Stufe aufgestiegen: Du hast Wertpunkte und einen Fertigkeitspunkt auszugeben. {character} öffnet "
		"deinen Charakterbildschirm und {skilltree} den Fertigkeitsbaum. Drinnen führe ich dich."},
	.levelUpSheet = {
		"Dein Charakterbildschirm. Du bist auf dem Plus von Stärke: {dpad} nach oben und unten gehen durch die vier "
		"Attribute, und {a} gedrückt halten gibt einen Punkt für das aus, auf dem du bist; {x} gedrückt halten gibt fünf "
		"auf einmal aus. {rs} nach oben und unten lesen deine Werte Zeile für Zeile, und nach rechts nennt die Punkte, "
		"die dir bleiben.",
		"Dein Charakterbildschirm. Die Pfeiltasten gehen zum Plus jedes Attributs, und {click} gibt einen Punkt dafür "
		"aus. {describe} liest die Beschreibung der Zeile, auf der du bist."},
	.levelUpSwitch = {
		"Deine Wertpunkte sind ausgegeben. Jetzt dein Fertigkeitspunkt: Drücke {rb}, bis du beim Fertigkeitsbaum bist; "
		"jedes Menü nennt seinen Namen.",
		"Deine Wertpunkte sind ausgegeben. Jetzt dein Fertigkeitspunkt: {skilltree} öffnet den Fertigkeitsbaum."},
	.levelUpTree = {
		"Der Fertigkeitsbaum. LT und RT wechseln den Zweig, {dpad} geht durch seine Fertigkeiten, und {rs} nach oben "
		"liest die, auf der du bist. {a} gedrückt halten gibt den Punkt dafür aus, und {rs} nach rechts nennt die "
		"Punkte, die dir bleiben. Wenn du fertig bist, schließe ihn mit {b}.",
		"Der Fertigkeitsbaum. {tabprev} und {tabnext} wechseln den Zweig, und die Pfeiltasten gehen durch seine "
		"Fertigkeiten. {describe} liest die, auf der du bist, und {click} gibt den Punkt dafür aus. {pointsleft} nennt "
		"die Punkte, die dir bleiben. {escape} schließt den Baum."},
	.levelUpTreeLater = {
		"Du hast noch deinen Fertigkeitspunkt. Drücke {menu}: Wenn die Wertpunkte ausgegeben sind, öffnet es den "
		"Fertigkeitsbaum.",
		"Du hast noch deinen Fertigkeitspunkt. {skilltree} öffnet den Fertigkeitsbaum."},
	.levelUpToSheet = {
		"Dein Fertigkeitspunkt ist ausgegeben. Es bleiben Wertpunkte: Drücke {lb}, bis du bei deinem Charakterbildschirm "
		"bist; jedes Menü nennt seinen Namen.",
		"Dein Fertigkeitspunkt ist ausgegeben. Es bleiben Wertpunkte: {character} öffnet deinen Charakterbildschirm."},
	.levelUpSheetLater = {
		"Du hast noch Wertpunkte. Drücke {menu} und gehe mit {lb} oder {rb} zu deinem Charakterbildschirm; jedes Menü "
		"nennt seinen Namen.",
		"Du hast noch Wertpunkte. {character} öffnet deinen Charakterbildschirm."},
	.levelUpBind = {
		"Um eine Fertigkeit zu benutzen, lege sie auf eine Taste: Drücke im Fertigkeitsbaum auf der Fertigkeit {x} und "
		"dann die Taste, auf die du sie legen willst. Die Ansage jeder Fertigkeit nennt, auf welcher Taste sie liegt. "
		"Passive Fertigkeiten, etwa die Meisterschaften, wirken von selbst: Sie brauchen keine Taste und können auch "
		"keine haben. Mit LT und RT findest du hinter den Zweigen deiner Klasse die Seite {general}; sie enthält, was "
		"jeder Charakter hat, etwa Stadtportal und Identifizieren; du legst sie auf dieselbe Weise auf Tasten.",
		"Um eine Fertigkeit zu benutzen, schließe den Baum und lege sie auf eine Taste: {skills}. {rightskills} öffnet "
		"die Fertigkeiten der rechten Hand und {leftskills} die der linken. {assign1} legt die Fertigkeit, auf der du "
		"bist, auf {skill1}, und mit den anderen Fertigkeitstasten geht es genauso. Passive Fertigkeiten, etwa die "
		"Meisterschaften, wirken von selbst und stehen nicht in den Listen."},
	.kit = {
		"Du hast etwas zum Anziehen aufgehoben. Drücke {menu}, um die Menüs zu öffnen; sie öffnen sich auf deinem "
		"Inventar, und ich führe dich darin.",
		"Du hast etwas zum Anziehen aufgehoben. {inventory} öffnet dein Inventar. Drinnen führe ich dich."},
	.kitOpen = {
		"Dein Inventar. {dpad} geht von Feld zu Feld, durch deinen Rucksack und das, was du anhast, und die Mod sagt, "
		"was jedes enthält. Auf einem Gegenstand liest {rs} nach oben seine Beschreibung und {rs} nach unten die Tasten, "
		"die du damit benutzen kannst, darunter die, die ihn anlegt. Ein Gegenstand, der \"nicht identifiziert\" sagt, "
		"kann erst getragen werden, wenn er identifiziert ist, mit einer Schriftrolle der Identifikation, die Akara "
		"verkauft.",
		"Dein Inventar. Die Pfeiltasten gehen von Feld zu Feld, durch deinen Rucksack und das, was du anhast. {describe} "
		"liest die Beschreibung eines Gegenstands, und {equip} legt ihn an. Ein nicht identifizierter Gegenstand kann "
		"erst getragen werden, wenn er identifiziert ist, mit einer Schriftrolle der Identifikation, die Akara verkauft."},
	.kitWorn = {
		"Du trägst ihn. Schließe das Inventar mit {b}, wenn du fertig bist.",
		"Du trägst ihn. {escape} schließt das Inventar."},
	.kitDone = {
		"Fertig. Was du auch aufhebst, im Inventar ziehst du es an. Zurück zu dem, was du getan hast:",
		"Was du auch aufhebst, im Inventar ziehst du es an. Zurück zu dem, was du getan hast:"},
	.levelUpDone = {
		"Fertig. Probiere jetzt einmal deine neue Fertigkeit aus: Drücke die Taste, auf die du sie gelegt hast, und "
		"höre, wie sie klingt. Immer wenn du eine Stufe aufsteigst, öffnet {menu} deinen Charakterbildschirm. Zurück zu "
		"dem, was du getan hast:",
		"Um deine neue Fertigkeit zu benutzen, wähle mit {enemy} einen Gegner und drücke die Taste, auf die du sie "
		"gelegt hast. Zurück zu dem, was du getan hast:"},
	.waypointMenu = {
		"Das Wegpunktmenü. {dpad} nach oben und unten geht durch die Gebiete des Akts, die einen Wegpunkt haben: Bei "
		"denen, die unentdeckt sagen, hast du ihn noch nicht berührt, und das Gebiet, das du bist hier sagt, ist dieses. "
		"Auf einem entdeckten Gebiet bringt dich {a} sofort dorthin; LT und RT wechseln den Akt. Im Moment hast du nur "
		"diesen; der nächste ist in {plains}, hinter {moor}: Berühre ihn, und von da an reist du in einem Augenblick "
		"zwischen beiden. Schließe das Menü mit {b}.",
		"Das Wegpunktmenü. Die Pfeiltasten nach oben und unten gehen durch die Gebiete des Akts, die einen Wegpunkt "
		"haben. Unentdeckt heißt, dass du ihn noch nicht berührt hast, und du bist hier bezeichnet diesen. {click} "
		"bringt dich in ein entdecktes Gebiet, und {tabprev} und {tabnext} wechseln den Akt. Der nächste Wegpunkt ist in "
		"{plains}, hinter {moor}. {escape} schließt das Menü."},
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
		"Möchtest du das Tutorial von D2R Access, das dir zeigt, wie du die Mod benutzt? Drücke zweimal {enter}, um es "
		"zu beginnen, zweimal {escape} für jetzt nicht oder zweimal {backspace}, damit ich nie wieder frage. Bis du "
		"antwortest, nimmt das Spiel keine Befehle an."},
	.offerLater = {
		"Vorerst kein Tutorial. Ich frage in einem späteren Spiel noch einmal.",
		"Vorerst kein Tutorial. Ich frage in einem späteren Spiel noch einmal."},
	.offerNever = {
		"Ich frage nicht mehr. Um das Tutorial zurückzuholen, schalte es in der Einstellungsliste ein, mit {view} und "
		"{rb}.",
		"Ich frage nicht mehr. Um das Tutorial zurückzuholen, schalte es in der Einstellungsliste ein, mit {settings}."},
};
}
