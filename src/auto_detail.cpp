#include "auto_detail.h"

#include "async_log.h"
#include "screen_reader.h"
#include "speech_strings.h"

#include <D2RLPlugin/api.h>

#include <atomic>

namespace D2RAccess::AutoDetail {

namespace {

std::atomic<bool>          g_enabled { false };
std::atomic<bool>          g_tooltips { true };
std::atomic<bool>          g_toggled { false };         // a press waiting to be announced
std::atomic<bool>          g_tooltipsToggled { false };

}

bool Enabled() {
	return g_enabled.load();
}

bool ControlTooltips() {
	return g_tooltips.load();
}

void Tick(const D2RL::PluginContext* context) {
	if (g_toggled.exchange(false)) {
		const bool enabled = g_enabled.load();
		AsyncLog::InfoF(context, "[detail] auto %s", enabled ? "on" : "off");
		ScreenReader::Speak(enabled ? Strings::Current().autoDetailEnabled : Strings::Current().autoDetailDisabled, true);
	}
	if (g_tooltipsToggled.exchange(false)) {
		const bool tooltips = g_tooltips.load();
		AsyncLog::InfoF(context, "[detail] control tooltips %s", tooltips ? "on" : "off");
		ScreenReader::Speak(tooltips ? Strings::Current().controlTooltipsEnabled : Strings::Current().controlTooltipsDisabled, true);
	}
}


// For the keyboard's settings list (settings_list.h): the switch as it stands,
// and the same change the console command makes.
void SetEnabled(bool enabled) {
	if (g_enabled.exchange(enabled) != enabled) g_toggled.store(true);
}
void SetControlTooltips(bool enabled) {
	if (g_tooltips.exchange(enabled) != enabled) g_tooltipsToggled.store(true);
}
}
