#include "native_skill_hand.h"

#include "async_log.h"
#include "layout_check.h"

#include <windows.h>

namespace D2RAccess::NativeSkillHand {
namespace {
// D2R 3.3.93787, READ in the image and not yet measured in the game; the
// working files are in the workspace, re/actions/widgets (notes.txt, D).
//
// The HUD's skill buttons (SkillSelectButtonWidget, OnClick 0x2389F0) write
// their side to the UI registry under one key and open UI state 3, the panel
// SkillSelect: 1 for LeftSkillButton, 2 for RightSkillButton. The handler of
// the game's key S (key action 13, 0x119F30) writes 2 and toggles the state.
// 0x238240 takes no argument and gives the side back: it looks the key up in
// the registry (0x8461C0) and reads the value, 0 when the key was never set.
constexpr uintptr_t ChosenSide = 0x238240;
struct Evidence { uintptr_t rva; size_t size; uint64_t hash; };
constexpr Evidence Checks[] = {
	{ChosenSide, 143, 0xB7370C1DF57D057CULL},
	{0x8461C0, 47, 0xE8EABDA7EA343C5BULL},   // the UI registry
	{0x0BFDC0, 35, 0x6C5786B0EFE2D0F7ULL},   // asked only of a node without a value
	{0x2389F0, 546, 0xB9B54A9E9333B2D6ULL},  // a skill button's click
	{0x119F30, 54, 0x4DE9613B2F95CC5CULL},   // the game's key for the right hand's list
};
// The game's key S ends in Toggle(3, 0), READ in 3.4.95041: UI state 3 is the list, and IsOpen(3) tells of it.
constexpr uintptr_t Toggle = 0xCDE00, IsOpen = 0xCE500;
constexpr int ListState = 3;
constexpr Evidence ShutChecks[] = {
	{Toggle, 1610, 0x75D8098CAD6E1954ULL},
	{IsOpen, 15, 0xA95E59F530B41744ULL},
};
constexpr uint32_t Left = 1, Right = 2;
uintptr_t g_base = 0;
uintptr_t g_shutBase = 0; // the image base once ShutChecks matched

Hand Call() noexcept {
	__try {
		const uint32_t side = reinterpret_cast<uint32_t(*)()>(g_base + ChosenSide)();
		return side == Left ? Hand::Left : side == Right ? Hand::Right : Hand::None;
	} __except (EXCEPTION_EXECUTE_HANDLER) { return Hand::None; }
}

bool CallShut() noexcept {
	__try {
		if (!reinterpret_cast<uint8_t(*)(int)>(g_shutBase + IsOpen)(ListState)) return false;
		reinterpret_cast<bool(*)(int, bool)>(g_shutBase + Toggle)(ListState, false);
		return true;
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		g_shutBase = 0;
		return false;
	}
}
}

bool Initialize(const D2RL::PluginContext* context) {
	g_base = g_shutBase = 0;
	if (context && LayoutCheck::Verify(context, context->exeBase, ShutChecks, "skill-hand", "Escape in the list of skills is the game's"))
		g_shutBase = context->exeBase;
	if (!context || !LayoutCheck::Verify(context, context->exeBase, Checks, "skill-hand", "the hand of the list of skills is not said")) return false;
	g_base = context->exeBase;
	AsyncLog::Info(context, "[skill-hand] Verified.");
	return true;
}

bool Available() { return g_base != 0; }

bool CanShut() { return g_shutBase != 0; }

bool Shut() { return CanShut() && CallShut(); }

Hand Chosen() { return Available() ? Call() : Hand::None; }
}
