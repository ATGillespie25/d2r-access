#include "skill_description.h"

#include "generated/skill_tree.h"
#include "generated/skill_words.h"
#include "localization.h"
#include "native_skill_bar.h"
#include "native_skill_text.h"
#include "progression_text.h"
#include "ui_text.h"

#include <algorithm>

namespace D2RAccess::SkillWords {
namespace {
bool InTree(int skill) {
	return std::ranges::any_of(Generated::SkillTree, [&](const auto& entry) { return entry.skill == skill; });
}

// The tree's text for what the trees hold, else the bar's: the tree's builders are for class skills.
std::optional<std::string> WithNumbers(int skill) {
	using NativeSkillText::Form;
	// At level 0 the numbers would be another level's than the player's.
	if (const auto level = NativeSkillText::LevelOf(skill); !level || level->total <= 0) return std::nullopt;
	auto lines = ProgressionText::SkillLines(NativeSkillText::Build(skill, InTree(skill) ? Form::TreeLocked : Form::Bar));
	// The caller says the name.
	if (!lines.empty() && lines.front() == NativeSkillBar::SkillName(skill)) lines.erase(lines.begin());
	return lines.empty() ? std::nullopt : std::optional(ProgressionText::JoinLines(lines));
}

std::optional<std::string> Sentence(int skill) {
	const auto at = std::ranges::lower_bound(Generated::SkillWords, skill, {}, [](const auto& row) { return static_cast<int>(row.skill); });
	if (at == Generated::SkillWords.end() || at->skill != skill) return std::nullopt;
	// The table's lines read from the top, unlike a drawn tooltip's; cleaning makes them one and drops colour codes.
	const auto text = UiText::Clean(Localization::Text(at->key));
	return text.empty() ? std::nullopt : std::optional(text);
}
}

std::optional<std::string> Of(int skill) {
	if (auto full = WithNumbers(skill)) return full;
	return Sentence(skill);
}
}
