#include "spoken_direction.h"
#include "test_support.h"

#include <array>
#include <cmath>
#include <numbers>
#include <string>

using namespace D2RAccess;
using DirectionFrame::Arrows;
using DirectionFrame::Heading;
using CollisionWorld::Position;
using SpokenDirection::Style;

namespace {
const Strings::Table& English = Strings::For(Strings::Language::enUS);

std::string Said(Position offset, Style style) {
	SpokenDirection::SetStyle(style);
	const std::string said = SpokenDirection::Of(offset, English);
	SpokenDirection::SetStyle(Style::Arrows);
	return said;
}

// The frame against the game's projection (CollisionWorld::ScreenOffset, x right and y down).
void Corner() {
	const auto up = CollisionWorld::ScreenOffset(DirectionFrame::Up), right = CollisionWorld::ScreenOffset(DirectionFrame::Right);
	const auto down = CollisionWorld::ScreenOffset(DirectionFrame::Down), left = CollisionWorld::ScreenOffset(DirectionFrame::Left);
	Check(up.x > 0 && up.y < 0, "up is the top right corner of the screen");
	Check(right.x > 0 && right.y > 0, "right is the bottom right");
	Check(down.x < 0 && down.y > 0, "down is the bottom left");
	Check(left.x < 0 && left.y < 0, "left is the top left");
	Check(DirectionFrame::Up.x == 0 && DirectionFrame::Up.y == -1 && DirectionFrame::Right.x == 1 && DirectionFrame::Right.y == 0,
		"up is world Y decreasing, right world X increasing");
}

struct Way { Arrows held; Position world; const char* arrows; const char* compass; const char* clock; };
constexpr std::array<Way, 8> Ways{{
	{{.up = true}, {0, -1}, "up", "north", "12 o'clock"},
	{{.up = true, .right = true}, {1, -1}, "up right", "northeast", "2 o'clock"},
	{{.right = true}, {1, 0}, "right", "east", "3 o'clock"},
	{{.right = true, .down = true}, {1, 1}, "down right", "southeast", "5 o'clock"},
	{{.down = true}, {0, 1}, "down", "south", "6 o'clock"},
	{{.down = true, .left = true}, {-1, 1}, "down left", "southwest", "8 o'clock"},
	{{.left = true}, {-1, 0}, "left", "west", "9 o'clock"},
	{{.up = true, .left = true}, {-1, -1}, "up left", "northwest", "11 o'clock"},
}};

void EightWays() {
	Check(SpokenDirection::CurrentStyle() == Style::Arrows, "directions are said as arrow keys unless the player chose otherwise");
	for (const auto& way : Ways) {
		const std::string name = way.arrows;
		Check(Said(way.world, Style::Arrows) == way.arrows, name + ": the arrow word of a world offset");
		Check(Said(way.world, Style::Compass) == way.compass, name + ": its compass point");
		Check(Said(way.world, Style::Clock) == way.clock, name + ": its hour");
		Check(Said({way.world.x * 37, way.world.y * 37}, Style::Clock) == way.clock, name + ": the same hour however far");
		const auto walked = Heading(way.held);
		Check(std::abs(std::hypot(walked.x, walked.y) - 1) < 1e-9, name + ": the keys ask for a step of one length");
		Check(walked.x * way.world.y == walked.y * way.world.x && walked.x * way.world.x + walked.y * way.world.y > 0,
			name + ": the keys walk that world offset");
		Check(Said(walked, Style::Arrows) == way.arrows && Said(walked, Style::Compass) == way.compass,
			name + ": the word names the very keys that walk that way");
		Check(std::string(SpokenDirection::Of(walked, English)) == way.arrows, name + ": and is what is said by default");
	}
	const auto none = Heading({}), opposite = Heading({.up = true, .down = true}), three = Heading({.up = true, .down = true, .left = true});
	Check(none.x == 0 && none.y == 0 && opposite.x == 0 && opposite.y == 0, "no arrow, or two opposite ones, walk nowhere");
	Check(Said(three, Style::Arrows) == "left", "opposite arrows cancel and the third one walks");
}

// Clockwise from up in twelfths of a turn, off the halves two arrows walk along.
void TwelveHours() {
	for (int hour = 0; hour < 12; ++hour) {
		const double turn = hour * std::numbers::pi / 6;
		const Position offset{std::sin(turn) * 40, -std::cos(turn) * 40};
		Check(Said(offset, Style::Clock) == English.clockHours[static_cast<size_t>(hour)], "hour " + std::to_string(hour) + " of the clock");
	}
}

// An offset a little off an axis is the one arrow that walks nearly there.
void Nearest() {
	Check(Said({12, -3}, Style::Arrows) == "right" && Said({-3, -12}, Style::Arrows) == "up", "a lean of 14 degrees is still one arrow");
	Check(Said({12, -8}, Style::Arrows) == "up right", "one of 34 degrees is two");
}

// The number a style is saved under must not change under a player who chose it.
void SavedStyles() {
	Check(static_cast<int>(Style::Compass) == 0 && static_cast<int>(Style::Clock) == 1 && static_cast<int>(Style::Arrows) == 2,
		"a saved compass or clock setting still means what it did");
	Check(std::string(English.directionStyles[2]) == "Directions: arrow keys", "and each names itself in the settings list");
}

void EveryLocale() {
	for (size_t i = 0; i < Strings::LanguageCount; ++i) {
		const auto language = static_cast<Strings::Language>(i);
		const auto& words = Strings::For(language).arrowWords;
		for (size_t a = 0; a < words.size(); ++a)
			for (size_t b = a + 1; b < words.size(); ++b)
				Check(std::string(words[a]) != words[b], std::string(Strings::LocaleCode(language)) + ": every way has its own words");
	}
}
}

int main() {
	Corner();
	EightWays();
	TwelveHours();
	Nearest();
	SavedStyles();
	EveryLocale();
	Passed();
}
