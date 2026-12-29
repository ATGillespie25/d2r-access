#pragma once

#include <D2RLPlugin/api.h>

#include <optional>

// What the game itself says about whether the character is free to act. Read only: it asks and changes nothing.
// UI thread only.
namespace D2RAccess::NativeFree {
// False when the functions behind it are not this build's: then nothing is ever answered.
bool Initialize(const D2RL::PluginContext* context);

struct Answer {
	bool free = false;    // the game would give a hand back now, and swap the weapons: the three below, all of them false
	bool acting = false;  // by the character's mode
	bool useWaits = false; // a click's use waits for its walk to be over
	bool slotHeld = false; // the key of a skill slot of the game's own is down (INFERRED)
	bool refuses = false; // it would drop a command given now: acting, with a skill that lets none through
};
std::optional<Answer> Read() noexcept;
}
