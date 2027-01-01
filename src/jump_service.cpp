#include "jump_service.h"

#include "async_log.h"
#include "combat_target.h"
#include "explore_goal.h"
#include "ground_item_layout.h"
#include "ground_items.h"
#include "kill_notice.h"
#include "known_ground_service.h"
#include "level_memory.h"
#include "map_survey_service.h"
#include "movement_service.h"
#include "native_pets.h"
#include "native_rooms.h"
#include "phrase.h"
#include "play_scene.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "target_service.h"
#include "terrain_service.h"

#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iterator>
#include <optional>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace D2RAccess::JumpService {
namespace {
using Jump::Kind;
using MapSurvey::Landmark;
using Play::Lifecycle;

const D2RL::PluginContext* g_context = nullptr;
Jump::Pass g_pass;
// The unexplored place a refused walk named, for the next H to name first (Suggest).
struct Suggested { uint64_t session = 0, room = 0, chosenMs = 0; int level = 0; };
std::optional<Suggested> g_suggested;
uint64_t ChosenMs(const CurrentTarget::Tracked* held) { return held ? held->chosenMs : 0; }
// The enemy S said to cut through, for the next Tab to name first (Offer).
struct Offered { uint64_t session = 0, chosenMs = 0; int level = 0; uint32_t enemy = 0; CollisionWorld::Position from; };
std::optional<Offered> g_offered;
constexpr double OfferedWithin = 5; // as far as S goes before it says the same again (away_course.h)

// Of enemies KillNotice says it.
const char* None(Kind kind) {
	const auto& strings = Strings::Current();
	static_assert(std::tuple_size_v<decltype(strings.jumpNone)> == Jump::KindCount - 1, "each kind but the first has a phrase");
	return strings.jumpNone[static_cast<size_t>(kind) - 1];
}

// The monsters that could be clicked, as the fighting keys have them.
bool Enemies(const Lifecycle& state, std::vector<Landmark>& found) {
	Play::Scene scene;
	if (!Play::Look(state, scene, false) || !scene.read) return false;
	for (auto& monster : Play::Monsters(scene)) {
		Landmark landmark;
		landmark.steps = monster.steps;
		landmark.reachable = monster.steps >= 0;
		landmark.straightLine = monster.distance;
		landmark.offset = {monster.entity.position.x - scene.world.player.x, monster.entity.position.y - scene.world.player.y};
		landmark.entity = std::move(monster.entity);
		found.push_back(std::move(landmark));
	}
	return true;
}

// The unexplored places in the order a sighted player goes to them: those that can be entered now first,
// and of either part the fewest rooms away. `enterable`: the rooms a walk can enter now, empty when walks
// are not limited. False when the way there could not be looked for.
bool InOrder(const Lifecycle& state, std::vector<Landmark>& found, KnownGround::Ids& enterable) {
	Play::Scene scene;
	const auto* graph = LevelMemory::Rooms(state);
	if (!graph || !Play::Look(state, scene, false)) return false;
	const auto player = scene.world.player;
	const auto explored = TerrainService::ExploredRooms(state.level, graph->rooms, player);
	std::vector<uint64_t> cutOff, leaveOut = MovementService::GivenUp();
	for (const auto& room : explored) leaveOut.push_back(room.id);
	// Looked for at each press, since a teleport pad changes it.
	if (const auto* reach = LevelMemory::Reached(state, scene.world))
		for (const auto& room : graph->rooms)
			if (reach->Within(NativeRooms::Subtiles(room)) == LevelRoute::Reach::Answer::CutOff) cutOff.push_back(room.id);
	std::optional<std::vector<uint64_t>> roomsAway;
	if (NativeRooms::Containing(graph->rooms, player) != NativeRooms::None) {
		roomsAway.emplace();
		for (const auto& choice : ExploreGoal::Ranked(*graph, scene.grid, explored, player, cutOff)) roomsAway->push_back(graph->rooms[choice.room].id);
	}
	if (const auto known = KnownGroundService::Enterable(state, scene.world)) {
		enterable = *known;
		if (roomsAway) std::stable_partition(roomsAway->begin(), roomsAway->end(), [&](uint64_t id) { return enterable.contains(id); });
		// Those past teleport pads keep the order they are listed in.
		std::stable_partition(found.begin(), found.end(), [&](const Landmark& place) { return enterable.contains(place.entity.placeId); });
	}
	const size_t listed = found.size();
	found = Jump::InOrderToExplore(std::move(found), roomsAway, cutOff, leaveOut);
	AsyncLog::InfoF(g_context, "[jump] unexplored: %zu of %zu listed; %zu rooms, %zu explored, %zu given up, %zu not walked to, %zu to enter", found.size(), listed,
		graph->rooms.size(), explored.size(), MovementService::GivenUp().size(), cutOff.size(), enterable.size());
	return true;
}

// Everything of the kind, nearest first but for the player's own death; false when the world could not be read.
// `hidden`: how many of the kind the loot filter keeps out of it.
bool Gather(const Lifecycle& state, Kind kind, std::vector<Landmark>& found, int& hidden) {
	if (kind == Kind::Enemy) return Enemies(state, found);
	std::vector<Landmark> known;
	if (!MapSurveyService::Known(known)) return false;
	const bool filter = kind == Kind::Loot && GroundItems::LootFilter::Active();
	for (auto& landmark : known) {
		if (!Jump::Offers(kind, landmark.entity)) continue;
		if (filter && landmark.entity.filtered) ++hidden;
		else found.push_back(std::move(landmark));
	}
	if (kind == Kind::Object) Jump::OwnDeathFirst(found);
	KnownGround::Ids enterable;
	return kind != Kind::Unexplored || InOrder(state, found, enterable);
}

// Puts the place a refused walk named first, once, unless something else was chosen since.
void PutSuggested(const Lifecycle& state, std::vector<Landmark>& found, const CurrentTarget::Tracked*& held) {
	const auto suggested = std::exchange(g_suggested, std::nullopt);
	if (!suggested || suggested->session != state.session || suggested->level != state.level || (held && held->chosenMs != suggested->chosenMs)) return;
	const auto place = std::find_if(found.begin(), found.end(), [&](const Landmark& landmark) { return landmark.entity.placeId == suggested->room; });
	if (place == found.end()) return;
	std::rotate(found.begin(), place, place + 1);
	g_pass.Clear();
	held = nullptr;
}

// Puts the enemy S named first, once, while it is still what was said.
void PutOffered(const Lifecycle& state, std::vector<Landmark>& found, const CurrentTarget::Tracked*& held) {
	const auto offered = std::exchange(g_offered, std::nullopt);
	if (!offered || offered->session != state.session || offered->level != state.level || (held && held->chosenMs != offered->chosenMs)) return;
	const auto player = NativePets::PositionOf(state.player, GroundItemLayout::PlayerType);
	if (!player || std::hypot(player->x - offered->from.x, player->y - offered->from.y) > OfferedWithin) return;
	const auto enemy = std::find_if(found.begin(), found.end(), [&](const Landmark& landmark) { return landmark.entity.id == offered->enemy; });
	if (enemy == found.end()) return;
	std::rotate(found.begin(), enemy, enemy + 1);
	g_pass.Clear();
	held = nullptr;
}

void LogEnemy(const EntityModel::Entity& entity) {
	const auto& enemy = entity.enemy;
	char slots[3 * std::tuple_size_v<decltype(enemy.enchantments)> + 1]{};
	for (size_t i = 0; i < enemy.enchantments.size(); ++i)
		std::snprintf(slots + 3 * i, sizeof(slots) - 3 * i, "%s%02X", i ? " " : "", enemy.enchantments[i]);
	AsyncLog::InfoF(g_context, "[jump] enemy id=%u flags=%04X slots=%s plate=%s/%s/%s", entity.id, enemy.flags, slots, enemy.rank.c_str(),
		enemy.nature.c_str(), enemy.details.c_str());
}

bool Go(const Lifecycle& state, Kind kind, int delta, bool fromTarget) {
	const auto& strings = Strings::Current();
	std::vector<Landmark> found;
	int hidden = 0;
	if (!Gather(state, kind, found, hidden)) {
		AsyncLog::InfoF(g_context, "[jump] kind %d: the world could not be read", static_cast<int>(kind));
		ScreenReader::Speak(strings.worldUnread, true);
		return false;
	}
	const auto* held = fromTarget ? TargetService::Held().Get() : nullptr; // after the look, which can let go of it
	if (kind == Kind::Unexplored) PutSuggested(state, found, held);
	// Plain Tab alone takes the offer; the other enemy keys end it.
	if (kind == Kind::Enemy) {
		if (delta > 0 && fromTarget) PutOffered(state, found, held);
		else g_offered.reset();
	}
	std::vector<const EntityModel::Entity*> things;
	for (const auto& landmark : found) things.push_back(&landmark.entity);
	const auto pick = g_pass.Step(kind, state.session, state.level, NativePets::PositionOf(state.player, GroundItemLayout::PlayerType), things, held, delta);
	if (!pick) {
		AsyncLog::InfoF(g_context, "[jump] kind %d: none", static_cast<int>(kind));
		if (kind == Kind::Enemy) KillNotice::SayNone();
		else {
			std::string text = None(kind);
			if (hidden) Phrase::Append(text, Play::Format(strings.lootFiltered, hidden));
			ScreenReader::Speak(text, true);
		}
		return false;
	}
	const auto& chosen = found[*pick];
	const std::string said = MapSurveyService::ChooseAndSay(chosen, kind == Kind::Enemy ? CurrentTarget::Source::Step : CurrentTarget::Source::Pick,
		{});
	AsyncLog::InfoF(g_context, "[jump] kind %d by %+d: %zu of %zu, id=%u -> %s", static_cast<int>(kind), delta, *pick + 1, found.size(),
		chosen.entity.id, said.c_str());
	if (kind == Kind::Enemy) LogEnemy(chosen.entity);
	return true;
}
}

