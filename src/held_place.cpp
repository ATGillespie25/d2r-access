#include "held_place.h"

#include "layout_check.h"
#include "native_memory.h"

#include <windows.h>

#include <algorithm>

namespace D2RAccess::HeldPlace {
namespace {
using NativeMemory::Peek;
// READ in 3.4.95041. 0x343720 puts path+0 aside at +0x262 and sets +0x260, for every unit before each frame is drawn;
// 0x343610 puts it back before the next turn. How often the two differ, and that the host has the one put aside, is
// MEASURED in docs/collision-semantics.md#where-the-character-stands.
constexpr size_t UnitPath = 0x38, PathShown = 0, PathAside = 0x260, PathHeld = 0x262;
struct Evidence { uintptr_t rva; size_t size; uint64_t hash; };
constexpr Evidence Checks[] = {
	{0x343720, 193, 0x3B099DB028BAA608ULL},
	{0x343610, 268, 0x14BB64BD3651D6BBULL},
};
constexpr unsigned FractionBits = 16;
constexpr uint32_t MaxApart = 2; // cells. GUESS: no more than 1 was ever seen
bool g_known = false;

uint32_t Apart(uint32_t a, uint32_t b) {
	a >>= FractionBits;
	b >>= FractionBits;
	return a > b ? a - b : b - a;
}
bool Put(uintptr_t path, Fixed place) noexcept {
	__try {
		auto* at = reinterpret_cast<uint32_t*>(path + PathShown);
		at[0] = place.x;
		at[1] = place.y;
		return true;
	} __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
}

void Initialize(const D2RL::PluginContext* context) {
	g_known = context && LayoutCheck::Verify(context, context->exeBase, Checks, "held-place", "the character is taken to stand where it is shown");
}
void Know(bool known) noexcept { g_known = known; }

Fixed Choose(bool aside, Fixed held, Fixed shown) noexcept {
	return aside && std::max(Apart(held.x, shown.x), Apart(held.y, shown.y)) <= MaxApart ? held : shown;
}

bool Read(uintptr_t path, Fixed& place) noexcept {
	Fixed shown, held;
	uint8_t aside = 0;
	if (!Peek(path + PathShown, shown)) return false;
	const bool kept = g_known && Peek(path + PathAside, aside) && aside && Peek(path + PathHeld, held);
	place = Choose(kept, held, shown);
	return true;
}

Stood Stand(uintptr_t unit) noexcept {
	Stood stood;
	uintptr_t path = 0;
	if (!Peek(unit + UnitPath, path) || !path || !Peek(path + PathShown, stood.shown) || !Read(path, stood.held)
		|| stood.held == stood.shown || !Put(path, stood.held)) return {};
	stood.path = path;
	return stood;
}

void Show(const Stood& stood) noexcept {
	Fixed now;
	// An order that moved the unit itself has the last word.
	if (stood.path && Peek(stood.path + PathShown, now) && now == stood.held) (void)Put(stood.path, stood.shown);
}
}
