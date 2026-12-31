#include "situation_facts.h"

#include <algorithm>
#include <cstdlib>
#include <utility>

namespace D2RAccess::SituationFacts {
namespace {
std::string Said(const std::optional<int>& number) { return number ? std::to_string(*number) : "?"; }
std::string Said(const std::optional<Meter>& meter) { return meter ? std::to_string(meter->now) + "/" + std::to_string(meter->most) : "?"; }
std::string Place(const Thing& thing) { return std::to_string(thing.x) + "," + std::to_string(thing.y); }
std::string Said(const std::optional<Thing>& thing) { return thing ? Place(*thing) : "?"; }
std::string Whole(const Thing& thing) {
	return "id=" + std::to_string(thing.id) + " " + thing.name + (thing.life < 0 ? "" : " " + std::to_string(thing.life) + "%") + " at " + Place(thing);
}
std::string List(const char* what, const std::optional<std::vector<Thing>>& things, const std::optional<Thing>& from) {
	std::string text = std::string(" ") + what + "=" + (things ? std::to_string(things->size()) : "?");
	if (!things || things->empty()) return text;
	auto near = *things;
	if (from) {
		const auto distance = [&](const Thing& each) { return (std::max)(std::abs(each.x - from->x), std::abs(each.y - from->y)); };
		std::ranges::stable_sort(near, {}, distance);
	}
	if (near.size() > Listed) near.resize(Listed);
	std::string list;
	for (const auto& each : near) list += (list.empty() ? "" : "; ") + Whole(each);
	return text + " [" + list + "]";
}
bool Has(const std::vector<Thing>& things, uint32_t id) { return std::ranges::find(things, id, &Thing::id) != things.end(); }
}

std::string Text(const Facts& facts) {
	return "level=" + Said(facts.level) + " at=" + Said(facts.player) + " mode=" + Said(facts.mode) + " life=" + Said(facts.life) + " mana=" + Said(facts.mana)
		+ " character-level=" + Said(facts.rank) + " stat-points=" + Said(facts.attributes) + " skill-points=" + Said(facts.skills) + " gold=" + Said(facts.gold)
		+ List("enemies", facts.enemies, facts.player) + List("ground", facts.ground, facts.player) + List("bag", facts.bag, std::nullopt);
}

void Watch::Begin(Facts before) {
	*this = {};
	before_ = std::move(before);
	left_ = Updates;
}

void Watch::Tell(std::vector<std::string>& lines, const char* what, bool& told, const std::string& before, const std::string& now) {
	if (told || now == before || now == "?") return; // unreadable for an update, as while a level loads, is no change
	told = true;
	lines.push_back(std::string(what) + " " + before + " -> " + now);
}

void Watch::Compare(std::vector<std::string>& lines, const char* what, std::vector<uint32_t>& told, const std::optional<std::vector<Thing>>& before,
	const std::optional<std::vector<Thing>>& now) {
	if (!before || !now) return;
	const auto once = [&](const Thing& thing, const char* how) {
		if (std::ranges::find(told, thing.id) != told.end()) return;
		told.push_back(thing.id);
		lines.push_back(std::string(what) + " " + how + " " + Whole(thing));
	};
	for (const auto& each : *now) if (!Has(*before, each.id)) once(each, "new");
	for (const auto& each : *before) if (!Has(*now, each.id)) once(each, "gone");
}

std::vector<std::string> Watch::Next(const Facts& now, unsigned turns) {
	if (!left_) return {};
	const unsigned updates = Updates - --left_;
	std::vector<std::string> lines;
	Tell(lines, "level", level_, Said(before_.level), Said(now.level));
	Tell(lines, "place", place_, Said(before_.player), Said(now.player));
	Tell(lines, "mode", mode_, Said(before_.mode), Said(now.mode));
	Tell(lines, "life", life_, Said(before_.life), Said(now.life));
	Tell(lines, "mana", mana_, Said(before_.mana), Said(now.mana));
	Tell(lines, "character level", rank_, Said(before_.rank), Said(now.rank));
	Tell(lines, "stat points", attributes_, Said(before_.attributes), Said(now.attributes));
	Tell(lines, "skill points", skills_, Said(before_.skills), Said(now.skills));
	Tell(lines, "gold", gold_, Said(before_.gold), Said(now.gold));
	Compare(lines, "enemy", enemies_, before_.enemies, now.enemies);
	Compare(lines, "ground", ground_, before_.ground, now.ground);
	Compare(lines, "bag", bag_, before_.bag, now.bag);
	for (auto& line : lines) line = "after " + std::to_string(updates) + " updates and " + std::to_string(turns) + " turns of the game: " + line;
	return lines;
}
}
