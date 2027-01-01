#include "async_log.h"
#include "close_cause.h"
#include "localization.h"
#include "native_widgets.h"
#include "panel_readers.h"
#include "panel_state.h"
#include "place_here.h"
#include "question_reader.h"
#include "screen_reader.h"
#include "test_support.h"
#include "update_count.h"
#include "window_announcer.h"

#include <windows.h>

#include <span>
#include <string>
#include <vector>

namespace {
using namespace D2RAccess;
struct Spoken { std::string text; bool interrupt = false, held = false; };
std::vector<Spoken> speech;
std::string asked, runtimeTitle;
bool byKey = false; // the window shut for a key
std::vector<std::string> withheld;
std::string figure; // the name of the widget in focus
std::string Said() {
	std::string all;
	for (const auto& phrase : speech) all += (all.empty() ? "" : " | ") + phrase.text;
	speech.clear();
	return all;
}
}

namespace D2RAccess::ScreenReader {
void Speak(std::string_view text, bool interrupt) { speech.push_back({std::string(text), interrupt}); }
void Withhold(std::string_view text, std::string_view, std::string_view) { withheld.emplace_back(text); }
void Urge(std::string_view text) { speech.push_back({std::string(text), true, true}); }
}
namespace D2RAccess::CloseCause { bool ByKey() { return byKey; } }
namespace D2RAccess::Localization {
std::string Text(std::string_view key) {
	if (key == "minipanelchar") return "Character";
	if (key == "Waypoint") return "Waypoint";
	if (key == "strselectdiff") return "Select Difficulty";
	if (key == "strDropGoldInfo") return "Drop Gold";
	if (key == "Druid") return "Druid";
	if (key == "strDruDesc") return "Shape shifter.";
	return {};
}
}
namespace D2RAccess::NativeWidgets {
std::string TextAt(std::string_view, std::span<const std::string>) { return runtimeTitle; }
std::string ReadName(uintptr_t) { return figure; }
}
namespace D2RAccess::NativeUi {
Focus CurrentFocus() { return {1, figure.empty() ? 0u : 2u}; }
Type Classify(uintptr_t) { return {}; }
uint64_t FocusSelection(uintptr_t) { return 0; }
}
namespace D2RAccess::QuestionReader { void Opened(std::string_view panel) { asked = panel; } }
namespace D2RAccess::AsyncLog { void InfoF(const D2RL::PluginContext*, const char*, ...) noexcept {} }

