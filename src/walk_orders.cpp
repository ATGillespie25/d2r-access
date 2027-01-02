#include "walk_orders.h"

#include "async_log.h"
#include "auto_walk.h"
#include "body_state.h"
#include "native_actions.h"
#include "native_entities.h"
#include "native_world.h"
#include "play_reach.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace D2RAccess::WalkOrders {
namespace {
using EntityModel::Entity;
using NativeActions::Unit;
using Play::Distance;
using CollisionWorld::Position;

const D2RL::PluginContext* g_context = nullptr;
std::atomic<bool> g_runs{true};

// Every order to walk goes through here. One given again from where it was
// first given, more than a second on, the character not having moved, is
// logged once a place with the character's own state and the game's cells
// around it: 2026-09-28 the character stood at 7580,13196 for 90 seconds and
// the game refused every order, the arrows' and the mouse's, and the log
// could not say why (mode, path, or the floor under it).
Position g_moveOrder{-1, -1}, g_moveFrom{-1, -1}, g_stuckAt{-1, -1};
uint64_t g_moveSince = 0;
By g_by = By::Nobody;
void LogStuck(const CollisionWorld::World& world, Position order) {
	const auto& state = BodyState::Now();
	std::string rows;
	const int px = static_cast<int>(world.player.x), py = static_cast<int>(world.player.y);
	for (int dy = -2; dy <= 2; ++dy) {
		if (dy > -2) rows += " |";
		for (int dx = -2; dx <= 2; ++dx) {
			uint16_t flags = 0;
			const auto cell = world.Cell(px + dx, py + dy, CollisionWorld::Layer::Movement, &flags);
			char text[16];
			std::snprintf(text, sizeof(text), " %04X/%d", flags, static_cast<int>(cell));
			rows += text;
		}
	}
	AsyncLog::InfoF(g_context, "[keyboard] stuck: no move for %llu ms at %d,%d, ordered to %.0f,%.0f; read=%u mode=%u path_type=%u"
		" position_raw=%08X,%08X pattern=%d mask %04X; cells x-2..x+2, rows y-2..y+2:%s",
		static_cast<unsigned long long>(StuckMs), px, py, order.x, order.y, state.read ? 1u : 0u, state.mode, state.pathType,
		state.rawX, state.rawY, world.bodyPattern, world.walkingMask, rows.c_str());
}
// Markers left on the game's own map where no unit stands any more
// (collision_world.h LeftMarkers) are taken off it, a cell at a time, with the game's
// own single-cell reset. 2026-09-29, the Blood Moor: two player stamps beside
// the character and a shrine on the third side refused every first step until
// Save and Exit. 2026-09-30, the Catacombs: three more a cell ahead of the
// character, each with an arm or two already gone, so the first remedy, which
// wanted a whole cross, took none of them off; a marker with nothing round it
// at 22570,9623; and a doorway walked through at 11:48:00 that no route
// passed eighteen seconds later. It was each order to walk given while the
// character was shown a cell from where the game had it (held_place.h), mended
// 2027-01-01; this stays for what else may leave one.
//
// Away from the character they are taken off twice a second in play. On the
// eight cells round it only once the game has refused a move, or the arrows
// find no step: a live stamp can sit a cell off the character, and only a
// refusal shows that one there is in the way. The reset reaches a cell only
// through the character's room and the rooms beside it, so a marker farther
// off does not come off yet: that is said once, and it is tried again when the
// character has come some way from where it was tried.
constexpr double RetryAfter = 20; // GUESS: cells walked before a marker that stayed is tried again
struct Kept { int x = 0, y = 0; Position from; }; // would not come off, tried from there
std::vector<Kept> g_kept;
}

