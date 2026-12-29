#include "free_probe.h"
#include "test_support.h"

#include <vector>

// Which differences between the game's word and ours get a line, and how many.
using namespace D2RAccess::FreeProbe;

namespace {
struct Said { uint64_t at = 0; Watch::Line line; };
// Updates every 16 ms up to `until`; `game` and `ours` say what each answers then.
std::vector<Said> Run(uint64_t until, auto game, auto ours) {
	Watch watch;
	std::vector<Said> said;
	for (uint64_t now = 1000; now <= 1000 + until; now += 16)
		if (const auto line = watch.Look(game(now - 1000), ours(now - 1000), now)) said.push_back({now - 1000, *line});
	return said;
}
constexpr auto Always = [](bool value) { return [value](uint64_t) -> std::optional<bool> { return value; }; };
constexpr auto Within = [](uint64_t from, uint64_t to, bool value) { return [=](uint64_t at) { return (at >= from && at < to) == value; }; };
}

int main() {
	Check(Run(5000, Always(true), Within(0, 9000, true)).empty() && Run(5000, Always(false), Within(0, 9000, false)).empty(), "agreeing they are not worth a word");
	{
		const auto said = Run(5000, Always(true), Within(320, 640, false));
		Check(said.size() == 1 && said[0].line.over && said[0].line.ms == 320 && !said[0].line.ours && said[0].at == 640, "one difference is one line, as it ends, with its length");
	}
	Check(Run(5000, Always(true), Within(320, 352, false)).empty(), "less than a step of the game is none");
	{
		const auto said = Run(9000, Always(false), Within(320, 9999, true));
		Check(said.size() == 1 && !said[0].line.over && said[0].line.ms >= LongMs && said[0].line.ours, "one that stays is told once while it lasts");
	}
	{
		const auto said = Run(5000, Always(true), Within(320, 2560, false));
		Check(said.size() == 1 && !said[0].line.over, "and not again as it ends");
	}
	{
		// The game free and we not, then the other way round with nothing between.
		const auto said = Run(1000, [](uint64_t at) -> std::optional<bool> { return at < 480; }, Within(480, 9999, true));
		Check(said.size() == 1 && said[0].line.over && !said[0].line.ours && said[0].line.ms == 480, "turned round it is another one");
	}
	{
		const auto said = Run(5000, [](uint64_t at) -> std::optional<bool> { return at < 320 ? std::optional(true) : std::nullopt; }, Within(0, 9999, false));
		Check(said.size() == 1 && said[0].line.ms == 320, "an answer that can't be had ends it");
	}
	{
		// Differing at every other update.
		int turn = 0;
		Check(Run(5000, [&](uint64_t) -> std::optional<bool> { return ++turn % 2 == 0; }, Within(0, 9999, true)).empty(), "never a line each frame");
	}
	Passed();
}
