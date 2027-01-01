#pragma once

#include "test_command.h"

#include <D2RLPlugin/api.h>

#include <optional>
#include <string>

// Items made and removed for a test by the SDK, for test mode alone. It is called on the game's own thread, which only
// whoever runs the game has. UI thread only. docs/background/set-ups.md#set-ups-by-the-loader
namespace D2RAccess::SituationItems {
// Why it can't be asked for now, or nullptr: then Take has an answer in a later update. One at a time.
const char* Ask(const D2RL::PluginContext* context, const TestCommand::Item& item);
// The same, to remove everything in the bag, what sits in sockets with it. Nothing worn, stashed or in the belt.
const char* AskEmpty(const D2RL::PluginContext* context);
struct Outcome {
	bool made = false;
	std::string text; // the item as the loader gave it, or its reason
};
// Once there is one. Another game begun meanwhile is one too, for the loader drops what waits for the old one.
std::optional<Outcome> Take();
// What still runs on the game's thread finds its request gone.
void Forget();
}
