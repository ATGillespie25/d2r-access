#pragma once

#include <optional>

// Whether a living enemy is on screen: one that Tab would go to. What is only new waits until none is (news.h), and
// "No enemies" is said when none is (kill_notice.h). UI thread only.
namespace D2RAccess::EnemiesAbout {
// None when the world can't be read. The answer is a fifth of a second old at most.
std::optional<bool> Any();
void Reset() noexcept; // the next one is asked of the game
}