void TakeOffMarkers(const Lifecycle& state, const CollisionWorld::World& world, bool beside) {
	const auto known = [](const CollisionWorld::LeftMarker& marker) {
		return std::find_if(g_kept.begin(), g_kept.end(), [&](const Kept& other) { return other.x == marker.x && other.y == marker.y; });
	};
	const auto kept = [&](const CollisionWorld::LeftMarker& marker) {
		const auto found = known(marker);
		return found != g_kept.end() && Distance(world.player, found->from) < RetryAfter;
	};
	// The cells are looked at first, with no unit known: nearly always there is
	// nothing, and the units of the whole level are not read for nothing.
	std::vector<Position> units;
	auto left = CollisionWorld::LeftMarkers(world, units, beside);
	std::erase_if(left, kept);
	if (left.empty()) return;
	std::vector<Entity> entities;
	// Every loaded room of the level: without the units a live one's marker cannot be told from a left one.
	if (!NativeEntities::Read(state.player, state.session, entities, {.wholeLevel = true})) return;
	for (const auto& entity : entities)
		if (entity.unit == static_cast<uint8_t>(Unit::Player) || entity.unit == static_cast<uint8_t>(Unit::Monster)) units.push_back(entity.position);
	left = CollisionWorld::LeftMarkers(world, units, beside);
	std::erase_if(left, kept);
	// With other players in the game, or a roster that cannot be read, a
	// stamp away from the character may be a player's whose unit was not read:
	// only a bare marker is taken off then, and a stamp after a refused move.
	std::vector<CorpseMemory::Owner> roster;
	const bool alone = NativeEntities::ReadRosterCorpses(state.player, roster)
		&& std::none_of(roster.begin(), roster.end(), [&](const CorpseMemory::Owner& owner) { return owner.id != state.player; });
	if (!alone && !beside) std::erase_if(left, [](const CollisionWorld::LeftMarker& marker) { return (marker.flags & 0x80) != 0; });
	if (left.empty()) return;
	for (const auto& marker : left)
		for (const auto& cell : CollisionWorld::MarkerCells(world, marker)) (void)NativeWorld::ClearCell(cell.x, cell.y, cell.mask);
	// The map is read again: only that shows what came off.
	CollisionWorld::World after;
	const bool read = NativeWorld::Read(state.player, state.session, state.level, after);
	for (const auto& marker : left) {
		uint16_t now = marker.flags;
		const bool gone = read && after.Cell(marker.x, marker.y, CollisionWorld::Layer::Movement, &now) != CollisionWorld::State::Unknown && !(now & 0x1000);
		const auto before = known(marker);
		// One that stayed is said once; when it comes off at a later try, that is said too.
		if (gone || before == g_kept.end())
			AsyncLog::InfoF(g_context, "[keyboard] marker left at %d,%d (%04X, %s), %.0f cells from the character%s: %s",
				marker.x, marker.y, marker.flags, marker.flags & 0x80 ? "a player stamp" : "bare",
				Distance(world.player, {static_cast<double>(marker.x), static_cast<double>(marker.y)}),
				beside ? ", looked for after a step the character could not take" : "", gone ? "taken off" : "NOT taken off");
		if (gone) { if (before != g_kept.end()) g_kept.erase(before); }
		else if (before != g_kept.end()) before->from = world.player;
		else g_kept.push_back({marker.x, marker.y, world.player});
	}
}

namespace {
// The order is "refused" while it is given again and again from the same
// cell: a second tap of the same arrow, seconds after the first, is not that.
// A walk gives a far order again only when it has stalled (AutoWalk stallMs,
// 1000), so the gap that still counts as "again and again" is longer than that. GUESS.
constexpr uint64_t OrderGapMs = 2000;
static_assert(OrderGapMs > AutoWalk::Settings{}.stallMs, "a stalled walk's repeated order must still count as the same refusal");
static_assert(AutoWalk::Settings{}.stallMs >= StuckMs, "and comes when the markers beside the character are due to be looked for");
uint64_t g_moveLast = 0;
}

bool Order(By by, const Lifecycle& state, const CollisionWorld::World& world, Position order, uint64_t now) {
	if (order.x != g_moveOrder.x || order.y != g_moveOrder.y || Distance(world.player, g_moveFrom) >= 1
		|| now - g_moveLast > OrderGapMs) {
		g_moveOrder = order;
		g_moveFrom = world.player;
		g_moveSince = now;
	} else if (now - g_moveSince >= StuckMs) {
		// Logged once a place; the markers are looked for again every second it lasts.
		if (Distance(world.player, g_stuckAt) >= 1) {
			g_stuckAt = world.player;
			LogStuck(world, order);
		}
		g_moveSince = now;
		TakeOffMarkers(state, world, true);
	}
	g_moveLast = now;
	if (!NativeActions::MoveTo(order, Runs())) return false;
	g_by = by;
	return true;
}

By Walking() noexcept { return g_by; }
bool Stand(By by) noexcept {
	if (by == By::Nobody || g_by != by) return false;
	StandStill();
	return true;
}
void StandStill() noexcept {
	g_by = By::Nobody;
	(void)NativeActions::Halt();
}
void Claim(By by) noexcept { g_by = by; }
void Overtaken() noexcept { g_by = By::Nobody; }

void LogStall(const CollisionWorld::World& world, Position order) {
	const double length = Distance(world.player, order);
	std::string cells;
	int lastX = 0, lastY = 0, listed = 0;
	for (double along = 0; length >= 1 && along <= length && listed < 24; along += 0.5) {
		const int x = static_cast<int>(std::lround(world.player.x + (order.x - world.player.x) * along / length));
		const int y = static_cast<int>(std::lround(world.player.y + (order.y - world.player.y) * along / length));
		if (listed && x == lastX && y == lastY) continue;
		lastX = x;
		lastY = y;
		++listed;
		uint16_t flags = 0;
		const auto state = world.Cell(x, y, CollisionWorld::Layer::Movement, &flags);
		char cell[40];
		std::snprintf(cell, sizeof(cell), " %d,%d=%04X/%d", x, y, flags, static_cast<int>(state));
		cells += cell;
	}
	AsyncLog::InfoF(g_context, "[keyboard] walk: no move on %.0f,%.0f from %.0f,%.0f, mask %04X; on the way:%s",
		order.x, order.y, world.player.x, world.player.y, world.walkingMask, cells.c_str());
}

void Dropped() { g_moveOrder = g_moveFrom = {-1, -1}; }

void EnterLevel() {
	// Another level's cells: what would not come off there, and where the character last stuck.
	g_kept.clear();
	g_by = By::Nobody;
	g_moveOrder = g_moveFrom = g_stuckAt = {-1, -1};
}

bool Runs() { return g_runs.load(); }
void SetRuns(bool on) { g_runs = on; }

void Register(const D2RL::PluginContext* context) { g_context = context; }
}
