#pragma once

#include <D2RLPlugin/api.h>

#include <cstdint>

// The box of text the player types in, for every menu: starts it, watches that the game goes on taking its letters and
// says what becomes of it. The rules are box_typing.h's, the game's side native_text_box.h's, and what is typed is
// echoed by text_field.h. UI thread. docs/keyboard-play.md#typing-in-a-box
namespace D2RAccess::TextEntry {
// Enter or A on the box the cursor is on.
void Begin(const D2RL::PluginContext* context, uint64_t now, uintptr_t box);
// Every update of an open menu. `box`: the one the cursor is on, or with a pad the one that has the game's focus; 0 for
// none. With a pad the game itself starts and ends the editing, and the keys type until Enter or Escape.
void Tick(const D2RL::PluginContext* context, uint64_t now, uintptr_t box, bool cursor);
// Enter or Escape pressed in the box, which ends the typing. True when Enter is to go on to the next control.
bool Leave(const D2RL::PluginContext* context);
// The keys are the box's.
bool Typing();
// The box the cursor types in; 0 when none is, or a pad's.
uintptr_t Box();
void Reset();
// A letter typed has not been answered.
bool Owes();
}
