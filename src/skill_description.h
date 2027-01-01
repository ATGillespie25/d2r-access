#pragma once

#include <optional>
#include <string>

// What a skill does, in words, by its id. Callers know nothing of where the words come from, so that a fuller source can
// take this one's place. Now: the game's own plain sentence in its language, with no level and no numbers, which are read
// in the skill tree. UI thread only.
namespace D2RAccess::SkillWords {
// Nothing for a skill the game has no sentence for, or whose string cannot be read.
std::optional<std::string> Of(int skill);
}
