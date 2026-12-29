#include "tutorial_watch.h"
#include "tutorial_player.h"
#include "tutorial_records.h"
#include "tutorial_service.h"
#include "tutorial_start.h"
#include "tutorial_words.h"

#include "async_log.h"
#include "native_entities.h"
#include "native_ground_items.h"
#include "native_quest_flags.h"
#include "native_status.h"
#include "native_ui.h"
#include "native_widgets.h"
#include "native_world.h"
#include "panel_state.h"
#include "town_npcs.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <string>

namespace D2RAccess::TutorialService {
namespace {
using Play::Lifecycle;
using Tutorial::Bit;
using Tutorial::Signal;
using Tutorial::Step;
// The waypoint menu (WaypointsPanelExpansion, src/waypoint_reader.cpp) and a shop's.
constexpr std::string_view WaypointPanelPrefix = "WaypointsPanel", VendorPanel = "VendorPanelLayout";
// Akara's and Act I's Warriv's rows in game-data/global/excel/monstats.txt.
constexpr uint32_t AkaraMonStats = 148, WarrivMonStats = 155;
// The Den of Evil's quest record row: Act I's intro is row 0 in the save's order (docs/quests.md).
constexpr int ActOneIntroRow = 0, DenOfEvilRow = 1, ActOneLastRow = 6;
// MEASURED 2026-10-21 on two new characters: row 0 turns 0001 the moment Akara's dialogue opens
// (not Warriv's); the Den's row stays 0000 until the cave is clear (201e), then 2001 with the reward.
constexpr uint16_t IntroDoneBit = 0x0001;
constexpr uint16_t RewardPendingBit = 0x0002, PrimaryGoalBit = 0x2000;
constexpr std::string_view NpcDialogPanel = "NpcDialogPanel";
// Calm: no monster within CalmRadius (the entities' units, as the scanner says them) for CalmMs (tutorial_service.cpp),
// walking or standing. It was any monster on screen, some 25 units, for 3 s: the lessons were long
// in coming (the user, 2026-11-02: "when no monsters are near, even while walking").
constexpr double CalmRadius = 15;
// Gold picked up the first time outside the camp: the stash keeps it from death (a tester,
// 2026-10-21); a shop opened the first time: the tomes. Kept as <key>#gold=1 and <key>#shop=1.
constexpr std::string_view GoldSuffix = "#gold", ShopSuffix = "#shop";

bool g_toldShopInDialog = false; // the shop step said in Akara's menu at the reward
// The gold lesson: waiting for gold; gold taken, waiting for calm; given. The shop's is said in the shop.
enum class News { Waiting, Armed, Given };
News g_goldNews = News::Waiting;
bool g_shopGiven = false;
bool g_shopped = false;      // a shop opened since the reward: the shop step done, or passed
bool g_toldWaypoint = false; // the waypoint's menu said at its step
int g_gold = -1;
std::optional<uint64_t> g_experience;
std::string g_questLog; // Act I's quest rows last logged

bool Look(Poll& poll, const NativeEntities::Reach& reach = {}) {
	if (poll.looked) return poll.seen;
	poll.looked = true;
	return poll.seen = NativeWorld::Read(poll.state.player, poll.state.session, poll.state.level, poll.world)
		&& NativeEntities::Read(poll.state.player, poll.state.session, poll.entities, reach);
}

// Act I's quest rows, logged as they change: which row and bits the Den's steps set is not
// measured yet. The first live test (2026-10-21) saw row 0 go 0000 -> 0001 as Akara gave her
// quest and row 1 stay 0000, so the Den may be row 0 (docs/tutorial.md).
void LogQuestRows(const D2RL::PluginContext* context) {
	std::string rows;
	for (int row = ActOneIntroRow; row <= ActOneLastRow; ++row) {
		const auto flags = NativeQuestFlags::Read(row);
		char word[8]{};
		std::snprintf(word, sizeof(word), flags ? "%04x " : "---- ", flags ? *flags : 0u);
		rows += word;
	}
	if (rows == g_questLog) return;
	g_questLog = rows;
	AsyncLog::InfoF(context, "[tutorial] quest rows 0-%d: %s", ActOneLastRow, rows.c_str());
}

bool DialogShown() {
	const auto& panels = PanelState::OpenPanels();
	return std::find(panels.begin(), panels.end(), NpcDialogPanel) != panels.end();
}
// The NPC's menu offers its choices (talk, trade): one has the focus. While the NPC speaks, none
// has (MEASURED 2026-11-02 12:41: Akara's speech ran 5 s, "Akara. Talk" read after it).
bool DialogChoices() {
	const auto focus = NativeUi::CurrentFocus();
	return focus.panel && focus.widget && NativeWidgets::ReadName(focus.panel) == NpcDialogPanel
		&& NativeUi::Classify(focus.widget).kind == UiText::Kind::ListItem;
}

// An NPC's menu open: whose is the nearest town NPC's, as the game opens one only beside its NPC.
// Back from the Den, Akara's menu is the reward step's, whether or not the game gives the reward at
// that talk (the user, 2026-11-02: it came only at the second), and her shop is told there, so
// the player need not shut her menu and talk again.
void WatchDialogue(Poll& poll) {
	const auto& panels = PanelState::OpenPanels();
	if (std::find(panels.begin(), panels.end(), NpcDialogPanel) == panels.end()) return;
	if (!Look(poll, {.townNpcs = true})) return;
	const EntityRadar::Entity* nearest = nullptr;
	double best = 0;
	for (const auto& entity : poll.entities) {
		if (entity.kind != EntityRadar::Kind::Npc || !entity.placeId) continue;
		const double distance = std::hypot(entity.position.x - poll.world.player.x, entity.position.y - poll.world.player.y);
		if (!nearest || distance < best) { nearest = &entity; best = distance; }
	}
	if (!nearest) return;
	if (nearest->placeId == TownNpcs::Identity(WarrivMonStats)) Tutorial::Post(Signal::TalkedToWarriv);
	if (nearest->placeId != TownNpcs::Identity(AkaraMonStats)) return;
	Tutorial::Post(Signal::TalkedToAkara);
	if (!(poll.states & Bit(Signal::DenCleared))) return;
	Tutorial::Post(Signal::RewardTalk);
	// Said once she has finished speaking and her menu offers trade (the user, 2026-11-02: it came over
	// her words).
	if (poll.step != Step::Reward || g_toldShopInDialog || !DialogChoices()) return;
	g_toldShopInDialog = true;
	g_shopGiven = false; // the shop's lesson in the shop she opens
	MenuMessage(StepWords(Step::Shop), DialogShown);
	AsyncLog::InfoF(poll.context, "[tutorial] the shop step said in Akara's menu for %s", Who().name.c_str());
}

// Experience gained outside the camp: a monster killed, as nothing else gives it there so early.
// The fight step waited for gold, which may not drop for long (a tester, 2026-10-21).
void WatchKill(const Lifecycle& state) {
	const auto experience = NativeStatus::PlayerExperience();
	if (!experience) return;
	if (g_experience && experience->total > *g_experience && state.level != RogueEncampment) Tutorial::Post(Signal::Kill);
	g_experience = experience->total;
}

// Gold taken outside the camp, where selling would count too, arms the stash's lesson.
void WatchGold(const Lifecycle& state) {
	const int gold = NativeGroundItems::PlayerGold();
	if (gold < 0) return;
	if (g_gold >= 0 && gold > g_gold && state.level != RogueEncampment && g_goldNews == News::Waiting) g_goldNews = News::Armed;
	g_gold = gold;
}

bool WaypointShown() { return PanelOpen(WaypointPanelPrefix); }
bool ShopShown() { return PanelOpen(VendorPanel); }

// The camp's own waypoint (the user, 2026-11-02: the Cold Plains' one meant crossing the Blood Moor,
// where they died): its menu said as it opens at the step, which any waypoint's menu finishes.
void WatchWaypoint(const Poll& poll) {
	if (!WaypointShown()) return;
	Tutorial::Post(Signal::Waypoint);
	if (poll.step != Step::Waypoint || g_toldWaypoint) return;
	g_toldWaypoint = true;
	MenuMessage(Render(Texts().waypointMenu), WaypointShown);
	AsyncLog::InfoF(poll.context, "[tutorial] waypoint menu lesson for %s", Who().name.c_str());
}

// The first shop, and the shop step's: the tomes and how to buy, said there (a tester, 2026-10-21:
// twenty loose scrolls fill the inventory; the user, 2026-11-02: buying the tomes was never taught).
// A shop since the Den was cleared is the shop step's, even before it is said, and before the game
// has given the reward.
void WatchShop(const Poll& poll) {
	if (!ShopShown()) return;
	if (poll.states & Bit(Signal::DenCleared)) g_shopped = true;
	if (g_shopGiven) return;
	g_shopGiven = true;
	MenuMessage(Render(Texts().shop), ShopShown, [] { TutorialRecords::Give(Who().key, ShopSuffix); });
	AsyncLog::InfoF(poll.context, "[tutorial] shop lesson for %s", Who().name.c_str());
}
}

Tutorial::Signals States(const D2RL::PluginContext* context, const Lifecycle& state) {
	Tutorial::Signals states = 0;
	if (state.level == BloodMoor) states |= Bit(Signal::InBloodMoor);
	if (state.level == DenOfEvil) states |= Bit(Signal::InDen);
	if (state.level == RogueEncampment) states |= Bit(Signal::InTown);
	const auto flags = NativeQuestFlags::Read(DenOfEvilRow);
	LogQuestRows(context);
	// Akara has spoken, and Warriv is behind: a game resumed after it passes both talks.
	if (const auto intro = NativeQuestFlags::Read(ActOneIntroRow); intro && (*intro & IntroDoneBit))
		states |= Bit(Signal::TalkedToAkara) | Bit(Signal::TalkedToWarriv);
	if (flags) {
		// Akara's quest given is past Warriv too.
		if (EntityRadar::QuestRunning(*flags) || (*flags & EntityRadar::QuestDoneBits))
			states |= Bit(Signal::TalkedToAkara) | Bit(Signal::TalkedToWarriv);
		if (*flags & (RewardPendingBit | PrimaryGoalBit | EntityRadar::QuestDoneBits)) states |= Bit(Signal::DenCleared);
		if (*flags & EntityRadar::QuestDoneBits) states |= Bit(Signal::DenDone);
	}
	if (g_shopped) states |= Bit(Signal::Shopped);
	// No skill point left. Not tied to the quest's flag: the game marked the Den done only at a later
	// talk with Akara, after the point was spent (the user, 2026-11-02, 12:42 and 12:43). Unread is not
	// spent: the step waits rather than passing on a guess.
	if (const auto points = NativeStatus::PlayerUnspent(); points && points->skills == 0) states |= Bit(Signal::SkillsSpent);
	return states;
}

// The dialogue first: it asks for the townsfolk too.
void WatchWorld(Poll& poll) {
	WatchDialogue(poll);
	WatchKill(poll.state);
	WatchGold(poll.state);
	WatchWaypoint(poll);
	WatchShop(poll);
}

bool EnemyNear(Poll& poll) {
	if (!Look(poll)) return true;
	return std::any_of(poll.entities.begin(), poll.entities.end(), [&](const auto& entity) {
		return entity.kind == EntityRadar::Kind::Enemy
			&& std::hypot(entity.position.x - poll.world.player.x, entity.position.y - poll.world.player.y) <= CalmRadius;
	});
}

bool PanelOpen(std::string_view prefix) {
	const auto& panels = PanelState::OpenPanels();
	return std::any_of(panels.begin(), panels.end(), [&](const auto& panel) { return std::string_view(panel).starts_with(prefix); });
}

bool GoldWaits() { return g_goldNews == News::Armed; }
void TellGold(const D2RL::PluginContext* context) {
	g_goldNews = News::Given;
	TutorialRecords::Give(Who().key, GoldSuffix);
	Message(Render(Texts().gold), 0);
	AsyncLog::InfoF(context, "[tutorial] gold lesson given to %s", Who().name.c_str());
}

void ShopAgain() { g_shopGiven = false; }

void ResetWorld() {
	g_toldShopInDialog = false;
	g_goldNews = TutorialRecords::Given(Who().key, GoldSuffix) ? News::Given : News::Waiting;
	g_shopGiven = TutorialRecords::Given(Who().key, ShopSuffix);
	g_shopped = g_toldWaypoint = false;
	g_gold = -1;
	g_experience.reset();
}
void ForgetQuestLog() { g_questLog.clear(); }

void Scanned(const EntityRadar::Entity& entity) {
	if (entity.kind != EntityRadar::Kind::Npc) return;
	if (entity.placeId == TownNpcs::Identity(WarrivMonStats)) Tutorial::Post(Signal::ScannedWarriv);
	if (entity.placeId == TownNpcs::Identity(AkaraMonStats)) Tutorial::Post(Signal::ScannedAkara);
}

void Routed(const EntityRadar::Entity& entity) {
	if (entity.kind == EntityRadar::Kind::Npc && entity.placeId == TownNpcs::Identity(AkaraMonStats)) Tutorial::Post(Signal::RouteToAkara);
}
}
