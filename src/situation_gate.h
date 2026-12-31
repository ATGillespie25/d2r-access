#pragma once

#include "test_mode.h"

#include <D2RLPlugin/api.h>

#include <string_view>

// What stands before everything that changes the game for a test: the loader's console and items made from nothing.
namespace D2RAccess::SituationGate {
// Why nothing may be changed, or nullptr. Asked right before each change. The loader's own word on which mod runs is
// asked beside the runner's: with another one the characters would be the player's.
inline const char* Refusal(const D2RL::PluginContext* context) noexcept {
	const auto& asked = TestMode::Asked();
	if (!TestMode::On() || !asked) return "this is no test";
	if (!context || !context->activeMod || std::string_view(context->activeMod) != asked->mod) return "the loader runs another mod than the test's";
	return nullptr;
}
}
