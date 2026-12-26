#pragma once

#include <D2RLPlugin/api.h>

#include <string>

// The hints of the character screens, spoken once per visit: what the list's buttons do, when the
// player rests on a character or the list is empty, and that a name can be made up. UI thread.
namespace D2RAccess::FrontEndHints {
// Called every tick: speaks the character-select hint when due, only while the list is
// in front (a tester, 2026-10-17: it was heard in the lobby and in the game). Each
// character row arms it as it is read; an empty list, once as it opens. With
// characters it points to right stick up, where a row keeps the controls.
void Tick(const D2RL::PluginContext* context);
// A character's row was read: its hint falls due from now.
void CharacterRead();
// Play, create and delete, in the tester's order (2026-10-14: nothing said what X and
// Start do; 2026-10-16: A first); with no character saved, only how to make one.
std::string SelectControls(bool none);
// The name box on the create screen gets its hint the first time it has focus.
void NameFieldHint(const D2RL::PluginContext* context, const char* panel);
// See focus_tracker.h.
void Cancel();
bool Enabled();
void SetEnabled(bool enabled);
}
