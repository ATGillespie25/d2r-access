#pragma once

#include <D2RLPlugin/input.h>

namespace D2RAccess {
// A key the mod asks the loader for. The id is what the loader saves the player's own choice
// under, so it never changes while the action means the same; the label is what Options shows.
struct KeyDefault {
	const char* id;
	const char* label;
	D2RL::Input::Key key;
	D2RL::Input::Modifier modifier;
};

inline D2RL::Input::ActionRegistration Registration(const KeyDefault& key, D2RL::Input::ActionCallback callback, void* data = nullptr) {
	return {.structSize = D2RL::Input::ActionRegistrationSize, .logicalId = key.id, .displayName = key.label,
		.category = "Accessibility", .defaultPrimary = {key.key, key.modifier}, .callback = callback, .userData = data};
}
}