int main() {
	using namespace WindowAnnouncer;
	const auto open = [](const char* panel) { Opened(nullptr, panel, false); };
	const auto close = [](const char* panel) { Closed(nullptr, panel); };

	// session5: the character sheet opened and closed.
	open("CharacterStatsPanel");
	Check(speech.empty() && PanelState::Active() == "CharacterStatsPanel", "the message is recorded: the panel is open at once, and nothing is said outside the update");
	Tick(nullptr);
	Check(speech.size() == 1 && speech[0].held && PlaceSpeech::Shared().TabNews("Character").text.empty() && Said() == "Character", "the update names it, before what stands in it, and a tab of that name is not said again");
	close("CharacterStatsPanel");
	Tick(nullptr);
	Check(speech.size() == 1 && !speech[0].interrupt && Said() == "Character closed", "its close is queued");
	Tick(nullptr);
	Check(speech.empty(), "each once");
	// "Skill Tree closed" and others came after the very key that closes them (2026-12-30).
	open("CharacterStatsPanel");
	Tick(nullptr);
	(void)Said();
	close("CharacterStatsPanel");
	byKey = true; // the game's message comes before the update that sees the key
	Tick(nullptr);
	Check(speech.empty() && withheld == std::vector<std::string>{"Character closed"}, "closed by a key it is silent, which is logged");
	byKey = false;
	for (const uint64_t each : {7u, 16u, 143u}) { // 144, 60 and 7 updates a second
		CloseCause::Watch watch;
		uint64_t now = 1000;
		watch.Update(false, now);
		Check(!watch.Near(), "no key yet");
		watch.Update(true, now += each);
		const uint64_t pressed = now;
		for (int update = 1; update < 3 || now + each < pressed + CloseCause::NearMs; ++update) {
			Check(watch.Near(), "the game may take two updates, and a moment, to shut a window for a key");
			watch.Update(false, now += each);
		}
		for (int update = 0; update < 2; ++update) watch.Update(false, now += each);
		Check(!watch.Near() && now - pressed < 1000, "and later than that it shut by itself");
	}

	// The game shows a window an update after its message, and may hide it before the message that closes it.
	open("CharacterStatsPanel");
	(void)PanelState::Sync({"HUDPanel"}, 1000);
	Tick(nullptr);
	Check(Said() == "Character", "a window is said with its message, whatever the game shows by then");
	for (const uint64_t now : {1016, 3000, 5000}) {
		(void)PanelState::Sync({"HUDPanel", "CharacterStatsPanel"}, now);
		Tick(nullptr);
	}
	(void)PanelState::Sync({"HUDPanel"}, 6000);
	(void)PanelState::Sync({"HUDPanel"}, 7000);
	close("CharacterStatsPanel");
	Tick(nullptr);
	Check(Said() == "Character closed", "once, and so is its closing");
	PanelState::Reset();

	open("WaypointsPanelExpansion");
	open("CharacterStatsPanel");
	close("WaypointsPanelExpansion");
	Tick(nullptr);
	Check(Said() == "Waypoint | Character", "in the order the messages came, and a close under another panel is not news");
	PanelState::Reset();

	for (const char* panel : {"MainMenuLinks", "HelpButtonPanel", "SkillSelect", "EndScreenPanel"}) { open(panel); close(panel); }
	Tick(nullptr);
	Check(speech.empty() && asked.empty(), "helper panels and the screens that say themselves have no title");
	open("ConfirmationModal");
	Tick(nullptr);
	Check(speech.empty() && asked == "ConfirmationModal", "a question is its reader's");
	close("ConfirmationModal");
	Tick(nullptr);
	Check(speech.empty(), "and its close is not said: the menu under it names itself");
	open("CharacterDifficultyModal");
	open("CreditsModal");
	Tick(nullptr);
	Check(Said() == "Select Difficulty | Credits Modal", "a dialog without a title widget has the game's own words, or its layout's name");
	PanelState::Reset();

	// The gold window's title is set as it opens.
	runtimeTitle = "Deposit";
	open("DropGoldModal");
	Tick(nullptr);
	Check(speech.empty(), "a title the game sets is not read while the layout's still stands there");
	Sleep(150);
	UpdateCount::Next();
	Tick(nullptr);
	Check(speech.empty(), "nor in the update after, however long that was in coming");
	UpdateCount::Next();
	Tick(nullptr);
	Check(Said() == "Deposit", "and then as it was set");
	close("DropGoldModal");
	Tick(nullptr);
	Check(Said() == "Deposit closed", "which its close keeps");
	open("DropGoldModal");
	GoldMoved();
	close("DropGoldModal");
	Sleep(150);
	UpdateCount::Next();
	UpdateCount::Next();
	Tick(nullptr);
	Check(speech.empty(), "closed as the gold moved, and before its title was read, it says nothing");

	open("DeleteCharacterModal");
	CharacterDeleted();
	close("DeleteCharacterModal");
	Tick(nullptr);
	Check(speech.size() == 1 && speech[0].held && !Said().empty(), "a character deleted is what the window's close says");

	// Entering a game stops the updates for up to 1.5 s.
	open("CharacterStatsPanel");
	Loading(nullptr);
	Check(speech.size() == 1 && speech[0].interrupt, "loading is said from the message itself");
	speech.clear();
	Tick(nullptr);
	Check(speech.empty(), "and what it cut off does not come after it");

	Selected("Druid");
	Selected("Druid");
	Tick(nullptr);
	Check(Said() == "Druid | Shape shifter.", "a class is named once, with what it is");
	figure = "Barbarian";
	PlaceSpeech::Shared().Landed(PlaceSpeech::Here(), false);
	(void)PlaceSpeech::Shared().Name(PlaceSpeech::By::Cursor, PlaceSpeech::Here(), "Barbarian", true);
	Selected("Barbarian");
	Tick(nullptr);
	Check(speech.empty(), "and not when the cursor has named it");
	Selected("Druid");
	Tick(nullptr);
	Check(Said() == "Druid | Shape shifter.", "but one the cursor is not on is news");

	for (const auto& panel : PanelReaders::Panels) Check(PanelReaders::Of(panel.name).body == panel.body, std::string(panel.name) + " is listed once");
	Check(PanelReaders::Of("InventoryPanel").title == PanelReaders::Title::Layout && PanelReaders::Of("InventoryPanel").body == PanelReaders::Body::Whole,
		"a panel not listed has its title and its texts said");
	Reset();
	Passed();
}
