#pragma once

#include "menu_model.h"
#include "menu_part.h"

// The skill tree's part of the menu (skill_tree_lists.h), and what only the game can tell it. UI thread.
namespace D2RAccess::SkillTreePart {
extern const MenuPart::Part Tree;
// What the part is told of a control of the tree beyond what every control tells.
void Fill(const D2RL::PluginContext* context, MenuView::Control& control, const MenuModel::Entry& entry);
}
