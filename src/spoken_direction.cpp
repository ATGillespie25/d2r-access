#include "spoken_direction.h"

#include <atomic>
#include <cmath>
#include <numbers>

namespace D2RAccess::SpokenDirection {
namespace {
static_assert(Strings::ArrowWordCount == DirectionFrame::Ways && Strings::CompassPointCount == DirectionFrame::Ways,
	"a word and a compass point for every way the arrows walk");
static_assert(Strings::DirectionStyleCount == static_cast<size_t>(Style::Count), "a phrase for every style");
constexpr int ClockHours = static_cast<int>(Strings::ClockHourCount);
// Two arrows walk exactly halfway between two hours. All four pairs take the later one, so
// opposite ways stay six hours apart; the margin keeps rounding from splitting them.
constexpr double HalfHourMargin = 1e-9;
std::atomic<Style> g_style{Style::Arrows};
}

Style CurrentStyle() { return g_style.load(); }
void SetStyle(Style style) { if (style < Style::Count) g_style = style; }

int Bucket(CollisionWorld::Position offset, Style style) {
	const double turn = DirectionFrame::Bearing(offset) / (2 * std::numbers::pi);
	if (style == Style::Clock) {
		const int hour = static_cast<int>(std::floor(turn * ClockHours + 0.5 + HalfHourMargin));
		return (hour + ClockHours) % ClockHours;
	}
	return static_cast<int>((std::lround(turn * DirectionFrame::Ways) + DirectionFrame::Ways) % DirectionFrame::Ways);
}

const char* Of(CollisionWorld::Position offset, const Strings::Table& strings) {
	const Style style = CurrentStyle();
	const auto bucket = static_cast<size_t>(Bucket(offset, style));
	switch (style) {
	case Style::Clock: return strings.clockHours[bucket];
	case Style::Compass: return strings.compassPoints[bucket];
	default: return strings.arrowWords[bucket];
	}
}
}
