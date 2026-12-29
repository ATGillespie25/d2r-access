// Whole tutorials played out against the clock: what is said, sounded, saved and held back, and when.
#include "tutorial_service.h"

#include "controller_text.h"
#include "entity_cue_audio.h"
#include "entity_radar.h"
#include "game_session.h"
#include "ground_items.h"
#include "input_actions.h"
#include "input_direction.h"
#include "item_audio.h"
#include "localization.h"
#include "native_entities.h"
#include "native_ground_items.h"
#include "native_quest_flags.h"
#include "native_status.h"
#include "native_ui.h"
#include "native_widgets.h"
#include "native_world.h"
#include "panel_state.h"
#include "play_screen.h"
#include "screen_reader.h"
#include "skill_bar_service.h"
#include "speech_strings.h"
#include "test_support.h"
#include "town_npcs.h"
#include "tutorial.h"
#include "tutorial_offer.h"
#include "tutorial_records.h"
#include "tutorial_text.h"
#include "typing_guard.h"

#include <D2RLPlugin/input.h>
#include <D2RLPlugin/inventory.h>
#include <windows.h>

#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

using namespace D2RAccess;
using Tutorial::Signal;
using Tutorial::Step;
namespace {
constexpr uint32_t Player = 42, Akara = 148, Warriv = 155, Sword = 5;
constexpr int Camp = 1, Moor = 2, Den = 8;
constexpr uint64_t TickMs = 50;

// The game, the reader and the player's hands, as each scene sets them.
struct Game {
	Play::Lifecycle state;
	std::string name = "Ana";
	bool friends = false, inPlay = true, uiSpeaks = false, pad = true, choices = false;
	std::vector<std::string> panels;
	std::vector<EntityRadar::Entity> entities;
	std::map<int, uint16_t> quests;
	NativeStatus::Experience experience{.level = 1};
	NativeStatus::Unspent unspent{.attributes = 0, .skills = 1};
	int gold = 0;
	std::vector<std::pair<uint32_t, D2RL::Items::ItemContainer>> items;
	InputDirection::StickPush side = InputDirection::StickPush::None;
	bool up = false;
	int msPerCharacter = 0; // the reader tells when it is done, at this pace; 0: it cannot tell
	TutorialOffer::Reply reply = TutorialOffer::Reply::None;
};
Game game;
uint64_t now = 0, began = 0, spokenAt = 0, silentAt = 0;
bool offerOpen = false, quiet = false, busy = false;
int entityReads = 0;
std::map<std::string, int> steps;
std::set<std::string> given;
std::vector<D2RL::Input::ActionRegistration> keys;
std::string story;
bool asExpected = true;
void Note(const std::string& what) { story += std::to_string(now - began) + " " + what + "\n"; }

std::string Button(uint32_t) { return "button"; }
const TutorialText::Names names{"Den", "Moor", "Plains", "tbk", "ibk", "GeneralSkills", "", "NPCMenuTrade"};

// Which of the tutorial's texts this is, so the scenes do not hold its words.
std::string Label(std::string_view text) {
	const auto& texts = TutorialText::For(Strings::Selected());
	std::vector<std::pair<std::string, std::string>> known;
	const auto add = [&](const std::string& label, const TutorialText::Lines& lines) {
		for (const char* line : {lines.pad, lines.keys}) {
			if (!line || !*line) continue;
			auto with = names;
			with.portal = "portal button";
			known.push_back({TutorialText::Render(line, texts, with, Button), label + (line == lines.pad ? " pad" : " keys")});
		}
	};
	for (size_t step = 0; step <= Tutorial::StepCount; ++step) add("step " + std::to_string(step), texts.steps[step]);
	add("welcome", texts.welcome); add("world task", texts.worldTask); add("leave task", texts.leaveTask);
	add("portal", texts.portalButton); add("gold", texts.gold); add("shop", texts.shop);
	add("level", texts.levelUp); add("sheet", texts.levelUpSheet); add("switch", texts.levelUpSwitch); add("tree", texts.levelUpTree);
	add("tree later", texts.levelUpTreeLater); add("to sheet", texts.levelUpToSheet); add("sheet later", texts.levelUpSheetLater);
	add("bind", texts.levelUpBind); add("level done", texts.levelUpDone); add("kit", texts.kit); add("kit open", texts.kitOpen);
	add("kit worn", texts.kitWorn); add("kit done", texts.kitDone); add("waypoint", texts.waypointMenu);
	add("offer", texts.offer); add("later", texts.offerLater); add("never", texts.offerNever);
	for (size_t cue = 0; cue < TutorialText::WorldCueCount; ++cue) known.push_back({texts.worldCues[cue], "world cue " + std::to_string(cue)});
	for (size_t cue = 0; cue < TutorialText::EnemyCueCount; ++cue) known.push_back({texts.enemyCues[cue], "enemy cue " + std::to_string(cue)});
	std::string before;
	for (const char* edge : {texts.firstMessage, texts.lastMessage})
		if (const std::string words = std::string(edge) + ". "; text.starts_with(words)) { before = edge == texts.firstMessage ? "first, " : "last, "; text.remove_prefix(words.size()); break; }
	size_t length = 0;
	std::string best(text);
	for (const auto& [words, label] : known) if (words.size() > length && text.starts_with(words)) { length = words.size(); best = label; }
	if (length && text.size() > length) best += text.substr(length) == " " + TutorialText::Render(texts.auditionWait.pad, texts, names, Button)
		|| text.substr(length) == " " + TutorialText::Render(texts.auditionWait.keys, texts, names, Button) ? ", waits" : ", again";
	return before + best;
}

EntityRadar::Entity Unit(uint32_t id, EntityRadar::Kind kind, double x, uint64_t place = 0) {
	EntityRadar::Entity entity;
	entity.id = id;
	entity.kind = kind;
	entity.position = {x, 0};
	entity.placeId = place;
	return entity;
}
EntityRadar::Entity Npc(uint32_t row, double x) { return Unit(row, EntityRadar::Kind::Npc, x, TownNpcs::Identity(row)); }

auto LocalPlayer(const D2RL::PluginContext*, D2RL::PlayerHandle* player) noexcept -> D2RL::Inventory::Result {
	*player = 1;
	return D2RL::Inventory::Result::Success;
}
auto EachItem(const D2RL::PluginContext* context, D2RL::PlayerHandle, const D2RL::Inventory::ItemFilter*, D2RL::Inventory::ItemCallback callback,
	void* data) noexcept -> D2RL::Inventory::Result {
	for (const auto& [id, container] : game.items) {
		D2RL::Items::ItemInfo info{};
		info.structSize = sizeof(info);
		info.runtimeId = id;
		info.classId = Sword;
		info.container = container;
		callback(context, &info, data);
	}
	return D2RL::Inventory::Result::Success;
}
const D2RL::InputService input{.serviceSize = D2RL::InputServiceSize, .serviceVersion = D2RL::InputService::AbiVersion};
const D2RL::InventoryService inventory{.serviceSize = D2RL::InventoryServiceSize, .serviceVersion = D2RL::InventoryService::AbiVersion,
	.getLocalPlayer = LocalPlayer, .forEachInventoryItem = EachItem};
auto Query(const D2RL::PluginContext*, D2RL::ServiceId id, uint32_t, const void** result) noexcept -> D2RL::ServiceQueryResult {
	if (id == D2RL::ServiceId::Input) *result = &input;
	else if (id == D2RL::ServiceId::Inventory) *result = &inventory;
	else return D2RL::ServiceQueryResult::Unavailable;
	return D2RL::ServiceQueryResult::Success;
}
const D2RL::PluginApi api{.apiSize = D2RL::PluginApiSize, .queryService = Query};
const D2RL::PluginContext context{.contextSize = sizeof(D2RL::PluginContext), .api = &api, .pluginDirectory = L"."};

ULONGLONG WINAPI Clock() { return now; }
}
// The service's clock is the scenes': this stands in for the import the linker would take from the system.
extern "C" ULONGLONG (WINAPI* __imp_GetTickCount64)() = Clock;

