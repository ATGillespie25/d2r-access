#include "native_click.h"

#include "async_log.h"
#include "layout_check.h"
#include "native_ground_items.h"
#include "native_memory.h"

#include <windows.h>

#include <cmath>

namespace D2RAccess::NativeClick {
namespace {
// D2R 3.4.95041, READ in a dump of the running game (2026-12-27); docs/native-click-trial.md has the reading.
// ClickCommand(player, action, x, y, keys): x and y are a cell. `keys` low byte: Shift, stand still; high byte: run.
constexpr uintptr_t ClickCommand = 0xFE3B0;
constexpr int LeftPress = 0, LeftRelease = 2;
constexpr uint16_t StandStill = 0x0001, Run = 0x0100;
// ForgetPending(player) clears the four fields below; the game's own click begins with it.
constexpr uintptr_t ForgetPending = 0xFD930;
// The player's data hangs off the unit; the use that waits for the walk is kept in it by 0xF9680.
constexpr uintptr_t PlayerData = 0x10, PendingSet = 0x1C8, PendingCommand = 0x1CC, PendingType = 0x1D0, PendingId = 0x1D4;

struct Evidence { uintptr_t rva; size_t size; uint64_t hash; };
// The two called, and what they were read to do on the way to the use.
constexpr Evidence Checks[] = {
	{ClickCommand, 1992, 0x2675E7C6F58940D9ULL}, // up to its jump table
	{ForgetPending, 139, 0xFAE90274DF1DE3D6ULL},
	{0x1023D0, 191, 0x4FC5075C13446257ULL},      // press, held or let go
	{0x102490, 1641, 0x106367A9D6BE7D4CULL},     // which kind of thing is clicked on
	{0x101020, 897, 0x6A7C9A032E9E7DD5ULL},      // run or walk, and the last click's use forgotten
	{0x101910, 1490, 0x946E27D1A9C8D38BULL},     // tiles, items, objects, townspeople
	{0x101590, 534, 0xD611619746CDE335ULL},      // objects that can be struck
	{0x100970, 357, 0xE6583C852737BEFAULL},      // enemies
	{0x102250, 369, 0x813BC0438E7D316BULL},      // the same use waits already
	{0xF9680, 195, 0x2BE204030692362BULL},       // keeps the use
	{0xF9BC0, 1410, 0x2747E9FEA0A5467FULL},      // every frame: carries it out, or walks nearer
};
const D2RL::PluginContext* g_context = nullptr;
uintptr_t g_base = 0;

uintptr_t Player() noexcept {
	uintptr_t player = 0, tables = 0;
	return g_base && NativeGroundItems::RuntimeRoots(player, tables) ? player : 0;
}

void Fault(const char* what) noexcept {
	g_base = 0;
	AsyncLog::ErrorF(g_context, "[native-click] %s faulted; the click is off for this session.", what);
}

std::optional<bool> Command(int action, Radar::Position cell, uint16_t keys) noexcept {
	const uintptr_t player = Player();
	if (!player) return std::nullopt;
	const int x = static_cast<int>(std::lround(cell.x)), y = static_cast<int>(std::lround(cell.y));
	__try {
		return reinterpret_cast<int (*)(uintptr_t, int, int, int, uint16_t)>(g_base + ClickCommand)(player, action, x, y, keys) != 0;
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		Fault(action == LeftPress ? "the press" : "the release");
		return std::nullopt;
	}
}
}

bool Initialize(const D2RL::PluginContext* context) {
	g_context = context;
	g_base = 0;
	if (!context || !LayoutCheck::Verify(context, context->exeBase, Checks, "native-click", "F cannot be tried as the game's own click")) return false;
	g_base = context->exeBase;
	return true;
}

bool Available() { return g_base != 0; }

std::optional<bool> Press(Radar::Position cell, bool standStill, bool run) noexcept {
	return Command(LeftPress, cell, static_cast<uint16_t>((standStill ? StandStill : 0) | (run ? Run : 0)));
}
std::optional<bool> Release(Radar::Position cell, bool run) noexcept { return Command(LeftRelease, cell, run ? Run : 0); }

std::optional<Pending> Awaited() noexcept {
	using NativeMemory::Peek;
	const uintptr_t player = Player();
	uintptr_t data = 0;
	uint32_t set = 0;
	Pending pending;
	if (!player || !Peek(player + PlayerData, data) || !data || !Peek(data + PendingSet, set) || !set || !Peek(data + PendingCommand, pending.command)
		|| !Peek(data + PendingType, pending.type) || !Peek(data + PendingId, pending.id)) return std::nullopt;
	return pending;
}

void Forget() noexcept {
	const uintptr_t player = Player();
	if (!player) return;
	__try { reinterpret_cast<void (*)(uintptr_t)>(g_base + ForgetPending)(player); }
	__except (EXCEPTION_EXECUTE_HANDLER) { Fault("forgetting a click"); }
}
}
