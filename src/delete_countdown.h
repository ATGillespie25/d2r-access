#pragma once

#include <cstdint>
#include <string_view>

namespace D2RL {
struct PluginContext;
}

// The count of the delete-character modal while A is held on its Confirm. docs/delete-character-modal.md
namespace D2RAccess::DeleteCountdown {
inline constexpr std::string_view Panel = "DeleteCharacterModal";
inline constexpr std::string_view Confirm = "Confirm"; // its Yes, which the game counts the hold of
// From five, as the tester saw it (2026-10-22; unmeasured).
inline constexpr int DeleteHoldSeconds = 5;
// The number to say after A has been held `heldMs` on that modal, 0 once the count is over.
int HoldCountdown(uint64_t heldMs);
// The keyboard's menu says when its A is held on Confirm, as a pad's A held counts. UI thread.
void SetKeyHold(bool held);

// While the modal is the panel on top.
void Tick(const D2RL::PluginContext* context);
void Reset();
}
