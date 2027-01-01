#pragma once

#include <D2RLPlugin/api.h>

#include <cstdint>

// What the game itself says of using an object, a chest, a bed, a door: whether it takes the use from where the character
// stands, and whether the thing is locked. UI thread only. Changes nothing.
namespace D2RAccess::NativeObjectUse {
// The two tests a click on an object makes, and the host after it: its reach, and a line to the object that no door and no
// missile barrier crosses. Unknown: they can't be asked, and ObjectReach stands alone.
enum class Answer : uint8_t { Unknown, Takes, TooFar, Barred };

// On a mismatch of the fingerprints every answer is Unknown, and the log says so.
void Initialize(const D2RL::PluginContext* context);
Answer Ask(uint32_t object) noexcept;
// A lock that wants a key. Gone once the object is open.
bool Locked(uint32_t object) noexcept;
// One line in the log with all that decides a use: where both stand, the object's size, kind, state and lock, and both tests.
// `when`: "sent", "refused" or "not sent".
void Note(const char* when, uint32_t object) noexcept;
}
