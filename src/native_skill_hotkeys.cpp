#include "native_skill_hotkeys.h"
#include "async_log.h"
#include "ground_item_layout.h"
#include "layout_check.h"
#include "native_ground_items.h"
#include "native_hover.h"
#include "native_skill_bar.h"

#include <windows.h>
#include <intrin.h>
#include <array>
#include <atomic>
#include <mutex>

namespace D2RAccess::NativeSkillHotkeys {
namespace {
// D2R 3.3.93787 (code identical on 3.3.94995), bladestorm360's disassembly; docs/skill-hotkeys.md.
// Select(slot, defaultAttack) is where the skill handlers end; QuickCast(manager, player, slot, pressed)
// is the shared quick-cast path. Both return whether the game accepted the call.
constexpr uintptr_t Select = 0x118D50, QuickCast = 0x149550;
// Return addresses inside the keyboard dispatcher (0x11FF30) and the quick-cast key handler (0x122F30):
// the call into Select / QuickCast from a key, not from the game restoring a skill or a pad button.
constexpr uintptr_t KeyReturn = 0x120373, QuickReturn = 0x122F6A;
// Assign(icon, slot): READ in 3.4.95041 at the end of the list's own F1 to F8 (the icon's message handler
// 0x238C20), which only asks it for the icon the pointer is on. It takes the skill and the item that grants it
// from the icon, the hand from the list, and writes the slot at once. docs/skill-hotkeys.md#assigning
constexpr uintptr_t Assign = 0x237A10;
constexpr GroundItemLayout::Evidence AssignChecks[] = {
	{Assign, 184, 0xDD4C9E84F3F9D68AULL},
	{0x238910, 215, 0x660EDEC9458E21FDULL}, // the hand the open list is for
	{0x14A9F0, 25, 0x5AD6F9CFBFC4865CULL},  // the skills that go to the left hand whatever the list
	{0x1185C0, 472, 0xB136BB7A4E75C310ULL}, // the record's write and the word to the server
	{0x118B40, 190, 0x3851311ADA9BE6B3ULL}, // a slot emptied
};
constexpr GroundItemLayout::Evidence Checks[] = {
	{Select, 445, 0x52F48A8FE16A96BEULL},
	{QuickCast, 1913, 0x818AADA16F9AE2ECULL},
	{0x11FF30, 1126, 0x3A457989987915C0ULL}, // pins KeyReturn
	{0x122F30, 74, 0x23DC6980027C458CULL},   // pins QuickReturn and press/release
};
// What the key handler gives QuickCast: the controller manager (READ by bladestorm360: "the shared controller-manager
// path") and the local player's index (INFERRED: the game's key handlers pair the two so, native_swap.cpp).
constexpr uintptr_t ControllerManager = 0x144640, LocalIndex = 0x8B2D0;
constexpr GroundItemLayout::Evidence QuickChecks[] = {
	{ControllerManager, 123, 0x7C0E28C9AED12207ULL},
	{LocalIndex, 7, 0x512D0A09BEF62F41ULL},
};
constexpr uint32_t LocalPlayers = 8; // bound in native 0x9A480
// Entry bytes the inline hooks overwrite (checked by the loader before it patches).
constexpr uint8_t SelectPrefix[] = {0x40, 0x53, 0x55, 0x48, 0x83, 0xEC, 0x38, 0x48, 0x63, 0xD9, 0x0F, 0xB6, 0xEA, 0x83, 0xFB, 0x0F};
constexpr uint8_t QuickPrefix[] = {0x40, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x56, 0x41, 0x57, 0x48, 0x8D, 0xAC, 0x24, 0xC8, 0xFD, 0xFF, 0xFF};
constexpr size_t QueueSize = 16; // one per binding slot; distinct presses of one skill all survive
using SelectFn = bool(*)(int, bool);
using QuickFn = bool(*)(uintptr_t, uint32_t, int, bool);
using AssignFn = bool(*)(uintptr_t, int);
SelectFn g_select = nullptr;
QuickFn g_quick = nullptr;
AssignFn g_assign = nullptr;
uintptr_t g_base = 0;
const D2RL::PluginContext* g_context = nullptr;
QuickAim (*g_aim)(int) = nullptr;
void (*g_cast)(int) = nullptr;
int g_aimedSlot = -1; // the quick cast key whose target the game is holding
int g_withheldSlot = -1; // the quick cast key whose press the game was not told of
uint64_t g_withheldAt = 0;
constexpr uint64_t RepeatMs = 1000; // Policy: presses of one key no farther apart are the key held down
constexpr int Slots = 16; // Select compares its slot with 15 (SelectPrefix ends in that)
bool g_selectFaulted = false; // our own call faulted: the game's go on through the hook
std::atomic<bool> g_quickCallable{false}; // our own quick casts: QuickChecks passed, none faulted, none of the game's differed
std::atomic<bool> g_watchQuick{false};
struct QuickArguments { uintptr_t manager = 0; uint32_t player = LocalPlayers; };
std::mutex g_mutex;
std::array<Event, QueueSize> g_events;
size_t g_count = 0;

void Capture(int slot, bool quickCast) {
	const auto skill = NativeSkillBar::KeyboardSkill(slot);
	if (!skill) return;
	std::lock_guard lock(g_mutex);
	if (g_count < g_events.size()) g_events[g_count++] = {slot, *skill, quickCast};
}

bool ObserveSelect(int slot, bool defaultAttack) {
	const uintptr_t caller = reinterpret_cast<uintptr_t>(_ReturnAddress());
	const bool accepted = g_select(slot, defaultAttack);
	if (accepted && !defaultAttack && caller == g_base + KeyReturn) Capture(slot, false);
	return accepted;
}

QuickArguments Arguments() noexcept {
	__try {
		return {reinterpret_cast<uintptr_t(*)()>(g_base + ControllerManager)(), reinterpret_cast<uint32_t(*)()>(g_base + LocalIndex)()};
	} __except (EXCEPTION_EXECUTE_HANDLER) { return {}; }
}

// The game's own call shows whether ours are given the right things.
void Compare(uintptr_t manager, uint32_t player, int slot, bool pressed) {
	const auto ours = Arguments();
	const bool same = manager == ours.manager && player == ours.player;
	AsyncLog::InfoF(g_context, "[native-click] the game's own quick cast slot=%d pressed=%d: manager %s ours, player %u, ours %u", slot, pressed ? 1 : 0,
		manager == ours.manager ? "as" : "NOT", player, ours.player);
	if (same) return;
	g_quickCallable = false;
	AsyncLog::Error(g_context, "[native-click] our quick cast would be given the wrong things; it is off for this session.");
}

bool ObserveQuick(uintptr_t manager, uint32_t player, int slot, bool pressed) {
	const uintptr_t caller = reinterpret_cast<uintptr_t>(_ReturnAddress());
	if (g_quickCallable && g_watchQuick && caller == g_base + QuickReturn) Compare(manager, player, slot, pressed);
	// A press the game never heard of is not let go of either: the release puts a skill back.
	if (!pressed && slot == g_withheldSlot) { g_withheldSlot = -1; return false; }
	const uint64_t now = GetTickCount64();
	if (pressed && slot == g_withheldSlot && now - g_withheldAt < RepeatMs) { g_withheldAt = now; return false; }
	const auto skill = pressed && g_aim ? NativeSkillBar::KeyboardSkill(slot) : std::nullopt;
	const QuickAim aim = skill ? g_aim(*skill) : QuickAim::Leave;
	if (aim == QuickAim::Withhold) {
		g_withheldSlot = slot;
		g_withheldAt = now;
		AsyncLog::InfoF(g_context, "[skill-hotkey] quick cast slot=%d skill=%d kept from the game: nobody to aim at", slot, *skill);
		return false;
	}
	if (pressed && slot == g_withheldSlot) g_withheldSlot = -1;
	const bool aimed = aim == QuickAim::Aimed;
	if (aimed) g_aimedSlot = slot;
	const bool accepted = g_quick(manager, player, slot, pressed);
	if (accepted && skill && g_cast) g_cast(*skill);
	// The cast goes out on a later frame: the target stays until the key comes up.
	if (!pressed && slot == g_aimedSlot) {
		g_aimedSlot = -1;
		NativeHover::Release();
	}
	if (pressed) AsyncLog::InfoF(g_context, "[skill-hotkey] quick cast slot=%d skill=%d accepted=%d aimed=%d", slot, skill.value_or(-1),
		accepted ? 1 : 0, aimed ? 1 : 0);
	if (accepted && pressed && caller == g_base + QuickReturn) Capture(slot, true);
	return accepted;
}

bool CallSelect(int slot) noexcept {
	__try { return g_select(slot, false); }
	__except (EXCEPTION_EXECUTE_HANDLER) {
		g_selectFaulted = true;
		return false;
	}
}

bool CallAssign(uintptr_t icon, int slot, bool& faulted) noexcept {
	__try { return g_assign(icon, slot); }
	__except (EXCEPTION_EXECUTE_HANDLER) {
		faulted = true;
		return false;
	}
}
}

bool Initialize(const D2RL::PluginContext* context) {
	g_quickCallable = false;
	g_select = nullptr;
	g_quick = nullptr;
	g_assign = nullptr;
	g_base = 0;
	g_aimedSlot = g_withheldSlot = -1;
	g_selectFaulted = false;
	if (!context || !NativeSkillBar::Ready()) {
		if (context) AsyncLog::Info(context, "[skill-hotkey] Skill reading unavailable; keyboard skill announcements are off.");
		return false;
	}
	g_context = context;
	if (LayoutCheck::Verify(context, context->exeBase, AssignChecks, "skill-hotkey", "assigning a skill to a key is off"))
		g_assign = reinterpret_cast<AssignFn>(context->exeBase + Assign);
	if (!LayoutCheck::Verify(context, context->exeBase, Checks, "skill-hotkey", "keyboard skill announcements are off")) return false;
	g_base = context->exeBase;
	const bool select = context->InstallInlineHook(Select, SelectPrefix, sizeof(SelectPrefix), &ObserveSelect, &g_select) && g_select;
	const bool quick = context->InstallInlineHook(QuickCast, QuickPrefix, sizeof(QuickPrefix), &ObserveQuick, &g_quick) && g_quick;
	AsyncLog::InfoF(context, "[skill-hotkey] Observers installed: selection=%d quick-cast=%d.", select ? 1 : 0, quick ? 1 : 0);
	g_quickCallable = quick && LayoutCheck::Verify(context, context->exeBase, QuickChecks, "skill-hotkey", "the skill keys cannot use the game's quick cast");
	return select || quick;
}

void SetQuickAim(QuickAim (*aim)(int skill), void (*cast)(int skill)) {
	g_aim = aim;
	g_cast = cast;
}

bool CanSelect() { return g_select && !g_selectFaulted; }

bool SelectSlot(int slot) {
	if (!CanSelect() || slot < 0 || slot >= Slots) return false;
	const bool accepted = CallSelect(slot);
	if (g_selectFaulted) AsyncLog::Error(g_context, "[skill-hotkey] selecting a slot faulted; the skill keys are off for this session.");
	return accepted;
}

bool CanAssign() { return g_assign != nullptr; }

bool AssignSlot(uintptr_t icon, int slot) {
	if (!CanAssign() || !icon || slot < 0 || slot >= Slots) return false;
	bool faulted = false;
	const bool taken = CallAssign(icon, slot, faulted);
	if (faulted) {
		g_assign = nullptr;
		AsyncLog::Error(g_context, "[skill-hotkey] assigning a slot faulted; assigning is off for this session.");
	}
	return taken;
}

bool CanQuickCast() { return g_quick && g_quickCallable; }

namespace {
enum class Called { Refused, Accepted, Faulted };
Called CallQuick(const QuickArguments& with, int slot, bool pressed) noexcept {
	__try { return g_quick(with.manager, with.player, slot, pressed) ? Called::Accepted : Called::Refused; }
	__except (EXCEPTION_EXECUTE_HANDLER) { return Called::Faulted; }
}
}

std::optional<bool> PressSlot(int slot, bool pressed) {
	if (!CanQuickCast() || slot < 0 || slot >= Slots) return std::nullopt;
	uintptr_t player = 0, tables = 0;
	const auto with = Arguments();
	if (!NativeGroundItems::RuntimeRoots(player, tables) || !player || !with.manager || with.player >= LocalPlayers) return std::nullopt;
	const Called called = CallQuick(with, slot, pressed);
	if (called == Called::Faulted) {
		g_quickCallable = false;
		AsyncLog::Error(g_context, "[native-click] the game's quick cast faulted; it is off for this session.");
		return std::nullopt;
	}
	return called == Called::Accepted;
}

void WatchQuickCalls(bool on) { g_watchQuick = on; }

std::vector<Event> Take() {
	std::lock_guard lock(g_mutex);
	std::vector<Event> events(g_events.begin(), g_events.begin() + g_count);
	g_count = 0;
	return events;
}
}
