#pragma once

#include <optional>
#include <string>

// What a skill does, in words, by its id: the game's own description with the numbers of the player's level
// (native_skill_text.h). Where that can't be built, or the player has no level in it, the game's plain sentence without
// numbers. UI thread only.
namespace D2RAccess::SkillWords {
// Nothing for a skill the game has no words for, or whose string cannot be read.
std::optional<std::string> Of(int skill);
}
