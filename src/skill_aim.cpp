#include "skill_aim.h"

#include "auto_walk.h"
#include "teleport_aim.h"

#include <algorithm>
#include <cmath>

namespace D2RAccess::SkillAim {
Aim Choose(int skill, const std::optional<Position>& arrow, const std::optional<Position>& away, bool target) {
	const auto& way = arrow ? arrow : away;
	if (SkillFacts::MovesPlayer(skill)) {
		if (way) return {Go::Way, *way};
		return {target ? Go::Target : Go::NoTarget};
	}
	if (SkillFacts::StrikesOnTheMove(skill) && way) return {Go::Way, *way};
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
