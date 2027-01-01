#include "situation_look.h"

#include "async_log.h"
#include "body_state.h"
#include "combat_target.h"
#include "keyboard_service.h"
#include "navigation_grid.h"
#include "game_session.h"
#include "native_entities.h"
#include "native_ground_items.h"
#include "native_status.h"
#include "native_world.h"
#include "play_screen.h"
#include "player_items.h"
#include "situation_facts.h"

#include <algorithm>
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

Facts ReadFacts(const D2RL::PluginContext* context) {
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
			facts.ground->push_back({each.id, CodeText(each.code) + " " + each.name, Cell(each.position.x), Cell(each.position.y), -1, CodeText(each.code)});
	}
	if (const auto items = PlayerItems::Read(context, D2RL::Items::ContainerBit(D2RL::Items::ItemContainer::Inventory))) {
		facts.bag.emplace();
		for (const auto& each : *items) facts.bag->push_back({each.id, CodeText(each.code), each.x, each.y, -1, CodeText(each.code)});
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

SituationFacts::Facts Read(const D2RL::PluginContext* context) { return ReadFacts(context); }

std::string Words(const D2RL::PluginContext* context) {
	const auto facts = ReadFacts(context);
	const auto said = [](const char* what, const std::optional<int>& number) { return std::string(" ") + what + "=" + (number ? std::to_string(*number) : "?"); };
	// Of the things on screen, how many there are.
	const auto seen = [&](const std::optional<std::vector<Thing>>& things) -> std::optional<int> {
		if (!things || !facts.player) return std::nullopt;
		const CollisionWorld::Position player{static_cast<double>(facts.player->x), static_cast<double>(facts.player->y)};
		return static_cast<int>(std::ranges::count_if(*things, [&](const Thing& thing) {
			return CombatTarget::OnScreen(player, {static_cast<double>(thing.x), static_cast<double>(thing.y)});
		}));
	};
	std::optional<int> life, dead;
	if (facts.life && facts.life->most > 0) life = facts.life->now * 100 / facts.life->most;
	if (facts.mode) dead = BodyState::BodyOf(static_cast<uint32_t>(*facts.mode)) == BodyState::Body::Down ? 1 : 0;
	return said("level", facts.level) + said("life", life) + said("enemies", seen(facts.enemies)) + said("loot", seen(facts.ground))
		+ said("dead", dead) + said("skill-points", facts.skills) + said("gold", facts.gold);
}

bool Playing() { return KeyboardService::Playing() && !PlayScreen::Loading(); }
bool Loading() { return PlayScreen::Loading(); }
std::string LevelName(int level) { return NativeEntities::LevelName(static_cast<uint32_t>(level)); }

bool KnownItem(const std::string& code) {
	if (code.empty() || code.size() > 4) return false;
	uint32_t packed = 0x20202020;
	for (size_t i = 0; i < code.size(); ++i) packed = (packed & ~(0xFFu << 8 * i)) | static_cast<uint32_t>(static_cast<unsigned char>(code[i])) << 8 * i;
	return NativeGroundItems::ClassOfCode(packed).has_value();
}

std::optional<std::pair<int, int>> Spot(const D2RL::PluginContext* context, SituationCommand::Way way, int distance) {
	constexpr int Around = 3; // subtiles; policy
	const auto game = GameSession::Now();
	CollisionWorld::World world;
	if (!game.ready || PlayScreen::Loading() || !NativeWorld::Read(game.player, game.session, game.level, world)) return std::nullopt;
	const auto grid = Navigation::Build(world, distance + Around + 16, CollisionWorld::Layer::Movement, false); // the way there may bend
	const auto [x, y] = SituationCommand::Toward({Cell(world.player.x), Cell(world.player.y)}, way, distance);
	std::optional<std::pair<int, int>> best;
	int least = 0;
	for (int dx = -Around; dx <= Around; ++dx) for (int dy = -Around; dy <= Around; ++dy) {
		const auto* cell = grid.At(x + dx, y + dy);
		const int apart = dx * dx + dy * dy;
		if (!cell || cell->steps < 0 || cell->body != CollisionWorld::State::Open || (best && apart >= least)) continue;
		best = std::pair{x + dx, y + dy};
		least = apart;
	}
	if (!best) AsyncLog::InfoF(context, "[make] no spot at %d,%d from %d,%d: %zu cells reachable in all, the one there is body=%d", x, y, Cell(world.player.x),
		Cell(world.player.y), grid.reachable, grid.At(x, y) ? static_cast<int>(grid.At(x, y)->body) : -1);
	return best;
}

bool Alone() {
	const auto game = GameSession::Now();
	std::vector<CorpseMemory::Owner> owners;
	return NativeEntities::ReadRosterCorpses(game.player, owners) && std::ranges::all_of(owners, [&](const auto& owner) { return owner.id == game.player; });
}

std::string Now(const D2RL::PluginContext* context) { return SituationFacts::Text(ReadFacts(context)) + " open=" + OpenGround(); }

void Begin(const D2RL::PluginContext* context) {
	End();
	if (!GameSession::Now().ready) return;
	g_watch.Begin(ReadFacts(context));
	g_told = false;
	g_turns = 0;
	g_turnAsked = false; // a change of game drops what was asked, and it would never come
	AskForTurn(context);
}

void Tick(const D2RL::PluginContext* context) {
	if (!g_watch.Runs() || PlayScreen::Loading()) return;
	for (const auto& line : g_watch.Next(ReadFacts(context), g_turns)) {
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
