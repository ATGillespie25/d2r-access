#include "situation_command.h"

#include "body_state.h"
#include "combat_target.h"
#include "direction_frame.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdlib>
#include <vector>

namespace D2RAccess::SituationCommand {
namespace {
using SituationFacts::Facts;
using SituationFacts::Thing;

constexpr Row Table[] = {
	{Kind::Place, "place", {Parameter::Level}},
	{Kind::Clear, "clear", {}},
	{Kind::Monster, "monster", {Parameter::Monster, Parameter::Count, Parameter::Direction, Parameter::Distance}},
	{Kind::ItemGround, "item", {Parameter::Item}},
	{Kind::ItemBag, "item", {Parameter::Item}},
	{Kind::BagFull, "bag", {Parameter::Item}},
	{Kind::BagEmpty, "bag", {}},
	{Kind::Life, "life", {Parameter::Percent}},
	{Kind::SkillPoints, "skill-points", {Parameter::Points}},
	{Kind::Gold, "gold", {Parameter::Amount}},
	{Kind::Rank, "character-level", {Parameter::Rank}},
	{Kind::Dead, "dead", {}},
};
constexpr std::string_view Ways[] = {"up", "up-right", "right", "down-right", "down", "down-left", "left", "up-left"};
// What a bag is filled with: the chipped amethyst, 1 by 1, which is not stacked and no belt takes.
constexpr std::string_view Filler = "gcv";
constexpr int MostGroups = 10, MostDistance = 40, MostPoints = 99; // policy: more asks for a mistake
// MEASURED 2026-12-31: of 90 the game showed 180, of 500 and 9000 what was asked. INFERRED: a sum that fits in a byte is told as an addition too.
constexpr int LeastGold = 256;
constexpr int MostGold = 10000; // policy: what a character of level 1 may carry, which the game allows at every level
constexpr int MostRank = 99;
// Points of life that came back before a set-up was seen: 4 of 93 in the camp (seen 2026-12-31), and one to spare.
constexpr int MostRegained = 5;

std::optional<int> Number(std::string_view text, int least, int most) {
	int value = 0;
	const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
	if (error != std::errc{} || end != text.data() + text.size() || value < least || value > most) return std::nullopt;
	return value;
}
std::vector<std::string_view> Words(std::string_view text) {
	std::vector<std::string_view> words;
	while (true) {
		const size_t space = text.find(' ');
		words.push_back(text.substr(0, space));
		if (space == std::string_view::npos) return words;
		text.remove_prefix(space + 1);
	}
}
bool All(std::string_view text, std::string_view others) {
	return !text.empty() && std::ranges::all_of(text, [&](char c) {
		return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || others.find(c) != std::string_view::npos;
	});
}
bool Code(std::string_view text) {
	return text.size() <= 4 && All(text, "") && std::ranges::none_of(text, [](char c) { return c >= 'A' && c <= 'Z'; });
}

std::string Point(std::pair<int, int> at) { return std::to_string(at.first) + "," + std::to_string(at.second); }
std::optional<std::pair<int, int>> PointOf(std::string_view text) {
	const size_t comma = text.find(',');
	if (comma == std::string_view::npos) return std::nullopt;
	const auto x = Number(text.substr(0, comma), 1, 1 << 20), y = Number(text.substr(comma + 1), 1, 1 << 20);
	if (!x || !y) return std::nullopt;
	return std::pair{*x, *y};
}

int Apart(const Thing& thing, std::pair<int, int> from) { return (std::max)(std::abs(thing.x - from.first), std::abs(thing.y - from.second)); }

bool OnScreen(const Thing& player, const Thing& thing) {
	return CombatTarget::OnScreen({static_cast<double>(player.x), static_cast<double>(player.y)}, {static_cast<double>(thing.x), static_cast<double>(thing.y)});
}

// Counts both, and takes into the verdict the new ones of `now` that `wanted` takes.
template<class Wanted>
void New(Verdict& verdict, const std::optional<std::vector<Thing>>& before, const std::optional<std::vector<Thing>>& now, size_t least, Wanted wanted) {
	if (!before || !now) return;
	verdict.before = static_cast<int>(before->size());
	verdict.now = static_cast<int>(now->size());
	for (const auto& each : *now) if (std::ranges::find(*before, each.id, &Thing::id) == before->end() && wanted(each)) {
		if (verdict.ids.empty()) verdict.at = {each.x, each.y};
		verdict.ids.push_back(each.id);
	}
	verdict.shows = verdict.ids.size() >= least;
}
}

std::span<const Row> Rows() { return Table; }

std::optional<Setup> Parse(std::string_view text) {
	const auto words = Words(text);
	const auto size = words.size();
	Setup setup;
	if (words[0] == "clear" || words[0] == "dead") {
		setup.kind = words[0] == "clear" ? Kind::Clear : Kind::Dead;
		return size == 1 ? std::optional(setup) : std::nullopt;
	}
	if (words[0] == "place" && (size == 2 || size == 3) && All(words[1], "-")) {
		setup.kind = Kind::Place;
		setup.name = words[1];
		if (size == 3 && !(setup.at = PointOf(words[2]))) return std::nullopt;
		return setup;
	}
	if (words[0] == "monster" && size >= 4) {
		setup.kind = Kind::Monster;
		setup.name = words[1];
		setup.still = words[size - 1] == "still";
		const size_t end = size - setup.still;
		if (!All(setup.name, "_") || (end != 4 && end != 5)) return std::nullopt;
		const auto groups = end == 5 ? Number(words[2], 1, MostGroups) : std::optional(1);
		const auto way = std::ranges::find(Ways, words[end - 2]);
		const auto distance = Number(words[end - 1], 1, MostDistance);
		if (!groups || way == std::end(Ways) || !distance) return std::nullopt;
		setup.number = *groups;
		setup.way = static_cast<Way>(way - Ways);
		setup.distance = *distance;
		return setup;
	}
	if (words[0] == "item" && size >= 3 && size <= 5 && Code(words[1])) {
		setup.name = words[1];
		if (size == 3 && words[2] == "ground") {
			setup.kind = Kind::ItemGround;
			return setup;
		}
		setup.kind = Kind::ItemBag;
		setup.identified = size < 5;
		if (!setup.identified && words[3] != "unidentified") return std::nullopt;
		const auto item = TestCommand::ParseItem(std::string(size >= 4 ? words[2] : "normal") + " " + setup.name + " " + std::string(words[size - 1]));
		if (!item) return std::nullopt;
		setup.quality = item->quality;
		return setup;
	}
	if (words[0] == "bag" && (size == 2 || size == 3) && words[1] == "full") {
		setup.kind = Kind::BagFull;
		setup.name = size == 3 ? words[2] : Filler;
		return Code(setup.name) ? std::optional(setup) : std::nullopt;
	}
	if (words[0] == "bag" && size == 2 && words[1] == "empty") {
		setup.kind = Kind::BagEmpty;
		return setup;
	}
	if ((words[0] == "life" || words[0] == "skill-points") && size == 2) {
		const bool life = words[0] == "life";
		const auto number = Number(words[1], 1, life ? 100 : MostPoints);
		if (!number) return std::nullopt; // life 0 is `dead`
		setup.kind = life ? Kind::Life : Kind::SkillPoints;
		setup.number = *number;
		return setup;
	}
	if ((words[0] == "gold" || words[0] == "character-level") && size == 2) {
		const bool gold = words[0] == "gold";
		const auto number = Number(words[1], gold ? LeastGold : 2, gold ? MostGold : MostRank);
		if (!number) return std::nullopt;
		setup.kind = gold ? Kind::Gold : Kind::Rank;
		setup.number = *number;
		return setup;
	}
	return std::nullopt;
}

std::string Slug(std::string_view name) {
	std::string slug;
	bool gap = false;
	for (char c : name) {
		if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
		if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) {
			if (gap && !slug.empty()) slug += '-';
			slug += c;
			gap = false;
		} else if (c != '\'') gap = true; // "Tal Rasha's" is "tal-rashas"
	}
	return slug;
}

