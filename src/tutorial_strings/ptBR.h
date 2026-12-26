#pragma once
#include "tutorial_text.h"

// Brazilian Portuguese (ptBR): the tutorial's words.
namespace D2RAccess::TutorialText::Tables {
inline constexpr Texts ptBR{
	.keyNames = {.shift = "Shift mais {}", .control = "Ctrl mais {}", .alt = "Alt mais {}", .tab = "Tab", .semicolon = "ponto e vírgula", .apostrophe = "apóstrofo", .home = "Home", .end = "End", .pageUp = "Page Up", .pageDown = "Page Down", .escape = "Esc", .enter = "Enter", .backspace = "Backspace"},
	.welcome = {
		"Tutorial do D2R Access. Vou mostrar como você se orienta com o mod até concluir a primeira missão. Cada passo "
		"pede que você faça algo; quando você faz, toca o som de passo concluído e vem o próximo. {view} e {rs} para a "
		"esquerda ou para a direita percorrem estas mensagens; {view} e {up} voltam à primeira. Na mensagem mais "
		"recente, {view} e {rs} para a direita deixam o passo e começam o próximo. Você pode desligar o tutorial na "
		"lista de ajustes, com {view} e {rb}.",
		"Tutorial do D2R Access. Cada lição ensina algumas teclas e espera até você usá-las; então toca um som e vem a "
		"próxima. {msgprev} e {msgnext} percorrem estas mensagens para trás e para a frente, e {msgfirst} vai à "
		"primeira. Na mensagem mais recente, {msgnext} deixa a lição e começa a próxima. {settings} abre a lista de "
		"ajustes, onde você pode desligar o tutorial."},
	.steps = {
		// Vitals
		{
			"Primeiro passo: o seu estado. Pressione {view} e {x} para ouvir a sua vida e a sua mana.",
			"O seu estado. {life} diz a sua vida, e {mana} a sua mana. Pressione qualquer uma das duas."},
		// Radar
		{
			"O radar soa em quatro direções conforme o que está ao redor muda; para a parte de baixo da tela, soa mais "
			"grave. Agora vou tocar os sons dele, cada um depois do seu nome e do que significa.",
			""},
		// Sounds
		{
			"[Além do radar, as coisas|As coisas] por perto emitem sons, mais alto quanto mais perto: pessoas, lugares e o "
			"que está no chão, os itens com os sons que você escolheu na lista de ajustes. [Até agora eu os mantive baixos "
			"para você ouvir só o radar. |]Vou tocar cada um depois do seu nome.",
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
			"Como escolher. {town} diz o nome da pessoa mais próxima no acampamento, depois a direção e a distância em "
			"metros. A direção é a seta que leva até lá, ou duas setas pressionadas juntas. Pressione {town} de novo para a "
			"próxima pessoa, e {townback} para voltar à anterior. A escolha nunca move você. Pressione {town} até ouvir "
			"Warriv."},
		// MeetWarriv
		{
			"Fale com Warriv. As direções do scanner são as setas do teclado: com {ls}, empurre um oitavo de volta adiante "
			"no sentido horário, então o cima dele é cima e direita. Ele está a poucos passos: ande até ele com {ls} como o "
			"scanner disse, pressione {a} ao lado dele e ouça o que ele tem a dizer. Quando ele terminar, feche o diálogo "
			"com {b}.",
			"Como agir. {act} anda até o que você escolheu e o usa: fala, abre, pega ou golpeia. Com Warriv escolhido, "
			"pressione {act}. Quando ele terminar, {escape} fecha o diálogo."},
		// Objects
		{
			"",
			"Objetos. {object} diz os baús, santuários, portas e o seu baú pessoal, que guarda os seus itens. {objectback} "
			"volta ao anterior, e {objectnear} sempre pega o mais próximo. As outras teclas de escolha funcionam do mesmo "
			"jeito. {act} usa o objeto, e você ouve o que aconteceu: usado, por exemplo, ou recusado quando o jogo não o "
			"fez. Pressione {object} agora."},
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
			"Agora Akara, a curandeira do acampamento: ela tem a primeira missão. Pressione {town} até ouvi-la, depois {act}. "
			"Você anda o caminho todo, por mais longe que seja, e se não puder chegar lá, ouve o porquê. {stop} ou qualquer "
			"seta faz você parar. Quando ela terminar, {escape} fecha o diálogo."},
		// LeaveTown
		{
			"Fora do acampamento há monstros, e cada tipo tem o seu próprio som. Antes de você sair, vou tocá-los, cada um "
			"depois do seu nome.",
			"Fora do acampamento há monstros, e cada tipo tem o seu próprio som. Antes de você sair, vou tocá-los, cada um "
			"depois do seu nome."},
		// Surroundings
		{
			"Você está em {moor}. Ao ar livre, duas perguntas situam você: {view} e {b} dão uma visão geral do terreno, e "
			"{view} e {rs} para cima, a descrição da área. Experimente a visão geral.",
			""},
		// Explore
		{
			"",
			"Você está aqui: {moor}. {explore} escolhe o terreno inexplorado mais próximo, e {act} anda até ele. Repita as "
			"duas para se orientar em um lugar novo. Pressione {explore}, depois {act}."},
		// Fight
		{
			"Há monstros aqui: eles soam como você os ouviu no acampamento, e o scanner os lista em uma categoria própria. "
			"Ataque com {a}; as suas outras habilidades estão nos botões que você deu a elas. O bipe duplo de mira diz que o "
			"seu ataque está apontado para um monstro: ataque quando o ouvir, e se ele ficar em silêncio, vire-se na direção "
			"que o scanner dá para o monstro até que apite, para não gastar nenhum ataque em uma parede ou um barril. Se a "
			"sua vida cair, beba uma poção com {dpad}. O que eles deixam cair também tem um som: chegue perto e pressione {a} "
			"para pegar; o ouro é pego quando você anda sobre ele. Mate um monstro.",
			"Como lutar. {enemy} diz o próximo inimigo na tela, e {enemynear} sempre pega o mais próximo. {act} vai até ele "
			"e golpeia uma vez; pressione de novo para cada golpe. Quando a sua vida estiver baixa, as teclas {potion1} a "
			"{potion4} bebem as poções do cinto. Se não houver inimigos aqui, explore mais com {explore} e {act}. Mate um "
			"monstro."},
		// Loot
		{
			"",
			"Saque. {loot} diz o que está no chão, do mais próximo, e {act} o pega. O ouro é pego quando você anda sobre "
			"ele. Pressione {loot} agora; se não houver nada no chão, a tecla diz isso."},
		// AssignSkill
		{
			"",
			"Habilidades. Oito teclas as lançam: {skills}. Primeiro, coloque uma habilidade em uma tecla, sem monstros por "
			"perto. {rightskills} abre a lista da mão direita, e {leftskills} a da mão esquerda. As setas percorrem a lista. "
			"{assign1} coloca a habilidade em que você está em {skill1}, e as outras teclas de habilidade funcionam do mesmo "
			"jeito. {escape} fecha a lista."},
		// CastSkill
		{
			"",
			"Como lançar. Selecione um inimigo com {enemy} e pressione a tecla da sua habilidade. Ela é lançada no inimigo, "
			"e antes você chega mais perto se for preciso. Com Shift, você a lança de onde está: {still1} para a habilidade "
			"em {skill1}. Lance uma habilidade agora."},
		// Steer
		{
			"",
			"Distância. Segure {toward} para andar até o seu alvo. Você para ao lado dele, e {act} faz o resto. Segure {away} "
			"para se afastar dos inimigos ao seu redor. Solte a tecla para parar. {where} diz onde o seu alvo está agora. "
			"Segure {toward} ou {away} por um momento."},
		// FindDen
		{
			"Encontre {den}. O mapa é refeito a cada jogo, então a entrada pode estar perto ou longe. [Siga os sons do "
			"radar, ou os tons das paredes se você os ligou: passagens inexploradas e chão inexplorado levam a terreno novo, "
			"e o radar avisa quando registra uma nova saída, que o scanner então lista entre as suas saídas. Procure ali "
			"{den}|Procure {den} entre as saídas do scanner]: quando ela aparecer na lista, a rota e a guia levam você até a "
			"entrada. Se você se perder, a categoria área inexplorada do scanner mostra para onde ir.",
			"Encontre {den}. Explore com {explore} e {act}, e pressione {exit} de vez em quando para ouvir as saídas que "
			"você encontrou. Quando ouvir {den}, {act} leva você para dentro. O mapa é novo a cada jogo, então pode estar "
			"perto ou longe. {questlog} abre o registro de missões."},
		// DenRooms
		{
			"Você está em {den}. Em cavernas e masmorras o mod conhece as salas: {view} e {y} dizem as saídas da sala em que "
			"você está. Experimente agora.",
			""},
		// ClearDen
		{
			"Ao entrar em cada sala, você ouvirá se partes dela ainda estão inexploradas. Mate todos os monstros em {den}; o "
			"jogo diz quantos restam. A categoria área inexplorada do scanner ajuda você a não deixar nenhum para trás.",
			"Você está aqui: {den}. Mate todos os monstros do lugar. {enemy} encontra os que estão na tela, e {explore} com "
			"{act} leva você aos outros. O jogo diz quantos restam."},
		// ReturnToTown
		{
			"Não restam monstros em {den}. Volte ao acampamento: abra o inventário, use o pergaminho do Portal da Cidade e "
			"entre no portal com {a}. Você também pode voltar andando com a rota e a guia.",
			"Não restam monstros em {den}. Volte ao acampamento. {inventory} abre o seu inventário; no pergaminho do Portal "
			"da Cidade, pressione {rightclick}, depois feche o inventário com {escape}. Pressione {exit} até ouvir o portal, "
			"depois {act}. Sem pergaminho, volte andando pelo mesmo caminho, saída por saída."},
		// Reward
		{
			"Fale com Akara para receber a sua recompensa, um ponto de habilidade: ao lado dela, pressione {a}.",
			"Akara tem a sua recompensa, um ponto de habilidade. Pressione {town} até ouvi-la, depois {act}."},
		// Shop
		{
			"Akara também vende livros, que economizam espaço no inventário. No menu dela, escolha {trade} com {dpad} e "
			"pressione {a}; se você o fechou, fale com ela de novo. Lá dentro eu explico como comprar.",
			"Akara também vende livros, que economizam espaço no inventário. No menu dela, vá até {trade} com as setas e "
			"pressione {click}. Se você fechou o menu, fale com ela de novo com {act}. Lá dentro eu digo como comprar."},
		// SpendSkill
		{
			"Agora gaste o seu ponto de habilidade: abra a árvore de habilidades com {menu}. LT e RT mudam o ramo, {dpad} "
			"percorre as habilidades dele, e manter {a} pressionado gasta o ponto na habilidade em que você está. Quando "
			"terminar, feche-a com {b}.",
			"Gaste o seu ponto de habilidade. {skilltree} abre a árvore de habilidades. {tabprev} e {tabnext} mudam o ramo, "
			"as setas percorrem as habilidades dele, e {click} gasta o ponto naquela em que você está. {escape} fecha a "
			"árvore."},
		// Waypoint
		{
			"Mais uma coisa que o jogo não conta: os pontos de passagem guardam o seu caminho. Toda vez que você volta a "
			"jogar, começa no acampamento, e uma área distante se alcança pelo seu ponto de passagem, que só é seu depois de "
			"você tocá-lo. O acampamento tem o dele: encontre-o na categoria de pontos de passagem do scanner, peça a rota, "
			"siga a guia e pressione {a} ao lado dele para abrir o menu.",
			"Pontos de passagem. Todo jogo começa no acampamento, e um ponto de passagem que você tocou leva você de volta à "
			"área dele. {exit} também os diz. Pressione {exit} até ouvir o ponto de passagem do acampamento, depois {act} "
			"para abrir o menu dele."},
		// Finished
		{
			"Tutorial concluído. [Você sabe se orientar: scanner, rota, guia e radar. |]Na maioria dos menus, {rs} para "
			"baixo diz o que os botões fazem ali: experimente em todo menu novo para você, como o baú pessoal. Na lista de "
			"ajustes, com {view} e {rb}, você escolhe o que o mod diz e toca. A partir daqui, o jogo é seu.",
			"Tutorial concluído. {settings} abre a lista de ajustes, onde você escolhe o que o mod diz e toca; o glossário "
			"de sons toca cada som depois do seu nome. {run} alterna entre correr e andar, para {act} e as setas. Com amigos "
			"no jogo, {player} diz os nomes deles, e {act} anda até aquele que você escolheu."}},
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
	.enemyCues = {"Monstro: os mais próximos rosnam, mais alto quanto mais perto",
		"Monstro que ataca de longe, como um arqueiro",
		"Xamã que traz monstros mortos de volta à vida: mate-o primeiro",
		"Elite: um campeão, um monstro único ou um chefe",
		"Ao alcance: um monstro entrou no alcance do seu ataque",
		"Mira: o seu ataque está apontado para um monstro que você vê"},
	.leaveTask = {
		"Agora saia do acampamento por conta própria, com o que aprendeu: entre as saídas do scanner, encontre {moor}, "
		"peça a rota, siga a guia e atravesse a saída.",
		"Agora a saída. {exit} diz cada saída pelo lugar aonde ela leva. Pressione {exit} até ouvir {moor}, depois {act}."},
	.auditionAgain = {
		"Eles vêm um depois do outro; você não precisa pressionar nada. Para ouvir um som de novo, pressione {view} e "
		"{rs} para a esquerda: o próximo espera então até {view} e {rs} para a direita. Mais tarde, ao voltar por estas "
		"mensagens, cada som toca de novo.",
		"Eles vêm um depois do outro. {msgprev} toca o último de novo e espera, e {msgnext} continua."},
	.auditionWait = {
		"Depois de cada som, {view} e {rs} para a esquerda o tocam de novo, e {view} e {rs} para a direita passam ao "
		"próximo. Mais tarde, ao voltar por estas mensagens, cada som toca de novo.",
		"Depois de cada som, {msgprev} o toca de novo, e {msgnext} passa ao próximo."},
	.portalButton = {
		"Mais rápido: {portal} abre um Portal da Cidade na hora, sem passar pelo inventário, enquanto você levar um "
		"pergaminho ou um tomo do Portal da Cidade.",
		""},
	.gold = {
		"Você pegou ouro; ele é pego quando você anda sobre ele. Quando você morre, perde parte do ouro que carrega, mas "
		"o ouro do baú está a salvo. De volta ao acampamento, abra o baú pessoal e deposite o que não precisa.",
		"Você pegou ouro. Quando você morre, perde parte do ouro que carrega, mas o ouro do baú pessoal está a salvo. De "
		"volta ao acampamento, abra o baú pessoal com {object} e {act}, e deposite o que não precisa."},
	.shop = {
		"Uma loja. O que ela vende fica de um lado, em abas que LT e RT trocam, e o seu inventário do outro. {dpad} vai "
		"de célula em célula, e {rs} para cima lê a descrição do item. Procure um {portaltome} e um {idtome}, que Akara "
		"vende; em um deles, pressione {a} e confirme para comprá-lo, se tiver o ouro. Cada um guarda até 20 pergaminhos "
		"em um espaço de uma coluna de largura e duas linhas de altura, e os pergaminhos do tipo dele que você comprar "
		"depois vão para dentro; pergaminhos soltos ocupam uma célula cada um e logo enchem o inventário. Um pergaminho "
		"de Identificação mostra o que é um item não identificado: use-o e depois escolha o item. Feche a loja com {b}. "
		"Mesmo sem comprar nada, o tutorial continua; os tomos podem esperar.",
		"Uma loja. O que ela vende fica de um lado, em abas que {tabprev} e {tabnext} trocam, e o seu inventário fica do "
		"outro. As setas vão de célula em célula, e {describe} lê a descrição de um item. Procure um {portaltome} e um "
		"{idtome}, que Akara vende; {rightclick} compra aquele em que você está, se tiver o ouro. Um tomo guarda 20 "
		"pergaminhos em duas células, enquanto pergaminhos soltos ocupam uma célula cada um. {escape} fecha a loja. Você "
		"não precisa comprar nada: o tutorial continua."},
	.levelUp = {
		"Você subiu de nível: tem pontos de atributos e um ponto de habilidade para gastar. Pressione {menu}: abre a "
		"tela do personagem ou a árvore de habilidades, e vou guiar você lá dentro.",
		"Você subiu de nível: tem pontos de atributos e um ponto de habilidade para gastar. {character} abre a tela do "
		"personagem, e {skilltree} a árvore de habilidades. Vou guiar você lá dentro."},
	.levelUpSheet = {
		"A tela do personagem. Você está no mais de Força: {dpad} para cima e para baixo percorrem os quatro atributos, "
		"e manter {a} pressionado gasta um ponto no atributo em que você está; manter {x} pressionado gasta cinco de uma "
		"vez. {rs} para cima e para baixo leem as suas estatísticas linha por linha, e para a direita diz os pontos que "
		"restam.",
		"A tela do personagem. As setas vão ao mais de cada atributo, e {click} gasta um ponto nele. {describe} lê a "
		"descrição da linha em que você está."},
	.levelUpSwitch = {
		"Os seus pontos de atributos foram gastos. Agora o seu ponto de habilidade: pressione {rb} até chegar à árvore "
		"de habilidades; cada menu diz o seu nome.",
		"Os seus pontos de atributos foram gastos. Agora o seu ponto de habilidade: {skilltree} abre a árvore de "
		"habilidades."},
	.levelUpTree = {
		"A árvore de habilidades. LT e RT mudam o ramo, {dpad} percorre as habilidades dele, e {rs} para cima lê a "
		"habilidade em que você está. Manter {a} pressionado gasta o ponto nela, e {rs} para a direita diz os pontos que "
		"restam. Quando terminar, feche-a com {b}.",
		"A árvore de habilidades. {tabprev} e {tabnext} mudam o ramo, e as setas percorrem as habilidades dele. "
		"{describe} lê aquela em que você está, e {click} gasta o ponto nela. {pointsleft} diz os pontos que restam. "
		"{escape} fecha a árvore."},
	.levelUpTreeLater = {
		"Você ainda tem o seu ponto de habilidade. Pressione {menu}: com os atributos gastos, ele abre a árvore de "
		"habilidades.",
		"Você ainda tem o seu ponto de habilidade. {skilltree} abre a árvore de habilidades."},
	.levelUpToSheet = {
		"O seu ponto de habilidade foi gasto. Ainda restam pontos de atributos: pressione {lb} até chegar à tela do "
		"personagem; cada menu diz o seu nome.",
		"O seu ponto de habilidade foi gasto. Ainda restam pontos de atributos: {character} abre a tela do personagem."},
	.levelUpSheetLater = {
		"Você ainda tem pontos de atributos. Pressione {menu} e vá com {lb} ou {rb} até a tela do personagem; cada menu "
		"diz o seu nome.",
		"Você ainda tem pontos de atributos. {character} abre a tela do personagem."},
	.levelUpBind = {
		"Para usar uma habilidade, coloque-a em um botão: na árvore de habilidades, sobre a habilidade, pressione {x} e "
		"depois o botão que quiser. A leitura de cada habilidade diz em qual botão ela está. Habilidades passivas, como "
		"as maestrias, funcionam sozinhas: não precisam de botão e não podem ter um. Com LT e RT, depois dos ramos da "
		"sua classe, a página {general} reúne o que todo personagem tem, como Portal da Cidade e Identificação; você as "
		"coloca em botões do mesmo modo.",
		"Para usar uma habilidade, feche a árvore e coloque-a em uma tecla: {skills}. {rightskills} abre as habilidades "
		"da mão direita, e {leftskills} as da esquerda. {assign1} coloca a habilidade em que você está em {skill1}, e as "
		"outras teclas de habilidade funcionam do mesmo jeito. Habilidades passivas, como as maestrias, funcionam "
		"sozinhas e não estão nas listas."},
	.kit = {
		"Você pegou algo para vestir. Pressione {menu} para abrir os menus; eles abrem no seu inventário, e vou guiar "
		"você lá dentro.",
		"Você pegou algo para vestir. {inventory} abre o seu inventário. Vou guiar você lá dentro."},
	.kitOpen = {
		"O seu inventário. {dpad} vai de célula em célula, pela mochila e pelo que você está vestindo, e o mod diz o que "
		"cada uma contém. Em um item, {rs} para cima lê a descrição dele, e {rs} para baixo os botões que você pode usar "
		"com ele, entre eles o que o equipa. Um item que diz não identificado não pode ser vestido até ser identificado, "
		"com um pergaminho de Identificação, que Akara vende.",
		"O seu inventário. As setas vão de célula em célula, pela mochila e pelo que você está vestindo. {describe} lê a "
		"descrição de um item, e {equip} o equipa. Um item não identificado não pode ser vestido até ser identificado, "
		"com um pergaminho de Identificação, que Akara vende."},
	.kitWorn = {
		"Você o está vestindo. Feche o inventário com {b} quando terminar.",
		"Você o está vestindo. {escape} fecha o inventário."},
	.kitDone = {
		"Pronto. O que quer que você pegue, o inventário é onde você veste. De volta ao que você estava fazendo:",
		"O que quer que você pegue, é no inventário que você veste. De volta ao que você estava fazendo:"},
	.levelUpDone = {
		"Pronto. Experimente agora a sua nova habilidade uma vez: pressione o botão em que você a colocou e ouça como "
		"ela soa. Sempre que você subir de nível, {menu} abre a tela do personagem. De volta ao que você estava fazendo:",
		"Para usar a sua nova habilidade, selecione um inimigo com {enemy} e pressione a tecla em que você a colocou. De "
		"volta ao que você estava fazendo:"},
	.waypointMenu = {
		"O menu do ponto de passagem. {dpad} para cima e para baixo percorre as áreas do ato que têm um: as que dizem "
		"não descoberto você ainda não tocou, e a que diz você está aqui é esta. Em uma área descoberta, {a} leva você "
		"até lá na hora; LT e RT mudam o ato. Por enquanto você só tem este; o próximo fica em {plains}, depois de {moor}: "
		"toque nele, e a partir daí você viaja de um para o outro num instante. Feche o menu com {b}.",
		"O menu do ponto de passagem. As setas para cima e para baixo percorrem as áreas do ato que têm um. Não "
		"descoberto significa que você ainda não o tocou, e você está aqui indica este. {click} leva você a uma área "
		"descoberta, e {tabprev} e {tabnext} mudam o ato. O próximo ponto de passagem fica em {plains}, depois de {moor}. "
		"{escape} fecha o menu."},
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
		"Quer fazer o tutorial do D2R Access, que ensina a usar o mod? Pressione {enter} duas vezes para começar, "
		"{escape} duas vezes para agora não, ou {backspace} duas vezes para eu não perguntar mais. Até você responder, o "
		"jogo não recebe nenhum comando."},
	.offerLater = {
		"Sem tutorial por enquanto. Vou perguntar de novo em outra partida.",
		"Sem tutorial por enquanto. Vou perguntar de novo em outra partida."},
	.offerNever = {
		"Não vou perguntar mais. Para ter o tutorial de volta, ligue-o na lista de ajustes, com {view} e {rb}.",
		"Não vou perguntar mais. Para ter o tutorial de volta, ligue-o na lista de ajustes, com {settings}."},
};
}
