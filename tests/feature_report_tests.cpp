#include "feature_report.h"
#include "speech_strings.h"
#include "test_support.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <set>
#include <string>
#include <vector>

using namespace D2RAccess;
namespace {
using FeatureReport::Group;

std::string Say(const std::vector<std::string>& tags) { return FeatureReport::Phrase(Strings::For(Strings::Language::enUS), tags); }

// The first string within the brackets that open at `at`; empty when there is none.
std::string FirstLiteral(const std::string& text, size_t at) {
	int depth = 0;
	for (; at < text.size(); ++at) {
		if (text[at] == '(') ++depth;
		else if (text[at] == ')' && --depth == 0) return {};
		else if (text[at] == '"') return text.substr(at + 1, text.find('"', at + 1) - at - 1);
	}
	return {};
}

// Every tag that a check or a refused hook of the source can report.
std::set<std::string> TagsOfTheSource() {
	std::set<std::string> tags;
	for (const auto& file : std::filesystem::directory_iterator(D2R_SOURCE_DIR)) {
		const auto name = file.path().filename().string();
		if (file.path().extension() != ".cpp" && file.path().extension() != ".h") continue;
		std::ifstream in(file.path(), std::ios::binary);
		const std::string text{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
		for (const std::string call : {"LayoutCheck::Verify(", "LayoutCheck::VerifyAny(", "FeatureReport::Note(", "part(Part::"})
			for (size_t at = text.find(call); at != std::string::npos; at = text.find(call, at + 1))
				if (const auto tag = FirstLiteral(text, at + call.find('(')); !tag.empty()) tags.insert(tag);
	}
	return tags;
}
}

int main() {
	Check(Say({}).empty(), "nothing is said when nothing is off");
	Check(FeatureReport::Off(Strings::For(Strings::Language::enUS), Group::Fighting) == "Mod: off, fighting", "a key that finds its feature off says it as the title does");
	Check(Say({"actions"}) == "Mod: off, walking, fighting", "a changed command of the game: walking and fighting");
	Check(Say({"skill-hotkey"}) == "Mod: off, fighting", "the skill keys: fighting");
	Check(Say({"scan"}) == "Mod: off, fighting, scanner, sounds", "monsters that cannot be read: fighting, the scanner and their sounds");
	Check(Say({"world"}) == "Mod: off, walking, fighting, scanner, sounds", "ground that cannot be read: all that stands on it");
	Check(Say({"skill-grid"}) == "Mod: off, menus with the keyboard", "the pointer adapter: the keyboard's menus");
	Check(Say({"tooltip"}) == "Mod: off, reading in menus", "tooltips: reading in menus");
	Check(Say({"plate"}) == "Mod: off, some details", "monster ranks: a detail");
	Check(Say({"plate", "sockets", "immunities"}) == "Mod: off, some details", "and several of them are said in one word");
	Check(Say({"tooltip", "plate", "actions", "captions"}) == "Mod: off, walking, fighting, reading in menus, some details",
		"each feature is said once, in the same order whichever failed first");
	Check(Say({"nobody-knows-it"}) == "Mod: off, some details" && !FeatureReport::Find("nobody-knows-it"), "a tag that has no entry is still said");
	const std::string all = "Mod: off, walking, fighting, scanner, menus with the keyboard, reading in menus, sounds";
	Check(Say({"text"}) == all, "without the widget tree no key plays, no cue sounds and no menu is read");
	Check(Say({"text", "text-box", "captions", "native-focus", "tooltip"}) == all, "and what rests on it is not said again");

	std::vector<std::string> everything;
	FeatureReport::Groups covered = 0;
	for (const auto& entry : FeatureReport::Table()) {
		Check(entry.groups != 0 && std::ranges::count(FeatureReport::Table(), entry.tag, &FeatureReport::Entry::tag) == 1, "each tag has one entry");
		covered |= entry.groups;
		everything.emplace_back(entry.tag);
		Check(!Say({std::string(entry.tag)}).empty(), "and each says something");
	}
	Check(covered == FeatureReport::Of(Group::Count) - 1, "each group is reached by some check");
	Check(Say(everything) == all + ", some details", "with everything down each group is said once");
	for (size_t language = 0; language < Strings::LanguageCount; ++language) {
		const auto phrase = FeatureReport::Phrase(Strings::For(static_cast<Strings::Language>(language)), everything);
		Check(phrase.find('%') == std::string::npos && phrase.ends_with(Strings::For(static_cast<Strings::Language>(language)).featureGroups.back()),
			"the whole list fits in every language");
	}

	const auto used = TagsOfTheSource();
	Check(used.size() > 60, "the source's tags were found");
	for (const auto& tag : used) Check(FeatureReport::Find(tag).has_value(), ("a check of the source has no feature in feature_report.cpp: " + tag).c_str());
	for (const auto& tag : everything) Check(used.contains(tag), ("a tag in feature_report.cpp that nothing reports: " + tag).c_str());

	FeatureReport::Note("scan"); FeatureReport::Note("plate"); FeatureReport::Note("scan");
	Check(FeatureReport::Noted() == std::vector<std::string>{"scan", "plate"}, "a check several services make is noted once");
	Passed();
}
