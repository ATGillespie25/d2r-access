#include "skill_description.h"

#include "generated/skill_words.h"
#include "localization.h"
#include "ui_text.h"

#include <algorithm>

namespace D2RAccess::SkillWords {
std::optional<std::string> Of(int skill) {
	const auto at = std::ranges::lower_bound(Generated::SkillWords, skill, {}, [](const auto& row) { return static_cast<int>(row.skill); });
	if (at == Generated::SkillWords.end() || at->skill != skill) return std::nullopt;
	// The table's lines read from the top, unlike a drawn tooltip's; cleaning makes them one and drops colour codes.
	const auto text = UiText::Clean(Localization::Text(at->key));
	return text.empty() ? std::nullopt : std::optional(text);
}
}