namespace D2RAccess {
namespace ControllerText { std::string_view Button(uint32_t) { return "button"; } }
namespace EntityCueAudio { void Play(Sound sound, Placement) { Note("unit sound " + std::to_string(static_cast<int>(sound))); } }
namespace ItemAudio {
void PlayTutorialMessage() { Note("chime"); }
void PlayTutorialStep() { Note("step sound"); }
void Preview(GroundItems::Sound sound) { Note("item sound " + std::to_string(static_cast<int>(sound))); }
}
namespace GroundItems { Sound Heard(uint32_t, uint32_t, Base base) { return static_cast<Sound>(100 + static_cast<int>(base)); } }
namespace GameSession { bool Available() { return true; } Play::Lifecycle Now() { return game.state; } }
namespace InputActions {
D2RL::Input::Result Register(const D2RL::InputService*, const D2RL::PluginContext*, const D2RL::Input::ActionRegistration* action, D2RL::Input::ActionHandle* handle) {
	keys.push_back(*action);
	*handle = keys.size();
	return D2RL::Input::Result::Success;
}
D2RL::Input::Result Unregister(const D2RL::InputService*, const D2RL::PluginContext*, D2RL::Input::ActionHandle) { keys.pop_back(); return D2RL::Input::Result::Success; }
}
namespace InputDirection {
StickPush TakeBackWithRightStickSide() { return std::exchange(game.side, StickPush::None); }
bool TakeBackWithDpadUp() { return std::exchange(game.up, false); }
bool PadPlayed() { return game.pad; }
}
namespace Localization { std::string Text(std::string_view key) { return std::string(key); } }
namespace NativeEntities {
bool Read(uint32_t, uint64_t, std::vector<EntityRadar::Entity>& output, const Reach&) { ++entityReads; output = game.entities; return true; }
bool ReadRosterCorpses(uint32_t, std::vector<CorpseMemory::Owner>& roster) {
	roster.resize(1);
	roster[0].id = Player;
	roster[0].name = game.name;
	if (game.friends) { roster.push_back(roster[0]); roster[1].id = Player + 1; }
	return true;
}
std::string LevelName(uint32_t level) { return level == Den ? "Den" : level == Moor ? "Moor" : "Plains"; }
}
namespace NativeGroundItems {
int PlayerGold() noexcept { return game.gold; }
bool ClassIsType(uint32_t classId, uint32_t) { return classId == Sword; }
}
namespace NativeQuestFlags {
std::optional<uint16_t> Read(int quest) { const auto found = game.quests.find(quest); return found == game.quests.end() ? uint16_t{0} : found->second; }
}
namespace NativeStatus {
std::optional<Experience> PlayerExperience() noexcept { return game.experience; }
std::optional<Unspent> PlayerUnspent() noexcept { return game.unspent; }
}
namespace NativeUi {
Focus CurrentFocus() { return game.choices ? Focus{1, 2} : Focus{}; }
Type Classify(uintptr_t) { return {"", UiText::Kind::ListItem}; }
}
namespace NativeWidgets { std::string ReadName(uintptr_t) { return "NpcDialogPanel"; } }
namespace NativeWorld { bool Read(uint32_t, uint64_t, int level, CollisionWorld::World& world, Diagnostics*) { world.level = level; world.player = {}; return true; } }
namespace PanelState { const std::vector<std::string>& OpenPanels() { return game.panels; } }
namespace PlayScreen { bool InPlay() { return game.inPlay; } }
namespace ScreenReader {
void Tell(std::string_view text, const News& news) {
	Note(std::string(news.interrupt ? "cut in: " : "say: ") + Label(text) + (news.holdMs ? ", whole" : ""));
	spokenAt = now;
	silentAt = now + text.size() * game.msPerCharacter;
}
unsigned long long LastSpoken() { return spokenAt; }
std::optional<bool> Speaking() { return game.msPerCharacter ? std::optional(now < silentAt) : std::nullopt; }
void Stop() { Note("silenced"); silentAt = now; }
}
namespace SkillBarService { std::string ButtonOf(std::initializer_list<int>) { return "portal button"; } }
namespace TownNpcs { uint64_t Identity(uint32_t monster) { return 1000 + monster; } }
namespace TutorialOffer {
void Open(std::string question) { offerOpen = true; Note("asked: " + Label(question)); }
Reply TakeAnswer() { const auto reply = std::exchange(game.reply, Reply::None); if (reply != Reply::None) offerOpen = false; return reply; }
void Close() { if (offerOpen) Note("question closed"); offerOpen = false; }
void Remove() {}
}
namespace TutorialRecords {
size_t Load(const D2RL::PluginContext*, std::filesystem::path) { return steps.size(); }
void Clear() { steps.clear(); given.clear(); }
std::string Key(const std::string& name) { return name + "@1"; }
std::optional<int> Step(const std::string& key) { const auto found = steps.find(key); return found == steps.end() ? std::nullopt : std::optional(found->second); }
void SetStep(const std::string& key, int step) { steps[key] = step; Note("saved " + key + "=" + std::to_string(step)); }
bool Given(const std::string& key, std::string_view lesson) { return given.contains(key + std::string(lesson)); }
void Give(const std::string& key, std::string_view lesson) { given.insert(key + std::string(lesson)); Note("given " + key + std::string(lesson)); }
size_t DropEarlier(const std::string&, const std::string&) { return 0; }
void DropDeleted(uint64_t) {}
}
namespace TypingGuard { bool Takes(D2RL::Input::Modifier) { return false; } }
}

