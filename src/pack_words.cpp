#include "pack_words.h"

#include "monster_plate.h"

#include <algorithm>
#include <cstdio>

namespace D2RAccess::PackWords {
namespace {
// The name most of them go by, ties to the nearest; `but` is not counted.
std::string Crowd(std::span<const EntityModel::Entity* const> living, const EntityModel::Entity* but) {
	const EntityModel::Entity* most = nullptr;
	std::ptrdiff_t count = 0;
	for (const auto* member : living) {
		if (member == but) continue;
		const auto same = std::ranges::count_if(living, [&](const auto* other) { return other != but && other->name == member->name; });
		if (same > count) { most = member; count = same; }
	}
	return most ? most->name : std::string{};
}
std::string Count(const Strings::Table& strings, const std::string& name, size_t count) {
	char text[512]{};
	std::snprintf(text, sizeof text, strings.packCount, name.c_str(), static_cast<int>(count));
	return text;
}
}

std::optional<Words> Of(std::span<const EntityModel::Entity* const> living, const EntityModel::Entity* boss, bool aimedAtBoss,
	const Strings::Table& strings) {
	if (living.size() < 2) return std::nullopt;
	if (!boss) return Words{{}, Count(strings, Crowd(living, nullptr), living.size()), {}};
	// A champion, or a boss named as the crowd is, is one of the crowd: its rank sets it apart.
	const std::string others = Crowd(living, boss);
	if ((boss->enemy.flags & MonsterPlate::FlagChampion && !boss->enemy.boss) || boss->name == others)
		return Words{boss->enemy.rank, Count(strings, Crowd(living, nullptr), living.size()), {}};
	const std::string counted = Count(strings, others, living.size() - 1);
	if (aimedAtBoss) return Words{{}, boss->name + strings.listSeparator + counted, {}};
	return Words{{}, counted, boss->name};
}
}
