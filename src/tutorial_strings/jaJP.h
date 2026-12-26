#pragma once
#include "tutorial_text.h"

// Japanese (jaJP): the tutorial's words.
namespace D2RAccess::TutorialText::Tables {
inline constexpr Texts jaJP{
	.keyNames = {.shift = "Shift plus {}", .control = "Control plus {}", .alt = "Alt plus {}", .tab = "Tab", .semicolon = "semicolon", .apostrophe = "apostrophe", .home = "Home", .end = "End", .pageUp = "Page Up", .pageDown = "Page Down", .escape = "Escape", .enter = "Enter", .backspace = "Backspace"},
	.welcome = {
		"D2R Accessのチュートリアルです。最初のクエストが終わるまで、このモッドで進む道を見つける方法をご案内します。各ス"
		"テップでは何かを行うよう案内します。行うとステップ完了の音が鳴り、次のステップに進みます。{view}と{rs}の左右でこ"
		"れらのメッセージを順に読み、{view}と{up}で最初に戻ります。チュートリアルは、設定リストで{view}と{rb}を押すとオフ"
		"にできます。",
		"D2R Access tutorial. Each lesson teaches a few keys and waits until you use them; then a sound plays and the "
		"next one comes. {msgprev} and {msgnext} go back and forth through these messages, and {msgfirst} goes to the "
		"first. On the newest message, {msgnext} leaves the lesson and starts the next one. {settings} opens the "
		"settings list, where you can turn the tutorial off."},
	.steps = {
		// Vitals
		{
			"最初のステップは、自分の状態です。{view}と{x}を押すと、ライフとマナを読み上げます。",
			"Your state. {life} says your life, and {mana} your mana. Press either one."},
		// Radar
		{
			"レーダーは、周囲が変わると四方向に音を出します。画面の下に向かう音は低くなります。これからレーダーの音を、名前と"
			"意味に続けて一つずつ再生します。",
			""},
		// Sounds
		{
			"[レーダーのほかに、|]近くにあるものは、その位置から音が聞こえ、近いほど大きく聞こえます。人、場所、地面にあるも"
			"ののうち、設定リストで選んだ音のものが鳴ります。[ここまでは、レーダーだけが聞こえるように小さくしていました。|]"
			"これから一つずつ、名前に続けて再生します。",
			""},
		// Scanner
		{
			"スキャナーです。マップにあるものを、出口、NPC、ウェイポイントなどのカテゴリーごとに、近い順に、距離と方向つきで"
			"一覧にします。{rs}の上下でカテゴリーを変え、左右で一覧を順に読みます。NPCカテゴリーでワリヴを探してください。い"
			"ちばん近くにいるのが彼です。",
			""},
		// Choose
		{
			"",
			"Choosing. {town} names the nearest person in the camp, then the direction and the distance in yards. The "
			"direction is the arrow key that walks there, or two arrow keys held together. Press {town} again for the next "
			"person, and {townback} to go back one. Choosing never moves you. Press {town} until you hear Warriv."},
		// MeetWarriv
		{
			"ワリヴと話します。スキャナーの方向はキーボードの方向キーの向きです。{ls}では時計回りに45度ずらして倒すので、スキ"
			"ャナーの上は右上になります。彼は数歩先にいます。スキャナーが伝えた方向へ{ls}で歩いて近づき、そばで{a}を押して、"
			"彼の話を聞いてください。話が終わったら、{b}で会話を閉じます。",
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
			"次は、キャンプの治療師アカラです。最初のクエストは彼女が持っています。彼女は少し離れています。スキャナーのNPCカ"
			"テゴリーで探してください。",
			""},
		// Route
		{
			"ルートです。スキャナーが示したものまでの道順を、ミニマップで計画するように、方向と距離で伝えます。自動では歩きま"
			"せん。アカラが示されている状態で、{route}を押してください。",
			""},
		// Beacon
		{
			"誘導です。スキャナーが示したものの方向に合図音を出して道案内をしますが、歩くのはあなたです。{view}と{lb}を押すと"
			"アカラへ誘導します。合図音のほうへ歩いて彼女のところまで行ってください。もう一度押すと解除されます。",
			""},
		// Talk
		{
			"アカラと話します。そばで{a}を押してください。彼女はあなたにクエストを持っています。話が終わったら、{b}で会話を閉"
			"じます。",
			"Now Akara, the camp's healer: she has the first quest. Press {town} until you hear her, then {act}. You walk "
			"the whole way, however far, and if you cannot get there, you hear why. {stop} or any arrow key stops you. When "
			"she has finished, {escape} closes the dialogue."},
		// LeaveTown
		{
			"キャンプの外には魔物がいて、種類ごとにその位置から違う音が聞こえます。出発する前に、名前に続けて一つずつ再生しま"
			"す。",
			"Outside the camp there are monsters, and each kind has its own sound. Before you go, I will play them, each "
			"after its name."},
		// Surroundings
		{
			"{moor}に着きました。屋外では二つの質問で居場所がわかります。{view}と{b}は地形の概要を、{view}と{rs}の上はエリア"
			"の説明を伝えます。概要を試してください。",
			""},
		// Explore
		{
			"",
			"You are in {moor}. {explore} chooses the nearest ground you have not explored, and {act} walks there. Repeat "
			"the two to find your way in a new place. Press {explore}, then {act}."},
		// Fight
		{
			"ここには魔物がいます。キャンプで聞いたのと同じ音が聞こえ、スキャナーは専用のカテゴリーに一覧にします。{a}で攻撃"
			"します。ほかのスキルは、割り当てたボタンにあります。照準音の二重ビープは、攻撃が魔物に向いていることを示します。"
			"聞こえたら攻撃し、鳴らないときは、鳴るまでうなり声のほうを向いて、壁や樽に攻撃を使わないようにします。ライフが減"
			"ったら、{dpad}でポーションを飲みます。魔物が落としたものは、その位置から音が聞こえます。近づいて{a}を押すと拾え"
			"ます。ゴールドは上を歩くと拾えます。魔物を一体倒してください。",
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
			"{den}を探します。マップはゲームごとに新しく作られるので、入口は近いことも遠いこともあります。[レーダーの音か、オ"
			"ンにしていれば壁の音に従ってください。未探索の通路と床は新しい土地へ続いています。レーダーは新しい出口を記録する"
			"と知らせ、スキャナーはそれを出口の一覧に加えます。その一覧で{den}を探してください|スキャナーの出口の一覧で{den}"
			"を探してください]。載ったら、ルートと誘導が入口まで案内します。迷ったら、スキャナーの未探索のエリアカテゴリーが"
			"行き先を示します。",
			"Find {den}. Explore with {explore} and {act}, and press {exit} now and then to hear the ways out you have "
			"found. When it names {den}, {act} takes you in. The map is new in every game, so it may be near or far. "
			"{questlog} opens the quest log."},
		// DenRooms
		{
			"{den}に着きました。洞窟やダンジョンでは、モッドが部屋を把握しています。{view}と{y}は今いる部屋の出口を伝えます。"
			"今試してください。",
			""},
		// ClearDen
		{
			"各部屋に入ると、まだ未探索の部分があるかどうかが聞こえます。{den}の魔物をすべて倒してください。残りの数はゲーム"
			"が伝えます。スキャナーの未探索のエリアカテゴリーを使うと、倒し漏らしを防げます。",
			"You are in {den}. Kill every monster in it. {enemy} finds those on screen, and {explore} with {act} takes you "
			"to the rest. The game says how many are left."},
		// ReturnToTown
		{
			"{den}は片付きました。キャンプに戻ります。所持品を開き、タウン・ポータルの巻物を使って、{a}でポータルに入ります。"
			"ルートと誘導で歩いて戻ることもできます。",
			"{den} is clear. Go back to the camp. {inventory} opens your inventory; on the town portal scroll, press "
			"{rightclick}, then close the inventory with {escape}. Press {exit} until you hear the portal, then {act}. "
			"Without a scroll, walk back the same way, exit by exit."},
		// Reward
		{
			"アカラと話して、報酬のスキル・ポイントを受け取ります。彼女のそばで{a}を押してください。",
			"Akara has your reward, a skill point. Press {town} until you hear her, then {act}."},
		// Shop
		{
			"アカラは巻物を収める書も売っていて、所持品の場所を節約できます。彼女のメニューで{dpad}を使って「{trade}」を選び"
			"、{a}を押してください。閉じてしまった場合は、もう一度彼女と話してください。中で買い方を説明します。",
			"Akara also sells tomes, which save room in your inventory. In her menu, go to {trade} with the arrow keys and "
			"press {click}. If you closed the menu, talk to her again with {act}. Inside, I will tell you how to buy."},
		// SpendSkill
		{
			"では、スキル・ポイントを使いましょう。{menu}を押してスキルツリーを開きます。LTとRTでブランチを変え、{dpad}でスキ"
			"ルを順に移動し、{a}を押し続けると今いるスキルにポイントを使います。終わったら{b}で閉じます。",
			"Spend your skill point. {skilltree} opens the skill tree. {tabprev} and {tabnext} change the branch, the arrow "
			"keys go through its skills, and {click} spends the point on the one you are on. {escape} closes the tree."},
		// Waypoint
		{
			"もう一つ、ゲームが教えてくれないことがあります。ウェイポイントはあなたの道を記憶します。戻るたびにキャンプから始"
			"まり、遠いエリアへはそのウェイポイントで行きます。ウェイポイントは、触れて初めてあなたのものになります。キャンプ"
			"にも専用のものがあります。スキャナーのウェイポイントカテゴリーで探し、ルートを頼み、誘導に従って進み、そばで{a}"
			"を押すとメニューが開きます。",
			"Waypoints. Every game starts in the camp, and a waypoint you have touched takes you back to its area. {exit} "
			"names them too. Press {exit} until you hear the camp's waypoint, then {act} to open its menu."},
		// Finished
		{
			"チュートリアルは終わりです。[スキャナー、ルート、誘導、レーダーで道を見つける方法がわかりました。|]ほとんどのメ"
			"ニューでは、{rs}の下を押すと、そこでボタンが何をするかを伝えます。収納箱など、初めてのメニューで試してください。"
			"設定リストは{view}と{rb}で開き、モッドが話すことや鳴らす音を選べます。ここからは、あなたのゲームです。",
			"Tutorial complete. {settings} opens the settings list, where you choose what the mod says and plays; its sound "
			"glossary plays each sound after its name. {run} switches between running and walking, for {act} and the arrow "
			"keys. With friends in the game, {player} names them, and {act} walks to the one you chose."}},
	.radarTask = {
		"今度は、壁の音が聞こえるまで{ls}で歩いてください。",
		""},
	.cues = {"通路：別の部屋や出口へ続く開口部",
		"未探索地への通路：端に二つの短い音がある通路で、まだ見ていない土地へ続いています",
		"開けた床：その方向へ歩けます。先には通路など、何があるかわかりません",
		"未探索の床：二つの短い音がある床で、その先にまだ見ていない土地があります",
		"壁：行く手をふさぎます",
		"扉：開くと通れます",
		"小さな障害物：道にある小さなもので、避けて通れます"},
	.worldCues = {"NPC、話しかけられる相手",
		"！マークのあるNPC：あなたに用があります",
		"収納箱、アイテムをしまっておく箱",
		"階段、入口またはポータル",
		"エリアの境界、別のエリアへの入口",
		"未探索のエリア",
		"地面のゴールド",
		"地面のポーション",
		"地面にある武器など、身につけられるアイテム"},
	.worldTask = {
		"今度は、周りにあるものの音が鳴ります。音が何かわからないときは、スキャナーで何があるか確認できます。それぞれの音"
		"は設定リストでオフにできます。",
		""},
	.enemyCues = {"Monster: the nearest ones growl, louder the closer they are",
		"遠くから攻撃する魔物、たとえば弓兵",
		"死んだ魔物を生き返らせるシャーマン：最初に倒してください",
		"エリート：チャンピオン、ユニークモンスター、またはボス",
		"射程内：魔物があなたの攻撃の届く範囲に入りました",
		"照準音：見えている魔物に攻撃が向いています"},
	.leaveTask = {
		"今度は、ここまでに学んだことで、自分でキャンプを出ます。スキャナーの出口から{moor}を探し、ルートを調べ、誘導に従"
		"って、出口を越えてください。",
		"Now the way out. {exit} names each exit by where it leads. Press {exit} until you hear {moor}, then {act}."},
	.auditionAgain = {
		"音は続けて再生されるので、何も押す必要はありません。もう一度聞きたいときは、{view}と{rs}の左を押してください。次"
		"の音は、{view}と{rs}の右を押すまで待ちます。あとでこれらのメッセージをさかのぼると、各音がもう一度再生されます。",
		"They play one after another. {msgprev} plays the last one again and waits, and {msgnext} goes on."},
	.auditionWait = {
		"各音のあと、{view}と{rs}の左でもう一度再生し、{view}と{rs}の右で次へ進みます。あとでこれらのメッセージをさかのぼ"
		"ると、各音がもう一度再生されます。",
		"After each sound, {msgprev} plays it again, and {msgnext} goes on to the next."},
	.portalButton = {
		"もっと手早く：タウン・ポータルの巻物か書を持っているあいだは、{portal}で所持品を開かずにすぐタウン・ポータルを開"
		"けます。",
		""},
	.gold = {
		"ゴールドを拾いました。ゴールドは上を歩くと拾えます。死亡すると、持っているゴールドの一部を失いますが、収納箱のゴ"
		"ールドは安全です。キャンプに戻ったら、収納箱を開いて、不要なゴールドを預けてください。",
		"You picked up gold. When you die, you lose part of the gold you carry, but gold in the stash is safe. Back in "
		"the camp, open the stash with {object} and {act}, and deposit what you do not need."},
	.shop = {
		"ショップです。売っているものは片側にあり、LTとRTで切り替えるタブに分かれています。反対側があなたの所持品です。"
		"{dpad}でマスからマスへ移動し、{rs}の上でアイテムの説明を読みます。アカラが売っている{portaltome}と{idtome}を探し"
		"てください。どちらかの上で{a}を押して確認すると、ゴールドがあれば買えます。どちらも横1マス・縦2マスの場所に巻物"
		"を20枚まで入れられ、その後に買った同じ種類の巻物はその中に入ります。ばらの巻物は一枚ごとに一マスを使い、すぐに所"
		"持品がいっぱいになります。鑑定の巻物は、未鑑定のアイテムの正体を表示します。使ってから、アイテムを選んでください"
		"。ショップは{b}で閉じます。何も買わなくてもチュートリアルは進みます。書は後で買えます。",
		"A shop. Its goods are on one side, in tabs that {tabprev} and {tabnext} change, and your inventory is on the "
		"other. The arrow keys go from cell to cell, and {describe} reads an item's description. Look for a {portaltome} "
		"and a {idtome}, which Akara sells; {rightclick} buys the one you are on, if you have the gold. A tome holds 20 "
		"scrolls in two cells, while loose scrolls take a cell each. {escape} closes the shop. You need not buy "
		"anything: the tutorial goes on."},
	.levelUp = {
		"レベルが上がりました。使えるステータス・ポイントとスキル・ポイントがあります。{menu}を押すとキャラクター画面かス"
		"キルツリーが開きます。中をご案内します。",
		"You have gone up a level: you have attribute points and a skill point to spend. {character} opens your "
		"character screen, and {skilltree} the skill tree. I will guide you inside."},
	.levelUpSheet = {
		"キャラクター画面です。筋力のプラスにいます。{dpad}の上下で四つのステータスを順に移動し、{a}を押し続けると今いる"
		"ステータスにポイントを使い、{x}を押し続けると一度に5ポイント使います。{rs}の上下で能力値を一行ずつ読み、右で残り"
		"のポイントを伝えます。",
		"Your character screen. The arrow keys go to each attribute's plus, and {click} spends a point on it. {describe} "
		"reads the description of the line you are on."},
	.levelUpSwitch = {
		"ステータス・ポイントを使いました。次はスキル・ポイントです。スキルツリーに着くまで{rb}を押してください。各メニュ"
		"ーが名前を伝えます。",
		"Your attribute points are spent. Now your skill point: {skilltree} opens the skill tree."},
	.levelUpTree = {
		"スキルツリーです。LTとRTでブランチを変え、{dpad}でスキルを順に移動し、{rs}の上で今いるスキルを読みます。{a}を押"
		"し続けるとそのスキルにポイントを使い、{rs}の右で残りのポイントを伝えます。終わったら{b}で閉じます。",
		"The skill tree. {tabprev} and {tabnext} change the branch, and the arrow keys go through its skills. {describe} "
		"reads the one you are on, and {click} spends the point on it. {pointsleft} says the points you have left. "
		"{escape} closes the tree."},
	.levelUpTreeLater = {
		"スキル・ポイントがまだ残っています。{menu}を押してください。ステータスを使い終えていれば、スキルツリーが開きます"
		"。",
		"You still have your skill point. {skilltree} opens the skill tree."},
	.levelUpToSheet = {
		"スキル・ポイントを使いました。ステータス・ポイントが残っています。キャラクター画面に着くまで{lb}を押してください"
		"。各メニューが名前を伝えます。",
		"Your skill point is spent. Attribute points are left: {character} opens your character screen."},
	.levelUpSheetLater = {
		"ステータス・ポイントがまだ残っています。{menu}を押し、{lb}か{rb}でキャラクター画面に移動してください。各メニュー"
		"が名前を伝えます。",
		"You still have attribute points. {character} opens your character screen."},
	.levelUpBind = {
		"スキルを使うには、ボタンに割り当てます。スキルツリーで、そのスキルの上で{x}を押し、続けて割り当てたいボタンを押"
		"します。各スキルの読み上げが、どのボタンに割り当てられているかを伝えます。パッシブスキル、たとえばマスタリーは、"
		"ボタンなしで自動的に働きます。ボタンは不要で、割り当てることもできません。LTとRTでクラスのブランチの先に進むと、"
		"{general}のページがあり、タウン・ポータルや鑑定など、全キャラクター共通のスキルが入っています。同じ方法でボタン"
		"に割り当てます。",
		"To use a skill, close the tree and put it on a key: {skills}. {rightskills} opens the skills of your right "
		"hand, and {leftskills} those of your left. {assign1} puts the skill you are on under {skill1}, and the other "
		"skill keys work the same way. Passive skills, such as the masteries, work on their own and are not in the lists."},
	.kit = {
		"身につけられるものを拾いました。{menu}を押すとメニューを開きます。最初に所持品が開くので、中をご案内します。",
		"You have picked up something to wear. {inventory} opens your inventory. I will guide you inside."},
	.kitOpen = {
		"所持品です。{dpad}でマスからマスへ、バックパックと装備中のものを移動し、モッドが各マスの中身を伝えます。アイテム"
		"の上で{rs}の上を押すと説明を読み、{rs}の下を押すとそのアイテムに使えるボタンを読みます。その中に装備するボタンも"
		"あります。未鑑定と読まれたアイテムは、鑑定するまで装備できません。鑑定にはアカラが売っている鑑定の巻物を使います"
		"。",
		"Your inventory. The arrow keys go from cell to cell, through your backpack and what you have on. {describe} "
		"reads an item's description, and {equip} puts it on. An unidentified item cannot be worn until it is "
		"identified, with a scroll of identify, which Akara sells."},
	.kitWorn = {
		"装備しました。終わったら{b}で所持品を閉じてください。",
		"You have it on. {escape} closes the inventory."},
	.kitDone = {
		"完了です。何を拾っても、装備する場所は所持品です。さきほどの続きに戻ります。",
		"Whatever you pick up, you put it on in the inventory. Back to what you were doing:"},
	.levelUpDone = {
		"完了です。新しいスキルを一度試してください。割り当てたボタンを押して、どんな音か聞きます。レベルが上がったときは"
		"、いつでも{menu}でキャラクター画面を開けます。さきほどの続きに戻ります。",
		"To use your new skill, choose an enemy with {enemy} and press the key you put it on. Back to what you were "
		"doing:"},
	.waypointMenu = {
		"ウェイポイントメニューです。{dpad}の上下で、そのアクトのウェイポイントがあるエリアを順に移動します。「未発見」と"
		"読まれるエリアはまだ触れていないもので、「現在地」と読まれるエリアがここです。発見済みのエリアでは{a}を押すとす"
		"ぐにそこへ移動します。LTとRTでアクトを変えます。今はここだけですが、次のものは{moor}の先の{plains}にあります。触"
		"れると、それ以降は二つの間を一瞬で移動できます。メニューは{b}で閉じます。",
		"The waypoint menu. The up and down arrow keys go through the act's areas that have one. Undiscovered means you "
		"have not touched it yet, and you are here marks this one. {click} takes you to a discovered area, and {tabprev} "
		"and {tabnext} change the act. The next waypoint is in {plains}, past {moor}. {escape} closes the menu."},
	.routeStick = "{view}と{rs}の下",
	.routeButton = "{view}と{a}",
	.firstMessage = "最初のメッセージ",
	.lastMessage = "最後のメッセージ",
	.den = "邪悪の巣窟",
	.moor = "血の荒野",
	.plains = "荒涼の平原",
	.portalTome = "タウン・ポータルの書",
	.identifyTome = "鑑定の書",
	.generalSkills = "一般スキル",
	.trade = "取引",
	.offer = {
		"このモッドの使い方を学ぶ、D2R Accessのチュートリアルを始めますか？始めるなら{a}（PlayStationでは×ボタン）を2回、"
		"今はしないなら{b}（○ボタン）を2回、今後たずねないなら{y}（△ボタン）を2回押してください。答えるまで、ゲームは入力"
		"を受け付けません。",
		"Do you want the D2R Access tutorial, which teaches you how to use the mod? Press {enter} twice to start it, "
		"{escape} twice for not now, or {backspace} twice to never be asked again. Until you answer, the game takes no "
		"input."},
	.offerLater = {
		"今回はチュートリアルなしにします。また別のゲームでおたずねします。",
		"今回はチュートリアルなしにします。また別のゲームでおたずねします。"},
	.offerNever = {
		"今後はおたずねしません。チュートリアルを戻すには、{view}と{rb}で設定リストを開き、オンにしてください。",
		"I will not ask again. To have the tutorial back, turn it on in the settings list, with {settings}."},
};
}