namespace {
void Run(uint64_t ms) {
	for (const uint64_t end = now + ms; now < end; now += TickMs) {
		TutorialService::Tick(&context, game.uiSpeaks);
		if (Tutorial::QuietWorld() != quiet) { quiet = !quiet; Note(quiet ? "world quiet" : "world heard"); }
		if (Tutorial::Busy() != busy) { busy = !busy; Note(busy ? "busy" : "idle"); }
	}
}
void Press(size_t key) {
	D2RL::Input::ActionEvent event{};
	event.structSize = sizeof(event);
	event.kind = D2RL::Input::ActionEventKind::Pressed;
	Check(keys.at(key).callback(&context, &event, keys[key].userData) == D2RL::Input::ActionResult::Handled, "a key is taken");
}
enum Key : size_t { Previous, Next, First };
void Start(Game with) {
	game = std::move(with);
	game.state = {.ready = true, .player = Player, .session = game.state.session, .level = game.state.level ? game.state.level : Camp};
	now += 100000;
	began = now;
	spokenAt = silentAt = 0;
	story.clear();
	entityReads = 0;
	Check(TutorialService::Register(&context) && keys.size() == 3, "the three keys are registered");
}
void Menu(std::vector<std::string> panels, uint64_t ms) {
	game.panels = std::move(panels);
	game.inPlay = false;
	Run(ms);
	game.panels.clear();
	game.inPlay = true;
	Run(100);
}
void Is(std::string_view expected, std::string_view scene) {
	Note("units read " + std::to_string(entityReads) + " times");
	if (!expected.empty() && expected.front() == '\n') expected.remove_prefix(1);
	if (story == expected) return;
	std::cerr << "=== " << scene << '\n' << story;
	asExpected = false;
}
void End() {
	TutorialService::Unregister();
	Check(keys.empty() && steps.empty() && !Tutorial::QuietWorld() && !Tutorial::Busy(), "nothing is left behind");
	quiet = busy = false;
	TutorialService::SetWaitForSounds(false);
}

// A new character with a pad, from the question to the farewell, the lessons beside the steps as they come up.
void WholeTutorial() {
	Start({.state = {.session = 1}});
	Run(5000);
	game.reply = TutorialOffer::Reply::Yes;
	Run(16000);
	Tutorial::Post(Signal::Vitals);
	Run(26000);
	game.side = InputDirection::StickPush::Left; // the last sound again, and the lesson held
	Run(5000);
	game.side = InputDirection::StickPush::Right;
	Run(70000);
	TutorialService::Scanned(Npc(Akara, 5)); // not yet her turn
	TutorialService::Scanned(Npc(Warriv, 5));
	Run(20000);
	game.entities = {Npc(Warriv, 4), Npc(Akara, 30)};
	game.quests[0] = 0;
	Menu({"NpcDialogPanel"}, 3000);
	Run(20000);
	TutorialService::Scanned(Npc(Akara, 5));
	Run(20000);
	TutorialService::Routed(Npc(Akara, 5));
	Run(20000);
	game.entities = {Npc(Warriv, 30), Npc(Akara, 4)};
	Menu({"NpcDialogPanel"}, 3000);
	Run(90000);
	game.state.level = Moor;
	game.entities = {Unit(9, EntityRadar::Kind::Enemy, 10)};
	Run(20000);
	Tutorial::Post(Signal::Terrain);
	Run(20000);
	game.experience.total = 50;
	game.gold = 12;
	Run(20000);
	game.entities = {Unit(9, EntityRadar::Kind::Enemy, 16)}; // far enough to be calm: the gold's lesson
	Run(20000);
	game.items = {{70, D2RL::Items::ItemContainer::Inventory}};
	Run(20000);
	Menu({"PlayerInventoryExpansionLayout"}, 12000);
	game.panels = {"PlayerInventoryExpansionLayout"};
	game.inPlay = false;
	game.items = {{70, D2RL::Items::ItemContainer::Equipment}};
	Run(12000);
	game.panels.clear();
	game.inPlay = true;
	Run(25000);
	game.experience = {.level = 2, .total = 600};
	game.unspent = {.attributes = 5, .skills = 1};
	Run(25000);
	game.panels = {"CharacterStatsPanel"};
	game.inPlay = false;
	Run(12000);
	game.unspent.attributes = 0;
	Run(12000);
	game.panels = {"SkillsTreePanel"};
	Run(12000);
	game.unspent.skills = 0;
	Run(12000);
	game.panels.clear();
	game.inPlay = true;
	Run(30000);
	game.state.level = Den;
	Run(20000);
	Tutorial::Post(Signal::RoomWays);
	Run(20000);
	game.unspent.skills = 1;
	game.quests[1] = 0x201e;
	Run(20000);
	game.state.level = Camp;
	Run(20000);
	game.entities = {Npc(Akara, 4)};
	game.panels = {"NpcDialogPanel"};
	game.inPlay = false;
	Run(3000);
	game.choices = true;
	Run(12000);
	game.choices = false;
	Menu({"VendorPanelLayout"}, 15000);
	Run(30000);
	game.unspent.skills = 0;
	Run(20000);
	Menu({"WaypointsPanelMain"}, 12000);
	Run(30000);
	Is(R"(
0 world quiet
0 busy
3000 asked: offer pad
5000 saved Ana@1=0
6000 chime
6600 say: welcome pad, whole
8100 say: step 0 pad, whole
21000 saved Ana@1=1
21050 step sound
22550 chime
23150 say: step 1 pad, again, whole
42450 say: world cue 0
43650 unit sound 0
45100 say: world cue 1
47000 silenced
47000 unit sound 0
52000 say: world cue 1
54600 unit sound 9
56050 say: world cue 2
57950 item sound 14
59400 say: world cue 3
60600 item sound 9
62050 say: world cue 4
63800 item sound 26
65250 say: world cue 5
66450 item sound 101
67900 say: world cue 6
69100 item sound 103
70550 say: world cue 7
73150 item sound 100
74550 chime
75150 say: world task pad, whole
82550 world heard
90550 saved Ana@1=2
90600 step sound
92100 chime
92700 say: step 2 pad, whole
110950 idle
122000 saved Ana@1=4
122050 step sound
122050 busy
123550 chime
124150 say: step 4 pad, whole
145000 saved Ana@1=6
145050 step sound
146550 chime
147150 say: step 6 pad, whole
154050 idle
165100 saved Ana@1=7
165150 step sound
165150 busy
166650 chime
167250 say: step 7 pad, whole
179150 idle
185100 saved Ana@1=8
185150 step sound
185150 busy
186650 chime
187250 say: step 8 pad, whole
199050 idle
208100 saved Ana@1=9
208150 step sound
208150 busy
209650 chime
210250 say: step 9 pad, again, whole
226450 say: enemy cue 0
226500 world quiet
229150 unit sound 4
230600 say: enemy cue 1
232850 unit sound 3
234300 say: enemy cue 2
237000 unit sound 2
238450 say: enemy cue 3
240500 unit sound 1
241950 say: enemy cue 4
244500 unit sound 5
245950 say: enemy cue 5
248500 unit sound 11
249900 chime
249950 world heard
250500 say: leave task pad, whole
260150 idle
298500 saved Ana@1=10
298550 step sound
298550 busy
300050 chime
300650 say: step 10 pad, whole
310800 idle
318200 saved Ana@1=12
318250 step sound
318250 busy
319750 chime
320350 say: step 12 pad, whole
338550 saved Ana@1=17
338600 step sound
340100 chime
340700 say: step 17 pad, whole
371350 given Ana@1#gold
371350 idle
371400 chime
371400 busy
372000 say: gold pad, whole
384300 idle
384350 chime
384350 busy
384950 say: kit pad, whole
392600 idle
398500 chime
398500 busy
399100 say: kit open pad, whole
410500 chime
411100 say: kit worn pad, whole
422500 given Ana@1#inventory
424000 chime
424600 say: kit done pad, whole
426100 say: step 17 pad, whole
446700 idle
449550 chime
449550 busy
450150 say: level pad, whole
460300 idle
472500 chime
472500 busy
473100 say: sheet pad, whole
484500 chime
485100 say: switch pad, whole
496500 chime
497100 say: tree pad, whole
508500 chime
509100 say: bind pad, whole
520500 given Ana@1#levelup
522000 chime
522600 say: level done pad, whole
524100 say: step 17 pad, whole
550500 saved Ana@1=18
550550 step sound
552050 chime
552650 say: step 18 pad, whole
570300 saved Ana@1=19
570350 step sound
571850 chime
572450 say: step 19 pad, whole
580500 idle
590500 saved Ana@1=20
590550 step sound
590550 busy
592050 chime
592650 say: step 20 pad, whole
594150 say: portal pad, whole
609400 idle
610500 saved Ana@1=21
610550 step sound
610550 busy
612050 chime
612650 say: step 21 pad, whole
616950 idle
633500 chime
633500 busy
634100 say: step 22 pad, whole
645500 chime
646100 say: shop pad, whole
646100 given Ana@1#shop
660300 saved Ana@1=23
660350 step sound
661850 chime
662450 say: step 23 pad, whole
690500 saved Ana@1=24
690550 step sound
692050 chime
692650 say: step 24 pad, whole
710500 chime
711100 say: waypoint pad, whole
722400 saved Ana@1=25
722450 step sound
723950 chime
724550 say: step 25 pad, whole
724550 idle
752500 units read 125 times
)", "a whole tutorial");
	End();
}

// The keyboard, a character met before, and a reader that says when it is done; the player goes back and on by keys.
void Resumed() {
	steps["Ana@1"] = static_cast<int>(Step::LeaveTown);
	given = {"Ana@1#gold", "Ana@1#shop"};
	TutorialService::SetWaitForSounds(true);
	Start({.state = {.session = 2}, .pad = false, .msPerCharacter = 20});
	Run(14000);
	Press(Next);
	Run(4000);
	Press(Previous);
	Run(4000);
	for (int sound = 0; sound < 6; ++sound) { Press(Next); Run(4000); }
	Run(8000);
	Press(Previous);
	Run(3000);
	Press(Previous);
	Run(3000);
	Press(First);
	Run(3000);
	Press(Next);
	Run(3000);
	game.pad = true; // taken up when the next step is given
	Tutorial::Post(Signal::SkillAssigned);
	game.quests[1] = 0x0004;
	game.state.level = Moor;
	Run(10000);
	game.pad = false;
	Press(First);
	Run(1000);
	for (int message = 0; message < 14; ++message) { Press(Next); Run(100); }
	Run(10000);
	Press(Next); // leaves the lesson
	Run(200);
	Press(Next); // brings the next message at once
	Run(10000);
	game.experience = {.level = 2, .total = 10};
	game.unspent = {.attributes = 5, .skills = 1};
	game.panels = {"SkillsTreePanel"}; // before any calm
	game.inPlay = false;
	Run(10000);
	game.panels.clear();
	game.inPlay = true;
	Run(12000);
	game.panels = {"SkillsTreePanel"};
	game.inPlay = false;
	game.unspent.skills = 0;
	Run(12000);
	game.panels = {"CharacterStatsPanel"};
	game.unspent.attributes = 0;
	Run(10000);
	game.panels.clear();
	game.inPlay = true;
	Run(15000);
	game.quests[1] = 0x1001; // the Den done: every step up to the shop is passed
	Run(15000);
	Menu({"VendorPanelLayout"}, 8000);
	Run(15000);
	Is(R"(
0 saved Ana@1=9
0 busy
3000 chime
3600 say: step 9 pad, waits, whole
7700 say: enemy cue 0
7750 world quiet
8900 unit sound 4
14000 say: enemy cue 1
15000 unit sound 3
18000 silenced
18000 unit sound 3
22000 say: enemy cue 2
23200 unit sound 2
26000 say: enemy cue 3
26900 unit sound 1
30000 say: enemy cue 4
31150 unit sound 5
34000 say: enemy cue 5
35150 unit sound 11
38000 chime
38050 world heard
38600 say: leave task keys, whole
40400 idle
42000 silenced
42000 saved Ana@1=11
42000 chime
42050 busy
42600 say: step 11 keys, whole
45650 idle
54000 cut in: leave task keys
54050 busy
55800 idle
57000 cut in: enemy cue 5
57050 busy
58150 unit sound 11
58150 idle
60000 cut in: welcome keys
60050 busy
63000 cut in: step 0 keys
64300 idle
76000 cut in: welcome keys
76050 busy
77000 cut in: step 0 keys
77100 cut in: step 3 keys
77200 cut in: step 4 keys
77300 cut in: step 5 keys
77400 cut in: step 8 keys
77500 cut in: step 9 pad, waits
77600 cut in: enemy cue 0
77700 cut in: enemy cue 1
77800 cut in: enemy cue 2
77900 cut in: enemy cue 3
78000 cut in: enemy cue 4
78100 cut in: enemy cue 5
78200 cut in: leave task keys
78300 cut in: step 11 keys
81350 idle
88400 silenced
88400 saved Ana@1=12
88400 chime
88450 busy
88600 silenced
88600 say: step 12 keys, whole
94350 idle
99000 chime
99000 busy
99600 say: tree keys, whole
104300 idle
108600 saved Ana@1=13
108650 step sound
108650 busy
110150 chime
110750 say: step 13 keys, whole
112250 chime
112850 say: sheet later keys, whole
114300 idle
121000 chime
121000 busy
121600 say: to sheet keys, whole
123100 chime
123700 say: bind keys, whole
130400 idle
133000 chime
133000 busy
133600 say: sheet keys, whole
136450 idle
143000 given Ana@1#levelup
143000 busy
144500 chime
145100 say: level done keys, whole
146600 say: step 13 keys, whole
149950 idle
158000 saved Ana@1=19
158050 step sound
158050 busy
159550 chime
160150 say: step 19 keys, whole
160150 saved Ana@1=22
160200 step sound
161700 chime
162300 say: step 22 keys, whole
166500 idle
173000 chime
173000 busy
173600 say: shop keys, whole
173600 given Ana@1#shop
180600 saved Ana@1=24
180650 step sound
182150 chime
182750 say: step 24 keys, whole
186550 idle
195700 units read 0 times
)", "a tutorial taken up again");
	End();
}

// Who is asked, and what the other answers do.
void Asked() {
	Start({.state = {.session = 3}, .msPerCharacter = 20});
	silentAt = now + 6000; // the arrival still being said
	Run(8000);
	game.reply = TutorialOffer::Reply::No;
	Run(12000);
	game.state.session = 4;
	Run(8000);
	game.state.ready = false; // left with the question open
	Run(1000);
	game.state = {.ready = true, .player = Player, .session = 5, .level = Camp};
	Run(8000);
	game.reply = TutorialOffer::Reply::Never;
	Run(12000);
	Check(!TutorialService::Enabled(), "never turns the tutorial off");
	game.state.session = 6;
	Run(8000);
	TutorialService::SetEnabled(true);
	Run(8000);
	TutorialService::SetEnabled(false);
	Run(1000);
	TutorialService::SetEnabled(true);
	game.state.session = 7;
	game.friends = true;
	Run(8000);
	game.friends = false;
	game.state.session = 8;
	game.experience.level = 12;
	Run(8000);
	Press(First);
	Run(1000);
	Is(R"(
0 world quiet
0 busy
6000 asked: offer pad
9000 say: later pad, whole
10100 world heard
10100 idle
20000 world quiet
20000 busy
23000 asked: offer pad
28000 question closed
28000 world heard
28000 idle
29000 world quiet
29000 busy
32000 asked: offer pad
38000 say: never pad, whole
40100 world heard
40100 idle
57000 world quiet
57000 busy
60000 asked: offer pad
65000 question closed
65000 world heard
65000 idle
83000 units read 0 times
)", "the question");
	End();
}
}

int main() {
	WholeTutorial();
	Resumed();
	Asked();
	Check(asExpected, "each scene goes as written; one that does not is printed above");
	Passed();
	return 0;
}
