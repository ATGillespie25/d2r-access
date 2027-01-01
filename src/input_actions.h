#pragma once

#include "binding_store.h"

#include <D2RLPlugin/api.h>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// Every action the plugin gives the loader's Controls menu, registered here so a key the player
// changes there and does not Apply can be pointed out (docs/keyboard-keys.md#changing-a-key).
namespace D2RAccess::InputActions {

D2RL::Input::Result Register(const D2RL::InputService* input, const D2RL::PluginContext* context,
	const D2RL::Input::ActionRegistration* action, D2RL::Input::ActionHandle* handle);
D2RL::Input::Result Unregister(const D2RL::InputService* input, const D2RL::PluginContext* context, D2RL::Input::ActionHandle handle);

// Asked as the loader, or Fire, reports a press, before the action has it: true keeps the press from the action and from
// the game. `first`: not the repeat of a key that is held. Any thread.
using PressHook = bool (*)(std::string_view id, bool first) noexcept;
void SetPressHook(PressHook hook);
// For an action being called with a press: whether the loader has told of the key's coming up since the press before. It
// repeats a key that is held, and its event doesn't say so.
bool Repeats();

// Watches the bindings while Options is open: the first change says to press Apply, and closing
// Options with a change the loader did not save says it will be lost.
void Tick(const D2RL::PluginContext* context, uint64_t now);

// Every action registered here with the keys it has now. Asks the loader for each, so not every update.
std::vector<BindingStore::Action> Current(const D2RL::PluginContext* context);

// For test mode, by the id an action was registered with: calls what the loader would call as `key` goes down or comes
// up. Whether the action kept the key from the game; nothing for an id that is not registered. UI thread.
std::optional<bool> Fire(const D2RL::PluginContext* context, std::string_view id, D2RL::Input::Binding key, bool pressed);

// The key an action has now, to be spoken, by the id it was registered with: "Q", "Shift F5". "" when it
// has none.
std::string SpokenKey(const D2RL::PluginContext* context, std::string_view id);

}
