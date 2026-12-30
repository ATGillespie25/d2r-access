#include "settings_groups.h"

#include "settings_rows.h"
#include "speech_strings.h"
#include "native_pad_approach.h"
#include "pad_filter.h"
#include "pad_typing.h"

#include <string>

// What is said unasked, and the controller.
namespace D2RAccess::SettingsMenu {
// The keys are not those of the levels before 2026-12-30, whose 0 was "waits its turn" and not off.
SettingsList::Group NewsGroup() {
	using News::Topic;
	return {GroupName(SettingsGroup::News), {
		NewsTopic("news-status-begins", Topic::StatusBegins),
		NewsTopic("news-status-ends", Topic::StatusEnds),
		NewsTopic("news-life-alerts", Topic::LifeAlerts),
		NewsTopic("news-boss-life", Topic::BossLife),
		NewsTopic("news-enemy-names", Topic::EnemyNames),
		NewsTopic("news-game-messages", Topic::GameNotices),
		NewsTopic("news-quest-updates", Topic::QuestAlerts),
		NewsTopic("news-places", Topic::Places),
		NewsTopic("news-ground-items", Topic::GroundItems),
		NewsTopic("news-tutorial", Topic::Tutorial),
		NewsTopic("news-durability", Topic::Durability),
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
