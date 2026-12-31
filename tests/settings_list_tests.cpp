#include "settings_list.h"
#include "test_support.h"

#include <string>
#include <utility>
#include <vector>

using namespace D2RAccess;

namespace {
struct Switch { const char* name; bool on; bool announces; };
std::vector<Switch> g_switches{{"Crafting", true, true}, {"Trade", true, false}, {"Doors", false, false}};

SettingsList::Menu List() {
	std::vector<SettingsList::Entry> entries;
	for (size_t i = 0; i < g_switches.size(); ++i)
		entries.push_back({[i] { return g_switches[i].on; }, [i](bool on) { g_switches[i].on = on; },
			[i](bool on) { return std::string(g_switches[i].name) + (on ? " on" : " off"); }, g_switches[i].announces});
	return SettingsList::Menu(std::move(entries), "Settings", "Settings closed");
}
bool HasDigit(const std::string& text) {
	for (const char c : text) if (c >= '0' && c <= '9') return true;
	return false;
}
}

int main() {
	auto list = List();
	Check(!list.Open(), "the list starts closed");
	Check(list.Step(1).empty() && list.Change().empty(), "a closed list neither steps nor changes anything");
	Check(g_switches[0].on, "a closed list changed nothing");

	Check(list.Toggle() == "Settings. Crafting on", "opening says the list and the first switch as it stands");
	Check(list.Open(), "the list is open");
	Check(list.Step(1) == "Trade on", "a step says the next switch as it stands");
	Check(list.Step(1) == "Doors off", "and the next");
	Check(list.Step(1) == "Crafting on", "past the last it wraps to the first");
	Check(list.Step(-1) == "Doors off", "a step back from the first wraps to the last");

	Check(list.Change() == "Doors on" && g_switches[2].on, "a change flips the switch and says its new state");
	Check(list.Change() == "Doors off" && !g_switches[2].on, "and flips it back");
	(void)list.Step(1);
	Check(list.Change().empty() && !g_switches[0].on, "a switch that says its own change is changed without a second word");
	Check(list.Step(1) == "Trade on" && list.Step(-1) == "Crafting off", "the list says a switch as it stands now");

	Check(list.Toggle() == "Settings closed" && !list.Open(), "closing says so");
	Check(list.Toggle() == "Settings. Crafting off", "opening again returns to the switch the list was left on");


	// Nothing the list says gives a position or a count.
	auto numbered = List();
	bool digits = HasDigit(numbered.Toggle());
	for (int i = 0; i < 6; ++i) digits |= HasDigit(numbered.Step(1));
	Check(!digits, "the list never says a position or a count");

	SettingsList::Menu empty;
	Check(empty.Toggle().empty() && !empty.Open(), "a list with no switches does not open");

	// The sound glossary rides on the list: a sound plays where the list lands on it.
	int played = 0;
	SettingsList::Entry sound;
	sound.on = [] { return false; };
	sound.set = [](bool) {};
	sound.say = [](bool) { return std::string("Sound: wall"); };
	sound.preview = [&played] { ++played; };
	SettingsList::Menu glossary({sound}, "Settings", "Settings closed");
	Check(glossary.Toggle() == "Settings. Sound: wall" && played == 1, "opening on a sound names it and plays it");
	Check(glossary.Step(1) == "Sound: wall" && played == 2, "stepping onto a sound plays it");
	Check(glossary.Change().empty() && played == 3, "a change plays it again and says nothing over it");

	// A setting of several values steps one value at a time.
	int level = 1;
	SettingsList::Entry strength;
	strength.levels = 3;
	strength.level = [&level] { return level; };
	strength.setLevel = [&level](int value) { level = value; };
	strength.sayLevel = [](int value) { return std::string("Pan ") + std::to_string(value); };
	SettingsList::Menu levels({strength}, "Settings", "Settings closed");
	(void)levels.Toggle();
	Check(levels.Change(1) == "Pan 2" && level == 2, "right raises a setting by one");
	Check(levels.Change(1) == "Pan 2" && level == 2, "and stops at the top");
	Check(levels.Change(-1) == "Pan 1" && levels.Change(-1) == "Pan 0" && levels.Change(-1) == "Pan 0",
		"left lowers it and stops at the bottom");
	Check(levels.Change() == "Pan 1" && levels.Change() == "Pan 2" && levels.Change() == "Pan 0",
		"the single change key raises it and wraps to the first");
	Check(strength.Value() == 0, "a setting is saved as its level");
	strength.Put(9);
	Check(level == 2, "a saved level beyond the setting is held to its last value");
	SettingsList::Entry flip{[] { return g_switches[1].on; }, [](bool on) { g_switches[1].on = on; },
		[](bool on) { return std::string(on ? "Trade on" : "Trade off"); }};
	SettingsList::Menu switches({flip}, "Settings", "Settings closed");
	(void)switches.Toggle();
	const bool before = g_switches[1].on;
	Check(!switches.Change(-1).empty() && g_switches[1].on != before, "left flips a switch as well");
	Check(switches.Back().empty() && switches.Enter() == (g_switches[1].on ? "Trade off" : "Trade on"),
		"without groups Back does nothing and Enter changes the switch");

	// Named groups: the list steps through the groups, Enter opens one, Back returns.
	g_switches = {{"Crafting", true, true}, {"Trade", true, false}, {"Doors", false, false}};
	SettingsList::Entry crafting{[] { return g_switches[0].on; }, [](bool on) { g_switches[0].on = on; },
		[](bool on) { return std::string(on ? "Crafting on" : "Crafting off"); }};
	SettingsList::Entry trade{[] { return g_switches[1].on; }, [](bool on) { g_switches[1].on = on; },
		[](bool on) { return std::string(on ? "Trade on" : "Trade off"); }};
	SettingsList::Entry doors{[] { return g_switches[2].on; }, [](bool on) { g_switches[2].on = on; },
		[](bool on) { return std::string(on ? "Doors on" : "Doors off"); }};
	SettingsList::Menu grouped({{"Navigation", {crafting, doors}}, {"Empty", {}}, {"Alerts", {trade}}}, "Settings", "Settings closed");
	Check(grouped.Toggle() == "Settings. Navigation", "a grouped list opens on its first group");
	Check(grouped.Change().empty() && g_switches[0].on, "a change among the groups changes nothing");
	Check(grouped.Step(1) == "Alerts" && grouped.Step(1) == "Navigation", "steps go group to group, an empty group left out");
	Check(grouped.Back().empty(), "Back among the groups has nowhere to go");
	Check(grouped.Enter() == "Crafting on", "Enter opens the group on its first switch");
	Check(grouped.Step(1) == "Doors off" && grouped.Step(1) == "Crafting on", "steps wrap within the group");
	(void)grouped.Step(1);
	Check(grouped.Enter() == "Doors on" && g_switches[2].on, "Enter within a group changes the switch");
	Check(grouped.Back() == "Navigation", "Back returns to the groups and names the group");
	Check(grouped.Step(1) == "Alerts" && grouped.Enter() == "Trade on", "another group opens on its own switch");
	(void)grouped.Back();
	(void)grouped.Step(-1);
	Check(grouped.Enter() == "Doors on", "a group reopens on the switch it was left on");
	Check(grouped.Toggle() == "Settings closed" && grouped.Toggle() == "Settings. Doors on",
		"the list reopens where it was left, inside a group too");

	// A group says it is a sub menu, and the list can start over on opening (a tester, 2026-10-14).
	static bool wordingOn = true;
	SettingsList::Entry worded{[] { return wordingOn; }, [](bool on) { wordingOn = on; },
		[](bool on) { return std::string(on ? "Crafting on" : "Crafting off"); }};
	SettingsList::Menu menu({{"Navigation", {worded}}, {"Alerts", {worded}}}, "Settings", "Settings closed");
	menu.SetGroupFormat("%s sub menu");
	Check(menu.Toggle() == "Settings. Navigation sub menu", "a group says it is a sub menu");
	Check(menu.Enter() == "Crafting on" && menu.Back() == "Navigation sub menu", "and again on the way back to it");
	(void)menu.Step(1);
	Check(menu.Toggle() == "Settings closed" && menu.Toggle() == "Settings. Alerts sub menu", "the list reopens where it was left");
	menu.SetRestart(true);
	(void)menu.Toggle();
	Check(menu.Toggle() == "Settings. Navigation sub menu", "with the restart on it reopens at the first entry");

	// A group of its own inside a group comes after the group's switches.
	SettingsList::Menu nested({{"Glossary", {sound, sound}, {{"Drops", {sound}, {}}, {"Nothing", {}, {}}}}},
		"Settings", "Settings closed");
	played = 0;
	(void)nested.Toggle();
	Check(nested.Enter() == "Sound: wall" && played == 1, "the group opens on its first sound");
	(void)nested.Step(1);
	Check(nested.Step(1) == "Drops" && played == 2, "the group's own group follows its switches and plays nothing");
	Check(nested.Step(1) == "Sound: wall", "an empty inner group is left out and the steps wrap");
	(void)nested.Step(-1);
	Check(nested.Change().empty() && nested.Enter() == "Sound: wall", "a change on a group does nothing, Enter opens it");
	Check(nested.Back() == "Drops" && nested.Back() == "Glossary" && nested.Back().empty(),
		"Back climbs one group at a time to the top");

	// At either end a list goes round or stays, and says which.
	g_switches = {{"Crafting", true, true}, {"Trade", true, false}, {"Doors", false, false}};
	auto ends = List();
	(void)ends.Toggle();
	Check(ends.Step(1, false) == "Trade on" && ends.LastEdge() == SettingsList::Edge::None,
		"a step inside the list meets no end");
	(void)ends.Step(1, false);
	Check(ends.Step(1, false) == "Doors off" && ends.LastEdge() == SettingsList::Edge::Stopped,
		"stopping at the last entry says it again");
	Check(ends.Step(1) == "Crafting on" && ends.LastEdge() == SettingsList::Edge::Wrapped, "wrapping goes round and says so");
	Check(ends.Step(-1, false) == "Crafting on" && ends.LastEdge() == SettingsList::Edge::Stopped,
		"stopping at the first entry too");
	Check(ends.Step(-1) == "Doors off" && ends.LastEdge() == SettingsList::Edge::Wrapped, "and wrapping back from it");
	for (const bool wrap : {true, false})
		Check(ends.Step(1, wrap, true).empty() && ends.LastEdge() == SettingsList::Edge::None, "a held step stops at the end and says nothing");
	Check(ends.Step(-1, true, true) == "Trade on", "and walks on inside the list");

	// The arrows over a menu: left and right change what the list is on.
	Check(ends.Slide(1, false) == "Trade off" && !g_switches[1].on && ends.Slide(1, false) == "Trade on", "an arrow flips a switch");
	Check(ends.Slide(1, true).empty() && g_switches[1].on, "and a held one does not flip it again");
	level = 0;
	SettingsList::Menu slides({{"Sounds", {strength}}}, "Settings", "Settings closed");
	(void)slides.Toggle();
	Check(slides.Slide(1, false) == "Sounds" && slides.Slide(-1, false) == "Sounds" && slides.Slide(1, true).empty(), "on a group they say it again");
	(void)slides.Enter();
	Check(slides.Slide(1, false) == "Pan 1" && slides.Slide(1, true) == "Pan 2", "they raise a value, held as well");
	Check(slides.Slide(1, true).empty() && slides.Slide(1, false) == "Pan 2", "which is said again at its end, once");
	Check(slides.Slide(-1, false) == "Pan 1", "and lower it");
	(void)ends.Toggle();
	Check(ends.Step(1).empty() && ends.LastEdge() == SettingsList::Edge::None, "a closed list's step meets nothing");
	Passed();
	return 0;
}
