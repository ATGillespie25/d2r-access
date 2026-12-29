#include "native_free.h"

#include "ground_item_layout.h"
#include "layout_check.h"
#include "native_ground_items.h"
#include "native_memory.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

namespace D2RAccess::NativeFree {
namespace {
// READ in a dump of the running game, 3.4.95041.
//
// FreeToAct(manager, index), 0x14B380, is what the game's swap key and its giving back of a hand ask. It answers
//   manager[index].slot == -1 && !player.data.useWaits && the player's mode is no blow, throw or cast
// and it is NOT called here, because it does more than answer: whenever that is so, or the slot's key has come up, it
// goes on to 0x14A1B0, which carries out the hand change kept in the manager and clears it. So its three conditions
// are read instead, from where it reads them; its fingerprint is what holds the offsets to this build.
//
// Refuses(player), 0xFFAC0, is what drops a command at the head of PlayerCommand. It only reads: a mode of the same
// list, and a flag at +0x27 of the skill under way that lets an order through all the same (what it is: INFERRED).
constexpr uintptr_t FreeToAct = 0x14B380, Manager = 0x144640, Refuses = 0xFFAC0;
struct Evidence { uintptr_t rva; size_t size; uint64_t hash; };
constexpr Evidence Checks[] = {
	{FreeToAct, 424, 0x55B80D0B92085E4CULL},
	{Manager, 123, 0x7C0E28C9AED12207ULL}, // returns the address below, once the guard says it was built
	{Refuses, 232, 0x7CB43AF827187F53ULL},
	{GroundItemLayout::LocalIndex, 7, 0x512D0A09BEF62F41ULL},
};
constexpr uintptr_t ManagerAt = 0x2A4EAB0, ManagerGuard = 0x2A886C8;
constexpr int32_t GuardUnbuilt = 0, GuardBuilding = -1; // MSVC's own marks of a static not constructed yet
constexpr size_t ManagerStride = 0xB8, ManagerSlot = 0x196C;
constexpr int32_t NoSlot = -1;
constexpr uint32_t LocalPlayers = 8; // bound in native 0x9A480
constexpr size_t DataUseWaits = 0x1C8; // 0xF9680 sets it with the use it is for (docs/native-click-trial.md)
uintptr_t g_base = 0;

bool Ask(uintptr_t player, uint32_t& index, bool& refuses) noexcept {
	__try {
		index = reinterpret_cast<uint32_t(*)()>(g_base + GroundItemLayout::LocalIndex)();
		refuses = reinterpret_cast<bool(*)(uintptr_t)>(g_base + Refuses)(player);
		return index < LocalPlayers;
	} __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
}

bool Initialize(const D2RL::PluginContext* context) {
	g_base = 0;
	if (!context || !LayoutCheck::Verify(context, context->exeBase, Checks, "free", "whether the game calls the character free is not logged")) return false;
	g_base = context->exeBase;
	return true;
}

std::optional<Answer> Read() noexcept {
	using NativeMemory::Peek;
	if (!g_base) return std::nullopt;
	const NativeMemory::ReadScope scope;
	uintptr_t player = 0, tables = 0, data = 0;
	// With no player the game's own answer is yes.
	if (!NativeGroundItems::RuntimeRoots(player, tables) || !player) return std::nullopt;
	uint32_t mode = 0, waits = 0, index = 0;
	int32_t guard = 0, slot = 0;
	if (!Peek(player + GroundItemLayout::UnitMode, mode) || !Peek(player + GroundItemLayout::UnitData, data) || !data
		|| !Peek(data + DataUseWaits, waits) || !Peek(g_base + ManagerGuard, guard) || guard == GuardUnbuilt || guard == GuardBuilding) return std::nullopt;
	Answer answer;
	if (!Ask(player, index, answer.refuses)) {
		g_base = 0; // a fault here is not to be met again at every update
		return std::nullopt;
	}
	if (!Peek(g_base + ManagerAt + index * ManagerStride + ManagerSlot, slot)) return std::nullopt;
	answer.acting = GroundItemLayout::Acts(mode);
	answer.useWaits = waits != 0;
	answer.slotHeld = slot != NoSlot;
	answer.free = !answer.acting && !answer.useWaits && !answer.slotHeld;
	return answer;
}
}
