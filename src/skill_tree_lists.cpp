#include "skill_tree_lists.h"

#include "generated/skill_tree.h"
#include "progression_text.h"
#include "speech_strings.h"

#include <algorithm>
#include <atomic>
#include <cstdio>

namespace D2RAccess::SkillTreeLists {
namespace {
using MenuPart::At;
using MenuPart::Controls;
using MenuPart::Id;
using MenuPart::IdOf;
using MenuView::Control;
using MenuView::TabSkill;
using Kind = MenuPart::Check::Kind;

constexpr std::string_view Panel = "SkillsTreePanel";

std::atomic<bool> g_ask{true};

std::string Format(const char* format, auto... values) {
	char text[200]{};
	std::snprintf(text, sizeof(text), format, values...);
	return text;
}
std::string Joined(std::string text, const std::string& more, const char* by) {
	if (!text.empty() && !more.empty()) text += by;
	return text + more;
}
std::string Listed(std::string text, const std::string& more) { return Joined(std::move(text), more, Strings::Current().listSeparator); }

Id StopOf(int skill) { return IdOf("skill " + std::to_string(skill)); }

const Control& TabOf(Controls controls, const MenuPart::List& list) { return controls[static_cast<size_t>(list.tab)]; }
const TabSkill* SkillOf(const At& at) {
	if (at.list.tab < 0) return nullptr;
	for (const auto& skill : TabOf(at.controls, at.list).skills)
		if (StopOf(skill.skill) == at.stop.id) return &skill;
	return nullptr;
}
const Generated::TreeSkill* Entry(int skill) {
	const auto found = std::ranges::find_if(Generated::SkillTree, [&](const auto& entry) { return entry.skill == skill; });
	return found == Generated::SkillTree.end() ? nullptr : &*found;
}

// What is in the way of a skill the game has off: the character's level, else the skills not yet learned.
std::string Reason(const At& at, const Control& button) {
	const auto& strings = Strings::Current();
	if (const auto* entry = Entry(button.skill)) {
		if (button.level == 0 && button.characterLevel > 0 && entry->level > button.characterLevel)
			return Format(strings.skillNeeds, Format(strings.characterLevel, static_cast<int>(entry->level)).c_str());
		std::string missing;
		for (const auto required : entry->required)
			for (const auto& control : at.controls)
				if (control.skill == required && control.level == 0) missing = Listed(std::move(missing), control.text);
		if (!missing.empty()) return Format(strings.skillNeeds, missing.c_str());
	}
	return strings.unavailable;
}
}

bool Owns(std::string_view panel) { return panel == Panel; }

MenuPart::Layout Read(Controls controls, const Facts& facts) {
	std::vector<size_t> tabs, buttons;
	for (size_t i = 0; i < controls.size(); ++i) {
		if (controls[i].kind == UiText::Kind::TabButton) tabs.push_back(i);
		else if (controls[i].skill >= 0) buttons.push_back(i);
	}
	if (tabs.empty() || buttons.empty()) return {}; // still being built: no order yet
	MenuPart::Layout layout{.keep = MenuPart::Keep::Game};
	std::vector<bool> used(controls.size(), false);
	// The tabs in the order the game draws them.
	for (const size_t i : MenuPart::Reading(controls, tabs)) {
		const Control& tab = controls[i];
		MenuPart::List list{.id = IdOf("skill tree " + tab.name), .name = tab.text, .tab = static_cast<int>(i), .shown = tab.chosen};
		if (tab.points > 0 || (tab.points == 0 && tab.saysNone)) list.opening = Joined(tab.remaining, tab.text, ". ");
		used[i] = true;
		if (tab.chosen) {
			std::vector<size_t> own;
			for (const size_t button : buttons)
				if (controls[button].tab == tab.name) own.push_back(button);
			for (const size_t button : MenuPart::Reading(controls, own)) {
				list.stops.push_back({.id = StopOf(controls[button].skill), .control = static_cast<int>(button)});
				used[button] = true;
			}
		} else {
			auto skills = tab.skills;
			std::ranges::stable_sort(skills, [](const TabSkill& a, const TabSkill& b) { return a.row != b.row ? a.row < b.row : a.column < b.column; });
			for (const auto& skill : skills) list.stops.push_back({.id = StopOf(skill.skill)});
		}
		layout.lists.push_back(std::move(list));
	}
	// The rest of the panel has its keys. A skill under no tab is left for the layer to list.
	for (size_t i = 0; i < controls.size(); ++i)
		if (!used[i] && controls[i].skill < 0) layout.leftOut.push_back(static_cast<int>(i));

	// Opening with a point to spend: the skill that took the last one, else the highest, of those that can take it; with
	// none the highest, though what was left there comes first; else the first of the tab that shows.
	struct Best { size_t list = 0; Id stop = 0; int rank = -1; } can, any;
	for (size_t i = 0; i < layout.lists.size(); ++i) {
		const auto& list = layout.lists[i];
		if (list.shown && !any.stop && !list.stops.empty()) any = {i, list.stops.front().id, 0};
		for (const auto& stop : list.stops) {
			const At at{controls, list, stop};
			const auto* skill = SkillOf(at);
			if (!skill) continue;
			const int level = stop.control < 0 ? skill->level : controls[static_cast<size_t>(stop.control)].level;
			if (level > 0 && level > any.rank) any = {i, stop.id, level};
			const int rank = skill->skill == facts.lastSpent ? 1 << 16 : level;
			if (Takes(at) && rank > can.rank) can = {i, stop.id, rank};
		}
	}
	const Best& entry = can.stop ? can : any;
	layout.enter = entry.list;
	if (entry.stop) layout.lists[entry.list].opens = entry.stop;
	layout.chooses = can.stop != 0;
	return layout;
}

std::string Line(const At& at) {
	if (at.stop.control < 0) return {};
	const Control& button = at.controls[static_cast<size_t>(at.stop.control)];
	if (button.text.empty()) return {}; // the readers name it
	std::string line = Listed(button.text, std::to_string(button.level));
	// With no points every button is off, which is no skill's fault.
	if (button.points > 0 && button.disabled) line = Listed(std::move(line), Reason(at, button));
	return Listed(std::move(line), button.key);
}

std::string Where(const At& at) {
	const auto* skill = SkillOf(at);
	std::string where = skill && skill->row >= 0 ? Format(Strings::Current().gridCell, skill->row + 1, skill->column + 1) : std::string{};
	return at.list.tab < 0 ? where : Listed(std::move(where), TabOf(at.controls, at.list).remaining);
}

bool Takes(const At& at) {
	const auto* skill = SkillOf(at);
	if (!skill || TabOf(at.controls, at.list).points <= 0) return false;
	return !(at.stop.control < 0 ? skill->disabled : at.controls[static_cast<size_t>(at.stop.control)].disabled);
}

std::string Nothing(Controls controls, const MenuPart::List& list) {
	if (list.tab < 0) return {};
	const Control& tab = TabOf(controls, list);
	if (tab.points < 0) return {};
	return tab.points == 0 ? tab.remaining : Strings::Current().skillNoneCanTake;
}

MenuPart::Check Check(const At& at, const MenuPart::Press& press) {
	const auto& strings = Strings::Current();
	if (at.stop.control < 0) return {};
	const Control& button = at.controls[static_cast<size_t>(at.stop.control)];
	// Shift, Ctrl and right clicks are not sent: what the game makes of them on a skill is not known.
	if (press.button == MenuPart::Button::Right || press.with.shift || press.with.control) return {Kind::Refuse, strings.unavailable};
	const uint64_t state = static_cast<uint64_t>(button.skill) << 32 | static_cast<uint64_t>(button.level & 0xFFFF) << 16
		| static_cast<uint64_t>(button.points & 0xFFFF);
	// Alt is the game's reset where that is switched on, and a plain click may be all it is where not.
	if (press.with.alt) return Ask() ? MenuPart::Check{Kind::Ask, strings.skillAltAsk, state} : MenuPart::Check{};
	if (button.points == 0 && at.list.tab >= 0) {
		const auto& remaining = TabOf(at.controls, at.list).remaining;
		return {Kind::Refuse, remaining.empty() ? std::string(strings.unavailable) : remaining};
	}
	if (button.disabled) return {Kind::Refuse, Reason(at, button)};
	if (!Ask()) return {};
	return {Kind::Ask, Format(strings.skillAsk, button.level + 1), state, true};
}

std::string Gain(const std::vector<std::string>& lines, std::string_view next, std::string_view first, std::string_view synergies) {
	const auto heading = [&](std::string_view wanted) {
		return wanted.empty() ? lines.end() : std::ranges::find(lines, wanted);
	};
	auto from = heading(next);
	if (from == lines.end()) from = heading(first);
	if (from == lines.end()) return {};
	// The synergies' heading is the game's phrase around a skill's name.
	const size_t name = synergies.find("%s");
	const auto before = synergies.substr(0, std::min(name, synergies.size()));
	const auto after = name == std::string_view::npos ? std::string_view{} : synergies.substr(name + 2);
	const auto to = std::find_if(from + 1, lines.end(), [&](const std::string& line) {
		return !synergies.empty() && line.find(before) != std::string::npos && line.find(after) != std::string::npos;
	});
	return ProgressionText::JoinLines({from, to});
}

bool Ask() { return g_ask.load(); }
void SetAsk(bool on) { g_ask = on; }
}
