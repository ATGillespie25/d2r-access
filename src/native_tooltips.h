#pragma once

#include <D2RLPlugin/api.h>
#include <cstdint>
#include <string>
#include <vector>

namespace D2RAccess::NativeTooltips {
struct Snapshot {
	std::string body, footer;
	uintptr_t panel = 0, widget = 0;
	uint64_t selection = UINT64_MAX;
	uint64_t seenAt = 0;
	// The records drawn after it in the same frame: the equipped item a held
	// compare button shows ("Currently Equipped"), and button images. Raw, as
	// copied; the reader decides what is text.
	std::vector<std::string> extras;
};
bool Initialize(const D2RL::PluginContext* context);
// Whether tooltips are read at all.
bool Available();
// UI thread: choose the live tooltip panel, or zero to suspend capture.
void Track(uintptr_t panel);
void Reset();
Snapshot Latest(uint64_t now);
// The longest time so far between two draws captured at one place, to judge how long a capture stays good.
// Gaps of a second or more are a tooltip gone and back, and are left out.
uint64_t LongestGapMs();
// The keyboard's cursor has moved and the pointer with it: what the game draws
// until `until` may still be the tooltip of what the pointer was on before, and
// is not taken for the new place's. What was captured is dropped.
void Discard(uint64_t until);
// For a click of ours on something else that the pointer does not come back from: it is off the cursor's place until it
// is put on one again. The bar of menus was read as the place's own, "Inventory (I) (B). socketed" (2026-12-30).
inline constexpr uint64_t UntilLanding = UINT64_MAX;
bool Elsewhere();
// In test mode: how often the game has begun to draw a tooltip with another text, those that Discard leaves out among them.
// How long our own wait is after the game has answered is measured by it (answer_log.h).
unsigned Drawn();
// Render hook delegates here; this only copies text, never speaks or changes it.
void Capture(uintptr_t tooltip) noexcept;
}
