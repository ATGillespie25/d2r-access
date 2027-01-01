#include "skill_aim.h"

#include "auto_walk.h"
#include "away_course.h"
#include "teleport_aim.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>

namespace D2RAccess::SkillAim {
Aim Choose(int skill, const Pointed& pointed, std::optional<EntityModel::Kind> target) {
	if (SkillFacts::GoesAWay(skill)) {
		if (pointed.arrow) return {Go::Way, *pointed.arrow};
		if (pointed.back) return {Go::Way, *pointed.back, true};
		if (pointed.away) return {Go::NoFoes};
	}
	if (SkillFacts::MovesPlayer(skill)) return {target ? Go::Target : Go::NoTarget};
	if (Generated::SkillTargetsCorpse(skill)) return {Go::Corpse};
	using SkillFacts::Needs;
	switch (SkillFacts::NeedsOf(skill)) {
	case Needs::Target: return {target ? Go::Unit : Go::NoTarget};
	case Needs::Item:   return {target == EntityModel::Kind::Item ? Go::Unit : Go::NoTarget};
	case Needs::Friend: return {target == EntityModel::Kind::Player ? Go::Unit : Go::Here};
	case Needs::Own:    return {Go::NoTarget};
	case Needs::Enemy:
	case Needs::Nothing: break;
	}
	return {SkillFacts::Fights(skill) ? Go::Fight : Go::Here};
}

std::optional<Position> Spot(const CollisionWorld::World& world, Position toward, double reach, bool straight) {
	const Position from = world.player, way{toward.x - from.x, toward.y - from.y};
	const double length = std::hypot(way.x, way.y);
	if (length < TeleportAim::MinHop) return std::nullopt;
	for (double far = std::min(length, reach); far >= TeleportAim::MinHop; far -= 1) {
		const Position at{std::round(from.x + way.x / length * far), std::round(from.y + way.y / length * far)};
		if (TeleportAim::Lands(world, static_cast<int>(at.x), static_cast<int>(at.y)) && (!straight || AutoWalk::Straight(world, from, at))) return at;
	}
	return std::nullopt;
}

static_assert(FoeNear == BackAway::Watch::Near);

std::optional<Position> Escape(const CollisionWorld::World& world, int skill, Position way, const std::vector<Position>& foes, int levelTeleport) {
	const bool teleport = skill == TeleportAim::Skill;
	if (teleport && levelTeleport == TeleportAim::TeleportRefused) return std::nullopt;
	const Position from = world.player;
	const double reach = teleport ? TeleportAim::AxisReach : SpotReach;
	const Position farthest{from.x + way.x * reach, from.y + way.y * reach};
	std::vector<Position> within; // those that can be near a landing at all
	std::ranges::copy_if(foes, std::back_inserter(within), [&](const Position& foe) {
		return std::abs(foe.x - from.x) < reach + FoeNear && std::abs(foe.y - from.y) < reach + FoeNear;
	});
	std::optional<Position> best;
	std::array<double, 3> least{}; // how much too near an enemy, how far from the farthest point, how long
	const int side = static_cast<int>(reach), cx = static_cast<int>(from.x), cy = static_cast<int>(from.y);
	for (int y = cy - side; y <= cy + side; ++y) {
		for (int x = cx - side; x <= cx + side; ++x) {
			const Position at{static_cast<double>(x), static_cast<double>(y)};
			const double dx = at.x - from.x, dy = at.y - from.y, hop = std::hypot(dx, dy);
			if (dx * way.x + dy * way.y <= 0 || hop < TeleportAim::MinHop || (!teleport && hop > reach)) continue;
			if (const int room = world.RoomAt(x, y); room < 0 || (teleport && !world.rooms[static_cast<size_t>(room)].nearPlayer)) continue;
			double clear = FoeNear;
			for (const Position& foe : within) clear = std::min(clear, std::hypot(foe.x - at.x, foe.y - at.y));
			const std::array score{FoeNear - clear, std::hypot(farthest.x - at.x, farthest.y - at.y), hop};
			if ((best && !(score < least)) || !TeleportAim::Lands(world, x, y)) continue;
			if (teleport && levelTeleport == TeleportAim::TeleportInSight && !TeleportAim::ClearLine(world, from, at)) continue;
			if (SkillFacts::StrikesOnTheMove(skill) && !AutoWalk::Straight(world, from, at)) continue;
			best = at;
			least = score;
		}
	}
	return best;
}
}
