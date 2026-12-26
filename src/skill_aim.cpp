#include "skill_aim.h"

#include "auto_walk.h"
#include "teleport_aim.h"

#include <algorithm>
#include <cmath>

namespace D2RAccess::SkillAim {
Aim Choose(int skill, const Pointed& pointed, bool target) {
	if (SkillFacts::GoesAWay(skill)) {
		if (const auto& way = pointed.arrow ? pointed.arrow : pointed.back) return {Go::Way, *way};
		if (pointed.away) return {Go::NoFoes};
	}
	if (SkillFacts::MovesPlayer(skill)) return {target ? Go::Target : Go::NoTarget};
	if (Generated::SkillTargetsCorpse(skill)) return {Go::Corpse};
	return {SkillFacts::Fights(skill) ? Go::Fight : Go::Here};
}

std::optional<Position> Spot(const Radar::World& world, Position toward, double reach, bool straight) {
	const Position from = world.player, way{toward.x - from.x, toward.y - from.y};
	const double length = std::hypot(way.x, way.y);
	if (length < TeleportAim::MinHop) return std::nullopt;
	for (double far = std::min(length, reach); far >= TeleportAim::MinHop; far -= 1) {
		const Position at{std::round(from.x + way.x / length * far), std::round(from.y + way.y / length * far)};
		if (TeleportAim::Lands(world, static_cast<int>(at.x), static_cast<int>(at.y)) && (!straight || AutoWalk::Straight(world, from, at))) return at;
	}
	return std::nullopt;
}
}
