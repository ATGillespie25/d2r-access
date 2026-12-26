#pragma once
#include "tutorial_text.h"

// Brazilian Portuguese (ptBR): the tutorial's words.
namespace D2RAccess::TutorialText::Tables {
inline constexpr Texts ptBR{
	.keyNames = {.shift = "Shift plus {}", .control = "Control plus {}", .alt = "Alt plus {}", .tab = "Tab", .semicolon = "semicolon", .apostrophe = "apostrophe", .home = "Home", .end = "End", .pageUp = "Page Up", .pageDown = "Page Down", .escape = "Escape", .enter = "Enter", .backspace = "Backspace"},
	.welcome = {
		"Tutorial do D2R Access. Vou mostrar como você se orienta com o mod até concluir a primeira missão. Cada passo "
		"pede que você faça algo; quando você faz, toca o som de passo concluído e vem o próximo. {view} e {rs} para a "
		"esquerda ou para a direita percorrem estas mensagens; {view} e {up} voltam à primeira. Você pode desligar o "
		"tutorial na lista de ajustes, com {view} e {rb}.",
		"D2R Access tutorial. Each lesson teaches a few keys and waits until you use them; then a sound plays and the "
		"next one comes. {msgprev} and {msgnext} go back and forth through these messages, and {msgfirst} goes to the "
		"first. On the newest message, {msgnext} leaves the lesson and starts the next one. {settings} opens the "
		"settings list, where you can turn the tutorial off."},
	.steps = {
		// Vitals
		{
			"Primeiro passo: o seu estado. Pressione {view} e {x} para ouvir a sua vida e a sua mana.",
			"Your state. {life} says your life, and {mana} your mana. Press either one."},
		// Radar
		{
			"O radar soa em quatro direções conforme o que está ao redor muda; para a parte de baixo da tela, soa mais "
			"grave. Agora vou tocar os sons dele, cada um depois do seu nome e do que significa.",
			""},
		// Sounds
		{
			"[Além do radar, as coisas|As coisas] por perto soam de onde estão, mais alto quanto mais perto: pessoas, "
			"lugares e o que está no chão, os itens com os sons que você escolheu na lista de ajustes. [Até agora eu os "
			"mantive baixos para você ouvir só o radar. |]Vou tocar cada um depois do seu nome.",
			""},
		// Scanner
		{
			"O scanner. Ele lista o que há no mapa por categoria: saídas, NPCs, pontos de passagem e mais, do mais próximo, "
			"com a distância e a direção. Com {rs}, para cima e para baixo mudam a categoria, e esquerda e direita a "
			"percorrem. Encontre Warriv na categoria de NPCs: ele é o mais próximo de você.",
			""},
		// Choose
		{
			"",
			"Choosing. {town} names the nearest person in the camp, then the direction and the distance in yards. The "
			"direction is the arrow key that walks there, or two arrow keys held together. Press {town} again for the next "
			"person, and {townback} to go back one. Choosing never moves you. Press {town} until you hear Warriv."},
		// MeetWarriv
		{
			"Fale com Warriv. As direções do scanner são as setas do teclado: com {ls}, empurre um oitavo de volta adiante "
			"no sentido horário, então o cima dele é cima e direita. Ele está a poucos passos: ande até ele com {ls} como o "
			"scanner disse, pressione {a} ao lado dele e ouça o que ele tem a dizer. Quando ele terminar, feche o diálogo "
			"com {b}.",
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
			"Agora Akara, a curandeira do acampamento: ela tem a primeira missão. Ela está mais longe; encontre-a na "
			"categoria de NPCs do scanner.",
			""},
		// Route
		{
			"A rota. Ela diz o caminho até o que o scanner nomeou, em direções e distâncias, como você planejaria no "
			"minimapa; ela não anda por você. Com Akara nomeada, pressione {route}.",
			""},
		// Beacon
		{
			"A guia. Ela emite sinais na direção do que o scanner nomeou e conduz você pelo caminho, mas quem anda é você. "
			"Pressione {view} e {lb} para seguir Akara, e ande em direção aos sinais até chegar nela; outro toque a solta.",
			""},
		// Talk
		{
			"Fale com Akara: ao lado dela, pressione {a}. Ela tem uma missão para você. Quando ela terminar, feche o diálogo "
			"com {b}.",
			"Now Akara, the camp's healer: she has the first quest. Press {town} until you hear her, then {act}. You walk "
			"the whole way, however far, and if you cannot get there, you hear why. {stop} or any arrow key stops you. When "
			"she has finished, {escape} closes the dialogue."},
		// LeaveTown
		{
			"Fora do acampamento há monstros, e cada tipo soa do seu jeito, de onde está. Antes de você sair, vou tocá-los, "
			"cada um depois do seu nome.",
			"Outside the camp there are monsters, and each kind has its own sound. Before you go, I will play them, each "
			"after its name."},
		// Surroundings
		{
			"Você está em {moor}. Ao ar livre, duas perguntas situam você: {view} e {b} dão uma visão geral do terreno, e "
			"{view} e {rs} para cima, a descrição da área. Experimente a visão geral.",
			""},
		// Explore
		{
			"",
			"You are in {moor}. {explore} chooses the nearest ground you have not explored, and {act} walks there. Repeat "
			"the two to find your way in a new place. Press {explore}, then {act}."},
		// Fight
		{
			"Há monstros aqui: eles soam como você os ouviu no acampamento, e o scanner os lista em uma categoria própria. "
			"Ataque com {a}; as suas outras habilidades estão nos botões que você deu a elas. O bipe duplo de mira diz que o "
			"seu ataque está apontado para um monstro: ataque quando o ouvir, e se ele ficar em silêncio, vire-se para o "
			"rosnado até que apite, para não gastar nenhum ataque em uma parede ou um barril. Se a sua vida cair, beba uma "
			"poção com {dpad}. O que eles deixam cair soa de onde está: chegue perto e pressione {a} para pegar; o ouro é "
			"pego quando você anda sobre ele. Mate um monstro.",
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
			"Encontre {den}. O mapa é refeito a cada jogo, então a entrada pode estar perto ou longe. [Siga os sons do "
			"radar, ou os tons das paredes se você os ligou: passagens inexploradas e chão inexplorado levam a terreno novo, "
			"e o radar avisa quando registra uma nova saída, que o scanner então lista entre as suas saídas. Procure ali "
			"{den}|Procure {den} entre as saídas do scanner]: quando ela aparecer na lista, a rota e a guia levam você até a "
			"entrada. Se você se perder, a categoria área inexplorada do scanner mostra para onde ir.",
			"Find {den}. Explore with {explore} and {act}, and press {exit} now and then to hear the ways out you have "
			"found. When it names {den}, {act} takes you in. The map is new in every game, so it may be near or far. "
			"{questlog} opens the quest log."},
		// DenRooms
		{
			"Você está em {den}. Em cavernas e masmorras o mod conhece as salas: {view} e {y} dizem as saídas da sala em que "
			"você está. Experimente agora.",
			""},
		// ClearDen
		{
			"Ao entrar em cada sala, você ouvirá se partes dela ainda estão inexploradas. Mate todos os monstros em {den}; o "
			"jogo diz quantos restam. A categoria área inexplorada do scanner ajuda você a não deixar nenhum para trás.",
			"You are in {den}. Kill every monster in it. {enemy} finds those on screen, and {explore} with {act} takes you "
			"to the rest. The game says how many are left."},
		// ReturnToTown
		{
			"Não restam monstros em {den}. Volte ao acampamento: abra o inventário, use o pergaminho do Portal da Cidade e "
			"entre no portal com {a}. Você também pode voltar andando com a rota e a guia.",
			"{den} is clear. Go back to the camp. {inventory} opens your inventory; on the town portal scroll, press "
			"{rightclick}, then close the inventory with {escape}. Press {exit} until you hear the portal, then {act}. "
			"Without a scroll, walk back the same way, exit by exit."},
		// Reward
		{
			"Fale com Akara para receber a sua recompensa, um ponto de habilidade: ao lado dela, pressione {a}.",
			"Akara has your reward, a skill point. Press {town} until you hear her, then {act}."},
		// Shop
		{
			"Akara também vende livros, que economizam espaço no inventário. No menu dela, escolha {trade} com {dpad} e "
			"pressione {a}; se você o fechou, fale com ela de novo. Lá dentro eu explico como comprar.",
			"Akara also sells tomes, which save room in your inventory. In her menu, go to {trade} with the arrow keys and "
			"press {click}. If you closed the menu, talk to her again with {act}. Inside, I will tell you how to buy."},
		// SpendSkill
		{
			"Agora gaste o seu ponto de habilidade: abra a árvore de habilidades com {menu}. LT e RT mudam o ramo, {dpad} "
			"percorre as habilidades dele, e manter {a} pressionado gasta o ponto na habilidade em que você está. Quando "
			"terminar, feche-a com {b}.",
			"Spend your skill point. {skilltree} opens the skill tree. {tabprev} and {tabnext} change the branch, the arrow "
			"keys go through its skills, and {click} spends the point on the one you are on. {escape} closes the tree."},
		// Waypoint
		{
			"Mais uma coisa que o jogo não conta: os pontos de passagem guardam o seu caminho. Toda vez que você volta a "
			"jogar, começa no acampamento, e uma área distante se alcança pelo seu ponto de passagem, que só é seu depois de "
			"você tocá-lo. O acampamento tem o dele: encontre-o na categoria de pontos de passagem do scanner, peça a rota, "
			"siga a guia e pressione {a} ao lado dele para abrir o menu.",
			"Waypoints. Every game starts in the camp, and a waypoint you have touched takes you back to its area. {exit} "
			"names them too. Press {exit} until you hear the camp's waypoint, then {act} to open its menu."},
		// Finished
		{
			"Tutorial concluído. [Você sabe se orientar: scanner, rota, guia e radar. |]Na maioria dos menus, {rs} para "
			"baixo diz o que os botões fazem ali: experimente em todo menu novo para você, como o baú pessoal. Na lista de "
			"ajustes, com {view} e {rb}, você escolhe o que o mod diz e toca. A partir daqui, o jogo é seu.",
			"Tutorial complete. {settings} opens the settings list, where you choose what the mod says and plays; its sound "
			"glossary plays each sound after its name. {run} switches between running and walking, for {act} and the arrow "
			"keys. With friends in the game, {player} names them, and {act} walks to the one you chose."}},
	.radarTask = {
		"Agora ande com {ls} até ouvir uma parede.",
		""},
	.cues = {"Passagem: uma abertura que leva a outra sala ou a uma saída",
		"Passagem inexplorada: a passagem com dois bipes no final; ela leva a terreno que você ainda não viu",
		"Chão livre: você pode andar nessa direção; mais adiante pode haver qualquer coisa, até uma passagem",
		"Chão inexplorado: o chão com os dois bipes; nessa direção há terreno que você ainda não viu",
		"Parede: ela bloqueia o seu caminho",
		"Porta: ela abre para deixar você passar",
		"Obstáculo pequeno: algo pequeno no seu caminho que você pode contornar"},
	.worldCues = {"NPC, alguém para conversar",
		"NPC com ponto de exclamação: ele tem algo para você",
		"Baú pessoal, o baú onde você guarda os seus itens",
		"Escada, entrada ou portal",
		"Limite da área, o caminho para outra área",
		"Área inexplorada",
		"Ouro no chão",
		"Uma poção no chão",
		"Um item no chão que você pode vestir, como uma arma"},
	.worldTask = {
		"Agora vão soar os que estão ao seu redor. Se você não sabe o que um som é, o scanner diz o que há ali, e cada "
		"som pode ser desligado na lista de ajustes.",
		""},
	.enemyCues = {"Monster: the nearest ones growl, louder the closer they are",
		"Monstro que ataca de longe, como um arqueiro",
		"Xamã que traz monstros mortos de volta à vida: mate-o primeiro",
		"Elite: um campeão, um monstro único ou um chefe",
		"Ao alcance: um monstro entrou no alcance do seu ataque",
		"Mira: o seu ataque está apontado para um monstro que você vê"},
	.leaveTask = {
		"Agora saia do acampamento por conta própria, com o que aprendeu: entre as saídas do scanner, encontre {moor}, "
		"peça a rota, siga a guia e atravesse a saída.",
		"Now the way out. {exit} names each exit by where it leads. Press {exit} until you hear {moor}, then {act}."},
	.auditionAgain = {
		"Eles vêm um depois do outro; você não precisa pressionar nada. Para ouvir um som de novo, pressione {view} e "
		"{rs} para a esquerda: o próximo espera então até {view} e {rs} para a direita. Mais tarde, ao voltar por estas "
		"mensagens, cada som toca de novo.",
		"They play one after another. {msgprev} plays the last one again and waits, and {msgnext} goes on."},
	.auditionWait = {
		"Depois de cada som, {view} e {rs} para a esquerda o tocam de novo, e {view} e {rs} para a direita passam ao "
		"próximo. Mais tarde, ao voltar por estas mensagens, cada som toca de novo.",
		"After each sound, {msgprev} plays it again, and {msgnext} goes on to the next."},
	.portalButton = {
		"Mais rápido: {portal} abre um Portal da Cidade na hora, sem passar pelo inventário, enquanto você levar um "
		"pergaminho ou um tomo do Portal da Cidade.",
		""},
	.gold = {
		"Você pegou ouro; ele é pego quando você anda sobre ele. Quando você morre, perde parte do ouro que carrega, mas "
		"o ouro do baú está a salvo. De volta ao acampamento, abra o baú pessoal e deposite o que não precisa.",
		"You picked up gold. When you die, you lose part of the gold you carry, but gold in the stash is safe. Back in "
		"the camp, open the stash with {object} and {act}, and deposit what you do not need."},
	.shop = {
		"Uma loja. O que ela vende fica de um lado, em abas que LT e RT trocam, e o seu inventário do outro. {dpad} vai "
		"de célula em célula, e {rs} para cima lê a descrição do item. Procure um {portaltome} e um {idtome}, que Akara "
		"vende; em um deles, pressione {a} e confirme para comprá-lo, se tiver o ouro. Cada um guarda até 20 pergaminhos "
		"em um espaço de uma coluna de largura e duas linhas de altura, e os pergaminhos do tipo dele que você comprar "
		"depois vão para dentro; pergaminhos soltos ocupam uma célula cada um e logo enchem o inventário. Um pergaminho "
		"de Identificação mostra o que é um item não identificado: use-o e depois escolha o item. Feche a loja com {b}. "
		"Mesmo sem comprar nada, o tutorial continua; os tomos podem esperar.",
		"A shop. Its goods are on one side, in tabs that {tabprev} and {tabnext} change, and your inventory is on the "
		"other. The arrow keys go from cell to cell, and {describe} reads an item's description. Look for a {portaltome} "
		"and a {idtome}, which Akara sells; {rightclick} buys the one you are on, if you have the gold. A tome holds 20 "
		"scrolls in two cells, while loose scrolls take a cell each. {escape} closes the shop. You need not buy "
		"anything: the tutorial goes on."},
	.levelUp = {
		"Você subiu de nível: tem pontos de atributos e um ponto de habilidade para gastar. Pressione {menu}: abre a "
		"tela do personagem ou a árvore de habilidades, e vou guiar você lá dentro.",
		"You have gone up a level: you have attribute points and a skill point to spend. {character} opens your "
		"character screen, and {skilltree} the skill tree. I will guide you inside."},
	.levelUpSheet = {
		"A tela do personagem. Você está no mais de Força: {dpad} para cima e para baixo percorrem os quatro atributos, "
		"e manter {a} pressionado gasta um ponto no atributo em que você está; manter {x} pressionado gasta cinco de uma "
		"vez. {rs} para cima e para baixo leem as suas estatísticas linha por linha, e para a direita diz os pontos que "
		"restam.",
		"Your character screen. The arrow keys go to each attribute's plus, and {click} spends a point on it. {describe} "
		"reads the description of the line you are on."},
	.levelUpSwitch = {
		"Os seus pontos de atributos foram gastos. Agora o seu ponto de habilidade: pressione {rb} até chegar à árvore "
		"de habilidades; cada menu diz o seu nome.",
		"Your attribute points are spent. Now your skill point: {skilltree} opens the skill tree."},
	.levelUpTree = {
		"A árvore de habilidades. LT e RT mudam o ramo, {dpad} percorre as habilidades dele, e {rs} para cima lê a "
		"habilidade em que você está. Manter {a} pressionado gasta o ponto nela, e {rs} para a direita diz os pontos que "
		"restam. Quando terminar, feche-a com {b}.",
		"The skill tree. {tabprev} and {tabnext} change the branch, and the arrow keys go through its skills. {describe} "
		"reads the one you are on, and {click} spends the point on it. {pointsleft} says the points you have left. "
		"{escape} closes the tree."},
	.levelUpTreeLater = {
		"Você ainda tem o seu ponto de habilidade. Pressione {menu}: com os atributos gastos, ele abre a árvore de "
		"habilidades.",
		"You still have your skill point. {skilltree} opens the skill tree."},
	.levelUpToSheet = {
		"O seu ponto de habilidade foi gasto. Ainda restam pontos de atributos: pressione {lb} até chegar à tela do "
		"personagem; cada menu diz o seu nome.",
		"Your skill point is spent. Attribute points are left: {character} opens your character screen."},
	.levelUpSheetLater = {
		"Você ainda tem pontos de atributos. Pressione {menu} e vá com {lb} ou {rb} até a tela do personagem; cada menu "
		"diz o seu nome.",
		"You still have attribute points. {character} opens your character screen."},
	.levelUpBind = {
		"Para usar uma habilidade, coloque-a em um botão: na árvore de habilidades, sobre a habilidade, pressione {x} e "
		"depois o botão que quiser. A leitura de cada habilidade diz em qual botão ela está. Habilidades passivas, como "
		"as maestrias, funcionam sozinhas: não precisam de botão e não podem ter um. Com LT e RT, depois dos ramos da "
		"sua classe, a página {general} reúne o que todo personagem tem, como Portal da Cidade e Identificação; você as "
		"coloca em botões do mesmo modo.",
		"To use a skill, close the tree and put it on a key: {skills}. {rightskills} opens the skills of your right "
		"hand, and {leftskills} those of your left. {assign1} puts the skill you are on under {skill1}, and the other "
		"skill keys work the same way. Passive skills, such as the masteries, work on their own and are not in the lists."},
	.kit = {
		"Você pegou algo para vestir. Pressione {menu} para abrir os menus; eles abrem no seu inventário, e vou guiar "
		"você lá dentro.",
		"You have picked up something to wear. {inventory} opens your inventory. I will guide you inside."},
	.kitOpen = {
		"O seu inventário. {dpad} vai de célula em célula, pela mochila e pelo que você está vestindo, e o mod diz o que "
		"cada uma contém. Em um item, {rs} para cima lê a descrição dele, e {rs} para baixo os botões que você pode usar "
		"com ele, entre eles o que o equipa. Um item que diz não identificado não pode ser vestido até ser identificado, "
		"com um pergaminho de Identificação, que Akara vende.",
		"Your inventory. The arrow keys go from cell to cell, through your backpack and what you have on. {describe} "
		"reads an item's description, and {equip} puts it on. An unidentified item cannot be worn until it is "
		"identified, with a scroll of identify, which Akara sells."},
	.kitWorn = {
		"Você o está vestindo. Feche o inventário com {b} quando terminar.",
		"You have it on. {escape} closes the inventory."},
	.kitDone = {
		"Pronto. O que quer que você pegue, o inventário é onde você veste. De volta ao que você estava fazendo:",
		"Whatever you pick up, you put it on in the inventory. Back to what you were doing:"},
	.levelUpDone = {
		"Pronto. Experimente agora a sua nova habilidade uma vez: pressione o botão em que você a colocou e ouça como "
		"ela soa. Sempre que você subir de nível, {menu} abre a tela do personagem. De volta ao que você estava fazendo:",
		"To use your new skill, choose an enemy with {enemy} and press the key you put it on. Back to what you were "
		"doing:"},
	.waypointMenu = {
		"O menu do ponto de passagem. {dpad} para cima e para baixo percorre as áreas do ato que têm um: as que dizem "
		"não descoberto você ainda não tocou, e a que diz você está aqui é esta. Em uma área descoberta, {a} leva você "
		"até lá na hora; LT e RT mudam o ato. Por enquanto você só tem este; o próximo fica em {plains}, depois de {moor}: "
		"toque nele, e a partir daí você viaja de um para o outro num instante. Feche o menu com {b}.",
		"The waypoint menu. The up and down arrow keys go through the act's areas that have one. Undiscovered means you "
		"have not touched it yet, and you are here marks this one. {click} takes you to a discovered area, and {tabprev} "
		"and {tabnext} change the act. The next waypoint is in {plains}, past {moor}. {escape} closes the menu."},
	.routeStick = "{view} e {rs} para baixo",
	.routeButton = "{view} e {a}",
	.firstMessage = "Primeira mensagem",
	.lastMessage = "Última mensagem",
	.den = "Covil do Mal",
	.moor = "Charco Sangrento",
	.plains = "Planície Gélida",
	.portalTome = "Tomo do Portal da Cidade",
	.identifyTome = "Tomo de Identificação",
	.generalSkills = "Habilidades gerais",
	.trade = "negociar",
	.offer = {
		"Quer fazer o tutorial do D2R Access, que ensina a usar o mod? Pressione {a} duas vezes (xis no PlayStation) "
		"para começar, {b} duas vezes (círculo) para agora não, ou {y} duas vezes (triângulo) para eu não perguntar "
		"mais. Até você responder, o jogo não recebe nenhum comando.",
		"Do you want the D2R Access tutorial, which teaches you how to use the mod? Press {enter} twice to start it, "
		"{escape} twice for not now, or {backspace} twice to never be asked again. Until you answer, the game takes no "
		"input."},
	.offerLater = {
		"Sem tutorial por enquanto. Vou perguntar de novo em outra partida.",
		"Sem tutorial por enquanto. Vou perguntar de novo em outra partida."},
	.offerNever = {
		"Não vou perguntar mais. Para ter o tutorial de volta, ligue-o na lista de ajustes, com {view} e {rb}.",
		"I will not ask again. To have the tutorial back, turn it on in the settings list, with {settings}."},
};
}
