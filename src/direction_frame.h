#pragma once

#include "collision_world.h"

#include <cmath>

// The frame every spoken direction and the arrow keys share, in the world's own
// coordinates and square to its grid, so walls, corridors and doorways run along it.
// It says nothing of where a sound is placed: pan and pitch follow the screen (collision_world.h).
// docs/speech-design.md#spoken-directions
namespace D2RAccess::DirectionFrame {
using CollisionWorld::Position;

// The world step the up arrow walks: the top right corner of the screen. World X is
// drawn down and right, Y down and left. This is the one place that picks the corner.
inline constexpr Position Up{0, -1};
// Each a quarter turn clockwise on the screen from the one before.
inline constexpr Position Right{-Up.y, Up.x}, Down{-Right.y, Right.x}, Left{-Down.y, Down.x};

// The ways the arrows walk: each key, and each pair of neighbours.
inline constexpr int Ways = 8;

inline constexpr double Along(Position offset, Position way) { return offset.x * way.x + offset.y * way.y; }
// The clockwise turn from up to a world offset, in radians, from -pi to pi; 0 for no offset.
inline double Bearing(Position offset) { return std::atan2(Along(offset, Right), Along(offset, Up)); }

struct Arrows { bool up = false, right = false, down = false, left = false; };
// The unit world step the held arrows ask for; zero when none is held or they cancel out.
inline Position Heading(Arrows held) {
	Position heading;
	const auto add = [&heading](bool key, Position way) { if (key) { heading.x += way.x; heading.y += way.y; } };
	add(held.up, Up); add(held.right, Right); add(held.down, Down); add(held.left, Left);
	const double length = std::hypot(heading.x, heading.y);
	return length > 0.01 ? Position{heading.x / length, heading.y / length} : Position{};
}
}
