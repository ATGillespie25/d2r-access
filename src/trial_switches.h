#pragma once

// The switches of the trials of the game's own code, off at every start: Ctrl+Q, Ctrl+G and Alt+G, or `access-actions`
// with `quick`, `click` or `lockout` and `on` or `off`. Each says the console's words back. docs/native-click-trial.md
namespace D2RAccess::TrialSwitches {
// Any thread. The skill keys by the game's own quick cast (QuickCastService). Says what came of it.
void SetQuick(bool on);
void ToggleQuick();
// F by the game's own click (ClickService). Either way the lockout is on again.
void SetClick(bool on);
void ToggleClick();
// Our wait before a second way out, for the clicks of F. Does nothing with the click off, and says so.
void SetLockout(bool on);
void ToggleLockout();
}
