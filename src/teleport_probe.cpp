#include "teleport_probe.h"

#include "async_log.h"
#include "auto_walk.h"
#include "native_actions.h"
#include "native_world.h"
#include "play_reach.h"
#include "screen_reader.h"
#include "teleport_aim.h"

#include <windows.h>
#include <cmath>
#include <cstdlib>
#include <iterator>
#include <mutex>
#include <numbers>
#include <string>
#include <utility>
#include <vector>

namespace D2RAccess::TeleportProbe {
namespace {
using NativeActions::Hand;
using Play::Distance;
using Play::Lifecycle;
using Radar::Position;

const D2RL::PluginContext* g_context = nullptr;
// The Teleport probe (access-actions teleport): casts queued by the console, sent one at a time
// from the tick, each followed by a look at where the player landed. docs/teleport.md
// A `range` above 0 chooses the aim when sent: open ground that far away in any direction.
struct TeleportShot { Position offset; std::string label; double range = 0; };
std::mutex g_teleportMutex;
std::vector<TeleportShot> g_teleportQueue;
// `still`: of the player's own cast (CastService), what is said when it moved them nowhere.
struct TeleportSent { bool active = false; uint64_t at = 0; Position from{}, aim{}; std::string label, still; };
TeleportSent g_teleportSent;
bool g_still = false;

// How long after a cast the landing is read: the cast and the server's answer take well under this.
constexpr uint64_t TeleportSettleMs = 1500;

// The screen's cardinals as world directions, up first: the projection makes each a world diagonal.
constexpr const char* Directions[] = {"up", "left", "right", "down"};
constexpr double Diagonal = std::numbers::sqrt2 / 2;
constexpr Position ScreenAxes[]{{-Diagonal, -Diagonal}, {-Diagonal, Diagonal}, {Diagonal, -Diagonal}, {Diagonal, Diagonal}};

const char* TerrainName(Radar::State state) {
	switch (state) {
	case Radar::State::Open: return "open";
	case Radar::State::Blocked: return "blocked";
	default: return "unknown";
	}
}
}

// One queued shot at a time: the next is sent only once the last one's landing was read.
void Tick(const Lifecycle& state, uint64_t now) {
	if (g_teleportSent.active) {
		if (now - g_teleportSent.at < TeleportSettleMs) return;
		g_teleportSent.active = false;
		Radar::World world;
		if (!NativeWorld::Read(state.player, state.session, state.level, world)) {
			AsyncLog::Info(g_context, "[teleport] landing: the world could not be read");
			return;
		}
		const auto& sent = g_teleportSent;
		const double moved = Distance(world.player, sent.from), asked = Distance(sent.aim, sent.from);
		const double off = Distance(world.player, sent.aim);
		// Where the landing lies along the line asked for, and how far beside it.
		const double ux = asked > 0 ? (sent.aim.x - sent.from.x) / asked : 0, uy = asked > 0 ? (sent.aim.y - sent.from.y) / asked : 0;
		const double along = (world.player.x - sent.from.x) * ux + (world.player.y - sent.from.y) * uy;
		const double beside = (world.player.x - sent.from.x) * -uy + (world.player.y - sent.from.y) * ux;
		AsyncLog::InfoF(g_context, "[teleport] %s: landed %.0f,%.0f; moved %.1f of %.1f asked; along %.1f, beside %.1f, %.1f from the aim; level %d",
			sent.label.c_str(), world.player.x, world.player.y, moved, asked, along, beside, off, state.level);
		if (!sent.still.empty() && moved < TeleportAim::MinHop && world.level == state.level) {
			g_still = true;
			ScreenReader::Speak(sent.still, false);
		}
		return;
	}
	TeleportShot shot;
	{
		std::lock_guard lock(g_teleportMutex);
		if (g_teleportQueue.empty()) return;
		shot = g_teleportQueue.front();
		g_teleportQueue.erase(g_teleportQueue.begin());
	}
	const int left = NativeActions::SelectedSkill(Hand::Left), right = NativeActions::SelectedSkill(Hand::Right);
	if (left != TeleportAim::Skill && right != TeleportAim::Skill) {
		AsyncLog::InfoF(g_context, "[teleport] %s: Teleport is in neither hand (left %d, right %d); queue dropped", shot.label.c_str(), left, right);
		std::lock_guard lock(g_teleportMutex);
		g_teleportQueue.clear();
		return;
	}
	Radar::World world;
	if (!NativeWorld::Read(state.player, state.session, state.level, world)) {
		AsyncLog::InfoF(g_context, "[teleport] %s: the world could not be read", shot.label.c_str());
		return;
	}
	const Hand hand = right == TeleportAim::Skill ? Hand::Right : Hand::Left;
	if (shot.range > 0) {
		// Open ground `range` away (TeleportAim::OpenAround): 64 headings, screen up first, then
		// alternating either side of it.
		const double up = std::atan2(ScreenAxes[0].y, ScreenAxes[0].x);
		bool found = false;
		for (int i = 0; i < 64 && !found; ++i) {
			const double angle = up + (i % 2 ? -1 : 1) * ((i + 1) / 2) * (std::numbers::pi / 32);
			const int x = static_cast<int>(std::round(world.player.x + std::cos(angle) * shot.range));
			const int y = static_cast<int>(std::round(world.player.y + std::sin(angle) * shot.range));
			if (TeleportAim::OpenAround(world, x, y)) { shot.offset = {x - world.player.x, y - world.player.y}; found = true; }
		}
		if (!found) {
			AsyncLog::InfoF(g_context, "[teleport] %s: no open ground that far in any direction; skipped", shot.label.c_str());
			return;
		}
	}
	const Position aim{std::round(world.player.x + shot.offset.x), std::round(world.player.y + shot.offset.y)};
	const auto cell = world.Cell(static_cast<int>(aim.x), static_cast<int>(aim.y), Radar::Layer::Terrain);
	const bool straight = AutoWalk::Straight(world, world.player, aim);
	const bool handed = NativeActions::SkillAt(hand, aim);
	AsyncLog::InfoF(g_context, "[teleport] %s: from %.0f,%.0f at %.0f,%.0f (%+.0f,%+.0f), %s hand; aim cell %s, %s; handed over %d",
		shot.label.c_str(), world.player.x, world.player.y, aim.x, aim.y, aim.x - world.player.x, aim.y - world.player.y,
		hand == Hand::Right ? "right" : "left", TerrainName(cell), straight ? "walkable straight line" : "a wall or gap between", handed ? 1 : 0);
	if (handed) g_teleportSent = {true, now, world.player, aim, shot.label, {}};
}

// access-actions teleport <dx> <dy> | up|down|left|right <n> [<n> ...] | range <n> [<n> ...] | clear
bool Queue(std::istringstream& words) {
	std::string first;
	if (!(words >> first)) return false;
	std::vector<TeleportShot> shots;
	size_t direction = std::size(Directions);
	for (size_t i = 0; i < std::size(Directions); ++i) if (first == Directions[i]) direction = i;
	if (first == "clear") {
		std::lock_guard lock(g_teleportMutex);
		g_teleportQueue.clear();
		return true;
	}
	if (first == "range") {
		for (int n = 0; words >> n;) {
			if (n <= 0 || n > 255) return false;
			shots.push_back({{}, "range " + std::to_string(n), static_cast<double>(n)});
		}
	} else if (direction < std::size(Directions)) {
		for (int n = 0; words >> n;) {
			if (n <= 0 || n > 255) return false;
			shots.push_back({{ScreenAxes[direction].x * n, ScreenAxes[direction].y * n}, std::string(Directions[direction]) + " " + std::to_string(n)});
		}
	} else {
		char* end = nullptr;
		const long dx = std::strtol(first.c_str(), &end, 10);
		int dy = 0;
		if (end == first.c_str() || *end || !(words >> dy)) return false;
		shots.push_back({{static_cast<double>(dx), static_cast<double>(dy)}, std::to_string(dx) + "," + std::to_string(dy)});
	}
	if (shots.empty()) return false;
	std::lock_guard lock(g_teleportMutex);
	g_teleportQueue.insert(g_teleportQueue.end(), shots.begin(), shots.end());
	return true;
}

void Cast(Position from, Position aim, std::string label, std::string still) {
	const auto& last = g_teleportSent;
	const bool again = last.active && !last.still.empty() && Distance(from, last.from) < TeleportAim::MinHop;
	const uint64_t at = again ? last.at : GetTickCount64();
	g_still = false;
	g_teleportSent = {true, at, from, aim, std::move(label), std::move(still)};
}

bool TakeStill() { return std::exchange(g_still, false); }

void Register(const D2RL::PluginContext* context) { g_context = context; }
void Reset() {
	g_context = nullptr;
	g_teleportSent = {};
	g_still = false;
}
}
