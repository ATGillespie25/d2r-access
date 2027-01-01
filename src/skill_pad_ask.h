#pragma once

#include <D2RLPlugin/api.h>

// The controller's A on a skill that can take a point asks first, as Enter does on the keyboard: the same check, words
// and question (skill_tree_lists.h, menu_layer.h). The first press is kept from the game (pad_ask_gate.h); the second
// reaches it, and the game spends the point as it does for any pad. UI thread, every update, after the keyboard's menu.
namespace D2RAccess::SkillPadAsk {
void Tick(const D2RL::PluginContext* context);
}