std::pair<int, int> Toward(std::pair<int, int> from, Way way, int distance) {
	const int turn = static_cast<int>(way);
	const auto heading = DirectionFrame::Heading({turn == 7 || turn <= 1, turn >= 1 && turn <= 3, turn >= 3 && turn <= 5, turn >= 5});
	return {from.first + static_cast<int>(std::lround(heading.x * distance)), from.second + static_cast<int>(std::lround(heading.y * distance))};
}

int LifePoints(int most, int percent) { return (std::max)(1, (most * percent + 99) / 100); }

std::string Line(const Setup& setup, const Where& where, bool back) {
	switch (setup.kind) {
	case Kind::Place: return "goto " + std::to_string(where.level) + (setup.at ? "," + Point(*setup.at) : "");
	case Kind::Clear: return back ? "goto " + std::to_string(where.level) + "," + Point(where.spot) : "cheat skillTestCleanup";
	// Idle is the one AI name that was seen to make a monster stand; of a group only the first gets it.
	case Kind::Monster:
		return "cheat mspawn " + setup.name + "," + std::to_string(setup.number) + (setup.still ? ",Idle" : "") + " @ " + Point(where.spot);
	// Never createItem: onto the ground it ended the game.
	case Kind::ItemGround: return "cheat spawn " + setup.name + ",num=1";
	case Kind::Life: return "cheat sethealth " + std::to_string(where.points);
	case Kind::SkillPoints: return "cheat skillpoints " + std::to_string(setup.number);
	case Kind::Gold: return "cheat stat gold," + std::to_string(setup.number);
	case Kind::Rank: return "cheat level " + std::to_string(setup.number);
	case Kind::Dead: return "cheat killme";
	case Kind::ItemBag:
	case Kind::BagFull:
	case Kind::BagEmpty: break;
	}
	return {};
}

