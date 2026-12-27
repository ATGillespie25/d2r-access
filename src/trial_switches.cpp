#include "trial_switches.h"

#include "click_service.h"
#include "quick_cast_service.h"
#include "screen_reader.h"
#include "speech_strings.h"

namespace D2RAccess::TrialSwitches {
void SetQuick(bool on) {
	const bool taken = QuickCastService::SetEnabled(on);
	ScreenReader::Speak(!taken ? Strings::Current().actionsUnavailable : on ? "quick on" : "quick off", true);
}
void ToggleQuick() { SetQuick(!QuickCastService::Enabled()); }

void SetClick(bool on) {
	const bool taken = ClickService::SetEnabled(on);
	ScreenReader::Speak(!taken ? Strings::Current().actionsUnavailable : on ? "click on" : "click off", true);
}
void ToggleClick() { SetClick(!ClickService::Enabled()); }

void SetLockout(bool on) { ScreenReader::Speak(!ClickService::SetLockout(on) ? "click off" : on ? "lockout on" : "lockout off", true); }
void ToggleLockout() { SetLockout(!ClickService::Lockout()); }
}
