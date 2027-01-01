#pragma once

#include "key_bindings.h"
#include "missed_press.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <vector>

// Looks at the keyboard itself for the keys of KeyBindings::Rows, as they are bound now, and finds the presses the loader
// did not report (missed_press.h). Before a game starts that is every press, of which the settings list's are found.
// UI thread only, unless said. docs/keyboard-keys.md#a-press-the-loader-swallows
namespace D2RAccess::KeyWatch {
struct Now {
	uint64_t ms = 0;
	bool plays = false;    // KeyBindings::Plays
	bool noGame = false;   // no game has begun and the window is in front: the loader reports no key
	bool settings = false; // the settings list is open
	int revision = 0;      // Play::Lifecycle's: another one is another level or game
	bool describing = false; // the describe key's press is not over (Play::Requests::Describing)
};
struct Press {
	const KeyBindings::Row* row = nullptr;
	uint32_t key = 0;
	D2RL::Input::Modifier modifier = D2RL::Input::Modifier::None;
	MissedPress::Found found = MissedPress::Found::None; // Missed, or Unplayed
	bool describing = false; // the describe key was down as it went down
};

// Every update. What is found is logged, one that went down out of play excepted. Of the settings list's keys only what
// the loader did not report before a game starts is found, as Missed.
std::vector<Press> Look(const D2RL::PluginContext* context, const Now& now);
// The loader reported a press of `key` that counts. Any thread.
void Reported(uint32_t key);
// Whether a key the describe command is bound to is down now; the bindings as Look last read them. Any thread.
bool DescribeKeyDown();
void Reset();
}
