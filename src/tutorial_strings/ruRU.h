#pragma once
#include "tutorial_text.h"

// Russian (ruRU): the tutorial's words.
namespace D2RAccess::TutorialText::Tables {
inline constexpr Texts ruRU{
	.keyNames = {.shift = "Shift plus {}", .control = "Control plus {}", .alt = "Alt plus {}", .tab = "Tab", .semicolon = "semicolon", .apostrophe = "apostrophe", .home = "Home", .end = "End", .pageUp = "Page Up", .pageDown = "Page Down", .escape = "Escape", .enter = "Enter", .backspace = "Backspace"},
	.welcome = {
		"Обучение D2R Access. Я покажу, как ориентироваться с помощью мода, пока не будет выполнено первое задание. "
		"Каждый шаг просит что-то сделать; когда ты это сделаешь, прозвучит сигнал выполненного шага и начнётся "
		"следующий. {view} и {rs} влево или вправо листают эти сообщения; {view} и {up} возвращают к первому. Обучение "
		"можно выключить в списке настроек: {view} и {rb}.",
		"D2R Access tutorial. Each lesson teaches a few keys and waits until you use them; then a sound plays and the "
		"next one comes. {msgprev} and {msgnext} go back and forth through these messages, and {msgfirst} goes to the "
		"first. On the newest message, {msgnext} leaves the lesson and starts the next one. {settings} opens the "
		"settings list, where you can turn the tutorial off."},
	.steps = {
		// Vitals
		{
			"Первый шаг: твоё состояние. Нажми {view} и {x}, чтобы услышать здоровье и ману.",
			"Your state. {life} says your life, and {mana} your mana. Press either one."},
		// Radar
		{
			"Радар звучит в четырёх направлениях, когда меняется то, что вокруг; к низу экрана звучит ниже. Сейчас я "
			"проиграю его звуки, каждый после названия и значения.",
			""},
		// Sounds
		{
			"[Кроме радара, всё|Всё], что рядом, звучит оттуда, где оно находится, и тем громче, чем ближе: люди, места и "
			"то, что лежит на земле, предметы со звуками, которые ты выбрал в списке настроек. [До сих пор я делал это "
			"тихим, чтобы ты слышал один радар. |]Сейчас я проиграю каждый звук после его названия.",
			""},
		// Scanner
		{
			"Сканер. Он перечисляет всё, что есть на карте, по категориям: выходы, НИП, путевые камни и другое, от ближнего "
			"к дальнему, с расстоянием и направлением. На {rs} вверх и вниз меняют категорию, а влево и вправо листают "
			"список. Найди Варрива в категории НИП: он ближе всех к тебе.",
			""},
		// Choose
		{
			"",
			"Choosing. {town} names the nearest person in the camp, then the direction and the distance in yards. The "
			"direction is the arrow key that walks there, or two arrow keys held together. Press {town} again for the next "
			"person, and {townback} to go back one. Choosing never moves you. Press {town} until you hear Warriv."},
		// MeetWarriv
		{
			"Поговори с Варривом. Направления сканера это стрелки клавиатуры: на {ls} отклоняйся от них на восьмую часть "
			"оборота по часовой стрелке, то есть его вверх это вверх и вправо. Он в нескольких шагах: подойди к нему на {ls}, "
			"как сказал сканер, нажми {a} рядом с ним и выслушай, что он скажет. Когда он закончит, закрой диалог на {b}.",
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
			"Теперь Акара, целительница лагеря: у неё первое задание. Она дальше; найди её в категории НИП сканера.",
			""},
		// Route
		{
			"Маршрут. Он говорит, как дойти до того, что назвал сканер, в направлениях и расстояниях, как ты проложил бы "
			"путь по миникарте; сам он не идёт. Когда названа Акара, нажми {route}.",
			""},
		// Beacon
		{
			"Наведение. Оно подаёт сигналы в сторону того, что назвал сканер, и ведёт тебя по пути, но идти нужно самому. "
			"Нажми {view} и {lb}, чтобы вести к Акаре, и иди на сигналы, пока не дойдёшь до неё; повторное нажатие отпускает "
			"цель.",
			""},
		// Talk
		{
			"Поговори с Акарой: рядом с ней нажми {a}. У неё есть для тебя задание. Когда она закончит, закрой диалог на {b}.",
			"Now Akara, the camp's healer: she has the first quest. Press {town} until you hear her, then {act}. You walk "
			"the whole way, however far, and if you cannot get there, you hear why. {stop} or any arrow key stops you. When "
			"she has finished, {escape} closes the dialogue."},
		// LeaveTown
		{
			"За лагерем есть монстры, и каждый вид звучит по-своему, оттуда, где он находится. Прежде чем ты уйдёшь, я "
			"проиграю их звуки, каждый после названия.",
			"Outside the camp there are monsters, and each kind has its own sound. Before you go, I will play them, each "
			"after its name."},
		// Surroundings
		{
			"Ты в {moor}. На открытой местности тебя ориентируют два вопроса: {view} и {b} дают обзор местности, а {view} и "
			"{rs} вверх читают описание области. Попробуй обзор.",
			""},
		// Explore
		{
			"",
			"You are in {moor}. {explore} chooses the nearest ground you have not explored, and {act} walks there. Repeat "
			"the two to find your way in a new place. Press {explore}, then {act}."},
		// Fight
		{
			"Здесь монстры: они звучат так, как ты слышал в лагере, а сканер перечисляет их в отдельной категории. Атакуй на "
			"{a}; остальные умения на кнопках, которые ты им назначил. Двойной сигнал прицела говорит, что твоя атака "
			"нацелена на монстра: атакуй, когда услышишь его, а если он молчит, поворачивайся к рычанию, пока не раздастся "
			"сигнал, чтобы не тратить атаку на стену или бочку. Если здоровье падает, выпей зелье на {dpad}. То, что с них "
			"выпадает, звучит оттуда, где лежит: подойди и нажми {a}, чтобы подобрать; золото подбирается, когда проходишь "
			"по нему. Убей монстра.",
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
			"Найди {den}. Карта создаётся заново для каждой игры, поэтому вход может быть рядом или далеко. [Следуй за "
			"звуками радара или за тонами стен, если они включены: неисследованные проходы и пол ведут на новую землю, а "
			"радар сообщает, когда записывает новый выход, и сканер затем перечисляет его среди выходов. Ищи там {den}|Ищи "
			"{den} среди выходов сканера]: когда вход появится в списке, маршрут и наведение приведут к нему. Если "
			"заблудился, категория сканера «неисследованная область» покажет, куда идти.",
			"Find {den}. Explore with {explore} and {act}, and press {exit} now and then to hear the ways out you have "
			"found. When it names {den}, {act} takes you in. The map is new in every game, so it may be near or far. "
			"{questlog} opens the quest log."},
		// DenRooms
		{
			"Ты в {den}. В пещерах и подземельях мод знает комнаты: {view} и {y} называют выходы из комнаты, где ты "
			"находишься. Попробуй сейчас.",
			""},
		// ClearDen
		{
			"Входя в каждую комнату, ты услышишь, остались ли в ней неисследованные части. Убей всех монстров в {den}; игра "
			"сообщает, сколько осталось. Категория сканера «неисследованная область» поможет никого не пропустить.",
			"You are in {den}. Kill every monster in it. {enemy} finds those on screen, and {explore} with {act} takes you "
			"to the rest. The game says how many are left."},
		// ReturnToTown
		{
			"В {den} монстров не осталось. Вернись в лагерь: открой инвентарь, используй свиток возвращения и войди в портал "
			"на {a}. Можно также вернуться пешком по маршруту и наведению.",
			"{den} is clear. Go back to the camp. {inventory} opens your inventory; on the town portal scroll, press "
			"{rightclick}, then close the inventory with {escape}. Press {exit} until you hear the portal, then {act}. "
			"Without a scroll, walk back the same way, exit by exit."},
		// Reward
		{
			"Поговори с Акарой, чтобы получить награду, очко умений: рядом с ней нажми {a}.",
			"Akara has your reward, a skill point. Press {town} until you hear her, then {act}."},
		// Shop
		{
			"Акара также продаёт книги, которые экономят место в инвентаре. В её меню выбери «{trade}» с помощью {dpad}, "
			"затем нажми {a}; если ты его закрыл, поговори с ней ещё раз. Внутри я расскажу, как покупать.",
			"Akara also sells tomes, which save room in your inventory. In her menu, go to {trade} with the arrow keys and "
			"press {click}. If you closed the menu, talk to her again with {act}. Inside, I will tell you how to buy."},
		// SpendSkill
		{
			"Теперь потрать очко умений: открой дерево умений кнопкой {menu}. LT и RT меняют ветку, {dpad} листает её "
			"умения, а удержание {a} тратит очко на то, на котором ты стоишь. Закончив, закрой дерево кнопкой {b}.",
			"Spend your skill point. {skilltree} opens the skill tree. {tabprev} and {tabnext} change the branch, the arrow "
			"keys go through its skills, and {click} spends the point on the one you are on. {escape} closes the tree."},
		// Waypoint
		{
			"Ещё одно, о чём игра не говорит: путевые камни хранят твой путь. Каждый раз, когда ты возвращаешься играть, ты "
			"начинаешь в лагере, а в дальнюю область попадают через её путевой камень, который становится твоим, только "
			"когда ты его коснёшься. У лагеря он свой: найди его в категории путевых камней сканера, запроси маршрут, иди за "
			"наведением и нажми {a} рядом с ним, чтобы открыть его меню.",
			"Waypoints. Every game starts in the camp, and a waypoint you have touched takes you back to its area. {exit} "
			"names them too. Press {exit} until you hear the camp's waypoint, then {act} to open its menu."},
		// Finished
		{
			"Обучение завершено. [Ты знаешь, как ориентироваться: сканер, маршрут, наведение и радар. |]В большинстве меню "
			"{rs} вниз называет, что там делают кнопки: попробуй это в каждом новом для тебя меню, например в личном "
			"сундуке. В списке настроек, на {view} и {rb}, ты выбираешь, что мод говорит и проигрывает. Дальше игра в твоих "
			"руках.",
			"Tutorial complete. {settings} opens the settings list, where you choose what the mod says and plays; its sound "
			"glossary plays each sound after its name. {run} switches between running and walking, for {act} and the arrow "
			"keys. With friends in the game, {player} names them, and {act} walks to the one you chose."}},
	.radarTask = {
		"Теперь иди на {ls}, пока не услышишь стену.",
		""},
	.cues = {"Проход: отверстие, ведущее в другую комнату или к выходу",
		"Проход в неисследованную область: проход с двумя короткими сигналами в конце; он ведёт на землю, которую ты ещё "
		"не видел",
		"Свободный пол: туда можно идти; дальше может быть что угодно, и проход тоже",
		"Неисследованный пол: пол с двумя короткими сигналами; там лежит земля, которую ты ещё не видел",
		"Стена: преграждает путь",
		"Дверь: открывается, чтобы пропустить тебя",
		"Небольшое препятствие: что-то небольшое на пути, что можно обойти"},
	.worldCues = {"NPC, с кем можно поговорить",
		"NPC с восклицательным знаком: у него есть для тебя поручение",
		"Личный сундук, где ты хранишь свои вещи",
		"Лестница, вход или портал",
		"Граница области, путь в другую область",
		"Неисследованная область",
		"Золото на земле",
		"Зелье на земле",
		"Предмет на земле, который можно надеть, например оружие"},
	.worldTask = {
		"Теперь зазвучат те, что вокруг тебя. Если не знаешь, что это за звук, сканер скажет, что там, а каждый звук "
		"можно отключить в списке настроек.",
		""},
	.enemyCues = {"Monster: the nearest ones growl, louder the closer they are",
		"Монстр, атакующий издали, например лучник",
		"Шаман, воскрешающий мёртвых монстров: убей его первым",
		"Элита: чемпион, уникальный монстр или босс",
		"В пределах досягаемости: монстр оказался в зоне твоей атаки",
		"Прицел: твоя атака нацелена на монстра, которого ты видишь"},
	.leaveTask = {
		"Теперь выйди из лагеря сам, используя то, чему научился: среди выходов сканера найди {moor}, запроси маршрут, "
		"следуй наведению и пересеки выход.",
		"Now the way out. {exit} names each exit by where it leads. Press {exit} until you hear {moor}, then {act}."},
	.auditionAgain = {
		"Они идут один за другим; нажимать ничего не нужно. Чтобы услышать звук ещё раз, нажми {view} и {rs} влево: "
		"следующий тогда ждёт до {view} и {rs} вправо. Позже, возвращаясь назад по этим сообщениям, ты снова услышишь "
		"каждый звук.",
		"They play one after another. {msgprev} plays the last one again and waits, and {msgnext} goes on."},
	.auditionWait = {
		"После каждого звука {view} и {rs} влево проигрывают его ещё раз, а {view} и {rs} вправо переходят к следующему. "
		"Позже, возвращаясь назад по этим сообщениям, ты снова услышишь каждый звук.",
		"After each sound, {msgprev} plays it again, and {msgnext} goes on to the next."},
	.portalButton = {
		"Быстрее: {portal} сразу открывает портал в город, без инвентаря, пока у тебя есть свиток или фолиант "
		"возвращения.",
		""},
	.gold = {
		"Ты подобрал золото; оно подбирается, когда проходишь по нему. Если ты умрёшь, ты потеряешь часть золота, "
		"которое носишь с собой, но золото в сундуке в безопасности. Вернувшись в лагерь, открой личный сундук и положи "
		"то, что тебе не нужно.",
		"You picked up gold. When you die, you lose part of the gold you carry, but gold in the stash is safe. Back in "
		"the camp, open the stash with {object} and {act}, and deposit what you do not need."},
	.shop = {
		"Магазин. То, что он продаёт, с одной стороны, во вкладках, которые меняют LT и RT, а твой инвентарь — с другой. "
		"{dpad} переходит от ячейки к ячейке, а {rs} вверх читает описание предмета. Найди {portaltome} и {idtome}, "
		"которые продаёт Акара; на одном из них нажми {a} и подтверди покупку, если хватает золота. Каждый вмещает до 20 "
		"свитков на месте шириной в один столбец и высотой в две строки, и свитки его вида, которые ты купишь потом, "
		"попадают в него; отдельные свитки занимают по ячейке и быстро заполняют инвентарь. Свиток распознания "
		"показывает, что за предмет перед тобой, если он неопознан: используй его, затем выбери предмет. Закрой магазин "
		"кнопкой {b}. Даже если ничего не купишь, обучение продолжится; книги подождут.",
		"A shop. Its goods are on one side, in tabs that {tabprev} and {tabnext} change, and your inventory is on the "
		"other. The arrow keys go from cell to cell, and {describe} reads an item's description. Look for a {portaltome} "
		"and a {idtome}, which Akara sells; {rightclick} buys the one you are on, if you have the gold. A tome holds 20 "
		"scrolls in two cells, while loose scrolls take a cell each. {escape} closes the shop. You need not buy "
		"anything: the tutorial goes on."},
	.levelUp = {
		"Ты повысил уровень: у тебя есть очки характеристик и очко умений, которые можно потратить. Нажми {menu}: "
		"откроется меню персонажа или дерево умений; я проведу тебя по нему.",
		"You have gone up a level: you have attribute points and a skill point to spend. {character} opens your "
		"character screen, and {skilltree} the skill tree. I will guide you inside."},
	.levelUpSheet = {
		"Меню персонажа. Ты на плюсе Силы: {dpad} вверх и вниз листают четыре характеристики, а удержание {a} тратит "
		"очко на ту, где ты стоишь; удержание {x} тратит сразу пять. {rs} вверх и вниз читают твои показатели строка за "
		"строкой, а вправо называет оставшиеся очки.",
		"Your character screen. The arrow keys go to each attribute's plus, and {click} spends a point on it. {describe} "
		"reads the description of the line you are on."},
	.levelUpSwitch = {
		"Очки характеристик потрачены. Теперь очко умений: нажимай {rb}, пока не дойдёшь до дерева умений; каждое меню "
		"называет себя.",
		"Your attribute points are spent. Now your skill point: {skilltree} opens the skill tree."},
	.levelUpTree = {
		"Дерево умений. LT и RT меняют ветку, {dpad} листает её умения, а {rs} вверх читает то, на котором ты стоишь. "
		"Удержание {a} тратит на него очко, а {rs} вправо называет оставшиеся очки. Закончив, закрой дерево на {b}.",
		"The skill tree. {tabprev} and {tabnext} change the branch, and the arrow keys go through its skills. {describe} "
		"reads the one you are on, and {click} spends the point on it. {pointsleft} says the points you have left. "
		"{escape} closes the tree."},
	.levelUpTreeLater = {
		"У тебя всё ещё есть очко умений. Нажми {menu}: когда характеристики потрачены, откроется дерево умений.",
		"You still have your skill point. {skilltree} opens the skill tree."},
	.levelUpToSheet = {
		"Очко умений потрачено. Остались очки характеристик: нажимай {lb}, пока не дойдёшь до меню персонажа; каждое "
		"меню называет себя.",
		"Your skill point is spent. Attribute points are left: {character} opens your character screen."},
	.levelUpSheetLater = {
		"У тебя ещё есть очки характеристик. Нажми {menu} и перейди с помощью {lb} или {rb} к меню персонажа; каждое "
		"меню называет себя.",
		"You still have attribute points. {character} opens your character screen."},
	.levelUpBind = {
		"Чтобы пользоваться умением, назначь его на кнопку: в дереве умений на нужном умении нажми {x}, а затем кнопку, "
		"на которую его поставить. В описании каждого умения сказано, на какой оно кнопке. Пассивные умения, например "
		"мастерство, работают сами: им не нужна кнопка, и назначить её нельзя. На LT и RT, за ветками твоего класса, "
		"страница {general} содержит то, что есть у каждого персонажа, например Портал в город и Распознание; их ставят "
		"на кнопки так же.",
		"To use a skill, close the tree and put it on a key: {skills}. {rightskills} opens the skills of your right "
		"hand, and {leftskills} those of your left. {assign1} puts the skill you are on under {skill1}, and the other "
		"skill keys work the same way. Passive skills, such as the masteries, work on their own and are not in the lists."},
	.kit = {
		"Ты подобрал что-то, что можно надеть. Нажми {menu}, чтобы открыть меню; они открываются на инвентаре, и я "
		"проведу тебя по нему.",
		"You have picked up something to wear. {inventory} opens your inventory. I will guide you inside."},
	.kitOpen = {
		"Инвентарь. {dpad} переходит от ячейки к ячейке по рюкзаку и по тому, что на тебе надето, а мод называет, что в "
		"каждой. На предмете {rs} вверх читает описание, а {rs} вниз — кнопки, которыми его можно использовать, среди "
		"них и ту, что надевает. Предмет с пометкой «неопознанный» нельзя надеть, пока он не опознан свитком "
		"распознания, который продаёт Акара.",
		"Your inventory. The arrow keys go from cell to cell, through your backpack and what you have on. {describe} "
		"reads an item's description, and {equip} puts it on. An unidentified item cannot be worn until it is "
		"identified, with a scroll of identify, which Akara sells."},
	.kitWorn = {
		"Надето. Закончив, закрой инвентарь на {b}.",
		"You have it on. {escape} closes the inventory."},
	.kitDone = {
		"Готово. Что бы ты ни подобрал, надевать это нужно в инвентаре. Возвращаемся к тому, что ты делал:",
		"Whatever you pick up, you put it on in the inventory. Back to what you were doing:"},
	.levelUpDone = {
		"Готово. Попробуй сейчас новое умение один раз: нажми кнопку, на которую ты его поставил, и послушай, как оно "
		"звучит. Каждый раз, когда ты повышаешь уровень, {menu} открывает меню персонажа. Возвращаемся к тому, что ты "
		"делал:",
		"To use your new skill, choose an enemy with {enemy} and press the key you put it on. Back to what you were "
		"doing:"},
	.waypointMenu = {
		"Меню путевого камня. {dpad} вверх и вниз листает области акта, где он есть: те, где сказано «не открыто», пока "
		"не тронуты, а та, где сказано «вы здесь», — эта. На открытой области {a} сразу переносит тебя туда; LT и RT "
		"меняют акт. Пока у тебя только этот; следующий — в области «{plains}», за областью «{moor}»: коснись его, и "
		"дальше ты будешь переходить между ними мгновенно. Закрой меню кнопкой {b}.",
		"The waypoint menu. The up and down arrow keys go through the act's areas that have one. Undiscovered means you "
		"have not touched it yet, and you are here marks this one. {click} takes you to a discovered area, and {tabprev} "
		"and {tabnext} change the act. The next waypoint is in {plains}, past {moor}. {escape} closes the menu."},
	.routeStick = "{view} и {rs} вниз",
	.routeButton = "{view} и {a}",
	.firstMessage = "Первое сообщение",
	.lastMessage = "Последнее сообщение",
	.den = "Логово зла",
	.moor = "Кровавая пустошь",
	.plains = "Стылые равнины",
	.portalTome = "Фолиант возвращения",
	.identifyTome = "Фолиант распознания",
	.generalSkills = "Общие умения",
	.trade = "торговать",
	.offer = {
		"Хотите пройти обучение D2R Access, которое научит пользоваться модом? Нажмите {a} дважды (крестик на "
		"PlayStation), чтобы начать, {b} дважды (кружок), чтобы не сейчас, или {y} дважды (треугольник), чтобы я больше "
		"не спрашивал. Пока вы не ответите, игра не принимает никаких команд.",
		"Do you want the D2R Access tutorial, which teaches you how to use the mod? Press {enter} twice to start it, "
		"{escape} twice for not now, or {backspace} twice to never be asked again. Until you answer, the game takes no "
		"input."},
	.offerLater = {
		"Пока без обучения. Я спрошу снова в другой игре.",
		"Пока без обучения. Я спрошу снова в другой игре."},
	.offerNever = {
		"Больше не спрошу. Чтобы вернуть обучение, включите его в списке настроек: {view} и {rb}.",
		"I will not ask again. To have the tutorial back, turn it on in the settings list, with {settings}."},
};
}
