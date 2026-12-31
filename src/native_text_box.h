#pragma once

#include <D2RLPlugin/api.h>

#include <cstddef>
#include <cstdint>
#include <optional>

// A box of text as the game types in it with the keyboard. Out of controller mode a box takes letters only while it has
// the game's own focus, which the cursor standing on it does not give; a mouse click gives it by selecting the box, and
// so does this, with no click and no pointer moved. docs/multiplayer.md#how-a-box-takes-the-keyboard. UI thread
namespace D2RAccess::NativeTextBox {
bool Initialize(const D2RL::PluginContext* context);
bool Available();

// Selects the box as the game's own click on it does. Whether it then takes keys is TakesKeys's to say.
bool TakeFocus(uintptr_t box);
// Whether typed letters go into the box now, by the game's own test; nothing when that cannot be asked.
std::optional<bool> TakesKeys(uintptr_t box);

// The same without looking whether it is a box still, for the thread that reads the keys. Any thread.
bool HasKeys(uintptr_t box) noexcept;

// Before which character the next one goes in, counted from 0; nothing when that cannot be read.
std::optional<size_t> CaretOf(uintptr_t box);

bool Masked(uintptr_t box); // a password's
// How many characters a password box holds, and a mark that differs when they do. What they are never leaves here.
struct Secret {
	int characters = 0;
	size_t mark = 0;
	bool operator==(const Secret&) const = default;
};
std::optional<Secret> SecretOf(uintptr_t box);
}
