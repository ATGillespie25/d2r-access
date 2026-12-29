#include "act_tabs.h"
#include "menu_cursor.h"
#include "test_support.h"

#include <string>
#include <vector>

using namespace D2RAccess;

int main() {
	Strings::Select(Strings::Language::enUS);
	for (const auto* acts : {"WaypointsPanelExpansion", "WaypointsPanelOriginal", "QuestLogPanelExpansion", "QuestLogPanelOriginal"})
		Check(ActTabs::On(acts), "the waypoint window and the quest log have the acts for tabs");
	for (const auto* other : {"BankExpansionLayout", "VendorPanelLayout", "SettingsPanel", "SkillsTreePanel", "ChronicleTabs", "QuestLogSpeechPanel", ""})
		Check(!ActTabs::On(other), "no other window's tabs step this way");
	Check(ActTabs::QuestLog("QuestLogPanelExpansion") && !ActTabs::QuestLog("WaypointsPanelExpansion"), "a waypoint is still entered on its acts");

	// The live run of 2026-12-29, 17:54:41 to 17:54:43, and the quest log at 17:52:50: five acts, one reached, each key
	// answered "unavailable".
	const std::vector<bool> first{true, false, false, false, false};
	const auto key = [](const std::vector<bool>& reached, int open, int delta) {
		const auto step = ActTabs::To(reached, open, delta);
		return ActTabs::Answer(step, "Act " + std::to_string(step.tab + 1));
	};
	Check(key(first, 0, 1) == "Act 2, unavailable", "Page Down names the act that is not reached");
	Check(key(first, 0, 1) == "Act 2, unavailable", "each time");
	Check(key(first, 0, -1) == "Act 1", "Page Up at the first says where the player is");
	Check(key(first, -1, 1) == "Act 2, unavailable", "with no tab open yet the first counts as open");

	const std::vector<bool> two{true, true, false, false, false}, all(5, true);
	Check(ActTabs::To(two, 0, 1).outcome == ActTabs::Outcome::Turn && ActTabs::To(two, 0, 1).tab == 1, "an act that was reached opens");
	Check(ActTabs::To(two, 1, -1).outcome == ActTabs::Outcome::Turn && key(two, 1, 1) == "Act 3, unavailable", "from either side");
	Check(ActTabs::To(all, 4, 1).outcome == ActTabs::Outcome::End && key(all, 4, 1) == "Act 5", "the last act says itself, as another bar's end does");

	// The things of that quest log. Its bar is aside, so the cursor starts on a quest.
	using MenuCursor::Target;
	enum : uintptr_t { Tabs = 1, Quest0, Quest1, Cancel };
	std::vector<Target> log{{Tabs, {156, 177, 102, 41}, {}}, {Quest0, {213, 259, 85, 85}, {}}, {Quest1, {367, 259, 85, 85}, {}},
		{Cancel, {656, 108, 41, 42}, {}}};
	log[0].aside = log[3].aside = true;
	Check(MenuCursor::First(log).widget == Quest0, "the quest log is entered on its first quest");
	Check(MenuCursor::Move(log, {Quest0, {}, {}}, GridJump::Direction::Up, false).widget == Tabs, "the acts are up from it");
	Passed();
}
