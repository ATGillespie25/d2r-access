#pragma once
#include "tutorial_text.h"

// Simplified Chinese (zhCN): the tutorial's words.
namespace D2RAccess::TutorialText::Tables {
inline constexpr Texts zhCN{
	.keyNames = {.shift = "Shift plus {}", .control = "Control plus {}", .alt = "Alt plus {}", .tab = "Tab", .semicolon = "semicolon", .apostrophe = "apostrophe", .home = "Home", .end = "End", .pageUp = "Page Up", .pageDown = "Page Down", .escape = "Escape", .enter = "Enter", .backspace = "Backspace"},
	.welcome = {
		"D2R Access 教程。我会教你如何用这个模组找路，直到完成第一个任务。每一步都会请你做一件事；你做到之后，会响起步骤"
		"完成提示音，然后进入下一步。{view}加{rs}向左或向右可以依次听这些消息；{view}加{up}回到第一条。你可以在设置列表中"
		"关闭教程，按{view}加{rb}。",
		"D2R Access tutorial. Each lesson teaches a few keys and waits until you use them; then a sound plays and the "
		"next one comes. {msgprev} and {msgnext} go back and forth through these messages, and {msgfirst} goes to the "
		"first. On the newest message, {msgnext} leaves the lesson and starts the next one. {settings} opens the "
		"settings list, where you can turn the tutorial off."},
	.steps = {
		// Vitals
		{
			"第一步：你的状态。按{view}加{x}，听你的生命和法力。",
			"Your state. {life} says your life, and {mana} your mana. Press either one."},
		// Radar
		{
			"周围环境变化时，雷达会向四个方向发声；朝屏幕下方的声音更低沉。现在我会播放雷达的声音，每个声音之前先说它的名称和"
			"含义。",
			""},
		// Sounds
		{
			"[除了雷达，附近的事物也会|附近的事物会]从它们所在的位置发出声音，越近越响：人物、地点和地上的东西，也就是你在设"
			"置列表中选择了声音的那些物品。[到现在为止我把它们调得很轻，好让你只听雷达。|]现在我会逐个播放，每个声音之前先说"
			"它的名称。",
			""},
		// Scanner
		{
			"扫描器。它按类别列出地图上的内容：出口、NPC、传送点等，从近到远，并说明距离和方向。用{rs}，上下切换类别，左右依"
			"次浏览。在 NPC 类别中找到瓦瑞夫：离你最近的就是他。",
			""},
		// Choose
		{
			"",
			"Choosing. {town} names the nearest person in the camp, then the direction and the distance in yards. The "
			"direction is the arrow key that walks there, or two arrow keys held together. Press {town} again for the next "
			"person, and {townback} to go back one. Choosing never moves you. Press {town} until you hear Warriv."},
		// MeetWarriv
		{
			"和瓦瑞夫交谈。扫描器的方向是键盘方向键的方向：用{ls}时，要再顺时针转八分之一圈，所以它说的上方就是右上方。他就在"
			"几步之外：按扫描器说的方向用{ls}走到他身边，在他旁边按{a}，听他说话。他说完后，用{b}关闭对话。",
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
			"现在去找营地的治疗师阿卡拉：第一个任务在她那里。她离得更远；在扫描器的 NPC 类别中找到她。",
			""},
		// Route
		{
			"路线。它以方向和距离告诉你怎样走到扫描器报出的目标，就像你在小地图上规划路线；它不会替你走。报出阿卡拉后，按"
			"{route}。",
			""},
		// Beacon
		{
			"引导。它朝扫描器报出的目标发出提示音，沿途为你带路，但走路要靠你自己。按{view}加{lb}开始引导到阿卡拉，朝着提示音"
			"走，直到走到她身边；再按一次则取消。",
			""},
		// Talk
		{
			"和阿卡拉交谈：在她旁边按{a}。她有一个任务给你。她说完后，用{b}关闭对话。",
			"Now Akara, the camp's healer: she has the first quest. Press {town} until you hear her, then {act}. You walk "
			"the whole way, however far, and if you cannot get there, you hear why. {stop} or any arrow key stops you. When "
			"she has finished, {escape} closes the dialogue."},
		// LeaveTown
		{
			"营地外有怪物，每种怪物都会从自己所在的位置发出独特的声音。出发之前，我会逐个播放，每个声音之前先说它的名称。",
			"Outside the camp there are monsters, and each kind has its own sound. Before you go, I will play them, each "
			"after its name."},
		// Surroundings
		{
			"你在{moor}。在野外，两个提问能让你确定位置：{view}加{b}说出地形概览，{view}加{rs}向上说出区域描述。先试试概览。",
			""},
		// Explore
		{
			"",
			"You are in {moor}. {explore} chooses the nearest ground you have not explored, and {act} walks there. Repeat "
			"the two to find your way in a new place. Press {explore}, then {act}."},
		// Fight
		{
			"这里有怪物：它们的声音和你在营地听到的一样，扫描器会在单独的类别中列出它们。用{a}攻击；其他技能在你分配的按键上"
			"。瞄准提示音连响两声，表示你的攻击已对准怪物：听到时就攻击；如果没有响，就转向低吼的方向，直到它响起，这样就不会"
			"把攻击浪费在墙或木桶上。如果生命下降，用{dpad}喝药剂。它们掉落的东西会从所在位置发出声音：走到旁边，按{a}捡起；"
			"走过金币就会自动捡起。杀死一只怪物。",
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
			"找到{den}。每局游戏的地图都是重新生成的，所以入口可能很近，也可能很远。[跟着雷达的声音走，如果开启了墙壁音调，也"
			"可以跟着它：未探索的通道和空地通向新的地方，雷达记录到新出口时会告诉你，扫描器随后会把它列入出口。在其中寻找"
			"{den}|在扫描器的出口中寻找{den}]：一旦它被列出，路线和引导会带你到它的入口。如果迷路了，扫描器的未探索区域类别会"
			"告诉你该往哪里走。",
			"Find {den}. Explore with {explore} and {act}, and press {exit} now and then to hear the ways out you have "
			"found. When it names {den}, {act} takes you in. The map is new in every game, so it may be near or far. "
			"{questlog} opens the quest log."},
		// DenRooms
		{
			"你在{den}。在洞穴和地牢里，模组知道房间：{view}加{y}说出你所在房间的出口。现在试一试。",
			""},
		// ClearDen
		{
			"每进入一个房间，你会听到其中是否还有未探索的部分。杀死{den}里的每一只怪物；游戏会告诉你还剩几只。扫描器的未探索"
			"区域类别能帮你不漏掉任何一只。",
			"You are in {den}. Kill every monster in it. {enemy} finds those on screen, and {explore} with {act} takes you "
			"to the rest. The game says how many are left."},
		// ReturnToTown
		{
			"{den}已清理完毕。回营地：打开物品栏，使用城镇传送卷轴，然后按{a}走进传送门。你也可以用路线和引导走回去。",
			"{den} is clear. Go back to the camp. {inventory} opens your inventory; on the town portal scroll, press "
			"{rightclick}, then close the inventory with {escape}. Press {exit} until you hear the portal, then {act}. "
			"Without a scroll, walk back the same way, exit by exit."},
		// Reward
		{
			"和阿卡拉交谈领取奖励，一个技能点：在她身边按{a}。",
			"Akara has your reward, a skill point. Press {town} until you hear her, then {act}."},
		// Shop
		{
			"阿卡拉还出售装卷轴的书，可以节省物品栏的空间。在她的菜单里用{dpad}选择“{trade}”，然后按{a}；如果关掉了，再和她交"
			"谈。进去之后我会告诉你怎么买。",
			"Akara also sells tomes, which save room in your inventory. In her menu, go to {trade} with the arrow keys and "
			"press {click}. If you closed the menu, talk to her again with {act}. Inside, I will tell you how to buy."},
		// SpendSkill
		{
			"现在加技能点：按{menu}打开技能树。LT 和 RT 切换分支，{dpad}浏览其中的技能，按住{a}在当前所在的技能上加点。完成后"
			"，按{b}关闭。",
			"Spend your skill point. {skilltree} opens the skill tree. {tabprev} and {tabnext} change the branch, the arrow "
			"keys go through its skills, and {click} spends the point on the one you are on. {escape} closes the tree."},
		// Waypoint
		{
			"还有一件游戏不会告诉你的事：传送点会记住你的路。每次回来玩，你都从营地开始，而远处的区域要通过它的传送点前往，只"
			"有碰过传送点它才属于你。营地有它自己的传送点：在扫描器的传送点类别中找到它，请求路线，跟着引导走，到旁边按{a}打"
			"开它的菜单。",
			"Waypoints. Every game starts in the camp, and a waypoint you have touched takes you back to its area. {exit} "
			"names them too. Press {exit} until you hear the camp's waypoint, then {act} to open its menu."},
		// Finished
		{
			"教程完成。[你已经知道如何找路：扫描器、路线、引导和雷达。|]在大多数菜单中，{rs}向下会说出那里的按键有什么作用："
			"在每个对你来说新的菜单里试一试，比如储物箱。在设置列表中，按{view}加{rb}，你可以选择模组说什么、播放什么。从现在"
			"起，游戏由你掌控。",
			"Tutorial complete. {settings} opens the settings list, where you choose what the mod says and plays; its sound "
			"glossary plays each sound after its name. {run} switches between running and walking, for {act} and the arrow "
			"keys. With friends in the game, {player} names them, and {act} walks to the one you chose."}},
	.radarTask = {
		"现在用{ls}走路，直到听到墙。",
		""},
	.cues = {"通道：通向另一个房间或出口的开口",
		"通往未探索区域的通道：末端有两声短促提示音的通道；它通向你还没见过的地方",
		"空地：可以往那边走；再往前可能有任何东西，也可能有通道",
		"未探索的空地：有两声短促提示音的空地；那边是你还没见过的地方",
		"墙：挡住你的路",
		"门：打开后可以通过",
		"小障碍物：路上的小东西，可以绕过去"},
	.worldCues = {"NPC，可以交谈的人",
		"头顶有感叹号的NPC：他们有事找你",
		"储物箱，存放物品的箱子",
		"楼梯、入口或传送门",
		"区域边界，通往另一个区域的路",
		"未探索的区域",
		"地上的金币",
		"地上的药剂",
		"地上可以穿戴的物品，例如武器"},
	.worldTask = {
		"现在会响起你周围事物的声音。如果你不知道某个声音是什么，扫描器会告诉你那里有什么，每种声音也都可以在设置列表中关"
		"闭。",
		""},
	.enemyCues = {"Monster: the nearest ones growl, louder the closer they are",
		"远程攻击的怪物，例如弓箭手",
		"能复活死亡怪物的萨满：先杀死它",
		"精英：冠军、独特怪物或首领",
		"在攻击范围内：有怪物进入了你的攻击范围",
		"瞄准提示音：你的攻击已对准你看得见的怪物"},
	.leaveTask = {
		"现在用你学到的方法自己离开营地：在扫描器的出口中找到{moor}，请求路线，跟着引导走，穿过出口。",
		"Now the way out. {exit} names each exit by where it leads. Press {exit} until you hear {moor}, then {act}."},
	.auditionAgain = {
		"它们会一个接一个播放；你不需要按任何键。想再听一遍某个声音，按{view}加{rs}向左：下一个声音会等到{view}加{rs}向右"
		"再播放。之后往回浏览这些消息时，每个声音会再播放一遍。",
		"They play one after another. {msgprev} plays the last one again and waits, and {msgnext} goes on."},
	.auditionWait = {
		"每个声音之后，{view}加{rs}向左再播放一遍，{view}加{rs}向右继续下一个。之后往回浏览这些消息时，每个声音会再播放一"
		"遍。",
		"After each sound, {msgprev} plays it again, and {msgnext} goes on to the next."},
	.portalButton = {
		"更快的方法：只要你带着城镇传送卷轴或书，{portal}不用打开物品栏就能立即开启城镇传送门。",
		""},
	.gold = {
		"你捡到了金币；走过金币就会自动捡起。死亡时你会损失身上携带的一部分金币，但存在储物箱里的金币是安全的。回到营地后"
		"，打开储物箱，存入你用不上的金币。",
		"You picked up gold. When you die, you lose part of the gold you carry, but gold in the stash is safe. Back in "
		"the camp, open the stash with {object} and {act}, and deposit what you do not need."},
	.shop = {
		"商店。它出售的东西在一侧，分成用 LT 和 RT 切换的标签页，你的物品栏在另一侧。{dpad}在格子之间移动，{rs}向上朗读物"
		"品的说明。找一本{portaltome}和一本{idtome}，阿卡拉有售；在其中一本上按{a}并确认即可购买，前提是金币够。每本占一"
		"格宽、两格高的空间，最多放 20 张卷轴，之后买的同类卷轴会放进书里。零散的卷轴每张占一个格子，很快会占满物品栏。鉴"
		"定卷轴能显示未鉴定物品是什么：使用它，然后选择该物品。用{b}关闭商店。即使什么都不买，教程也会继续；书可以以后再"
		"买。",
		"A shop. Its goods are on one side, in tabs that {tabprev} and {tabnext} change, and your inventory is on the "
		"other. The arrow keys go from cell to cell, and {describe} reads an item's description. Look for a {portaltome} "
		"and a {idtome}, which Akara sells; {rightclick} buys the one you are on, if you have the gold. A tome holds 20 "
		"scrolls in two cells, while loose scrolls take a cell each. {escape} closes the shop. You need not buy "
		"anything: the tutorial goes on."},
	.levelUp = {
		"你升级了：你有属性点和技能点可以分配。按{menu}打开角色界面或技能树；我会在里面为你引路。",
		"You have gone up a level: you have attribute points and a skill point to spend. {character} opens your "
		"character screen, and {skilltree} the skill tree. I will guide you inside."},
	.levelUpSheet = {
		"你的角色界面。你在力量的加号上：{dpad}上下浏览四项属性，按住{a}就在当前这一项上加一点，按住{x}则一次加五点。{rs}"
		"上下逐行朗读你的数据，向右则说出剩余点数。",
		"Your character screen. The arrow keys go to each attribute's plus, and {click} spends a point on it. {describe} "
		"reads the description of the line you are on."},
	.levelUpSwitch = {
		"属性点已分配完。现在分配技能点：按{rb}直到进入技能树；每个菜单都会说出自己的名称。",
		"Your attribute points are spent. Now your skill point: {skilltree} opens the skill tree."},
	.levelUpTree = {
		"技能树。LT 和 RT 切换分支，{dpad}浏览其中的技能，{rs}向上朗读当前技能。按住{a}在当前技能上加点，{rs}向右说出剩余"
		"点数。完成后，用{b}关闭。",
		"The skill tree. {tabprev} and {tabnext} change the branch, and the arrow keys go through its skills. {describe} "
		"reads the one you are on, and {click} spends the point on it. {pointsleft} says the points you have left. "
		"{escape} closes the tree."},
	.levelUpTreeLater = {
		"你还有技能点。按{menu}：属性点分配完后，它会打开技能树。",
		"You still have your skill point. {skilltree} opens the skill tree."},
	.levelUpToSheet = {
		"技能点已分配。还有属性点：按{lb}直到进入角色界面；每个菜单都会说出自己的名称。",
		"Your skill point is spent. Attribute points are left: {character} opens your character screen."},
	.levelUpSheetLater = {
		"你还有属性点。按{menu}，再用{lb}或{rb}前往角色界面；每个菜单都会说出自己的名称。",
		"You still have attribute points. {character} opens your character screen."},
	.levelUpBind = {
		"要使用技能，先把它放到一个按键上：在技能树里，在该技能上按{x}，再按你想要的按键。每个技能的朗读会说明它在哪个按"
		"键上。被动技能，例如精通，会自动生效：它们不需要按键，也不能分配按键。用 LT 和 RT 越过你职业的分支，{general}页"
		"面里是每个角色都有的技能，例如城镇传送门和鉴定；分配到按键的方法相同。",
		"To use a skill, close the tree and put it on a key: {skills}. {rightskills} opens the skills of your right "
		"hand, and {leftskills} those of your left. {assign1} puts the skill you are on under {skill1}, and the other "
		"skill keys work the same way. Passive skills, such as the masteries, work on their own and are not in the lists."},
	.kit = {
		"你捡到了可以穿戴的东西。按{menu}打开菜单；菜单会先打开你的物品栏，我会在里面为你引路。",
		"You have picked up something to wear. {inventory} opens your inventory. I will guide you inside."},
	.kitOpen = {
		"你的物品栏。{dpad}在格子之间移动，遍历背包和你身上穿戴的东西，模组会说出每个格子里有什么。在物品上，{rs}向上朗读"
		"它的说明，{rs}向下朗读可对它使用的按键，其中包括装备它的按键。说“未鉴定”的物品在鉴定前不能穿戴，需要用鉴定卷轴，"
		"阿卡拉出售。",
		"Your inventory. The arrow keys go from cell to cell, through your backpack and what you have on. {describe} "
		"reads an item's description, and {equip} puts it on. An unidentified item cannot be worn until it is "
		"identified, with a scroll of identify, which Akara sells."},
	.kitWorn = {
		"已穿戴。完成后，用{b}关闭物品栏。",
		"You have it on. {escape} closes the inventory."},
	.kitDone = {
		"完成。无论捡到什么，物品栏都是穿戴它的地方。回到你刚才在做的事：",
		"Whatever you pick up, you put it on in the inventory. Back to what you were doing:"},
	.levelUpDone = {
		"完成。现在试用一次你的新技能：按你分配的按键，听听它的声音。每次升级，{menu}都会打开你的角色界面。回到你刚才在做"
		"的事：",
		"To use your new skill, choose an enemy with {enemy} and press the key you put it on. Back to what you were "
		"doing:"},
	.waypointMenu = {
		"传送点菜单。{dpad}上下浏览本幕中有传送点的区域：读作“未发现”的区域你还没碰过，读作“你在这里”的就是当前这个。在已"
		"发现的区域上，按{a}立刻传送过去；LT 和 RT 切换幕。目前你只有这一个；下一个在{moor}之后的{plains}：碰一下，从那以"
		"后你就能在两者之间瞬间往返。用{b}关闭菜单。",
		"The waypoint menu. The up and down arrow keys go through the act's areas that have one. Undiscovered means you "
		"have not touched it yet, and you are here marks this one. {click} takes you to a discovered area, and {tabprev} "
		"and {tabnext} change the act. The next waypoint is in {plains}, past {moor}. {escape} closes the menu."},
	.routeStick = "{view}加{rs}向下",
	.routeButton = "{view}加{a}",
	.firstMessage = "第一条消息",
	.lastMessage = "最后一条消息",
	.den = "邪恶洞穴",
	.moor = "精华荒地",
	.plains = "冰冷之原",
	.portalTome = "城镇传送之书",
	.identifyTome = "鉴定之书",
	.generalSkills = "综合技能",
	.trade = "交易",
	.offer = {
		"要进行 D2R Access 教程，学习如何使用这个模组吗？按两次{a}（PlayStation 上的叉键）开始，按两次{b}（圆圈键）表示暂"
		"不，按两次{y}（三角键）表示不再询问。在你回答之前，游戏不接收任何输入。",
		"Do you want the D2R Access tutorial, which teaches you how to use the mod? Press {enter} twice to start it, "
		"{escape} twice for not now, or {backspace} twice to never be asked again. Until you answer, the game takes no "
		"input."},
	.offerLater = {
		"暂时不进行教程。以后的游戏中我会再问你。",
		"暂时不进行教程。以后的游戏中我会再问你。"},
	.offerNever = {
		"不会再问了。如需恢复教程，请按{view}加{rb}打开设置列表并开启它。",
		"I will not ask again. To have the tutorial back, turn it on in the settings list, with {settings}."},
};
}
