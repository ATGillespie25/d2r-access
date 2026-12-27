#include "trial_switches.h"

#include "quick_cast_service.h"
#include "screen_reader.h"
#include "speech_strings.h"

namespace D2RAccess::TrialSwitches {
void SetQuick(bool on) {
	const bool taken = QuickCastService::SetEnabled(on);
	ScreenReader::Speak(!taken ? Strings::Current().actionsUnavailable : on ? "quick on" : "quick off", true);
}
void ToggleQuick() { SetQuick(!QuickCastService::Enabled()); }
}
