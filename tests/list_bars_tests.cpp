#include "list_bars.h"
#include "test_support.h"

using namespace D2RAccess::ListBars;

int main() {
	// The multiplayer window with PLAYERS open: the games, the players and the players' bar (MEASURED 2026-12-30).
	const Span games{547, 1015}, players{1056, 1352};
	const Span window[] = {games, players};
	const int playersBar[] = {1358};
	Check(!BarOf(window, 0, playersBar), "the bar of the list beside it is not the games'");
	Check(BarOf(window, 1, playersBar) == 0, "but the players'");
	const int gamesBar[] = {1021};
	Check(BarOf(window, 0, gamesBar) == 0 && !BarOf(window, 1, gamesBar), "nor the other way round");
	const int both[] = {1358, 1021};
	Check(BarOf(window, 0, both) == 1 && BarOf(window, 1, both) == 0, "each has its own when both are too long");

	const Span nested[] = {{100, 700}, {120, 640}};
	const int one[] = {705};
	Check(BarOf(nested, 0, one) == 0 && BarOf(nested, 1, one) == 0, "a list inside another goes by the same bar");
	const Span alone[] = {{100, 700}};
	Check(BarOf(alone, 0, one) == 0 && !BarOf(alone, 0, {}), "a list alone has whatever bar there is");
	Passed();
}
