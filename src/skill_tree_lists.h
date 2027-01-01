#pragma once

#include "menu_part.h"

#include <span>
#include <string>
#include <string_view>
#include <vector>

// The skill tree as a menu: a list for each of its tabs, the skills in the order they can be learned, and what a press
// on one comes to. Without the game; skill_tree_part.cpp reads what it needs of it. docs/menus.md
namespace D2RAccess::SkillTreeLists {
// What is known beyond the controls: the skill that last took a point in this game, -1 for none.
struct Facts { int lastSpent = -1; };

bool Owns(std::string_view panel);
MenuPart::Layout Read(MenuPart::Controls controls, const Facts& facts);
// "Holy Bolt, 0, Needs: level 6, Q"
std::string Line(const MenuPart::At& at);
std::string Where(const MenuPart::At& at);
// Whether it can take a point now, its tab open or not.
bool Takes(const MenuPart::At& at);
// Why U found nothing.
std::string Nothing(MenuPart::Controls controls, const MenuPart::List& list);
// The id of a skill's stop.
MenuOrder::Id StopOf(int skill);
// Why a press does nothing, or the question before one that spends a point. The game has the last word on who may take
// a point: its own button, off or on. Nothing here decides it.
MenuPart::Check Check(const MenuPart::At& at, const MenuPart::Press& press);
// What the next point gives, out of the lines of a skill's tooltip: the block headed `next`, or `first` for a skill not
// learned, up to the synergies, whose heading is `synergies` with %s for the skill's name. Empty when neither is there.
std::string Gain(const std::vector<std::string>& lines, std::string_view next, std::string_view first, std::string_view synergies);

// Ctrl+S `skill-spend-ask`, on: a point is spent by the second press. Any thread.
bool Ask();
void SetAsk(bool on);
}
