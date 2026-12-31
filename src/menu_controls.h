#pragma once

#include "menu_model.h"

#include <D2RLPlugin/api.h>

#include <cstdint>

// The two things a key begins on a control and a later update finishes: the step of
// a value, which the game may have made itself on the key, and the choice of a class,
// which the game takes a moment later (class_choice.h). Each is said when it is seen to have happened. UI thread.
// docs/keyboard-play.md
namespace D2RAccess::MenuControls {
// The left and right arrows on a slider or an option that steps change its
// value and leave the cursor where it is (the user, 2026-09-27). False for
// any other control.
bool Adjust(const D2RL::PluginContext* context, uint64_t now, const MenuModel::Entry& entry, bool up);
// The class whose figure was clicked, until Chosen has said what became of it.
void Choose(uintptr_t widget, uint64_t now);
// Every update; `at` is where the cursor is.
void Adjusted(const D2RL::PluginContext* context, uint64_t now, const MenuCursor::Place& at);
void Chosen(const D2RL::PluginContext* context, uint64_t now, const MenuCursor::Place& at);
// The menu was left: neither is waited for.
void Forget();
// A class clicked is not yet said to be chosen or refused.
bool Owes();
}
