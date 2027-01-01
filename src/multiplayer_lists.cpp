#include "multiplayer_lists.h"

#include "speech_strings.h"
#include "phrase.h"

#include <algorithm>
#include <cctype>
#include <iterator>
#include <vector>

namespace D2RAccess::MultiplayerLists {
namespace {
using MenuPart::Controls;
using MenuPart::Id;
using MenuPart::IdOf;
using MenuPart::Layout;
using MenuPart::List;
using UiText::Kind;

// The controls of the window by how often each is used (names MEASURED 2026-12-29).
constexpr std::string_view HostForm[] = {"HostGameNameInput", "HostPasswordInput", "HostDescriptionInput", "DifficultyNormal",
	"DifficultyNightmare", "DifficultyHell", "UnlistedToggle", "LanOnlyToggle", "MaxPlayersIncrementButton", "LevelDifferenceToggle",
	"LevelDifferenceIncrementButton", "ItemSpacingToggle", "TerrorizedToggle", "RejectCheatedItemsToggle", Host};
constexpr std::string_view Finding[] = {"DirectJoinButton", JoinSelected, "SearchInput", "BrowseDifficultyFilterDropdown",
	"BrowseTypeFilterButton", "BrowseTerrorizedFilterButton", Refresh};
// Drawn over both tabs.
constexpr std::string_view Under[] = {CopyAddress, "ExternalAddressEyeButton", "HostingStatusRecheckButton", "HostingInfoButton", "CloseButton"};
constexpr std::string_view Forms[] = {"DirectJoinAddressInput", "DirectJoinPasswordInput", JoinDirect, "DirectJoinCancelButton",
	"JoinPasswordInput", JoinPassword};
constexpr std::string_view RaisesEnd = "IncrementButton", LowersEnd = "DecrementButton";

// A wait for the game's own answer: nothing signals a button that did nothing. It only speaks, and gives nothing up.
constexpr uint64_t AnswerMs = 3000;

bool Has(Controls controls, std::string_view name) { return std::ranges::find(controls, name, &MenuView::Control::name) != controls.end(); }
bool Among(std::span<const std::string_view> table, std::string_view name) { return std::ranges::find(table, name) != table.end(); }

// A stop for a control, or one for each of its places.
void Add(Controls controls, const std::vector<Id>& ids, size_t i, List& list) {
	const auto& grid = controls[i].grid;
	if (grid.width < 1) { list.stops.push_back({.id = ids[i], .control = static_cast<int>(i)}); return; }
	for (int y = 0; y < grid.height; ++y)
		for (int x = 0; x < grid.width; ++x)
			list.stops.push_back({.id = IdOf(std::to_string(ids[i]) + ':' + std::to_string(x) + ',' + std::to_string(y)), .control = static_cast<int>(i), .cell = {x, y}});
}
// Entered on the first that can be used.
void Open(Controls controls, List& list) {
	const auto usable = std::ranges::find_if(list.stops, [&](const auto& stop) { return !controls[static_cast<size_t>(stop.control)].disabled; });
	if (usable != list.stops.end()) list.opens = usable->id;
}
bool Dash(std::string_view word) { return word.empty() || word == "-"; }
std::string_view Trim(std::string_view text) {
	while (!text.empty() && text.front() == ' ') text.remove_prefix(1);
	while (!text.empty() && text.back() == ' ') text.remove_suffix(1);
	return text;
}
// The parts of `words` between `at` that `keep` keeps, joined with commas.
template <class Keep> std::string Parts(std::string_view words, std::string_view at, Keep&& keep) {
	std::string joined;
	while (true) {
		const size_t end = words.find(at);
		if (const auto part = Trim(words.substr(0, end)); keep(part)) joined += (joined.empty() ? "" : ", ") + std::string(part);
		if (end == std::string_view::npos) return joined;
		words.remove_prefix(end + at.size());
	}
}
}

bool OwnsWindow(std::string_view panel) { return panel == MultiplayerWindow::Panel; }
bool OwnsFront(std::string_view panel) { return panel.starts_with(MultiplayerWindow::Panel) && panel.size() > MultiplayerWindow::Panel.size(); }

Layout ReadWindow(Controls controls, const MenuPart::Hand&) {
	const bool hosting = Has(controls, HostForm[0]) || Has(controls, Host), finding = Has(controls, Finding[0]);
	// Until one of its tabs is there it is only the frame of the window.
	if (!hosting && !finding) return {};
	const auto& strings = Strings::Current();
	const auto ids = MenuPart::Ids(controls);
	Layout layout;
	int bar = -1;
	std::vector<size_t> own, games, details, under;
	for (size_t i = 0; i < controls.size(); ++i) {
		const auto& control = controls[i];
		if (control.name == MainTabs && control.grid.width > 0) bar = static_cast<int>(i);
		else if (control.name == DetailsTabs) details.push_back(i);
		else if (control.kind == Kind::ListItem) games.push_back(i);
		else if (control.name.ends_with(LowersEnd) && Has(controls, control.name.substr(0, control.name.size() - LowersEnd.size()) + std::string(RaisesEnd))) {
			layout.leftOut.push_back(static_cast<int>(i));
			layout.values = true;
		} else if (Among(Under, control.name) || control.name == MainTabs) under.push_back(i);
		else own.push_back(i);
	}
	const auto list = [&](std::string_view id, std::string name, const std::vector<size_t>& which) {
		List made{.id = IdOf(id), .name = std::move(name)};
		for (const size_t i : which) Add(controls, ids, i, made);
		Open(controls, made);
		return made;
	};
	// The host's form ends in the button that hosts, whatever an update puts in it; after either form comes the way to
	// the other tab. The key that turns the tab says its name, so the two are one heading.
	auto form = list(hosting ? "host" : "find", bar >= 0 ? controls[static_cast<size_t>(bar)].text : std::string{},
		MenuPart::Ordered(controls, own, hosting ? std::span<const std::string_view>(HostForm) : Finding, hosting ? Host : std::string_view{}));
	form.section = IdOf(MainTabs);
	if (bar >= 0) {
		const int open = controls[static_cast<size_t>(bar)].openTab;
		List tabs;
		Add(controls, ids, static_cast<size_t>(bar), tabs);
		for (const auto& tab : tabs.stops)
			if (tab.cell.x != open) form.stops.push_back(tab);
	}
	layout.lists.push_back(std::move(form));
	if (!hosting) {
		// The rows are in the loader's order, which is down the list.
		auto rows = list("games", strings.gamesHeading, MenuPart::Reading(controls, games));
		for (const auto& stop : rows.stops)
			if (controls[static_cast<size_t>(stop.control)].chosen) rows.opens = rows.chosen = stop.id;
		if (!rows.stops.empty()) layout.lists.push_back(std::move(rows));
		if (!details.empty()) layout.lists.push_back(list("game details", strings.gameDetails, details));
	}
	if (!under.empty()) layout.lists.push_back(list("under", strings.moreHeading, MenuPart::Ordered(controls, under, Under)));
	return layout;
}

Layout ReadFront(Controls controls, const MenuPart::Hand&) {
	const auto ids = MenuPart::Ids(controls);
	std::vector<size_t> all(controls.size());
	for (size_t i = 0; i < all.size(); ++i) all[i] = i;
	List list{.id = IdOf(controls.empty() ? std::string_view{} : controls.front().panel)};
	for (const size_t i : MenuPart::Ordered(controls, all, Forms)) Add(controls, ids, i, list);
	Open(controls, list);
	return {.lists = {std::move(list)}};
}

bool Raises(std::string_view name) { return name.ends_with(RaisesEnd) && name.size() > RaisesEnd.size(); }
std::string LowerOf(std::string_view raises) {
	return std::string(raises.substr(0, raises.size() - RaisesEnd.size())) + std::string(LowersEnd);
}
bool Tells(std::string_view front) {
	return !front.empty() && !front.ends_with("DirectJoinContainer") && !front.ends_with("JoinPasswordContainer");
}

std::string Stem(std::string_view name) {
	for (const std::string_view end : {RaisesEnd, LowersEnd, std::string_view{"Button"}, std::string_view{"Toggle"}, std::string_view{"Input"}, std::string_view{"Dropdown"}})
		if (name.ends_with(end) && name.size() > end.size()) { name.remove_suffix(end.size()); break; }
	return std::string(name);
}

std::string Spelled(std::string_view control) {
	std::string name = Stem(control);
	if (constexpr std::string_view Form = "Host"; name.starts_with(Form) && name.size() > Form.size()) name.erase(0, Form.size());
	std::string words;
	for (size_t i = 0; i < name.size(); ++i) {
		const auto upper = [&](size_t at) { return std::isupper(static_cast<unsigned char>(name[at])) != 0; };
		if (i && upper(i) && !upper(i - 1)) words += ' ';
		words += name[i];
	}
	return words;
}

std::string Row(std::string_view words) { return Parts(words, ", ", [](std::string_view part) { return !Dash(part); }); }
std::string WithoutHint(std::string_view caption, std::string_view hint) {
	if (hint.empty() || caption.size() <= hint.size() || !caption.ends_with(hint)) return std::string(caption);
	const std::string_view name = caption.substr(0, caption.size() - hint.size());
	return std::string(name.substr(0, name.find_last_not_of("., ") + 1));
}

std::string Summary(std::string_view words) {
	return Parts(words, "\xE2\x80\xA2", [](std::string_view part) {
		const size_t slash = part.find('/');
		const bool count = slash != std::string_view::npos && slash && slash + 1 < part.size()
			&& std::isdigit(static_cast<unsigned char>(part[slash - 1])) && std::isdigit(static_cast<unsigned char>(part[slash + 1]));
		return !Dash(part) && !count;
	});
}

std::string Page(const std::vector<std::string>& texts, bool headed) {
	constexpr size_t Headings = 2;
	std::string page;
	for (size_t i = 0; i < texts.size(); ++i) {
		if (headed && i >= Headings && i + 1 < texts.size() && texts[i] == texts[0] && texts[i + 1] == texts[1]) { ++i; continue; }
		page += (page.empty() ? "" : Phrase::Gap(page)) + texts[i];
	}
	return page;
}

void Wait::Begin(std::string_view front, uint64_t now) {
	since_ = now ? now : 1;
	front_ = front;
}

bool Wait::Look(std::string_view front, uint64_t now) {
	if (!since_) return false;
	if (front != front_) { End(); return false; }
	if (now - since_ < AnswerMs) return false;
	End();
	return true;
}
}
