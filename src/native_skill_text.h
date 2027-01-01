#pragma once

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <optional>
#include <string>

// A skill's description with the numbers of the player's current level, built by the game's own tooltip code. It needs
// no window: the builders read the player and the tables, and the skill bar's tooltip is built by them in play.
// docs/native-skill-text.md. UI thread only.
namespace D2RAccess::NativeSkillText {
enum class Form {
	Tree,       // the skill tree's for a skill that takes a point now: the next level, then the current one
	TreeLocked, // the tree's for one that takes none: the current level, and the character level the next point needs
	Bar,        // the skill bar's and the list's: the short sentence and the current level, no synergies
};
struct Level {
	int points = 0; // spent on it
	int total = 0;  // with what worn things and shrines add, which is what the numbers are for
};
bool Initialize(const D2RL::PluginContext* context);
bool Ready();
// Nothing when it can't be read. A skill that only an item's charges give counts as level 0.
std::optional<Level> LevelOf(int skill);
// Which of its two the skill tree would show now.
std::optional<Form> TreeForm(int skill);
// Raw as a tooltip's body, the bottom line first (tooltip_text.h reads it); empty when it can't be built.
std::string Build(int skill, Form form);
}
