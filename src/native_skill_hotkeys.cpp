#include "native_skill_hotkeys.h"
#include "async_log.h"
#include "ground_item_layout.h"
#include "layout_check.h"
#include "native_ground_items.h"
#include "native_hover.h"
#include "native_memory.h"
#include "native_skill_bar.h"

#include <windows.h>
#include <intrin.h>
#include <array>
#include <mutex>
#include <optional>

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
// READ in 3.4.95041. SlotIsLeft(slot) gives the byte at +8 of the slot's record, the hand Select always puts it into.
// HoldSkill(skill, left, item) sends the same message 0x3C and changes the hand at once; the quick cast calls it at
// 0x14A1FD when a hand's old skill stands in no slot. docs/skill-hotkeys.md#the-hand-gets-its-skill-back
constexpr uintptr_t SlotIsLeft = 0x117DE0, HoldSkill = 0x117B10;
constexpr GroundItemLayout::Evidence HandChecks[] = {
	{SlotIsLeft, 94, 0x95CC2CD6EF2A233AULL},
	{HoldSkill, 177, 0x5427FF18495E8272ULL},
	{0x1187A0, 111, 0xC42FB769648FD22AULL}, // whether the character has the skill and may use it
	{0x33DCD0, 102, 0x77FB9EA4A7A46A49ULL}, // the walk along the character's skills, by id and item: the offsets below
};
constexpr size_t UnitSkills = 0x100, SkillsFirst = 0, SkillNext = 8, SkillItem = 0x4C;
constexpr int32_t NoItem = -1;   // the item of a skill that is the character's own
constexpr int MostSkills = 1024; // Policy: a longer list is a misreading
constexpr GroundItemLayout::Evidence Checks[] = {
	{Select, 445, 0x52F48A8FE16A96BEULL},
	{QuickCast, 1913, 0x818AADA16F9AE2ECULL},
	{0x11FF30, 1126, 0x3A457989987915C0ULL}, // pins KeyReturn
	{0x122F30, 74, 0x23DC6980027C458CULL},   // pins QuickReturn and press/release
};
// Entry bytes the inline hooks overwrite (checked by the loader before it patches).
constexpr uint8_t SelectPrefix[] = {0x40, 0x53, 0x55, 0x48, 0x83, 0xEC, 0x38, 0x48, 0x63, 0xD9, 0x0F, 0xB6, 0xEA, 0x83, 0xFB, 0x0F};
constexpr uint8_t QuickPrefix[] = {0x40, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x56, 0x41, 0x57, 0x48, 0x8D, 0xAC, 0x24, 0xC8, 0xFD, 0xFF, 0xFF};
constexpr size_t QueueSize = 16; // one per binding slot; distinct presses of one skill all survive
using SelectFn = bool(*)(int, bool);
using QuickFn = bool(*)(uintptr_t, uint32_t, int, bool);
using AssignFn = bool(*)(uintptr_t, int);
using SlotIsLeftFn = bool(*)(int);
using HoldFn = bool(*)(int, bool, int);
SelectFn g_select = nullptr;
QuickFn g_quick = nullptr;
AssignFn g_assign = nullptr;
SlotIsLeftFn g_slotIsLeft = nullptr;
HoldFn g_hold = nullptr;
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
std::mutex g_mutex;
std::array<Event, QueueSize> g_events;
size_t g_count = 0;

// The hooks' own work. What it throws must not reach the game, which called them.
template <class Work> bool Guarded(const char* what, Work&& work) noexcept {
	try {
		work();
		return true;
	} catch (...) {
		AsyncLog::ErrorF(g_context, "[skill-hotkey] %s failed", what);
		return false;
	}
}

void Capture(int slot, bool quickCast) noexcept {
	(void)Guarded("noting a skill key", [&] {
		const auto skill = NativeSkillBar::KeyboardSkill(slot);
		if (!skill) return;
		std::lock_guard lock(g_mutex);
		if (g_count < g_events.size()) g_events[g_count++] = {slot, *skill, quickCast};
	});
}

bool ObserveSelect(int slot, bool defaultAttack) {
	const uintptr_t caller = reinterpret_cast<uintptr_t>(_ReturnAddress());
	const bool accepted = g_select(slot, defaultAttack);
	if (accepted && !defaultAttack && caller == g_base + KeyReturn) Capture(slot, false);
	return accepted;
}

