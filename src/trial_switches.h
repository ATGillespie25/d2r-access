#pragma once

// The switches of the trials of the game's own code, off at every start: Ctrl+Q and `access-actions quick on|off`.
// Both say the console's words back. docs/native-click-trial.md
namespace D2RAccess::TrialSwitches {
// Any thread. The skill keys by the game's own quick cast (QuickCastService). Says what came of it.
void SetQuick(bool on);
void ToggleQuick();
}