Verdict Judge(const Setup& setup, const Where& where, const Facts& before, const Facts& now, bool back) {
	Verdict verdict;
	const bool there = now.level && *now.level == where.level && now.player;
	const auto coded = [&](const Thing& thing) { return thing.code == setup.name; };
	switch (setup.kind) {
	case Kind::Place:
		verdict.now = now.level.value_or(0);
		verdict.shows = there && (!setup.at || Apart(*now.player, *setup.at) <= 1);
		break;
	case Kind::Clear: {
		if (back) {
			verdict.shows = there && Apart(*now.player, where.spot) <= SpotSlack;
			break;
		}
		if (!now.player || !now.enemies || !now.ground) break;
		const auto seen = [&](const Thing& thing) { return OnScreen(*now.player, thing); };
		verdict.now = static_cast<int>(std::ranges::count_if(*now.enemies, seen) + std::ranges::count_if(*now.ground, seen));
		verdict.shows = verdict.now == 0;
		break;
	}
	// The count is of groups, so there may be more.
	case Kind::Monster:
		New(verdict, before.enemies, now.enemies, static_cast<size_t>(setup.number), [&](const Thing& thing) { return Apart(thing, where.spot) <= SpotSlack; });
		break;
	case Kind::ItemGround: New(verdict, before.ground, now.ground, 1, coded); break;
	case Kind::ItemBag: New(verdict, before.bag, now.bag, 1, coded); break;
	case Kind::Life: {
		if (!now.life) break;
		verdict.before = before.life ? before.life->now : 0;
		verdict.now = now.life->now;
		// Some life can be back by the first look: less than asked is wrong, and so is more that never fell.
		const int over = now.life->now - where.points;
		verdict.shows = std::abs(over) <= 1 || (over > 0 && over <= MostRegained && before.life && now.life->now < before.life->now);
		break;
	}
	case Kind::SkillPoints:
		if (!before.skills || !now.skills) break;
		verdict.before = *before.skills;
		verdict.now = *now.skills;
		verdict.shows = *now.skills == *before.skills + setup.number;
		break;
	case Kind::Gold:
	case Kind::Rank: {
		const auto of = [&](const Facts& facts) { return setup.kind == Kind::Gold ? facts.gold : facts.rank; };
		verdict.before = of(before).value_or(0);
		verdict.now = of(now).value_or(0);
		verdict.shows = of(now) == setup.number;
		break;
	}
	case Kind::Dead:
		verdict.now = now.mode.value_or(-1);
		verdict.shows = now.mode && BodyState::BodyOf(static_cast<uint32_t>(*now.mode)) == BodyState::Body::Down;
		break;
	case Kind::BagEmpty:
		if (!now.bag) break;
		verdict.before = before.bag ? static_cast<int>(before.bag->size()) : 0;
		verdict.now = static_cast<int>(now.bag->size());
		verdict.shows = now.bag->empty();
		break;
	case Kind::BagFull: break; // by the cells taken, which the service counts
	}
	return verdict;
}
}