bool ObserveQuick(uintptr_t manager, uint32_t player, int slot, bool pressed) {
	const uintptr_t caller = reinterpret_cast<uintptr_t>(_ReturnAddress());
	// A press the game never heard of is not let go of either: the release puts a skill back.
	if (!pressed && slot == g_withheldSlot) { g_withheldSlot = -1; return false; }
	const uint64_t now = GetTickCount64();
	if (pressed && slot == g_withheldSlot && now - g_withheldAt < RepeatMs) { g_withheldAt = now; return false; }
	std::optional<int> skill;
	QuickAim aim = QuickAim::Leave;
	const bool chosen = Guarded("aiming a quick cast", [&] {
		if (pressed && g_aim) skill = NativeSkillBar::KeyboardSkill(slot);
		if (skill) aim = g_aim(*skill);
	});
	// An unfinished aim leaves the cast to the game, with nobody held for it.
	if (!chosen) NativeHover::Release();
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
	if (accepted && skill && g_cast) (void)Guarded("a quick cast at a corpse", [&] { g_cast(*skill); });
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

bool CallSlotIsLeft(int slot, bool& faulted) noexcept {
	__try { return g_slotIsLeft(slot); }
	__except (EXCEPTION_EXECUTE_HANDLER) {
		faulted = true;
		return false;
	}
}

bool CallHold(int skill, bool left, int item, bool& faulted) noexcept {
	__try { return g_hold(skill, left, item); }
	__except (EXCEPTION_EXECUTE_HANDLER) {
		faulted = true;
		return false;
	}
}

// The item that grants the character `skill`, NoItem for one of their own, which goes first; none when they have no such skill.
std::optional<int32_t> ItemOf(int skill) {
	using NativeMemory::Peek;
	const NativeMemory::ReadScope scope;
	uintptr_t player = 0, tables = 0, skills = 0, node = 0;
	if (!NativeGroundItems::RuntimeRoots(player, tables) || !player || !Peek(player + UnitSkills, skills) || !skills
		|| !Peek(skills + SkillsFirst, node)) return std::nullopt;
	std::optional<int32_t> found;
	for (int count = 0; node && count < MostSkills; ++count) {
		uintptr_t record = 0;
		int16_t id = -1;
		int32_t item = NoItem;
		if (!Peek(node, record) || !record || !Peek(record, id) || !Peek(node + SkillItem, item)) return std::nullopt;
		if (id == skill && (!found || item == NoItem)) found = item;
		if (!Peek(node + SkillNext, node)) return std::nullopt;
	}
	return found;
}

void HandsOff() {
	g_slotIsLeft = nullptr;
	g_hold = nullptr;
	AsyncLog::Error(g_context, "[skill-hotkey] a call about a hand's skill faulted; hands are not given back for this session.");
}
}

bool Initialize(const D2RL::PluginContext* context) {
	g_select = nullptr;
	g_quick = nullptr;
	g_assign = nullptr;
	g_slotIsLeft = nullptr;
	g_hold = nullptr;
	g_base = 0;
	g_aimedSlot = g_withheldSlot = -1;
	g_selectFaulted = false;
	if (!context || !NativeSkillBar::Ready()) {
		if (context) AsyncLog::Info(context, "[skill-hotkey] Skill reading unavailable; keyboard skill announcements are off.");
		return false;
	}
	g_context = context;
	if (LayoutCheck::Verify(context, context->exeBase, AssignChecks, "skill-assign", "assigning a skill to a key is off"))
		g_assign = reinterpret_cast<AssignFn>(context->exeBase + Assign);
	if (LayoutCheck::Verify(context, context->exeBase, HandChecks, "skill-return", "a hand is not given back what it held before a skill key")) {
		g_slotIsLeft = reinterpret_cast<SlotIsLeftFn>(context->exeBase + SlotIsLeft);
		g_hold = reinterpret_cast<HoldFn>(context->exeBase + HoldSkill);
	}
	if (!LayoutCheck::Verify(context, context->exeBase, Checks, "skill-hotkey", "keyboard skill announcements are off")) return false;
	g_base = context->exeBase;
	const bool select = context->InstallInlineHook(Select, SelectPrefix, sizeof(SelectPrefix), &ObserveSelect, &g_select) && g_select;
	const bool quick = context->InstallInlineHook(QuickCast, QuickPrefix, sizeof(QuickPrefix), &ObserveQuick, &g_quick) && g_quick;
	if (!select) FeatureReport::Note("skill-hotkey");
	AsyncLog::InfoF(context, "[skill-hotkey] Observers installed: selection=%d quick-cast=%d.", select ? 1 : 0, quick ? 1 : 0);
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

std::optional<NativeActions::Hand> SlotHand(int slot) {
	if (!g_slotIsLeft || slot < 0 || slot >= Slots) return std::nullopt;
	bool faulted = false;
	const bool left = CallSlotIsLeft(slot, faulted);
	if (faulted) {
		HandsOff();
		return std::nullopt;
	}
	return left ? NativeActions::Hand::Left : NativeActions::Hand::Right;
}

bool CanHold() { return g_hold != nullptr; }

bool Hold(NativeActions::Hand hand, int skill) {
	if (!CanHold()) return false;
	const auto item = ItemOf(skill);
	if (!item) return false;
	bool faulted = false;
	const bool taken = CallHold(skill, hand == NativeActions::Hand::Left, *item, faulted);
	if (faulted) HandsOff();
	return taken;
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

std::vector<Event> Take() {
	std::lock_guard lock(g_mutex);
	std::vector<Event> events(g_events.begin(), g_events.begin() + g_count);
	g_count = 0;
	return events;
}
}
