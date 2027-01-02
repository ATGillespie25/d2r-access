#include "feature_report.h"

#include "speech_strings.h"

#include <algorithm>
#include <cstdio>

namespace D2RAccess::FeatureReport {
namespace {
constexpr Groups Walking = Of(Group::Walking), Fighting = Of(Group::Fighting), Scanner = Of(Group::Scanner),
	KeyboardMenus = Of(Group::KeyboardMenus), Reading = Of(Group::Reading), Sounds = Of(Group::Sounds), Details = Of(Group::Details);

// A feature is named only when what it is there for is gone; the rest is a detail.
constexpr Entry Entries[] = {
	// Whether a menu is up is read from the widget tree, and without that answer no key plays and no cue sounds (play_screen.cpp).
	{"text", Walking | Fighting | Scanner | KeyboardMenus | Reading | Sounds},
	{"text-box", Reading}, {"captions", Reading}, {"native-focus", Reading}, {"grids", Reading}, {"tooltip", Reading},
	{"legends", Details}, {"links", Details}, {"rects", Details}, {"tabs", Details}, {"slots", Details}, {"list-rows", Details},
	{"notice", Details}, {"tomb", Details}, {"buttons", Details}, {"hit-chance", Details}, {"waypoint", Details},
	{"skill-grid", KeyboardMenus},
	{"menu-mouse", Details}, {"menu-clicks", Details}, {"typing", Details}, {"begin-edit", Details}, {"text-boxes", Details}, {"text-box-keys", Details}, {"values", Details}, {"classes", Details}, {"rows", Details},
	{"sort", Details}, {"stash-pages", Details}, {"belt", Details}, {"belt-fill", Details}, {"belt-rows", Details},
	{"skill-hand", Details}, {"skill-icons", Details}, {"skill-bar", Details}, {"skill-assign", Details}, {"skill-text", Details},
	// The ground, the monsters, and the player's own place among them, which the item reader finds for both.
	{"world", Walking | Fighting | Scanner | Sounds},
	{"scan", Fighting | Scanner | Sounds}, {"items", Fighting | Scanner | Sounds},
	{"actions", Walking | Fighting}, {"skill-hotkey", Fighting},
	{"action-skill", Details}, {"action-stop", Details}, {"action-length", Details}, {"object-use", Details}, {"skill-return", Details}, {"swap", Details},
	{"weapon-set", Details}, {"hover", Details}, {"pad-approach", Details}, {"movement", Details}, {"left-markers", Details},
	{"rooms", Details}, {"automap", Details}, {"places", Details}, {"plate", Details}, {"immunities", Details}, {"corpse", Details},
	{"corpses", Details}, {"players", Details}, {"roster", Details}, {"roster-corpses", Details}, {"sockets", Details},
	{"town-npcs", Details}, {"npc-alerts", Details}, {"portals", Details}, {"pets", Details}, {"low-quality names", Details},
	{"item levels", Details}, {"cairn", Details}, {"eclipse", Details}, {"quest", Details}, {"quest-text", Details}, {"trade", Details},
	{"poison", Details}, {"mercenary", Details}, {"boss-life", Details}, {"gait", Details}, {"experience", Details}, {"host", Details}, {"held-place", Details},
};
}

std::span<const Entry> Table() { return Entries; }

std::optional<Groups> Find(std::string_view tag) {
	const auto entry = std::ranges::find(Entries, tag, &Entry::tag);
	return entry == std::end(Entries) ? std::nullopt : std::optional(entry->groups);
}

std::string Off(const Strings::Table& strings, Group group) {
	char phrase[200]{};
	std::snprintf(phrase, sizeof(phrase), strings.featuresOff, strings.featureGroups[static_cast<size_t>(group)]);
	return phrase;
}

std::string Phrase(const Strings::Table& strings, std::span<const std::string> tags) {
	static_assert(std::tuple_size_v<decltype(strings.featureGroups)> == static_cast<size_t>(Group::Count), "each group has its words");
	Groups off = 0;
	for (const auto& tag : tags) off |= Find(tag).value_or(Details);
	std::string names;
	for (size_t i = 0; i < strings.featureGroups.size(); ++i) {
		if (!(off & Of(static_cast<Group>(i)))) continue;
		if (!names.empty()) names += ", ";
		names += strings.featureGroups[i];
	}
	if (names.empty()) return {};
	char phrase[500]{};
	std::snprintf(phrase, sizeof(phrase), strings.featuresOff, names.c_str());
	return phrase;
}
}
