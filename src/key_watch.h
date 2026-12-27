#pragma once

#include "key_bindings.h"
#include "missed_press.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <vector>

// Looks at the keyboard itself for the keys of KeyBindings::Rows, as they are bound now, and finds the presses the loader
// did not report (missed_press.h). UI thread only, unless said. docs/keyboard-keys.md#a-press-the-loader-swallows
namespace D2RAccess::KeyWatch {
struct Now {
	uint64_t ms = 0;
	bool plays = false; // KeyBindings::Plays
	int revision = 0;   // Play::Lifecycle's: another one is another level or game
};
struct Press {
	const KeyBindings::Row* row = nullptr;
	uint32_t key = 0;
	D2RL::Input::Modifier modifier = D2RL::Input::Modifier::None;
	MissedPress::Found found = MissedPress::Found::None; // Missed, or Unplayed
};

// Every update. What is found is logged, one that went down out of play excepted.
std::vector<Press> Look(const D2RL::PluginContext* context, const Now& now);
// The loader reported a press of `key` that counts. Any thread.
void Reported(uint32_t key);
void Reset();
}
