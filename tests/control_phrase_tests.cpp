#include "control_phrase.h"
#include "frontend_native_fallback.h"
#include "speech_strings.h"
#include "test_support.h"
#include "ui_text.h"

#include <string>

// One control as each reader finds it: from the catalogue (Say), from the tree before a game (Phrase), and from the
// tree in a game (UiText), which the cursor's own name goes by too.
using namespace D2RAccess;
using ControlPhrase::Say;
using UiText::Kind;

namespace {
// The control under `label`, a caption beside it.
UiText::Snapshot Row(UiText::Node control, const char* label = "") {
	UiText::Snapshot row;
	row.name = "Panel";
	row.focus = control.id = 3;
	control.parent = 0;
	row.nodes = {{1, -1, Kind::Other, "Panel", "Panel"}, {2, 0, Kind::Text, "Label", "TextBoxWidget", label}, std::move(control)};
	return row;
}
std::string Tree(const UiText::Snapshot& snapshot) { return FrontendNativeFallback::Phrase(FrontendNativeFallback::Describe(snapshot), {}); }
std::string Game(const UiText::Snapshot& snapshot) { return UiText::Describe(snapshot).option; }
}

int main() {
	const auto button = Row({0, 0, Kind::Button, "Yes", "ButtonWidget", "YES"});
	Check(Say({"YES", "button"}) == "YES, button" && Tree(button) == "YES, button", "a button is its words and what it is");
	Check(Game(button) == "YES", "in a game a choice needs no role");

	const auto off = Row({0, 0, Kind::Button, "Create", "ButtonWidget", "Create", false});
	Check(Say({"Create", "button", {}, {}, false}) == "Create, button, unavailable" && Tree(off) == "Create, button, unavailable", "one that cannot be pressed says so last");
	Check(Game(off) == "Create, unavailable", "in a game too");

	auto box = Row({0, 0, Kind::Toggle, "Hardcore", "ToggleButtonWidget", "Hardcore"});
	box.nodes.back().toggled = false;
	Check(Say({"Hardcore", "checkbox", {}, {"unchecked"}}) == "Hardcore, checkbox, unchecked" && Tree(box) == "Hardcore, checkbox, unchecked", "a box and whether it is ticked");

	auto list = Row({0, 0, Kind::ValueControl, "Filter", "DropdownListWidget", "Normal"}, "Difficulty");
	Check(Say({"Difficulty", "dropdown", {}, {"Normal"}}) == "Difficulty, dropdown, Normal", "a list and its choice");
	Check(Tree(list) == "Difficulty, dropdown, Normal", "from the tree too");
	list.nodes.back().hint = "Filter by difficulty";
	Check(Tree(list) == "Difficulty, dropdown, Normal. Filter by difficulty", "its tooltip is detail, which the next key cuts off");

	const auto slider = Row({0, 0, Kind::ValueControl, "Tabs", "SettingsSliderWidget", "3"}, "Additional shared tabs");
	Check(Say({"Gamma", "slider", "50"}) == "Gamma, slider, 50" && Tree(slider) == "Additional shared tabs, slider, 3", "a slider and its number");

	const auto field = Row({0, 0, Kind::TextInput, "Name", "InputTextBoxWidget", "Ana"}, "Game name");
	Check(Say({"Game name", "text field", "Ana"}) == "Game name, text field, Ana" && Tree(field) == "Game name, text field, Ana", "a text box and what it holds");

	const auto bell = Row({0, 0, Kind::Button, "Bell", "ButtonWidget", "View your active notifications."});
	Check(Tree(bell) == "View your active notifications. button", "a tooltip for a name ends in its own full stop");

	auto waypoint = Row({0, 0, Kind::Button, "Act1 Button3", "ButtonWidget", "Stony Field"});
	waypoint.nodes.back().state = Strings::Current().undiscovered;
	Check(Game(waypoint) == "Stony Field, undiscovered", "a waypoint says when it is not found");

	const auto bare = Row({0, 0, Kind::ValueControl, "Filter", "DropdownListWidget", "Normal"});
	Check(Tree(bare) == "Normal, dropdown", "a list with no caption is called by its choice, once");
	const auto screen = Row({0, 0, Kind::ValueControl, "Screen", "DropdownListWidget", "1920x1080"}, "Resolution");
	Check(Tree(screen) == "Resolution, dropdown, 1920 by 1080", "a resolution is said in words");
	Check(ControlPhrase::Spoken("100x") == "100x" && ControlPhrase::Spoken("Act 1") == "Act 1", "and nothing else is touched");

	using ControlPhrase::WithoutHeading;
	Check(WithoutHeading("Hardcore\r\n\r\nIf a hardcore character dies", "Hardcore") == "If a hardcore character dies", "a tooltip loses the heading that repeats the name");
	Check(WithoutHeading("Hardcore characters die", "Hardcore") == "Hardcore characters die", "a sentence that begins with it stays whole");
	Check(WithoutHeading("Learn More", "Shop") == "Learn More" && WithoutHeading("Shop", "Shop").empty(), "another text stays, a mere repeat goes");
	Passed();
}
