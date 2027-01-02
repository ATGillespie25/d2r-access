#include "host_view.h"

#include "async_log.h"
#include "game_session.h"
#include "game_turns.h"
#include "layout_check.h"
#include "loader_console.h"
#include "native_memory.h"
#include "test_mode.h"

#include <windows.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdio>
#include <map>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace D2RAccess::HostView {
namespace {
using NativeMemory::Peek;

// READ in 3.4.95041: the game's own way to the local game, 0x8B8E9, is GameOf(SlotState(1)).
// The rest is docs/history/server-units-re.md, read there for 3.3.93787 and found to hold in a running 3.4.95041.
constexpr uintptr_t SlotStateRva = 0x4061E0, GameOfRva = 0x4062F0;
constexpr uintptr_t ClearCellRva = 0x366130; // (room, x, y, mask): native_world.h ClearCell, here on the host's room
constexpr size_t GameActs = 0x190, GameActCount = 0x198, ActFirstRoom = 0x18, RoomNext = 0xB0;
constexpr size_t RoomNear = 0, RoomNearCount = 0x40, RoomGrid = 0x38, RoomFirstUnit = 0xA8;
constexpr size_t UnitType = 0, UnitClass = 4, UnitId = 8, UnitMode = 0xC, UnitPath = 0x38, UnitNext = 0x160;
// READ in 0x340E70, which makes a path: its points' place and count, and how many are behind the unit.
constexpr size_t PathX = 2, PathY = 6, PathTarget = 0x10, PathRoom = 0x20, PathAt = 0x30, PathCount = 0x34, PathFlags = 0x48, PathType = 0x50;
constexpr size_t PathPoints = 0xC8;
constexpr uint16_t NoPath = 0x1000;
constexpr int Window = 24;                                              // subtiles each way; policy
constexpr size_t MaxActs = 8, MaxRooms = 1024, MaxUnits = 512, MaxNear = 64; // bounds on the work
constexpr int MaxRoomSide = 1024;
// Players, monsters and missiles. The others have a path of another kind.
constexpr bool Walks(uint32_t type) { return type <= 1 || type == 3; }

struct Evidence { uintptr_t rva; size_t size; uint64_t hash; };
constexpr Evidence Checks[] = {
	{SlotStateRva, 41, 0xDEFF6F016C9AF6BEULL},
	{GameOfRva, 137, 0x1608C0B48A677F0DULL},
	{0x340E70, 1101, 0x50E68EBBAF4C7181ULL},
	{ClearCellRva, 141, 0x273A215C091C1A9DULL},
};

struct Grid { int x, y, width, height, tiles[4]; uintptr_t cells; };
struct Unit { uint32_t type = 0, kind = 0, id = 0, mode = 0; int x = 0, y = 0; };
using Cell = std::pair<int, int>;
struct Marker { uint16_t flags = 0; bool told = false; Unit last; bool owned = false; };

uintptr_t g_base = 0;
std::atomic<uint32_t> g_player{0};
std::atomic<bool> g_asked{false};
// The game's thread alone.
std::map<Cell, Marker> g_markers;
std::string g_was;
uint32_t g_of = 0;
uint32_t g_mended = 0;  // the cleanups that are seen to
bool g_mending = false; // and whether the next one is under way
// Between the two.
std::mutex g_mutex;
std::vector<std::string> g_lines;

uintptr_t Game() noexcept {
	__try {
		const auto slot = reinterpret_cast<uint64_t(*)(uint16_t)>(g_base + SlotStateRva)(1);
		return slot ? reinterpret_cast<uintptr_t(*)(uint64_t)>(g_base + GameOfRva)(slot) : 0;
	} __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
}

template <typename Each> void Units(uintptr_t room, Each each) {
	uintptr_t unit = 0;
	if (!Peek(room + RoomFirstUnit, unit)) return;
	for (size_t n = 0; unit && n < MaxUnits; ++n) {
		if (!each(unit) || !Peek(unit + UnitNext, unit)) return;
	}
}

template <typename Each> void Rooms(uintptr_t game, Each each) {
	uintptr_t acts = 0;
	uint64_t count = 0;
	if (!Peek(game + GameActs, acts) || !acts || !Peek(game + GameActCount, count) || count > MaxActs) return;
	for (uint64_t act = 0; act < count; ++act) {
		uintptr_t at = 0, room = 0;
		if (!Peek(acts + act * sizeof(uintptr_t), at) || !at || !Peek(at + ActFirstRoom, room)) continue;
		for (size_t n = 0; room && n < MaxRooms; ++n) {
			each(room);
			if (!Peek(room + RoomNext, room)) break;
		}
	}
}

// The player's unit, every cell that somebody stands on, and every room.
uintptr_t FindUnits(uintptr_t game, uint32_t id, std::vector<Cell>& standing, std::vector<uintptr_t>& rooms) {
	uintptr_t found = 0;
	Rooms(game, [&](uintptr_t room) {
		rooms.push_back(room);
		Units(room, [&](uintptr_t unit) {
			std::array<uint32_t, 3> head{};
			uintptr_t path = 0;
			uint16_t x = 0, y = 0;
			if (!Peek(unit, head)) return false;
			const auto type = head[UnitType / 4];
			if (type == 0 && head[UnitId / 4] == id) found = unit;
			if (Walks(type) && Peek(unit + UnitPath, path) && path && Peek(path + PathX, x) && Peek(path + PathY, y)) standing.push_back({x, y});
			return true;
		});
	});
	return found;
}

void Put(std::string line) {
	const std::scoped_lock lock(g_mutex);
	g_lines.push_back(std::move(line));
}

std::string Words(const Unit& unit) {
	char text[96];
	std::snprintf(text, sizeof(text), "unit %u:%u class=%u mode=%u", unit.type, unit.id, unit.kind, unit.mode);
	return text;
}

bool ReadGrid(uintptr_t room, Grid& grid) {
	uintptr_t at = 0;
	return Peek(room + RoomGrid, at) && at && Peek(at, grid) && grid.width > 0 && grid.height > 0 && grid.width <= MaxRoomSide && grid.height <= MaxRoomSide;
}
bool Clear(uintptr_t room, int x, int y) noexcept {
	__try {
		reinterpret_cast<void(*)(uintptr_t, int, int, uint32_t)>(g_base + ClearCellRva)(room, x, y, NoPath);
		return true;
	} __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

// The loader's skillTestCleanup takes the monsters out of the host's rooms and leaves their markers on its map, which
// nothing in play was seen to do. No guest is told of them, and no unit crosses them: a set-up that used it has walls
// nobody can know of. So every marker that nobody stands at goes, from the first turn that has one until one has none.
void Mend(const std::vector<Cell>& standing, const std::vector<uintptr_t>& rooms) {
	const auto asked = LoaderConsole::Cleanups();
	if (g_mended == asked) return;
	int gone = 0;
	for (const auto room : rooms) {
		Grid grid{};
		if (!ReadGrid(room, grid)) continue;
		std::vector<uint16_t> cells(static_cast<size_t>(grid.width) * grid.height);
		if (!NativeMemory::Copy(grid.cells, cells.data(), cells.size() * sizeof(uint16_t))) continue;
		for (size_t n = 0; n < cells.size(); ++n) {
			if (!(cells[n] & NoPath)) continue;
			const int x = grid.x + static_cast<int>(n) % grid.width, y = grid.y + static_cast<int>(n) / grid.width;
			// A big one's marker is a cross of five.
			if (std::ranges::any_of(standing, [&](const Cell& unit) { return std::abs(unit.first - x) + std::abs(unit.second - y) <= 1; })) continue;
			if (Clear(room, x, y)) ++gone;
		}
	}
	if (gone) {
		g_mending = true;
		Put("[host] " + std::to_string(gone) + " markers the loader's cleanup left are taken off, turn=" + std::to_string(GameTurns::Count()));
	} else if (std::exchange(g_mending, false)) g_mended = asked;
}

void Look(uint32_t id) {
	const auto game = Game();
	std::vector<Cell> standing;
	std::vector<uintptr_t> all;
	uintptr_t player = 0;
	{
		const NativeMemory::ReadScope scope;
		player = game ? FindUnits(game, id, standing, all) : 0;
	}
	if (player) Mend(standing, all);
	const NativeMemory::ReadScope scope;
	uintptr_t path = 0, room = 0;
	uint32_t mode = 0;
	uint16_t x = 0, y = 0;
	if (!player || !Peek(player + UnitPath, path) || !path || !Peek(path + PathRoom, room) || !room || !Peek(player + UnitMode, mode)
		|| !Peek(path + PathX, x) || !Peek(path + PathY, y)) {
		if (std::exchange(g_was, "none") != "none") Put("[host] the player is not found");
		return;
	}
	std::array<uint16_t, 2> target{}, end{};
	uint32_t at = 0, count = 0, flags = 0, type = 0;
	(void)Peek(path + PathTarget, target);
	(void)Peek(path + PathAt, at);
	(void)Peek(path + PathCount, count);
	(void)Peek(path + PathFlags, flags);
	(void)Peek(path + PathType, type);
	if (count && count < 200) (void)Peek(path + PathPoints + (count - 1) * sizeof(end), end);
	char text[240];
	std::snprintf(text, sizeof(text), "at=%u,%u mode=%u target=%u,%u path=%u/%u end=%u,%u type=%u flags=%X", x, y, mode, target[0], target[1],
		at, count, end[0], end[1], type, flags);
	if (g_was != text) {
		g_was = text;
		Put("[host] player " + g_was + " turn=" + std::to_string(GameTurns::Count()));
	}

	std::vector<uintptr_t> rooms{room};
	uintptr_t nearRooms = 0;
	uint32_t nearCount = 0;
	std::array<uintptr_t, MaxNear> others{};
	if (Peek(room + RoomNear, nearRooms) && nearRooms && Peek(room + RoomNearCount, nearCount) && nearCount <= MaxNear
		&& NativeMemory::Copy(nearRooms, others.data(), nearCount * sizeof(uintptr_t)))
		for (uint32_t n = 0; n < nearCount; ++n) if (others[n] && std::ranges::find(rooms, others[n]) == rooms.end()) rooms.push_back(others[n]);

	std::vector<Unit> units;
	std::map<Cell, uint16_t> now;
	for (const auto each : rooms) {
		Units(each, [&](uintptr_t unit) {
			std::array<uint32_t, 4> head{};
			uintptr_t way = 0;
			uint16_t ux = 0, uy = 0;
			if (!Peek(unit, head)) return false;
			if (!Walks(head[0])) return true;
			if (!Peek(unit + UnitPath, way) || !way || !Peek(way + PathX, ux) || !Peek(way + PathY, uy)) return true;
			units.push_back({head[0], head[UnitClass / 4], head[UnitId / 4], head[UnitMode / 4], ux, uy});
			return true;
		});
		Grid grid{};
		if (!ReadGrid(each, grid)) continue;
		const int fromX = std::max(grid.x, x - Window), toX = std::min(grid.x + grid.width, x + Window + 1);
		if (fromX >= toX) continue;
		std::vector<uint16_t> row(static_cast<size_t>(toX - fromX));
		for (int cy = std::max(grid.y, y - Window); cy < std::min(grid.y + grid.height, y + Window + 1); ++cy) {
			const auto from = grid.cells + sizeof(uint16_t) * (static_cast<size_t>(cy - grid.y) * grid.width + (fromX - grid.x));
			if (!NativeMemory::Copy(from, row.data(), row.size() * sizeof(uint16_t))) break;
			for (size_t n = 0; n < row.size(); ++n) if (row[n] & NoPath) now[{fromX + static_cast<int>(n), cy}] = row[n];
		}
	}
	const auto inside = [&](const Cell& cell) { return std::abs(cell.first - x) <= Window && std::abs(cell.second - y) <= Window; };
	std::erase_if(g_markers, [&](const auto& known) {
		if (now.contains(known.first)) return false;
		if (known.second.told) Put("[host] marker at " + std::to_string(known.first.first) + "," + std::to_string(known.first.second)
			+ (inside(known.first) ? " is gone" : " is out of sight") + " turn=" + std::to_string(GameTurns::Count()));
		return true;
	});
	for (const auto& [cell, bits] : now) {
		auto& marker = g_markers[cell];
		marker.flags = bits;
		// A big one's marker is a cross of five.
		const auto owner = std::ranges::find_if(units, [&](const Unit& unit) { return unit.x == cell.first && unit.y == cell.second; });
		const bool beside = std::ranges::any_of(units, [&](const Unit& unit) { return std::abs(unit.x - cell.first) + std::abs(unit.y - cell.second) <= 1; });
		if (owner != units.end()) { marker.last = *owner; marker.owned = true; }
		if (beside || marker.told) continue;
		marker.told = true;
		char head[64];
		std::snprintf(head, sizeof(head), "[host] marker with nobody at %d,%d (%04X), ", cell.first, cell.second, bits);
		Put(head + (marker.owned ? "left by " + Words(marker.last) : "there when first seen") + " turn=" + std::to_string(GameTurns::Count()));
	}
}

void __cdecl OnTurn(const D2RL::PluginContext*, void*) noexcept {
	try {
		const auto id = g_player.load();
		if (id != g_of) { g_markers.clear(); g_was.clear(); g_of = id; }
		if (id) Look(id);
	} catch (...) {}
	g_asked = false;
}
}

bool Register(const D2RL::PluginContext* context) {
	if (!TestMode::On()) return true;
	if (LayoutCheck::Verify(context, context->exeBase, Checks, "host", "the host's own map is not logged")) g_base = context->exeBase;
	return true;
}

void Tick(const D2RL::PluginContext* context) {
	if (!g_base) return;
	std::vector<std::string> lines;
	{
		const std::scoped_lock lock(g_mutex);
		lines.swap(g_lines);
	}
	for (const auto& line : lines) AsyncLog::Info(context, line.c_str());
	static uint64_t session = 0;
	const auto game = GameSession::Now();
	g_player = game.ready ? game.player : 0;
	if (game.session != session) { session = game.session; g_asked = false; } // a change of game drops what was asked
	const D2RL::ThreadService* threads = nullptr;
	if (!game.ready || g_asked || context->QueryService(&threads) != D2RL::ServiceQueryResult::Success
		|| !D2RL::HasThreadServiceField(threads, D2RL::ThreadServiceRequiredSize)) return;
	g_asked = true; // before the call: the other thread may be faster
	if (threads->runOnGameThread(context, OnTurn, nullptr) != D2RL::Threads::Result::Success) g_asked = false;
}
}