void Run(const Lifecycle& state, Play::Command command) {
	using Play::Command;
	struct Key { Kind kind; Command next, previous, nearest; };
	static constexpr Key Keys[] = {
		{Kind::Enemy, Command::TargetNext, Command::TargetPrevious, Command::EnemyNearest},
		{Kind::Unexplored, Command::UnexploredNext, Command::UnexploredPrevious, Command::UnexploredNearest},
		{Kind::Loot, Command::LootNext, Command::LootPrevious, Command::LootNearest},
		{Kind::Object, Command::ObjectNext, Command::ObjectPrevious, Command::ObjectNearest},
		{Kind::Exit, Command::ExitNext, Command::ExitPrevious, Command::ExitNearest},
		{Kind::Player, Command::PlayerNext, Command::PlayerPrevious, Command::PlayerNearest},
		{Kind::Townsfolk, Command::TownNext, Command::TownPrevious, Command::TownNearest},
	};
	static_assert(std::size(Keys) == Jump::KindCount, "every kind has its keys");
	for (const Key& key : Keys) {
		if (command == key.next || command == key.previous) (void)Step(state, key.kind, command == key.next ? 1 : -1);
		else if (command == key.nearest) (void)Nearest(state, key.kind);
	}
}

bool Step(const Lifecycle& state, Kind kind, int delta) { return Go(state, kind, delta, true); }
bool Nearest(const Lifecycle& state, Kind kind) {
	g_pass.Clear();
	g_suggested.reset();
	return Go(state, kind, 1, false);
}
bool Unexplored(const Lifecycle& state, std::vector<Landmark>& places, KnownGround::Ids& enterable) {
	places.clear();
	std::vector<Landmark> known;
	if (!MapSurveyService::Known(known)) return false;
	std::copy_if(known.begin(), known.end(), std::back_inserter(places), [](const Landmark& place) { return Jump::Offers(Kind::Unexplored, place.entity); });
	return InOrder(state, places, enterable);
}
void Suggest(const Lifecycle& state, uint64_t room) {
	g_suggested = Suggested{state.session, room, ChosenMs(TargetService::Held().Get()), state.level};
}

void Offer(const Lifecycle& state, uint32_t enemy, CollisionWorld::Position player) {
	g_offered = Offered{state.session, ChosenMs(TargetService::Held().Get()), state.level, enemy, player};
}
void Withdraw() { g_offered.reset(); }
void OfferInstead(uint32_t enemy) { if (g_offered) g_offered->enemy = enemy; }

void Register(const D2RL::PluginContext* context) { g_context = context; }
void Reset() noexcept { g_pass.Clear(); g_suggested.reset(); g_offered.reset(); }
}
