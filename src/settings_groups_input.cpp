#include "settings_groups.h"

#include "settings_rows.h"
#include "speech_strings.h"
#include "native_pad_approach.h"
#include "pad_filter.h"
#include "pad_typing.h"

#include <string>

// Which news may cut in on other speech, and the controller.
namespace D2RAccess::SettingsMenu {
// Which news may cut in on other speech, kind by kind (a tester and the user, 2026-10-19).
SettingsList::Group SpeechPriorityGroup() {
	using K = SpeechPriority::Kind;
	return {GroupName(SettingsGroup::SpeechPriority), {
		Priority("priority-status-begins", K::StatusBegins),
		Priority("priority-status-ends", K::StatusEnds),
		Priority("priority-life-alerts", K::LifeAlerts),
		Priority("priority-boss-life", K::BossLife),
		Priority("priority-enemy-names", K::EnemyNames),
		Priority("priority-game-messages", K::GameNotices),
		Priority("priority-quest-updates", K::QuestAlerts),
		Priority("priority-places", K::Places),
		Priority("priority-ground-items", K::NearbyItems),
		Priority("priority-tutorial", K::Tutorial),
		Priority("priority-arrivals", K::Arrivals),
		Priority("priority-durability", K::Durability),
	}};
}

SettingsList::Group ControllerGroup() {
	using T = Strings::Table;
	const auto phrase = [](const char* T::* on, const char* T::* off) {
		return [on, off](bool state) { return std::string(Strings::Current().*(state ? on : off)); };
	};
	return {GroupName(SettingsGroup::Controller), {
		{PadFilter::KeepBack, PadFilter::SetKeepBack, phrase(&T::backToModOn, &T::backToModOff), false, "pad-back-to-mod"},
		{PadTyping::Enabled, PadTyping::SetEnabled, phrase(&T::padTypingOn, &T::padTypingOff), false, "pad-typing"},
		{PadTyping::Qwerty, PadTyping::SetQwerty, phrase(&T::padQwertyOn, &T::padQwertyOff), false, "pad-typing-qwerty"},
		{NativePadApproach::Enabled, NativePadApproach::SetEnabled, phrase(&T::padApproachOn, &T::padApproachOff), false, "pad-approach"},
	}};
}
}
