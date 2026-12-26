#pragma once
#include "tutorial_text.h"

// Traditional Chinese (zhTW): the tutorial's words.
namespace D2RAccess::TutorialText::Tables {
inline constexpr Texts zhTW{
	.keyNames = {.shift = "Shift plus {}", .control = "Control plus {}", .alt = "Alt plus {}", .tab = "Tab", .semicolon = "semicolon", .apostrophe = "apostrophe", .home = "Home", .end = "End", .pageUp = "Page Up", .pageDown = "Page Down", .escape = "Escape", .enter = "Enter", .backspace = "Backspace"},
	.welcome = {
		"D2R Access 教學。我會教你如何用這個模組找路，直到完成第一個任務。每一步都會請你做一件事；你做到之後，會響起步驟"
		"完成提示音，然後進入下一步。{view}加{rs}向左或向右可以依序聽這些訊息；{view}加{up}回到第一則。你可以在設定清單中"
		"關閉教學，按{view}加{rb}。",
		"D2R Access tutorial. Each lesson teaches a few keys and waits until you use them; then a sound plays and the "
		"next one comes. {msgprev} and {msgnext} go back and forth through these messages, and {msgfirst} goes to the "
		"first. On the newest message, {msgnext} leaves the lesson and starts the next one. {settings} opens the "
		"settings list, where you can turn the tutorial off."},
	.steps = {
		// Vitals
		{
			"第一步：你的狀態。按{view}加{x}，聽你的生命和法力。",
			"Your state. {life} says your life, and {mana} your mana. Press either one."},
		// Radar
		{
			"周圍環境變化時，雷達會向四個方向發聲；朝螢幕下方的聲音更低沉。現在我會播放雷達的聲音，每個聲音之前先說它的名稱和"
			"含義。",
			""},
		// Sounds
		{
			"[除了雷達，附近的事物也會|附近的事物會]從它們所在的位置發出聲音，越近越響：人物、地點和地上的東西，也就是你在設"
			"定清單中選擇了聲音的那些物品。[到現在為止我把它們調得很輕，好讓你只聽雷達。|]現在我會逐個播放，每個聲音之前先說"
			"它的名稱。",
			""},
		// Scanner
		{
			"掃描器。它按類別列出地圖上的內容：出口、NPC、傳送點等，從近到遠，並說明距離和方向。用{rs}，上下切換類別，左右依"
			"序瀏覽。在 NPC 類別中找到瓦瑞夫：離你最近的就是他。",
			""},
		// Choose
		{
			"",
			"Choosing. {town} names the nearest person in the camp, then the direction and the distance in yards. The "
			"direction is the arrow key that walks there, or two arrow keys held together. Press {town} again for the next "
			"person, and {townback} to go back one. Choosing never moves you. Press {town} until you hear Warriv."},
		// MeetWarriv
		{
			"和瓦瑞夫交談。掃描器的方向是鍵盤方向鍵的方向：用{ls}時，要再順時針轉八分之一圈，所以它說的上方就是右上方。他就在"
			"幾步之外：按掃描器說的方向用{ls}走到他身邊，在他旁邊按{a}，聽他說話。他說完後，用{b}關閉對話。",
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
			"現在去找營地的治療師阿卡拉：第一個任務在她那裡。她離得更遠；在掃描器的 NPC 類別中找到她。",
			""},
		// Route
		{
			"路線。它以方向和距離告訴你怎樣走到掃描器報出的目標，就像你在小地圖上規劃路線；它不會替你走。報出阿卡拉後，按"
			"{route}。",
			""},
		// Beacon
		{
			"引導。它朝掃描器報出的目標發出提示音，沿途為你帶路，但走路要靠你自己。按{view}加{lb}開始引導到阿卡拉，朝著提示音"
			"走，直到走到她身邊；再按一次則取消。",
			""},
		// Talk
		{
			"和阿卡拉交談：在她旁邊按{a}。她有一個任務給你。她說完後，用{b}關閉對話。",
			"Now Akara, the camp's healer: she has the first quest. Press {town} until you hear her, then {act}. You walk "
			"the whole way, however far, and if you cannot get there, you hear why. {stop} or any arrow key stops you. When "
			"she has finished, {escape} closes the dialogue."},
		// LeaveTown
		{
			"營地外有怪物，每種怪物都會從自己所在的位置發出獨特的聲音。出發之前，我會逐個播放，每個聲音之前先說它的名稱。",
			"Outside the camp there are monsters, and each kind has its own sound. Before you go, I will play them, each "
			"after its name."},
		// Surroundings
		{
			"你在{moor}。在野外，兩個提問能讓你確定位置：{view}加{b}說出地形概覽，{view}加{rs}向上說出區域描述。先試試概覽。",
			""},
		// Explore
		{
			"",
			"You are in {moor}. {explore} chooses the nearest ground you have not explored, and {act} walks there. Repeat "
			"the two to find your way in a new place. Press {explore}, then {act}."},
		// Fight
		{
			"這裡有怪物：它們的聲音和你在營地聽到的一樣，掃描器會在單獨的類別中列出它們。用{a}攻擊；其他技能在你分配的按鍵上"
			"。瞄準提示音連響兩聲，表示你的攻擊已對準怪物：聽到時就攻擊；如果沒有響，就轉向低吼的方向，直到它響起，這樣就不會"
			"把攻擊浪費在牆或木桶上。如果生命下降，用{dpad}喝藥水。它們掉落的東西會從所在位置發出聲音：走到旁邊，按{a}撿起；"
			"走過金幣就會自動撿起。殺死一隻怪物。",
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
			"找到{den}。每局遊戲的地圖都是重新生成的，所以入口可能很近，也可能很遠。[跟著雷達的聲音走，如果開啟了牆壁音調，也"
			"可以跟著它：未探索的通道和空地通向新的地方，雷達記錄到新出口時會告訴你，掃描器隨後會把它列入出口。在其中尋找"
			"{den}|在掃描器的出口中尋找{den}]：一旦它被列出，路線和引導會帶你到它的入口。如果迷路了，掃描器的未探索區域類別會"
			"告訴你該往哪裡走。",
			"Find {den}. Explore with {explore} and {act}, and press {exit} now and then to hear the ways out you have "
			"found. When it names {den}, {act} takes you in. The map is new in every game, so it may be near or far. "
			"{questlog} opens the quest log."},
		// DenRooms
		{
			"你在{den}。在洞窟和地牢裡，模組知道房間：{view}加{y}說出你所在房間的出口。現在試一試。",
			""},
		// ClearDen
		{
			"每進入一個房間，你會聽到其中是否還有未探索的部分。殺死{den}裡的每一隻怪物；遊戲會告訴你還剩幾隻。掃描器的未探索"
			"區域類別能幫你不漏掉任何一隻。",
			"You are in {den}. Kill every monster in it. {enemy} finds those on screen, and {explore} with {act} takes you "
			"to the rest. The game says how many are left."},
		// ReturnToTown
		{
			"{den}已清理完畢。回營地：打開物品欄，使用城鎮傳送卷軸，然後按{a}走進傳送門。你也可以用路線和引導走回去。",
			"{den} is clear. Go back to the camp. {inventory} opens your inventory; on the town portal scroll, press "
			"{rightclick}, then close the inventory with {escape}. Press {exit} until you hear the portal, then {act}. "
			"Without a scroll, walk back the same way, exit by exit."},
		// Reward
		{
			"和阿卡拉交談領取獎勵，一個技能點：在她身邊按{a}。",
			"Akara has your reward, a skill point. Press {town} until you hear her, then {act}."},
		// Shop
		{
			"阿卡拉還出售裝卷軸的書，可以節省物品欄的空間。在她的選單裡用{dpad}選擇「{trade}」，然後按{a}；如果關掉了，再和她"
			"交談。進去之後我會告訴你怎麼買。",
			"Akara also sells tomes, which save room in your inventory. In her menu, go to {trade} with the arrow keys and "
			"press {click}. If you closed the menu, talk to her again with {act}. Inside, I will tell you how to buy."},
		// SpendSkill
		{
			"現在加技能點：按{menu}打開技能樹。LT 和 RT 切換分支，{dpad}瀏覽其中的技能，按住{a}在目前所在的技能上加點。完成後"
			"，按{b}關閉。",
			"Spend your skill point. {skilltree} opens the skill tree. {tabprev} and {tabnext} change the branch, the arrow "
			"keys go through its skills, and {click} spends the point on the one you are on. {escape} closes the tree."},
		// Waypoint
		{
			"還有一件遊戲不會告訴你的事：傳送點會記住你的路。每次回來玩，你都從營地開始，而遠處的區域要透過它的傳送點前往，只"
			"有碰過傳送點它才屬於你。營地有它自己的傳送點：在掃描器的傳送點類別中找到它，請求路線，跟著引導走，到旁邊按{a}打"
			"開它的選單。",
			"Waypoints. Every game starts in the camp, and a waypoint you have touched takes you back to its area. {exit} "
			"names them too. Press {exit} until you hear the camp's waypoint, then {act} to open its menu."},
		// Finished
		{
			"教學完成。[你已經知道如何找路：掃描器、路線、引導和雷達。|]在大多數選單中，{rs}向下會說出那裡的按鍵有什麼作用："
			"在每個對你來說新的選單裡試一試，例如儲物箱。在設定清單中，按{view}加{rb}，你可以選擇模組說什麼、播放什麼。從現在"
			"起，遊戲由你掌控。",
			"Tutorial complete. {settings} opens the settings list, where you choose what the mod says and plays; its sound "
			"glossary plays each sound after its name. {run} switches between running and walking, for {act} and the arrow "
			"keys. With friends in the game, {player} names them, and {act} walks to the one you chose."}},
	.radarTask = {
		"現在用{ls}走路，直到聽到牆。",
		""},
	.cues = {"通道：通向另一個房間或出口的開口",
		"通往未探索區域的通道：末端有兩聲短促提示音的通道；它通向你還沒見過的地方",
		"空地：可以往那邊走；再往前可能有任何東西，也可能有通道",
		"未探索的空地：有兩聲短促提示音的空地；那邊是你還沒見過的地方",
		"牆：擋住你的路",
		"門：打開後可以通過",
		"小障礙物：路上的小東西，可以繞過去"},
	.worldCues = {"NPC，可以交談的人",
		"頭上有驚嘆號的NPC：他們有事找你",
		"儲物箱，存放物品的箱子",
		"樓梯、入口或傳送門",
		"區域邊界，通往另一個區域的路",
		"未探索的區域",
		"地上的金幣",
		"地上的藥水",
		"地上可以穿戴的物品，例如武器"},
	.worldTask = {
		"現在會響起你周圍事物的聲音。如果你不知道某個聲音是什麼，掃描器會告訴你那裡有什麼，每種聲音也都可以在設定清單中關"
		"閉。",
		""},
	.enemyCues = {"Monster: the nearest ones growl, louder the closer they are",
		"遠程攻擊的怪物，例如弓箭手",
		"能復活死亡怪物的薩滿：先殺死它",
		"精英：冠軍、獨特怪物或首領",
		"在攻擊範圍內：有怪物進入了你的攻擊範圍",
		"瞄準提示音：你的攻擊已對準你看得見的怪物"},
	.leaveTask = {
		"現在用你學到的方法自己離開營地：在掃描器的出口中找到{moor}，請求路線，跟著引導走，穿過出口。",
		"Now the way out. {exit} names each exit by where it leads. Press {exit} until you hear {moor}, then {act}."},
	.auditionAgain = {
		"它們會一個接一個播放；你不需要按任何鍵。想再聽一遍某個聲音，按{view}加{rs}向左：下一個聲音會等到{view}加{rs}向右"
		"再播放。之後往回瀏覽這些訊息時，每個聲音會再播放一遍。",
		"They play one after another. {msgprev} plays the last one again and waits, and {msgnext} goes on."},
	.auditionWait = {
		"每個聲音之後，{view}加{rs}向左再播放一遍，{view}加{rs}向右繼續下一個。之後往回瀏覽這些訊息時，每個聲音會再播放一"
		"遍。",
		"After each sound, {msgprev} plays it again, and {msgnext} goes on to the next."},
	.portalButton = {
		"更快的方法：只要你帶著城鎮傳送卷軸或書，{portal}不用打開物品欄就能立即開啟城鎮傳送門。",
		""},
	.gold = {
		"你撿到了金幣；走過金幣就會自動撿起。死亡時你會損失身上攜帶的一部分金幣，但存在儲物箱裡的金幣是安全的。回到營地後"
		"，打開儲物箱，存入你用不上的金幣。",
		"You picked up gold. When you die, you lose part of the gold you carry, but gold in the stash is safe. Back in "
		"the camp, open the stash with {object} and {act}, and deposit what you do not need."},
	.shop = {
		"商店。它出售的東西在一側，分成用 LT 和 RT 切換的標籤頁，你的物品欄在另一側。{dpad}在格子之間移動，{rs}向上朗讀物"
		"品的說明。找一本{portaltome}和一本{idtome}，阿卡拉有售；在其中一本上按{a}並確認即可購買，前提是金幣夠。每本占一"
		"格寬、兩格高的空間，最多放 20 張卷軸，之後買的同類卷軸會放進書裡。零散的卷軸每張占一個格子，很快會占滿物品欄。鑑"
		"定卷軸能顯示尚未鑑定的物品是什麼：使用它，然後選擇該物品。用{b}關閉商店。即使什麼都不買，教學也會繼續；書可以以"
		"後再買。",
		"A shop. Its goods are on one side, in tabs that {tabprev} and {tabnext} change, and your inventory is on the "
		"other. The arrow keys go from cell to cell, and {describe} reads an item's description. Look for a {portaltome} "
		"and a {idtome}, which Akara sells; {rightclick} buys the one you are on, if you have the gold. A tome holds 20 "
		"scrolls in two cells, while loose scrolls take a cell each. {escape} closes the shop. You need not buy "
		"anything: the tutorial goes on."},
	.levelUp = {
		"你升級了：你有屬性點數和技能點數可以分配。按{menu}打開角色畫面或技能樹；我會在裡面為你引路。",
		"You have gone up a level: you have attribute points and a skill point to spend. {character} opens your "
		"character screen, and {skilltree} the skill tree. I will guide you inside."},
	.levelUpSheet = {
		"你的角色畫面。你在力量的加號上：{dpad}上下瀏覽四項屬性，按住{a}就在目前這一項上加一點，按住{x}則一次加五點。{rs}"
		"上下逐行朗讀你的數據，向右則說出剩餘點數。",
		"Your character screen. The arrow keys go to each attribute's plus, and {click} spends a point on it. {describe} "
		"reads the description of the line you are on."},
	.levelUpSwitch = {
		"屬性點數已分配完。現在分配技能點數：按{rb}直到進入技能樹；每個選單都會說出自己的名稱。",
		"Your attribute points are spent. Now your skill point: {skilltree} opens the skill tree."},
	.levelUpTree = {
		"技能樹。LT 和 RT 切換分支，{dpad}瀏覽其中的技能，{rs}向上朗讀目前技能。按住{a}在目前技能上加點，{rs}向右說出剩餘"
		"點數。完成後，用{b}關閉。",
		"The skill tree. {tabprev} and {tabnext} change the branch, and the arrow keys go through its skills. {describe} "
		"reads the one you are on, and {click} spends the point on it. {pointsleft} says the points you have left. "
		"{escape} closes the tree."},
	.levelUpTreeLater = {
		"你還有技能點數。按{menu}：屬性點數分配完後，它會打開技能樹。",
		"You still have your skill point. {skilltree} opens the skill tree."},
	.levelUpToSheet = {
		"技能點數已分配。還有屬性點數：按{lb}直到進入角色畫面；每個選單都會說出自己的名稱。",
		"Your skill point is spent. Attribute points are left: {character} opens your character screen."},
	.levelUpSheetLater = {
		"你還有屬性點數。按{menu}，再用{lb}或{rb}前往角色畫面；每個選單都會說出自己的名稱。",
		"You still have attribute points. {character} opens your character screen."},
	.levelUpBind = {
		"要使用技能，先把它放到一個按鍵上：在技能樹裡，在該技能上按{x}，再按你想要的按鍵。每個技能的朗讀會說明它在哪個按"
		"鍵上。被動技能，例如精通，會自動生效：它們不需要按鍵，也不能分配按鍵。用 LT 和 RT 越過你職業的分支，{general}頁"
		"面裡是每個角色都有的技能，例如城鎮傳送和鑑定；分配到按鍵的方法相同。",
		"To use a skill, close the tree and put it on a key: {skills}. {rightskills} opens the skills of your right "
		"hand, and {leftskills} those of your left. {assign1} puts the skill you are on under {skill1}, and the other "
		"skill keys work the same way. Passive skills, such as the masteries, work on their own and are not in the lists."},
	.kit = {
		"你撿到了可以穿戴的東西。按{menu}打開選單；選單會先打開你的物品欄，我會在裡面為你引路。",
		"You have picked up something to wear. {inventory} opens your inventory. I will guide you inside."},
	.kitOpen = {
		"你的物品欄。{dpad}在格子之間移動，遍歷背包和你身上穿戴的東西，模組會說出每個格子裡有什麼。在物品上，{rs}向上朗讀"
		"它的說明，{rs}向下朗讀可對它使用的按鍵，其中包括裝備它的按鍵。說「尚未鑑定」的物品在鑑定前不能穿戴，需要用鑑定卷"
		"軸，阿卡拉出售。",
		"Your inventory. The arrow keys go from cell to cell, through your backpack and what you have on. {describe} "
		"reads an item's description, and {equip} puts it on. An unidentified item cannot be worn until it is "
		"identified, with a scroll of identify, which Akara sells."},
	.kitWorn = {
		"已穿戴。完成後，用{b}關閉物品欄。",
		"You have it on. {escape} closes the inventory."},
	.kitDone = {
		"完成。無論撿到什麼，物品欄都是穿戴它的地方。回到你剛才在做的事：",
		"Whatever you pick up, you put it on in the inventory. Back to what you were doing:"},
	.levelUpDone = {
		"完成。現在試用一次你的新技能：按你分配的按鍵，聽聽它的聲音。每次升級，{menu}都會打開你的角色畫面。回到你剛才在做"
		"的事：",
		"To use your new skill, choose an enemy with {enemy} and press the key you put it on. Back to what you were "
		"doing:"},
	.waypointMenu = {
		"傳送點選單。{dpad}上下瀏覽本幕中有傳送點的區域：讀作「未發現」的區域你還沒碰過，讀作「你在這裡」的就是目前這個。"
		"在已發現的區域上，按{a}立刻傳送過去；LT 和 RT 切換幕。目前你只有這一個；下一個在{moor}之後的{plains}：碰一下，從"
		"那以後你就能在兩者之間瞬間往返。用{b}關閉選單。",
		"The waypoint menu. The up and down arrow keys go through the act's areas that have one. Undiscovered means you "
		"have not touched it yet, and you are here marks this one. {click} takes you to a discovered area, and {tabprev} "
		"and {tabnext} change the act. The next waypoint is in {plains}, past {moor}. {escape} closes the menu."},
	.routeStick = "{view}加{rs}向下",
	.routeButton = "{view}加{a}",
	.firstMessage = "第一則訊息",
	.lastMessage = "最後一則訊息",
	.den = "邪惡洞窟",
	.moor = "鮮血荒地",
	.plains = "冰冷之原",
	.portalTome = "城鎮傳送之書",
	.identifyTome = "鑑定之書",
	.generalSkills = "一般技能",
	.trade = "交易",
	.offer = {
		"要進行 D2R Access 教學，學習如何使用這個模組嗎？按兩次{a}（PlayStation 上的叉鍵）開始，按兩次{b}（圓圈鍵）表示暫"
		"不，按兩次{y}（三角鍵）表示不再詢問。在你回答之前，遊戲不接收任何輸入。",
		"Do you want the D2R Access tutorial, which teaches you how to use the mod? Press {enter} twice to start it, "
		"{escape} twice for not now, or {backspace} twice to never be asked again. Until you answer, the game takes no "
		"input."},
	.offerLater = {
		"暫時不進行教學。之後的遊戲中我會再問你。",
		"暫時不進行教學。之後的遊戲中我會再問你。"},
	.offerNever = {
		"不會再問了。如需恢復教學，請按{view}加{rb}打開設定清單並啟用它。",
		"I will not ask again. To have the tutorial back, turn it on in the settings list, with {settings}."},
};
}
