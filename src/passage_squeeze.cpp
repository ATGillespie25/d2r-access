#include "passage_squeeze.h"

#include <algorithm>

namespace D2RAccess::PassageSqueeze {
bool Contact(const CollisionWorld::World& world, CollisionWorld::Position push) {
	const double length = std::hypot(push.x, push.y);
	if (!(length > 0)) return false;
	const double ux = push.x / length, uy = push.y / length;
	// Screen up, down, left and right are world diagonals, whose wall can be
	// ContactCells away on an axis and so farther than that along the push.
	const double reach = ContactCells / std::max(std::abs(ux), std::abs(uy));
	const double x = world.player.x + world.subtileFraction.x, y = world.player.y + world.subtileFraction.y;
	// Off the map is a wall too: the game reads a cell outside every room as 0x27,
	// WALL included (docs/collision-semantics.md), the borders of the outdoor areas.
	const auto blocks = [](CollisionWorld::State state) { return state != CollisionWorld::State::Open; };
	for (double along = ContactStep; along <= reach; along += ContactStep) {
		const int cellX = static_cast<int>(std::floor(x + along * ux));
		const int cellY = static_cast<int>(std::floor(y + along * uy));
		if (blocks(world.Cell(cellX, cellY, CollisionWorld::Layer::Terrain))) return true;
		// The body one step on, a cell narrower: a ragged border can refuse it beside the line.
		if (along >= 1 && along <= reach - 1 && blocks(world.Body(cellX, cellY, CollisionWorld::Layer::Terrain))) return true;
	}
	return false;
}

uint8_t Squeezes(const CollisionWorld::World& world) {
	uint8_t ways = 0;
	for (int way = 0; way < 4; ++way) {
		const double angle = way * std::numbers::pi / 4;
		const CollisionWorld::Position across{-std::sin(angle), std::cos(angle)};
		if (Contact(world, across) && Contact(world, {-across.x, -across.y})) ways |= static_cast<uint8_t>((1u << way) | (1u << (way + 4)));
	}
	return ways;
}
}
