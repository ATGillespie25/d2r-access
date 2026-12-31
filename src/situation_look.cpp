#include "situation_look.h"

#include "async_log.h"
#include "body_state.h"
#include "game_session.h"
#include "native_entities.h"
#include "native_ground_items.h"
#include "native_status.h"
#include "native_world.h"
#include "play_screen.h"
#include "player_items.h"
#include "situation_facts.h"

#include <atomic>
#include <utility>
#include <vector>

namespace D2RAccess::SituationLook {
namespace {
using SituationFacts::Facts;
using SituationFacts::Thing;

SituationFacts::Watch g_watch;
bool g_told = false; // of any change since it began
// Both of the watch under way. A turn that comes late counts for the next one, by one at most.
std::atomic<unsigned> g_turns{0};
std::atomic<bool> g_turnAsked{false};

int Cell(double place) { return static_cast<int>(place); }
int Points(int fixed) { return fixed >> 8; } // the game keeps life and mana in 256ths

std::string CodeText(uint32_t code) {
	std::string text;
	for (int byte = 0; byte < 4; ++byte) if (const char c = static_cast<char>(code >> 8 * byte); c > ' ' && c < 0x7F) text += c;
	return text;
}

Facts Read(const D2RL::PluginContext* context) {
	Facts facts;
	const auto game = GameSession::Now();
	if (!game.ready || PlayScreen::Loading()) return facts;
	if (game.level) facts.level = game.level;
	if (const auto& body = BodyState::Now(); body.read) {
		facts.player = Thing{.x = Cell(body.at.x), .y = Cell(body.at.y)};
		facts.mode = static_cast<int>(body.mode);
	}
	if (const auto orbs = NativeStatus::PlayerOrbs()) {
		facts.life = {Points(orbs->life), Points(orbs->maxLife)};
		facts.mana = {Points(orbs->mana), Points(orbs->maxMana)};
	}
	if (const auto experience = NativeStatus::PlayerExperience()) facts.rank = experience->level;
	if (const auto points = NativeStatus::PlayerUnspent()) {
		facts.attributes = points->attributes;
		facts.skills = points->skills;
	}
	if (const int gold = NativeGroundItems::PlayerGold(); gold >= 0) facts.gold = gold;
	if (std::vector<EntityModel::Entity> entities; NativeEntities::Read(game.player, game.session, entities, {.wholeLevel = true})) {
		facts.enemies.emplace();
		for (const auto& each : entities) if (each.kind == EntityModel::Kind::Enemy)
			facts.enemies->push_back({each.id, each.name, Cell(each.position.x), Cell(each.position.y), NativeStatus::MonsterLife(each.id).value_or(-1)});
	}
	if (GroundItems::Snapshot ground; NativeGroundItems::ReadLevel(game.player, game.session, ground)) {
		facts.ground.emplace();
		for (const auto& each : ground.items) if (each.source == GroundItems::SourceKind::Item)
			facts.ground->push_back({each.id, CodeText(each.code) + " " + each.name, Cell(each.position.x), Cell(each.position.y)});
	}
	if (const auto items = PlayerItems::Read(context, D2RL::Items::ContainerBit(D2RL::Items::ItemContainer::Inventory))) {
		facts.bag.emplace();
		for (const auto& each : *items) facts.bag->push_back({each.id, CodeText(each.code), each.x, each.y});
	}
	return facts;
}

// The open ones of the eight places around the player at a distance a monster or an item could be put.
std::string OpenGround() {
	constexpr int Away = 10; // subtiles; policy
	const auto game = GameSession::Now();
	CollisionWorld::World world;
	if (!game.ready || PlayScreen::Loading() || !NativeWorld::Read(game.player, game.session, game.level, world)) return "?";
	std::string text;
	for (int dx = -1; dx <= 1; ++dx) for (int dy = -1; dy <= 1; ++dy) {
		const int x = Cell(world.player.x) + dx * Away, y = Cell(world.player.y) + dy * Away;
		if ((dx || dy) && world.Cell(x, y) == CollisionWorld::State::Open) text += (text.empty() ? "" : " ") + std::to_string(x) + "," + std::to_string(y);
	}
	return "[" + text + "]";
}

void __cdecl OnTurn(const D2RL::PluginContext*, void*) noexcept {
	++g_turns;
	g_turnAsked = false;
}
void AskForTurn(const D2RL::PluginContext* context) {
	const D2RL::ThreadService* threads = nullptr;
	if (g_turnAsked || context->QueryService(&threads) != D2RL::ServiceQueryResult::Success || !D2RL::HasThreadServiceField(threads, D2RL::ThreadServiceRequiredSize)) return;
	g_turnAsked = true; // before the call: the other thread may be faster
	if (threads->runOnGameThread(context, OnTurn, nullptr) != D2RL::Threads::Result::Success) g_turnAsked = false;
}
}

std::string Now(const D2RL::PluginContext* context) { return SituationFacts::Text(Read(context)) + " open=" + OpenGround(); }

void Begin(const D2RL::PluginContext* context) {
	End();
	if (!GameSession::Now().ready) return;
	g_watch.Begin(Read(context));
	g_told = false;
	g_turns = 0;
	g_turnAsked = false; // a change of game drops what was asked, and it would never come
	AskForTurn(context);
}

void Tick(const D2RL::PluginContext* context) {
	if (!g_watch.Runs() || PlayScreen::Loading()) return;
	for (const auto& line : g_watch.Next(Read(context), g_turns)) {
		AsyncLog::InfoF(context, "[test] %s", line.c_str());
		g_told = true;
	}
	if (!g_watch.Runs()) return AsyncLog::InfoF(context, "[test] watched for %u updates and %u turns of the game%s", SituationFacts::Watch::Updates, g_turns.load(),
		g_told ? "" : ": nothing changed");
	AskForTurn(context);
}

bool Runs() { return g_watch.Runs(); }
void End() { g_watch.End(); }
}
