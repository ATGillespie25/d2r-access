#pragma once
#include "tutorial_text.h"

// Polish (plPL): the tutorial's words.
namespace D2RAccess::TutorialText::Tables {
inline constexpr Texts plPL{
	.keyNames = {.shift = "Shift plus {}", .control = "Control plus {}", .alt = "Alt plus {}", .tab = "Tab", .semicolon = "semicolon", .apostrophe = "apostrophe", .home = "Home", .end = "End", .pageUp = "Page Up", .pageDown = "Page Down", .escape = "Escape", .enter = "Enter", .backspace = "Backspace"},
	.welcome = {
		"Samouczek D2R Access. Pokażę ci, jak odnajdywać drogę z pomocą moda, aż do ukończenia pierwszego zadania. Każdy "
		"krok prosi cię o zrobienie czegoś; gdy to zrobisz, rozbrzmi dźwięk ukończonego kroku i nadejdzie następny. "
		"{view} i {rs} w lewo lub w prawo przechodzą przez te komunikaty; {view} i {up} wracają do pierwszego. Samouczek "
		"możesz wyłączyć na liście ustawień, przez {view} i {rb}.",
		"D2R Access tutorial. Each lesson teaches a few keys and waits until you use them; then a sound plays and the "
		"next one comes. {msgprev} and {msgnext} go back and forth through these messages, and {msgfirst} goes to the "
		"first. On the newest message, {msgnext} leaves the lesson and starts the next one. {settings} opens the "
		"settings list, where you can turn the tutorial off."},
	.steps = {
		// Vitals
		{
			"Pierwszy krok: twój stan. Naciśnij {view} i {x}, aby usłyszeć swoje zdrowie i manę.",
			"Your state. {life} says your life, and {mana} your mana. Press either one."},
		// Radar
		{
			"Radar brzmi w czterech kierunkach, gdy zmienia się otoczenie; w stronę dołu ekranu brzmi niżej. Teraz odtworzę "
			"jego dźwięki, każdy po jego nazwie i znaczeniu.",
			""},
		// Sounds
		{
			"[Oprócz radaru rzeczy|Rzeczy] w pobliżu brzmią z miejsca, w którym są, tym głośniej, im są bliżej: ludzie, "
			"miejsca i to, co leży na ziemi, przedmioty z dźwiękami, które wybrałeś na liście ustawień. [Dotąd trzymałem je "
			"cicho, żebyś mógł usłyszeć sam radar. |]Odtworzę każdą po jej nazwie.",
			""},
		// Scanner
		{
			"Skaner. Wymienia to, co jest na mapie, według kategorii: wyjścia, NPC, punkty podróży i inne, od najbliższego, "
			"z odległością i kierunkiem. Przy {rs} góra i dół zmieniają kategorię, a lewo i prawo przechodzą przez nią. "
			"Znajdź Warriva w kategorii NPC: to ten, który jest najbliżej ciebie.",
			""},
		// Choose
		{
			"",
			"Choosing. {town} names the nearest person in the camp, then the direction and the distance in yards. The "
			"direction is the arrow key that walks there, or two arrow keys held together. Press {town} again for the next "
			"person, and {townback} to go back one. Choosing never moves you. Press {town} until you hear Warriv."},
		// MeetWarriv
		{
			"Porozmawiaj z Warrivem. Kierunki skanera to strzałki klawiatury: za pomocą {ls} idź o jedną ósmą obrotu dalej "
			"zgodnie z ruchem wskazówek zegara, więc jego góra to góra i prawo. Jest kilka kroków stąd: podejdź do niego za "
			"pomocą {ls}, tak jak powiedział skaner, naciśnij {a} obok niego i posłuchaj, co ma ci do powiedzenia. Gdy "
			"skończy, zamknij dialog przez {b}.",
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
			"Teraz Akara, uzdrowicielka obozu: ma pierwsze zadanie. Jest dalej; znajdź ją w kategorii NPC skanera.",
			""},
		// Route
		{
			"Trasa. Mówi ci, jak dojść do tego, co wskazał skaner, w kierunkach i odległościach, tak jak zaplanowałbyś to na "
			"minimapie; nie idzie za ciebie. Gdy Akara jest wskazana, naciśnij {route}.",
			""},
		// Beacon
		{
			"Prowadzenie. Wysyła sygnały w stronę tego, co wskazał skaner, i prowadzi cię po drodze, ale idziesz ty. "
			"Naciśnij {view} i {lb}, aby podążać za Akarą, i idź w stronę sygnałów, aż do niej dotrzesz; kolejne naciśnięcie "
			"puszcza cel.",
			""},
		// Talk
		{
			"Porozmawiaj z Akarą: obok niej naciśnij {a}. Ma dla ciebie zadanie. Gdy skończy, zamknij dialog przez {b}.",
			"Now Akara, the camp's healer: she has the first quest. Press {town} until you hear her, then {act}. You walk "
			"the whole way, however far, and if you cannot get there, you hear why. {stop} or any arrow key stops you. When "
			"she has finished, {escape} closes the dialogue."},
		// LeaveTown
		{
			"Poza obozem są potwory, a każdy rodzaj brzmi po swojemu, z miejsca, w którym jest. Zanim wyjdziesz, odtworzę "
			"je, każdy po jego nazwie.",
			"Outside the camp there are monsters, and each kind has its own sound. Before you go, I will play them, each "
			"after its name."},
		// Surroundings
		{
			"Jesteś w: {moor}. Na zewnątrz zorientują cię dwa pytania: {view} i {b} dają przegląd terenu, a {view} i {rs} w "
			"górę opis obszaru. Wypróbuj przegląd.",
			""},
		// Explore
		{
			"",
			"You are in {moor}. {explore} chooses the nearest ground you have not explored, and {act} walks there. Repeat "
			"the two to find your way in a new place. Press {explore}, then {act}."},
		// Fight
		{
			"Są tu potwory: brzmią tak, jak słyszałeś w obozie, a skaner wymienia je w osobnej kategorii. Atakuj przez {a}; "
			"twoje inne umiejętności są na przyciskach, które im przypisałeś. Podwójny sygnał celownika mówi, że twój atak "
			"jest wycelowany w potwora: atakuj, gdy go usłyszysz, a jeśli milczy, obróć się w stronę warczenia, aż zabrzmi, "
			"by nie zmarnować ataku na ścianę czy beczkę. Gdy twoje zdrowie spada, wypij miksturę przez {dpad}. To, co "
			"upuszczą, brzmi z miejsca, w którym leży: podejdź i naciśnij {a}, aby to podnieść; złoto podnosi się, gdy się "
			"po nim przejdzie. Zabij potwora.",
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
			"Znajdź: {den}. Mapa jest tworzona od nowa w każdej grze, więc jej wejście może być blisko lub daleko. [Podążaj "
			"za dźwiękami radaru albo za tonami ścian, jeśli masz je włączone: niezbadane przejścia i niezbadana podłoga "
			"prowadzą do nowego terenu, a radar mówi ci, gdy zapisze nowe wyjście, które skaner potem wymienia wśród swoich "
			"wyjść. Szukaj tam: {den}|Szukaj wśród wyjść skanera: {den}]. Gdy znajdzie się na liście, trasa i prowadzenie "
			"zaprowadzą cię do wejścia. Jeśli się zgubisz, kategoria niezbadany obszar skanera pokaże ci, dokąd iść.",
			"Find {den}. Explore with {explore} and {act}, and press {exit} now and then to hear the ways out you have "
			"found. When it names {den}, {act} takes you in. The map is new in every game, so it may be near or far. "
			"{questlog} opens the quest log."},
		// DenRooms
		{
			"Jesteś w: {den}. W jaskiniach i lochach mod zna pokoje: {view} i {y} podają wyjścia z pokoju, w którym jesteś. "
			"Wypróbuj to teraz.",
			""},
		// ClearDen
		{
			"Gdy wejdziesz do każdego pokoju, usłyszysz, czy jego części są jeszcze niezbadane. Zabij każdego potwora w: "
			"{den}; gra mówi, ilu zostało. Kategoria niezbadany obszar skanera pomaga ci nie pominąć żadnego.",
			"You are in {den}. Kill every monster in it. {enemy} finds those on screen, and {explore} with {act} takes you "
			"to the rest. The game says how many are left."},
		// ReturnToTown
		{
			"Brak już potworów w: {den}. Wróć do obozu: otwórz ekwipunek, użyj zwoju miejskiego portalu i wejdź do portalu "
			"przez {a}. Możesz też wrócić pieszo z trasą i prowadzeniem.",
			"{den} is clear. Go back to the camp. {inventory} opens your inventory; on the town portal scroll, press "
			"{rightclick}, then close the inventory with {escape}. Press {exit} until you hear the portal, then {act}. "
			"Without a scroll, walk back the same way, exit by exit."},
		// Reward
		{
			"Porozmawiaj z Akarą, aby odebrać nagrodę, punkt umiejętności: obok niej naciśnij {a}.",
			"Akara has your reward, a skill point. Press {town} until you hear her, then {act}."},
		// Shop
		{
			"Akara sprzedaje też księgi, które oszczędzają miejsce w ekwipunku. W jej menu wybierz: {trade} przez {dpad}, a "
			"potem naciśnij {a}; jeśli je zamknąłeś, porozmawiaj z nią jeszcze raz. W środku powiem ci, jak kupować.",
			"Akara also sells tomes, which save room in your inventory. In her menu, go to {trade} with the arrow keys and "
			"press {click}. If you closed the menu, talk to her again with {act}. Inside, I will tell you how to buy."},
		// SpendSkill
		{
			"Teraz wydaj punkt umiejętności: otwórz drzewo umiejętności przez {menu}. LT i RT zmieniają gałąź, {dpad} "
			"przechodzi przez jej umiejętności, a przytrzymanie {a} wydaje punkt na tę, na której jesteś. Gdy skończysz, "
			"zamknij je przez {b}.",
			"Spend your skill point. {skilltree} opens the skill tree. {tabprev} and {tabnext} change the branch, the arrow "
			"keys go through its skills, and {click} spends the point on the one you are on. {escape} closes the tree."},
		// Waypoint
		{
			"Jeszcze jedno, czego gra ci nie mówi: punkty podróży strzegą twojej drogi. Za każdym razem, gdy wracasz do gry, "
			"zaczynasz w obozie, a do odległego obszaru dociera się przez jego punkt podróży, który jest twój dopiero, gdy "
			"go dotkniesz. Obóz ma swój własny: znajdź go w kategorii punktów podróży skanera, poproś o trasę, idź za "
			"prowadzeniem i naciśnij {a} obok niego, aby otworzyć jego menu.",
			"Waypoints. Every game starts in the camp, and a waypoint you have touched takes you back to its area. {exit} "
			"names them too. Press {exit} until you hear the camp's waypoint, then {act} to open its menu."},
		// Finished
		{
			"Samouczek ukończony. [Wiesz, jak odnajdywać drogę: skaner, trasa, prowadzenie i radar. |]W większości menu {rs} "
			"w dół mówi, do czego służą tam przyciski: wypróbuj to w każdym menu, które jest dla ciebie nowe, na przykład w "
			"skrzyni osobistej. Na liście ustawień, przez {view} i {rb}, wybierasz, co mod mówi i odtwarza. Od teraz gra "
			"należy do ciebie.",
			"Tutorial complete. {settings} opens the settings list, where you choose what the mod says and plays; its sound "
			"glossary plays each sound after its name. {run} switches between running and walking, for {act} and the arrow "
			"keys. With friends in the game, {player} names them, and {act} walks to the one you chose."}},
	.radarTask = {
		"Teraz idź przez {ls}, aż usłyszysz ścianę.",
		""},
	.cues = {"Przejście: otwór prowadzący do innego pokoju lub do wyjścia",
		"Niezbadane przejście: przejście z dwoma piskami na końcu; prowadzi do terenu, którego jeszcze nie widziałeś",
		"Wolna podłoga: możesz iść w tę stronę; dalej może być cokolwiek, także przejście",
		"Niezbadana podłoga: podłoga z dwoma piskami; w tę stronę leży teren, którego jeszcze nie widziałeś",
		"Ściana: blokuje ci drogę",
		"Drzwi: otwierają się, by cię przepuścić",
		"Mała przeszkoda: coś małego na twojej drodze, co możesz obejść"},
	.worldCues = {"Postać, ktoś do rozmowy",
		"Postać z wykrzyknikiem: ma coś dla ciebie",
		"Skrzynia osobista, skrzynia, w której trzymasz swoje przedmioty",
		"Schody, wejście lub portal",
		"Krawędź obszaru, droga do innego obszaru",
		"Niezbadany obszar",
		"Złoto na ziemi",
		"Mikstura na ziemi",
		"Przedmiot na ziemi, który możesz założyć, na przykład broń"},
	.worldTask = {
		"Teraz zabrzmią te wokół ciebie. Jeśli nie wiesz, czym jest dany dźwięk, skaner powie ci, co tam jest, a każdy "
		"dźwięk można wyłączyć na liście ustawień.",
		""},
	.enemyCues = {"Monster: the nearest ones growl, louder the closer they are",
		"Potwór atakujący z daleka, na przykład łucznik",
		"Szaman wskrzeszający martwe potwory: zabij go jako pierwszego",
		"Elita: czempion, unikatowy potwór lub boss",
		"W zasięgu: potwór wszedł w zasięg twojego ataku",
		"Celownik: twój atak jest wycelowany w potwora, którego widzisz"},
	.leaveTask = {
		"Teraz opuść obóz sam, z tym, czego się nauczyłeś: wśród wyjść skanera znajdź: {moor}, poproś o trasę, podążaj "
		"za prowadzeniem i przekrocz wyjście.",
		"Now the way out. {exit} names each exit by where it leads. Press {exit} until you hear {moor}, then {act}."},
	.auditionAgain = {
		"Następują jeden po drugim; nie musisz niczego naciskać. Aby usłyszeć dźwięk jeszcze raz, naciśnij {view} i {rs} "
		"w lewo: następny czeka wtedy do {view} i {rs} w prawo. Później cofanie się po tych komunikatach odtwarza każdy "
		"dźwięk ponownie.",
		"They play one after another. {msgprev} plays the last one again and waits, and {msgnext} goes on."},
	.auditionWait = {
		"Po każdym dźwięku {view} i {rs} w lewo odtwarzają go jeszcze raz, a {view} i {rs} w prawo przechodzą do "
		"następnego. Później cofanie się po tych komunikatach odtwarza każdy dźwięk ponownie.",
		"After each sound, {msgprev} plays it again, and {msgnext} goes on to the next."},
	.portalButton = {
		"Szybciej: {portal} otwiera miejski portal od razu, bez ekwipunku, dopóki masz przy sobie zwój miejskiego "
		"portalu lub księgę miejskiego portalu.",
		""},
	.gold = {
		"Podniosłeś złoto; podnosi się je, gdy się po nim przejdzie. Gdy umrzesz, tracisz część złota, które nosisz przy "
		"sobie, ale złoto w skrzyni jest bezpieczne. Po powrocie do obozu otwórz skrzynię osobistą i wpłać to, czego nie "
		"potrzebujesz.",
		"You picked up gold. When you die, you lose part of the gold you carry, but gold in the stash is safe. Back in "
		"the camp, open the stash with {object} and {act}, and deposit what you do not need."},
	.shop = {
		"Sklep. To, co sprzedaje, jest po jednej stronie, w kartach, które zmieniają LT i RT, a twój ekwipunek po "
		"drugiej. {dpad} przechodzi z pola na pole, a {rs} w górę czyta opis przedmiotu. Poszukaj: {portaltome} i "
		"{idtome}, które sprzedaje Akara; na jednej z nich naciśnij {a} i potwierdź, aby kupić, jeśli masz złoto. Każda "
		"mieści do 20 zwojów na miejscu szerokim na jedną kolumnę i wysokim na dwa wiersze, a zwoje jej rodzaju, które "
		"kupisz potem, trafiają do niej; luźne zwoje zajmują po jednym polu i szybko zapełniają ekwipunek. Zwój "
		"identyfikacji pokazuje, czym jest niezidentyfikowany przedmiot: użyj go, a potem wybierz przedmiot. Zamknij "
		"sklep przez {b}. Nawet jeśli nic nie kupisz, samouczek pójdzie dalej; księgi mogą poczekać.",
		"A shop. Its goods are on one side, in tabs that {tabprev} and {tabnext} change, and your inventory is on the "
		"other. The arrow keys go from cell to cell, and {describe} reads an item's description. Look for a {portaltome} "
		"and a {idtome}, which Akara sells; {rightclick} buys the one you are on, if you have the gold. A tome holds 20 "
		"scrolls in two cells, while loose scrolls take a cell each. {escape} closes the shop. You need not buy "
		"anything: the tutorial goes on."},
	.levelUp = {
		"Awansowałeś na wyższy poziom: masz punkty atrybutów i punkt umiejętności do wydania. Naciśnij {menu}: otworzy "
		"się ekran postaci albo drzewo umiejętności; poprowadzę cię w środku.",
		"You have gone up a level: you have attribute points and a skill point to spend. {character} opens your "
		"character screen, and {skilltree} the skill tree. I will guide you inside."},
	.levelUpSheet = {
		"Twój ekran postaci. Jesteś na plusie Siły: {dpad} w górę i w dół przechodzą przez cztery atrybuty, a "
		"przytrzymanie {a} wydaje punkt na ten, na którym jesteś; przytrzymanie {x} wydaje pięć naraz. {rs} w górę i w "
		"dół czytają twoje statystyki wiersz po wierszu, a w prawo mówi, ile punktów ci zostało.",
		"Your character screen. The arrow keys go to each attribute's plus, and {click} spends a point on it. {describe} "
		"reads the description of the line you are on."},
	.levelUpSwitch = {
		"Twoje punkty atrybutów są wydane. Teraz twój punkt umiejętności: naciskaj {rb}, aż dojdziesz do drzewa "
		"umiejętności; każde menu mówi swoją nazwę.",
		"Your attribute points are spent. Now your skill point: {skilltree} opens the skill tree."},
	.levelUpTree = {
		"Drzewo umiejętności. LT i RT zmieniają gałąź, {dpad} przechodzi przez jej umiejętności, a {rs} w górę czyta tę, "
		"na której jesteś. Przytrzymanie {a} wydaje na nią punkt, a {rs} w prawo mówi, ile punktów ci zostało. Gdy "
		"skończysz, zamknij je przez {b}.",
		"The skill tree. {tabprev} and {tabnext} change the branch, and the arrow keys go through its skills. {describe} "
		"reads the one you are on, and {click} spends the point on it. {pointsleft} says the points you have left. "
		"{escape} closes the tree."},
	.levelUpTreeLater = {
		"Nadal masz swój punkt umiejętności. Naciśnij {menu}: gdy atrybuty są wydane, otwiera drzewo umiejętności.",
		"You still have your skill point. {skilltree} opens the skill tree."},
	.levelUpToSheet = {
		"Twój punkt umiejętności jest wydany. Zostały punkty atrybutów: naciskaj {lb}, aż dojdziesz do ekranu postaci; "
		"każde menu mówi swoją nazwę.",
		"Your skill point is spent. Attribute points are left: {character} opens your character screen."},
	.levelUpSheetLater = {
		"Nadal masz punkty atrybutów. Naciśnij {menu} i przejdź przez {lb} lub {rb} do ekranu postaci; każde menu mówi "
		"swoją nazwę.",
		"You still have attribute points. {character} opens your character screen."},
	.levelUpBind = {
		"Aby użyć umiejętności, przypisz ją do przycisku: w drzewie umiejętności, na umiejętności, naciśnij {x}, a potem "
		"przycisk, do którego ma trafić. Odczyt każdej umiejętności mówi, na którym przycisku jest. Umiejętności "
		"pasywne, takie jak biegłości, działają same: nie potrzebują przycisku i nie mogą go mieć. Przyciskami LT i RT, "
		"za gałęziami twojej klasy, wchodzisz na stronę {general}; zawiera to, co ma każda postać, na przykład Miejski "
		"portal i Identyfikację; przypisujesz je do przycisków tak samo.",
		"To use a skill, close the tree and put it on a key: {skills}. {rightskills} opens the skills of your right "
		"hand, and {leftskills} those of your left. {assign1} puts the skill you are on under {skill1}, and the other "
		"skill keys work the same way. Passive skills, such as the masteries, work on their own and are not in the lists."},
	.kit = {
		"Podniosłeś coś do noszenia. Naciśnij {menu}, aby otworzyć menu; otwierają się na twoim ekwipunku, a ja "
		"poprowadzę cię w środku.",
		"You have picked up something to wear. {inventory} opens your inventory. I will guide you inside."},
	.kitOpen = {
		"Twój ekwipunek. {dpad} przechodzi z pola na pole, przez plecak i to, co masz na sobie, a mod mówi, co zawiera "
		"każde. Na przedmiocie {rs} w górę czyta jego opis, a {rs} w dół przyciski, których możesz z nim użyć, w tym "
		"ten, który go zakłada. Przedmiot, który mówi nie zidentyfikowany, nie może być noszony, dopóki nie zostanie "
		"zidentyfikowany, zwojem identyfikacji, który sprzedaje Akara.",
		"Your inventory. The arrow keys go from cell to cell, through your backpack and what you have on. {describe} "
		"reads an item's description, and {equip} puts it on. An unidentified item cannot be worn until it is "
		"identified, with a scroll of identify, which Akara sells."},
	.kitWorn = {
		"Masz go na sobie. Zamknij ekwipunek przez {b}, gdy skończysz.",
		"You have it on. {escape} closes the inventory."},
	.kitDone = {
		"Gotowe. Cokolwiek podniesiesz, w ekwipunku to zakładasz. Wracamy do tego, co robiłeś:",
		"Whatever you pick up, you put it on in the inventory. Back to what you were doing:"},
	.levelUpDone = {
		"Gotowe. Wypróbuj teraz raz swoją nową umiejętność: naciśnij przycisk, do którego ją przypisałeś, i posłuchaj, "
		"jak brzmi. Za każdym razem, gdy awansujesz na wyższy poziom, {menu} otwiera ekran postaci. Wracamy do tego, co "
		"robiłeś:",
		"To use your new skill, choose an enemy with {enemy} and press the key you put it on. Back to what you were "
		"doing:"},
	.waypointMenu = {
		"Menu punktu podróży. {dpad} w górę i w dół przechodzi przez obszary aktu, które mają taki punkt: obszary z "
		"napisem nieodkryty nie mają jeszcze dotkniętego punktu, a ten z napisem jesteś tutaj to ten, w którym stoisz. "
		"Na odkrytym obszarze {a} zabiera cię tam od razu; LT i RT zmieniają akt. Na razie masz tylko ten; następny jest "
		"w: {plains}, za: {moor}: dotknij go, a od tej pory będziesz podróżować między nimi w jednej chwili. Zamknij "
		"menu przez {b}.",
		"The waypoint menu. The up and down arrow keys go through the act's areas that have one. Undiscovered means you "
		"have not touched it yet, and you are here marks this one. {click} takes you to a discovered area, and {tabprev} "
		"and {tabnext} change the act. The next waypoint is in {plains}, past {moor}. {escape} closes the menu."},
	.routeStick = "{view} i {rs} w dół",
	.routeButton = "{view} i {a}",
	.firstMessage = "Pierwszy komunikat",
	.lastMessage = "Ostatni komunikat",
	.den = "Siedlisko Zła",
	.moor = "Krwawe Wrzosowisko",
	.plains = "Zimna Równina",
	.portalTome = "Księga miejskiego portalu",
	.identifyTome = "Księga identyfikacji",
	.generalSkills = "Ogólne umiejętności",
	.trade = "handel",
	.offer = {
		"Chcesz przejść samouczek D2R Access, który uczy korzystania z moda? Naciśnij dwa razy {a} (krzyżyk na "
		"PlayStation), aby go zacząć, dwa razy {b} (kółko), jeśli nie teraz, albo dwa razy {y} (trójkąt), abym więcej "
		"nie pytał. Dopóki nie odpowiesz, gra nie odbiera żadnych poleceń.",
		"Do you want the D2R Access tutorial, which teaches you how to use the mod? Press {enter} twice to start it, "
		"{escape} twice for not now, or {backspace} twice to never be asked again. Until you answer, the game takes no "
		"input."},
	.offerLater = {
		"Na razie bez samouczka. Zapytam ponownie w innej grze.",
		"Na razie bez samouczka. Zapytam ponownie w innej grze."},
	.offerNever = {
		"Nie zapytam więcej. Aby przywrócić samouczek, włącz go na liście ustawień, przez {view} i {rb}.",
		"I will not ask again. To have the tutorial back, turn it on in the settings list, with {settings}."},
};
}
