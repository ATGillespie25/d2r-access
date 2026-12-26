#pragma once
#include "tutorial_text.h"

// Polish (plPL): the tutorial's words.
namespace D2RAccess::TutorialText::Tables {
inline constexpr Texts plPL{
	.keyNames = {.shift = "Shift plus {}", .control = "Ctrl plus {}", .alt = "Alt plus {}", .tab = "Tab", .semicolon = "średnik", .apostrophe = "apostrof", .home = "Home", .end = "End", .pageUp = "Page Up", .pageDown = "Page Down", .escape = "Esc", .enter = "Enter", .backspace = "Backspace"},
	.welcome = {
		"Samouczek D2R Access. Pokażę ci, jak odnajdywać drogę z pomocą moda, aż do ukończenia pierwszego zadania. Każdy "
		"krok prosi cię o zrobienie czegoś; gdy to zrobisz, rozbrzmi dźwięk ukończonego kroku i nadejdzie następny. "
		"{view} i {rs} w lewo lub w prawo przechodzą przez te komunikaty; {view} i {up} wracają do pierwszego. Na "
		"najnowszym komunikacie {view} i {rs} w prawo opuszczają krok i zaczynają następny. Samouczek możesz wyłączyć na "
		"liście ustawień, przez {view} i {rb}.",
		"Samouczek D2R Access. Każda lekcja uczy kilku klawiszy i czeka, aż ich użyjesz; wtedy rozbrzmiewa dźwięk i "
		"nadchodzi następna. {msgprev} i {msgnext} przechodzą przez te komunikaty wstecz i naprzód, a {msgfirst} wraca "
		"do pierwszego. Na najnowszym komunikacie {msgnext} opuszcza lekcję i zaczyna następną. {settings} otwiera listę "
		"ustawień, gdzie możesz wyłączyć samouczek."},
	.steps = {
		// Vitals
		{
			"Pierwszy krok: twój stan. Naciśnij {view} i {x}, aby usłyszeć swoje zdrowie i manę.",
			"Twój stan. {life} mówi, ile masz zdrowia, a {mana}, ile many. Naciśnij jeden z tych klawiszy."},
		// Radar
		{
			"Radar brzmi w czterech kierunkach, gdy zmienia się otoczenie; w stronę dołu ekranu brzmi niżej. Teraz odtworzę "
			"jego dźwięki, każdy po jego nazwie i znaczeniu.",
			""},
		// Sounds
		{
			"[Oprócz radaru rzeczy|Rzeczy] w pobliżu wydają dźwięki, tym głośniej, im są bliżej: ludzie, miejsca i to, co "
			"leży na ziemi, przedmioty z dźwiękami, które wybrałeś na liście ustawień. [Dotąd trzymałem je cicho, żebyś mógł "
			"usłyszeć sam radar. |]Odtworzę każdą po jej nazwie.",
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
			"Wybieranie. {town} podaje najbliższą osobę w obozie, potem kierunek i odległość w metrach. Kierunek to "
			"strzałka, która tam prowadzi, albo dwie strzałki trzymane razem. Naciśnij {town} jeszcze raz, aby usłyszeć "
			"następną osobę, a {townback}, aby cofnąć się o jedną. Wybieranie nigdy cię nie przesuwa. Naciskaj {town}, aż "
			"usłyszysz Warriva."},
		// MeetWarriv
		{
			"Porozmawiaj z Warrivem. Kierunki skanera to strzałki klawiatury: za pomocą {ls} idź o jedną ósmą obrotu dalej "
			"zgodnie z ruchem wskazówek zegara, więc jego góra to góra i prawo. Jest kilka kroków stąd: podejdź do niego za "
			"pomocą {ls}, tak jak powiedział skaner, naciśnij {a} obok niego i posłuchaj, co ma ci do powiedzenia. Gdy "
			"skończy, zamknij dialog przez {b}.",
			"Działanie. {act} idzie do tego, co wybierzesz, i używa tego: rozmawia, otwiera, podnosi lub uderza. Gdy wybrany "
			"jest Warriv, naciśnij {act}. Gdy skończy, {escape} zamyka dialog."},
		// Objects
		{
			"",
			"Obiekty. {object} podaje skrzynie, kapliczki, drzwi i twoją skrzynię osobistą, w której trzymasz przedmioty. "
			"{objectback} cofa się o jeden, a {objectnear} zawsze bierze najbliższy. Pozostałe klawisze wyboru działają tak "
			"samo. {act} używa obiektu, a ty słyszysz, co z tego wyszło: na przykład użyto albo odmowa, gdy gra tego nie "
			"zrobiła. Naciśnij teraz {object}."},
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
			"Teraz Akara, uzdrowicielka obozu: ma pierwsze zadanie. Naciskaj {town}, aż ją usłyszysz, a potem {act}. "
			"Przejdziesz całą drogę, choćby najdłuższą, a jeśli nie da się tam dojść, usłyszysz dlaczego. {stop} lub dowolna "
			"strzałka cię zatrzymuje. Gdy skończy, {escape} zamyka dialog."},
		// LeaveTown
		{
			"Poza obozem są potwory, a każdy rodzaj ma własny dźwięk. Zanim wyjdziesz, odtworzę je, każdy po jego nazwie.",
			"Poza obozem są potwory, a każdy rodzaj ma własny dźwięk. Zanim wyjdziesz, odtworzę je, każdy po jego nazwie."},
		// Surroundings
		{
			"Jesteś w: {moor}. Na zewnątrz zorientują cię dwa pytania: {view} i {b} dają przegląd terenu, a {view} i {rs} w "
			"górę opis obszaru. Wypróbuj przegląd.",
			""},
		// Explore
		{
			"",
			"Jesteś tutaj: {moor}. {explore} wybiera najbliższy niezbadany teren, a {act} tam idzie. Powtarzaj to na "
			"przemian, aby odnaleźć się w nowym miejscu. Naciśnij {explore}, a potem {act}."},
		// Fight
		{
			"Są tu potwory: brzmią tak, jak słyszałeś w obozie, a skaner wymienia je w osobnej kategorii. Atakuj przez {a}; "
			"twoje inne umiejętności są na przyciskach, które im przypisałeś. Podwójny sygnał celownika mówi, że twój atak "
			"jest wycelowany w potwora: atakuj, gdy go usłyszysz, a jeśli milczy, obróć się w kierunku, który skaner podaje "
			"dla potwora, aż zabrzmi, by nie zmarnować ataku na ścianę czy beczkę. Gdy twoje zdrowie spada, wypij miksturę "
			"przez {dpad}. To, co upuszczą, też ma swój dźwięk: podejdź i naciśnij {a}, aby to podnieść; złoto podnosi się, "
			"gdy się po nim przejdzie. Zabij potwora.",
			"Walka. {enemy} podaje następnego wroga na ekranie, a {enemynear} zawsze bierze najbliższego. {act} podchodzi do "
			"niego i uderza raz; naciskaj ponownie, aby zadać każdy kolejny cios. Gdy masz mało zdrowia, klawisze od "
			"{potion1} do {potion4} wypijają mikstury z pasa. Jeśli nie ma tu wrogów, badaj dalej przez {explore} i {act}. "
			"Zabij potwora."},
		// Loot
		{
			"",
			"Łupy. {loot} podaje, co leży na ziemi, od najbliższego, a {act} to podnosi. Złoto podnosi się, gdy się po nim "
			"przejdzie. Naciśnij teraz {loot}; jeśli nic nie leży na ziemi, usłyszysz to."},
		// AssignSkill
		{
			"",
			"Umiejętności. Rzuca je osiem klawiszy: {skills}. Najpierw przypisz umiejętność do klawisza, gdy w pobliżu nie "
			"ma potworów. {rightskills} otwiera listę dla prawej ręki, a {leftskills} listę dla lewej. Strzałki przechodzą "
			"przez listę. {assign1} przypisuje umiejętność, na której jesteś, do {skill1}, a pozostałe klawisze umiejętności "
			"działają tak samo. {escape} zamyka listę."},
		// CastSkill
		{
			"",
			"Rzucanie. Wybierz wroga przez {enemy}, a potem naciśnij klawisz swojej umiejętności. Rzucisz ją na wroga, a "
			"jeśli trzeba, najpierw podejdziesz bliżej. Z klawiszem Shift rzucasz z miejsca, w którym stoisz: {still1} dla "
			"umiejętności na {skill1}. Rzuć teraz umiejętność."},
		// Steer
		{
			"",
			"Odległość. Przytrzymaj {toward}, aby iść do celu. Zatrzymasz się obok niego, a resztę robi {act}. Przytrzymaj "
			"{away}, aby wycofać się od wrogów wokół ciebie. Puść klawisz, aby się zatrzymać. {where} mówi, gdzie teraz jest "
			"twój cel. Przytrzymaj {toward} lub {away} przez chwilę."},
		// FindDen
		{
			"Znajdź: {den}. Mapa jest tworzona od nowa w każdej grze, więc jej wejście może być blisko lub daleko. [Podążaj "
			"za dźwiękami radaru albo za tonami ścian, jeśli masz je włączone: niezbadane przejścia i niezbadana podłoga "
			"prowadzą do nowego terenu, a radar mówi ci, gdy zapisze nowe wyjście, które skaner potem wymienia wśród swoich "
			"wyjść. Szukaj tam: {den}|Szukaj wśród wyjść skanera: {den}]. Gdy znajdzie się na liście, trasa i prowadzenie "
			"zaprowadzą cię do wejścia. Jeśli się zgubisz, kategoria niezbadany obszar skanera pokaże ci, dokąd iść.",
			"Znajdź: {den}. Badaj teren przez {explore} i {act}, a co jakiś czas naciśnij {exit}, aby usłyszeć znalezione "
			"wyjścia. Gdy usłyszysz: {den}, {act} zaprowadzi cię do środka. Mapa jest nowa w każdej grze, więc może to być "
			"blisko lub daleko. {questlog} otwiera dziennik zadań."},
		// DenRooms
		{
			"Jesteś w: {den}. W jaskiniach i lochach mod zna pokoje: {view} i {y} podają wyjścia z pokoju, w którym jesteś. "
			"Wypróbuj to teraz.",
			""},
		// ClearDen
		{
			"Gdy wejdziesz do każdego pokoju, usłyszysz, czy jego części są jeszcze niezbadane. Zabij każdego potwora w: "
			"{den}; gra mówi, ilu zostało. Kategoria niezbadany obszar skanera pomaga ci nie pominąć żadnego.",
			"Jesteś tutaj: {den}. Zabij wszystkie potwory w tym miejscu. {enemy} znajduje te na ekranie, a {explore} z {act} "
			"prowadzi do pozostałych. Gra mówi, ile zostało."},
		// ReturnToTown
		{
			"Brak już potworów w: {den}. Wróć do obozu: otwórz ekwipunek, użyj zwoju miejskiego portalu i wejdź do portalu "
			"przez {a}. Możesz też wrócić pieszo z trasą i prowadzeniem.",
			"Brak już potworów w: {den}. Wróć do obozu. {inventory} otwiera twój ekwipunek; na zwoju miejskiego portalu "
			"naciśnij {rightclick}, a potem zamknij ekwipunek przez {escape}. Naciskaj {exit}, aż usłyszysz portal, a potem "
			"{act}. Bez zwoju wróć pieszo tą samą drogą, od wyjścia do wyjścia."},
		// Reward
		{
			"Porozmawiaj z Akarą, aby odebrać nagrodę, punkt umiejętności: obok niej naciśnij {a}.",
			"Akara ma twoją nagrodę, punkt umiejętności. Naciskaj {town}, aż ją usłyszysz, a potem {act}."},
		// Shop
		{
			"Akara sprzedaje też księgi, które oszczędzają miejsce w ekwipunku. W jej menu wybierz: {trade} przez {dpad}, a "
			"potem naciśnij {a}; jeśli je zamknąłeś, porozmawiaj z nią jeszcze raz. W środku powiem ci, jak kupować.",
			"Akara sprzedaje też księgi, które oszczędzają miejsce w ekwipunku. W jej menu przejdź strzałkami do: {trade} i "
			"naciśnij {click}. Jeśli menu jest zamknięte, porozmawiaj z nią jeszcze raz przez {act}. W środku powiem ci, jak "
			"kupować."},
		// SpendSkill
		{
			"Teraz wydaj punkt umiejętności: otwórz drzewo umiejętności przez {menu}. LT i RT zmieniają gałąź, {dpad} "
			"przechodzi przez jej umiejętności, a przytrzymanie {a} wydaje punkt na tę, na której jesteś. Gdy skończysz, "
			"zamknij je przez {b}.",
			"Wydaj punkt umiejętności. {skilltree} otwiera drzewo umiejętności. {tabprev} i {tabnext} zmieniają gałąź, "
			"strzałki przechodzą przez jej umiejętności, a {click} wydaje punkt na tę, na której jesteś. {escape} zamyka "
			"drzewo."},
		// Waypoint
		{
			"Jeszcze jedno, czego gra ci nie mówi: punkty podróży strzegą twojej drogi. Za każdym razem, gdy wracasz do gry, "
			"zaczynasz w obozie, a do odległego obszaru dociera się przez jego punkt podróży, który jest twój dopiero, gdy "
			"go dotkniesz. Obóz ma swój własny: znajdź go w kategorii punktów podróży skanera, poproś o trasę, idź za "
			"prowadzeniem i naciśnij {a} obok niego, aby otworzyć jego menu.",
			"Punkty podróży. Każda gra zaczyna się w obozie, a punkt podróży, który został przez ciebie dotknięty, przenosi "
			"cię z powrotem do swojego obszaru. {exit} podaje także je. Naciskaj {exit}, aż usłyszysz punkt podróży obozu, a "
			"potem {act}, aby otworzyć jego menu."},
		// Finished
		{
			"Samouczek ukończony. [Wiesz, jak odnajdywać drogę: skaner, trasa, prowadzenie i radar. |]W większości menu {rs} "
			"w dół mówi, do czego służą tam przyciski: wypróbuj to w każdym menu, które jest dla ciebie nowe, na przykład w "
			"skrzyni osobistej. Na liście ustawień, przez {view} i {rb}, wybierasz, co mod mówi i odtwarza. Od teraz gra "
			"należy do ciebie.",
			"Samouczek ukończony. {settings} otwiera listę ustawień, gdzie wybierasz, co mod mówi i odtwarza; słownik "
			"dźwięków odtwarza każdy dźwięk po jego nazwie. {run} przełącza między bieganiem a chodzeniem, dla {act} i "
			"strzałek. Gdy w grze są znajomi, {player} podaje ich imiona, a {act} idzie do tego, którego wybierzesz."}},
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
	.enemyCues = {"Potwór: najbliższe warczą, tym głośniej, im są bliżej",
		"Potwór atakujący z daleka, na przykład łucznik",
		"Szaman wskrzeszający martwe potwory: zabij go jako pierwszego",
		"Elita: czempion, unikatowy potwór lub boss",
		"W zasięgu: potwór wszedł w zasięg twojego ataku",
		"Celownik: twój atak jest wycelowany w potwora, którego widzisz"},
	.leaveTask = {
		"Teraz opuść obóz sam, z tym, czego się nauczyłeś: wśród wyjść skanera znajdź: {moor}, poproś o trasę, podążaj "
		"za prowadzeniem i przekrocz wyjście.",
		"Teraz droga na zewnątrz. {exit} podaje każde wyjście według miejsca, do którego prowadzi. Naciskaj {exit}, aż "
		"usłyszysz: {moor}, a potem {act}."},
	.auditionAgain = {
		"Następują jeden po drugim; nie musisz niczego naciskać. Aby usłyszeć dźwięk jeszcze raz, naciśnij {view} i {rs} "
		"w lewo: następny czeka wtedy do {view} i {rs} w prawo. Później cofanie się po tych komunikatach odtwarza każdy "
		"dźwięk ponownie.",
		"Następują jeden po drugim. {msgprev} odtwarza ostatni jeszcze raz i czeka, a {msgnext} idzie dalej."},
	.auditionWait = {
		"Po każdym dźwięku {view} i {rs} w lewo odtwarzają go jeszcze raz, a {view} i {rs} w prawo przechodzą do "
		"następnego. Później cofanie się po tych komunikatach odtwarza każdy dźwięk ponownie.",
		"Po każdym dźwięku {msgprev} odtwarza go jeszcze raz, a {msgnext} przechodzi do następnego."},
	.portalButton = {
		"Szybciej: {portal} otwiera miejski portal od razu, bez ekwipunku, dopóki masz przy sobie zwój miejskiego "
		"portalu lub księgę miejskiego portalu.",
		""},
	.gold = {
		"Podniosłeś złoto; podnosi się je, gdy się po nim przejdzie. Gdy umrzesz, tracisz część złota, które nosisz przy "
		"sobie, ale złoto w skrzyni jest bezpieczne. Po powrocie do obozu otwórz skrzynię osobistą i wpłać to, czego nie "
		"potrzebujesz.",
		"Masz teraz złoto. Gdy umrzesz, tracisz część złota, które nosisz przy sobie, ale złoto w skrzyni osobistej jest "
		"bezpieczne. Po powrocie do obozu otwórz skrzynię osobistą przez {object} i {act}, i wpłać to, czego nie "
		"potrzebujesz."},
	.shop = {
		"Sklep. To, co sprzedaje, jest po jednej stronie, w kartach, które zmieniają LT i RT, a twój ekwipunek po "
		"drugiej. {dpad} przechodzi z pola na pole, a {rs} w górę czyta opis przedmiotu. Poszukaj: {portaltome} i "
		"{idtome}, które sprzedaje Akara; na jednej z nich naciśnij {a} i potwierdź, aby kupić, jeśli masz złoto. Każda "
		"mieści do 20 zwojów na miejscu szerokim na jedną kolumnę i wysokim na dwa wiersze, a zwoje jej rodzaju, które "
		"kupisz potem, trafiają do niej; luźne zwoje zajmują po jednym polu i szybko zapełniają ekwipunek. Zwój "
		"identyfikacji pokazuje, czym jest niezidentyfikowany przedmiot: użyj go, a potem wybierz przedmiot. Zamknij "
		"sklep przez {b}. Nawet jeśli nic nie kupisz, samouczek pójdzie dalej; księgi mogą poczekać.",
		"Sklep. Towary są po jednej stronie, w kartach, które zmieniają {tabprev} i {tabnext}, a twój ekwipunek po "
		"drugiej. Strzałki przechodzą z pola na pole, a {describe} czyta opis przedmiotu. Poszukaj: {portaltome} i "
		"{idtome}, które sprzedaje Akara; {rightclick} kupuje tę, na której jesteś, jeśli masz złoto. Księga mieści 20 "
		"zwojów na dwóch polach, a luźne zwoje zajmują po jednym polu. {escape} zamyka sklep. Nie musisz nic kupować: "
		"samouczek pójdzie dalej."},
	.levelUp = {
		"Awansowałeś na wyższy poziom: masz punkty atrybutów i punkt umiejętności do wydania. Naciśnij {menu}: otworzy "
		"się ekran postaci albo drzewo umiejętności; poprowadzę cię w środku.",
		"Awans na wyższy poziom: masz punkty atrybutów i punkt umiejętności do wydania. {character} otwiera ekran "
		"postaci, a {skilltree} drzewo umiejętności. Poprowadzę cię w środku."},
	.levelUpSheet = {
		"Twój ekran postaci. Jesteś na plusie Siły: {dpad} w górę i w dół przechodzą przez cztery atrybuty, a "
		"przytrzymanie {a} wydaje punkt na ten, na którym jesteś; przytrzymanie {x} wydaje pięć naraz. {rs} w górę i w "
		"dół czytają twoje statystyki wiersz po wierszu, a w prawo mówi, ile punktów ci zostało.",
		"Twój ekran postaci. Strzałki przechodzą do plusa każdego atrybutu, a {click} wydaje na niego punkt. {describe} "
		"czyta opis wiersza, na którym jesteś."},
	.levelUpSwitch = {
		"Twoje punkty atrybutów są wydane. Teraz twój punkt umiejętności: naciskaj {rb}, aż dojdziesz do drzewa "
		"umiejętności; każde menu mówi swoją nazwę.",
		"Twoje punkty atrybutów są wydane. Teraz twój punkt umiejętności: {skilltree} otwiera drzewo umiejętności."},
	.levelUpTree = {
		"Drzewo umiejętności. LT i RT zmieniają gałąź, {dpad} przechodzi przez jej umiejętności, a {rs} w górę czyta tę, "
		"na której jesteś. Przytrzymanie {a} wydaje na nią punkt, a {rs} w prawo mówi, ile punktów ci zostało. Gdy "
		"skończysz, zamknij je przez {b}.",
		"Drzewo umiejętności. {tabprev} i {tabnext} zmieniają gałąź, a strzałki przechodzą przez jej umiejętności. "
		"{describe} czyta tę, na której jesteś, a {click} wydaje na nią punkt. {pointsleft} mówi, ile punktów ci "
		"zostało. {escape} zamyka drzewo."},
	.levelUpTreeLater = {
		"Nadal masz swój punkt umiejętności. Naciśnij {menu}: gdy atrybuty są wydane, otwiera drzewo umiejętności.",
		"Nadal masz swój punkt umiejętności. {skilltree} otwiera drzewo umiejętności."},
	.levelUpToSheet = {
		"Twój punkt umiejętności jest wydany. Zostały punkty atrybutów: naciskaj {lb}, aż dojdziesz do ekranu postaci; "
		"każde menu mówi swoją nazwę.",
		"Twój punkt umiejętności jest wydany. Zostały punkty atrybutów: {character} otwiera ekran postaci."},
	.levelUpSheetLater = {
		"Nadal masz punkty atrybutów. Naciśnij {menu} i przejdź przez {lb} lub {rb} do ekranu postaci; każde menu mówi "
		"swoją nazwę.",
		"Nadal masz punkty atrybutów. {character} otwiera ekran postaci."},
	.levelUpBind = {
		"Aby użyć umiejętności, przypisz ją do przycisku: w drzewie umiejętności, na umiejętności, naciśnij {x}, a potem "
		"przycisk, do którego ma trafić. Odczyt każdej umiejętności mówi, na którym przycisku jest. Umiejętności "
		"pasywne, takie jak biegłości, działają same: nie potrzebują przycisku i nie mogą go mieć. Przyciskami LT i RT, "
		"za gałęziami twojej klasy, wchodzisz na stronę {general}; zawiera to, co ma każda postać, na przykład Miejski "
		"portal i Identyfikację; przypisujesz je do przycisków tak samo.",
		"Aby użyć umiejętności, zamknij drzewo i przypisz ją do klawisza: {skills}. {rightskills} otwiera umiejętności "
		"prawej ręki, a {leftskills} lewej. {assign1} przypisuje umiejętność, na której jesteś, do {skill1}, a pozostałe "
		"klawisze umiejętności działają tak samo. Umiejętności pasywne, takie jak biegłości, działają same i nie ma ich "
		"na listach."},
	.kit = {
		"Podniosłeś coś do noszenia. Naciśnij {menu}, aby otworzyć menu; otwierają się na twoim ekwipunku, a ja "
		"poprowadzę cię w środku.",
		"Masz coś do noszenia. {inventory} otwiera twój ekwipunek. Poprowadzę cię w środku."},
	.kitOpen = {
		"Twój ekwipunek. {dpad} przechodzi z pola na pole, przez plecak i to, co masz na sobie, a mod mówi, co zawiera "
		"każde. Na przedmiocie {rs} w górę czyta jego opis, a {rs} w dół przyciski, których możesz z nim użyć, w tym "
		"ten, który go zakłada. Przedmiot, który mówi nie zidentyfikowany, nie może być noszony, dopóki nie zostanie "
		"zidentyfikowany, zwojem identyfikacji, który sprzedaje Akara.",
		"Twój ekwipunek. Strzałki przechodzą z pola na pole, przez plecak i to, co masz na sobie. {describe} czyta opis "
		"przedmiotu, a {equip} go zakłada. Niezidentyfikowany przedmiot nie może być noszony, dopóki nie zostanie "
		"zidentyfikowany, zwojem identyfikacji, który sprzedaje Akara."},
	.kitWorn = {
		"Masz go na sobie. Zamknij ekwipunek przez {b}, gdy skończysz.",
		"Masz to na sobie. {escape} zamyka ekwipunek."},
	.kitDone = {
		"Gotowe. Cokolwiek podniesiesz, w ekwipunku to zakładasz. Wracamy do tego, co robiłeś:",
		"Cokolwiek podniesiesz, zakładasz to w ekwipunku. Wracamy do poprzedniego zadania:"},
	.levelUpDone = {
		"Gotowe. Wypróbuj teraz raz swoją nową umiejętność: naciśnij przycisk, do którego ją przypisałeś, i posłuchaj, "
		"jak brzmi. Za każdym razem, gdy awansujesz na wyższy poziom, {menu} otwiera ekran postaci. Wracamy do tego, co "
		"robiłeś:",
		"Aby użyć nowej umiejętności, wybierz wroga przez {enemy} i naciśnij klawisz, do którego jest przypisana. "
		"Wracamy do poprzedniego zadania:"},
	.waypointMenu = {
		"Menu punktu podróży. {dpad} w górę i w dół przechodzi przez obszary aktu, które mają taki punkt: obszary z "
		"napisem nieodkryty nie mają jeszcze dotkniętego punktu, a ten z napisem jesteś tutaj to ten, w którym stoisz. "
		"Na odkrytym obszarze {a} zabiera cię tam od razu; LT i RT zmieniają akt. Na razie masz tylko ten; następny jest "
		"w: {plains}, za: {moor}: dotknij go, a od tej pory będziesz podróżować między nimi w jednej chwili. Zamknij "
		"menu przez {b}.",
		"Menu punktu podróży. Strzałki w górę i w dół przechodzą przez obszary aktu, które mają taki punkt. Nieodkryty "
		"znaczy, że nie został jeszcze dotknięty, a jesteś tutaj oznacza ten. {click} przenosi cię do odkrytego obszaru, "
		"a {tabprev} i {tabnext} zmieniają akt. Następny punkt podróży jest w: {plains}, za: {moor}. {escape} zamyka "
		"menu."},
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
		"Chcesz przejść samouczek D2R Access, który uczy korzystania z moda? Naciśnij dwa razy {enter}, aby go zacząć, "
		"dwa razy {escape}, jeśli nie teraz, albo dwa razy {backspace}, abym więcej nie pytał. Dopóki nie odpowiesz, gra "
		"nie odbiera żadnych poleceń."},
	.offerLater = {
		"Na razie bez samouczka. Zapytam ponownie w innej grze.",
		"Na razie bez samouczka. Zapytam ponownie w innej grze."},
	.offerNever = {
		"Nie zapytam więcej. Aby przywrócić samouczek, włącz go na liście ustawień, przez {view} i {rb}.",
		"Nie zapytam więcej. Aby przywrócić samouczek, włącz go na liście ustawień, przez {settings}."},
};
}
