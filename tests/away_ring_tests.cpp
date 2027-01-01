#include "back_away_chase.h"

#include <chrono>
#include <iostream>
#include <numbers>

// S with enemies all round: the gap it runs through, whom it says to cut through, and the ground seen before.
namespace {
using Known = std::function<bool(Position)>;

// A look, with each enemy's cell shut to the body as the game has it.
Found Look(World world, const std::vector<Foe>& foes, const std::vector<Foe>& beyond = {}, const Found* last = nullptr, const Known& known = {}) {
	const auto grid = GridOf(world);
	for (const auto* list : {&foes, &beyond})
		for (const auto& foe : *list) {
			auto& room = world.rooms.front();
			room.cells[static_cast<size_t>(std::lround(foe.at.y)) * room.width + static_cast<size_t>(std::lround(foe.at.x))] |= 0x1100;
		}
	return Find({world, grid, nullptr, known}, foes, beyond, last);
}
// Foes `spacing` degrees apart round a place, bearing 0 being world +X, without those `hole` takes.
std::vector<Foe> Ring(int count, double radius, const std::function<bool(int)>& hole = {}, Position round = {120, 120}, uint32_t first = 1) {
	std::vector<Foe> foes;
	for (int i = 0; i < count; ++i) {
		if (hole && hole(i)) continue;
		const double turn = 2 * std::numbers::pi * i / count;
		foes.push_back({first + static_cast<uint32_t>(i), {std::round(round.x + radius * std::cos(turn)), std::round(round.y + radius * std::sin(turn))}});
	}
	return foes;
}
Foe* Of(std::vector<Foe>& foes, uint32_t id) {
	for (auto& foe : foes) if (foe.id == id) return &foe;
	return nullptr;
}

void Gaps() {
	const World world = Field({120, 120});
	{
		const auto found = Look(world, Ring(12, 8));
		Check(found.out == Out::Cut && found.around && found.through && !found.way, "inside a ring one is named to cut through");
	}
	{
		// Three of twelve gone, round bearing 0.
		const auto found = Look(world, Ring(12, 8, [](int i) { return i <= 1 || i == 11; }));
		Check(found.out == Out::Gap && found.way && found.way->heading.x > 0.9, "a ring with three missing is left by the gap");
		Check(found.tightest >= 2 && !found.way->leg.empty(), "which clears the enemies on either side");
		// Six subtiles between its neighbours: the body would fit, but not with room to spare.
		Check(Look(world, Ring(16, 8, [](int i) { return i == 0; })).out == Out::Cut, "one missing is no gap to run into");
	}
	{
		// Neighbours three subtiles apart: the body does not fit between them.
		for (const bool on : {false, true}) {
			const Found gap{Out::Gap};
			Check(Look(world, Ring(17, 8), {}, on ? &gap : nullptr).out == Out::Cut, "a gap the body doesn't fit is never taken");
		}
	}
	{
		// A hole of a quarter turn round bearing 180 and one of a sixth round bearing 0.
		const auto found = Look(world, Ring(24, 10, [](int i) { return i <= 1 || i == 23 || (i >= 10 && i <= 14); }));
		Check(found.out == Out::Gap && found.way && found.way->heading.x < -0.7, "of two gaps the wide one is taken");
	}
	{
		const auto holes = [](int i) { return i <= 2 || i >= 22 || (i >= 10 && i <= 14); }; // two alike
		const auto ring = Ring(24, 10, holes);
		const auto plain = Look(world, ring);
		Check(plain.out == Out::Gap && plain.way, "fixture: two gaps alike");
		// Whichever of the two it takes with nothing else about, something on that side turns it to the other.
		const double side = plain.way->heading.x > 0 ? 1 : -1;
		const auto at = [&](double out, double across) { return Position{120 + side * out, 120 + across}; };
		const std::vector<Foe> pack{{101, at(16, -8)}, {102, at(17, -2)}, {103, at(17, 2)}, {104, at(16, 8)}, {105, at(20, -16)}, {106, at(20, 16)}};
		const auto guarded = Look(world, ring, pack);
		Check(guarded.out == Out::Gap && guarded.way && guarded.way->heading.x * side < -0.7, "a gap with a pack beyond it loses to one that is clear");
		World walled = world;
		Fill(walled, static_cast<int>(120 + side * 22) - 1, 100, static_cast<int>(120 + side * 22) + 1, 140, Wall);
		Fill(walled, side > 0 ? 120 : 97, 100, side > 0 ? 143 : 120, 102, Wall);
		Fill(walled, side > 0 ? 120 : 97, 138, side > 0 ? 143 : 120, 140, Wall);
		const auto pocket = Look(walled, ring);
		Check(pocket.out == Out::Gap && pocket.way && pocket.way->heading.x * side < -0.7, "nor is anybody run into a walled pocket");
	}
	{
		// The player off the middle, the gap on the far side: its flanks end up nearer than they are now.
		World off = world;
		off.player = {115, 120};
		const auto found = Look(off, Ring(16, 10, [](int i) { return i <= 2 || i >= 14; }));
		Check(found.out == Out::Gap && found.way && found.way->heading.x > 0.7, "a far gap is taken from off the middle");
	}
}

void Cuts() {
	const World world = Field({120, 120});
	{
		// A live stamp can sit a cell off where its unit is drawn: it is still that enemy's, and gone with it.
		for (const int off : {-1, 1}) {
			World packed = world;
			const auto grid = GridOf(world);
			const auto foes = Ring(34, 8);
			for (const auto& foe : foes)
				packed.rooms.front().cells[static_cast<size_t>(foe.at.y) * Size + static_cast<size_t>(foe.at.x + off)] |= 0x1100;
			Check(Find({packed, grid, nullptr, {}}, foes).out == Out::Cut, "a ring stamped a cell off is still cut through");
		}
	}
	{
		// A second layer behind the half at +X.
		auto foes = Ring(12, 8);
		for (const auto& foe : Ring(24, 12, [](int i) { return i > 6 && i < 18; }, {120, 120}, 100)) foes.push_back(foe);
		const auto found = Look(world, {foes.begin(), foes.begin() + 12}, {foes.begin() + 12, foes.end()});
		const auto* through = Of(foes, found.through);
		Check(found.out == Out::Cut && through && through->at.x < 120, "the single layer is chosen over the double");
	}
	{
		// Two holes' worth of enemies alike but one: the unique at +X, plain ones elsewhere.
		auto foes = Ring(12, 8);
		for (auto& foe : foes) foe.tough = 3;
		foes[6].tough = 1; // the one at -X
		Check(Look(world, foes).through == 7, "a plain one is cut through before a unique");
		for (auto& foe : foes) foe.tough = 1;
		foes[3].tough = 0.505; // nearly dead
		Check(Look(world, foes).through == 4, "and a nearly dead one before an unhurt one");
	}
	{
		// A river shuts all the ground beyond x 128: what stands there can't be cut through.
		World river = world;
		Fill(river, 124, 0, 126, Size - 1, Wall);
		std::vector<Foe> foes = Ring(12, 8, [](int i) { return i <= 2 || i >= 10; });
		foes.push_back({50, {129, 120}});
		const auto found = Look(river, foes);
		Check(found.out == Out::Cut && found.through != 50, "none across a river is named");
	}
	{
		auto foes = Ring(16, 8); // one gone leaves no room, three do
		const auto first = Look(world, foes);
		std::erase_if(foes, [&](const Foe& foe) { return foe.id == first.through; });
		const auto alone = Look(world, foes, {}, &first);
		Check(alone.out == Out::Cut && alone.through != first.through, "the one named dead, another is named while there is no gap");
		// With two beside each other gone there is room.
		const uint32_t next = first.through % 16 + 1, before = (first.through + 14) % 16 + 1;
		std::erase_if(foes, [&](const Foe& foe) { return foe.id == next || foe.id == before; });
		const auto open = Look(world, foes, {}, &alone);
		Check(open.out == Out::Gap || open.out == Out::Open, "and a hole wide enough is run through");
	}
	{
		std::vector<Foe> foes;
		for (int layer = 0; layer < 3; ++layer)
			for (const auto& foe : Ring(10, 7 + 4.0 * layer, {}, {120, 120}, 1 + layer * 10)) foes.push_back(foe);
		const auto found = Look(world, foes);
		Check(found.out == Out::Cut && found.through, "thirty in three layers still get an answer");
	}
}

void Walls() {
	{
		// A corridor shut at x 123, open toward -X.
		World world = Field({120, 120}, Wall);
		Fill(world, 40, 117, 123, 123, 0);
		const auto one = Look(world, {{1, {112, 120}}});
		Check(one.out == Out::Cut && one.through == 1 && !one.around, "in a dead end the enemy at the mouth is named, not surrounding");
		const auto four = Look(world, {{1, {112, 118}}, {2, {112, 120}}, {3, {112, 122}}, {4, {109, 120}}});
		Check(four.out == Out::Cut && !four.around, "so are four of them");
		Fill(world, 123, 117, 200, 123, 0);
		const auto both = Look(world, {{1, {112, 120}}, {2, {128, 120}}});
		Check(both.out == Out::Cut && both.around, "one at each end of a corridor surround");
	}
	{
		World world = Field({120, 120}, Wall);
		Fill(world, 114, 117, 123, 123, 0);
		Check(Look(world, {{1, {115, 120}}}).out == Out::Shut, "a closed cell has no way out, even without them");
	}
}

void SeenGround() {
	{
		// A way down to a passage that leads off the screen both ways, the enemy above.
		World world = Field({120, 120}, Wall);
		Fill(world, 117, 60, 123, 132, 0);
		Fill(world, 40, 132, 200, 138, 0);
		const std::vector<Foe> above{{1, {120, 110}}}; // world Y falling is up
		for (const double side : {-1.0, 1.0}) {
			const auto found = Look(world, above, {}, nullptr, [side](Position at) { return side * (at.x - 120) > 0; });
			Check(found.out == Out::Open && found.way && side * (found.way->goal.x - 120) > 3, "the side whose ground has been seen is taken");
		}
		const auto plain = Look(world, above), never = Look(world, above, {}, nullptr, [](Position) { return false; });
		Check(never.way && plain.way && never.way->goal.x == plain.way->goal.x && never.way->goal.y == plain.way->goal.y, "with nothing seen it chooses as ever");
	}
	const World world = Field({120, 120});
	const std::vector<Foe> above{{1, {120, 110}}};
	const auto toward = Look(world, above, {}, nullptr, [](Position at) { return at.y < 105; });
	Check(toward.way && toward.way->heading.y > 0.3, "ground seen toward the enemy does not draw it back");
}

ptrdiff_t Named(const Chase& chase) {
	return std::ranges::count_if(chase.said, [](const std::string& line) { return line.starts_with("Surrounded, ") || line.starts_with("Blocked, "); });
}
Chase Solid(const std::vector<Foe>& foes, double speed) {
	Chase chase{.world = Field({120, 120}), .beasts = {}};
	chase.solid = true;
	for (const auto& foe : foes) chase.beasts.push_back({foe, speed});
	return chase;
}

void Chases() {
	for (const double speed : {3.0, 6.0, 9.0}) {
		auto chase = Solid(Ring(12, 11, [](int i) { return i <= 1 || i == 11; }), speed);
		chase.Run(6);
		std::cout << chase.Tell(("a ring with a gap, at " + std::to_string(static_cast<int>(speed))).c_str()) << '\n';
		Check(Named(chase) == 0 && chase.said.size() <= 1, "nothing is told of the gap, and little after it");
		Check(std::hypot(chase.world.player.x - 120, chase.world.player.y - 120) > 15, "and the ring is left");
	}
	{
		// The gap shuts when the character is on its way to it, all round, and opens again later.
		auto chase = Solid(Ring(12, 11, [](int i) { return i <= 1 || i == 11; }), 0);
		int shut = 0;
		chase.each = [&shut](Chase& run) {
			if (!shut && run.world.player.x >= 125) {
				shut = run.looks;
				for (const auto& foe : Ring(16, 7, {}, run.world.player, 30)) run.beasts.push_back({foe, 0});
			}
			if (shut && run.looks == shut + 15) std::erase_if(run.beasts, [&](const Beast& beast) {
				return beast.foe.id >= 30 && (beast.foe.at.x - run.world.player.x) > 4; });
		};
		chase.Run(10);
		std::cout << chase.Tell("a gap that shuts") << '\n';
		Check(shut && Named(chase) == 1, "a gap that shuts stops it, and is told once");
		Check(chase.covered > 15, "and it goes on when a way opens");
	}
	{
		// The one named dies with S held.
		auto chase = Solid(Ring(12, 8), 0);
		chase.each = [](Chase& run) {
			if (run.looks != 10 || run.through.empty()) return;
			const uint32_t dead = run.through.front(), next = dead % 12 + 1, before = (dead + 10) % 12 + 1;
			std::erase_if(run.beasts, [&](const Beast& beast) { return beast.foe.id == dead || beast.foe.id == next || beast.foe.id == before; });
		};
		chase.Run(8);
		std::cout << chase.Tell("a named one dies") << '\n';
		Check(Named(chase) == 1, "its death opens the way, and nobody else is named");
		Check(chase.covered > 10, "and run");
	}
	// In a pack another steps in front: of the same name that is no news while the one named lives.
	for (const bool alike : {true, false}) {
		auto ring = Ring(12, 8);
		for (auto& foe : ring) foe.name = alike ? 7 : foe.id;
		auto chase = Solid(ring, 0);
		// Once the first is named, the one opposite is all but dead, so that the way through is there.
		chase.each = [](Chase& run) {
			if (run.looks != 10 || run.through.empty()) return;
			for (auto& beast : run.beasts) beast.foe.tough = beast.foe.id == (run.through.front() + 5) % 12 + 1 ? 0.1 : 3;
		};
		chase.Run(6);
		Check(chase.chosen.size() == 2, "fixture: another is chosen");
		Check(Named(chase) == (alike ? 1 : 2), "another of the same name is not told, one of another name is");
		Check(alike == (chase.instead == chase.chosen.back()), "and Tab is to mean the one in the way now");
	}
	{
		// The one named dies and its place is taken at once: still shut in, and that is news though the name is the same.
		auto ring = Ring(12, 8);
		for (auto& foe : ring) foe.name = 7;
		auto chase = Solid(ring, 0);
		chase.each = [](Chase& run) {
			if (run.looks != 10 || run.through.empty()) return;
			for (auto& beast : run.beasts) if (beast.foe.id == run.through.front()) beast.foe.id = 50;
		};
		chase.Run(6);
		Check(Named(chase) == 2, "with the one named dead and no way yet, it is told again");
	}
	{
		// Beasts that sway by one cell each look.
		auto chase = Solid(Ring(12, 8), 0);
		const auto home = chase.beasts;
		chase.each = [home](Chase& run) {
			for (size_t i = 0; i < home.size(); ++i) run.beasts[i].foe.at.x = home[i].foe.at.x + ((run.looks + static_cast<int>(i)) % 2 ? 1 : 0);
		};
		chase.Run(6);
		std::cout << chase.Tell("a swaying ring") << '\n';
		Check(Named(chase) == 1 && chase.chosen.size() == 1, "one enemy is named, with no alternation");
	}
	{
		auto chase = Solid(Ring(12, 8), 0);
		chase.struck = {{1000, 6000}};
		chase.Run(6);
		Check(Named(chase) == 1, "struck all the time in a ring, it is told all the same");
	}
}

// Maps and rings drawn by chance: what must hold whatever the ground.
void Anywhere() {
	uint32_t seed = 987654;
	const auto draw = [&seed](int below) { seed = seed * 1664525 + 1013904223; return static_cast<int>((seed >> 8) % static_cast<uint32_t>(below)); };
	constexpr int Runs = 60;
	int phrases = 0, changes = 0, worst = 0, escaped = 0, many = 0;
	for (int run = 0; run < Runs; ++run) {
		World world = Field({120, 120});
		for (int block = 0; block < run % 4 * 20; ++block) {
			const int x = draw(200) + 10, y = draw(200) + 10, width = 2 + draw(14), height = 2 + draw(14);
			if (x - 14 <= 120 && x + width + 14 >= 120 && y - 14 <= 120 && y + height + 14 >= 120) continue;
			Fill(world, x, y, x + width, y + height, Wall);
		}
		Chase chase{.world = world, .beasts = {}};
		chase.solid = true;
		const int count = 4 + draw(17);
		for (int i = 0; i < count; ++i) {
			const double turn = 2 * std::numbers::pi * i / count + draw(40) / 100.0, away = 6 + draw(6);
			chase.beasts.push_back(At(i + 1, std::round(120 + away * std::cos(turn)), std::round(120 + away * std::sin(turn)), 3 + draw(7)));
		}
		chase.Run(4);
		const std::string name = "ring " + std::to_string(run);
		if (chase.said.size() > 4 || chase.chosen.size() > 3) std::cout << chase.Tell(name.c_str()) << " named " << chase.chosen.size() << '\n';
		many += chase.chosen.size() > 3;
		Check(chase.blamed == 0, name + ": no ground is blamed");
		Check(!chase.onEnemy, name + ": no way leads through an enemy");
		phrases += static_cast<int>(chase.said.size()); changes += static_cast<int>(chase.chosen.size()); escaped += std::hypot(chase.world.player.x - 120, chase.world.player.y - 120) > 12;
		worst = std::max(worst, static_cast<int>(chase.said.size()));
	}
	std::cout << Runs << " rings of 4 seconds: " << phrases << " phrases, " << worst << " at most, " << changes << " enemies chosen, " << escaped << " got out, " << many << " changed more than twice\n";
	// Enemies closing in step in front of one another, and then the one in the way is another. Seen in 7 of these 60.
	Check(many <= Runs / 8, "whom to cut through seldom changes more than twice while nobody dies");
	Check(phrases <= Runs * 3, "it is not chatty on the whole");
}

void Quick() {
	const World world = Field({120, 120});
	const auto ring = Ring(30, 8);
	std::vector<Foe> apart;
	for (int i = 0; i < 30; ++i) apart.push_back({static_cast<uint32_t>(i + 1), {105.0 - i % 5, 105.0 + i}});
	const Known half = [](Position at) { return at.x < 120; };
	const auto time = [&](const char* what, const std::vector<Foe>& foes, const Known& known) {
		const auto grid = GridOf(world);
		const auto start = std::chrono::steady_clock::now();
		for (int i = 0; i < 20; ++i) (void)Find({world, grid, nullptr, known}, foes);
		std::cout << what << ": " << std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count() / 20 << " ms\n";
	};
	time("a look", apart, {});
	time("a look, ground seen", apart, half);
	time("a look ringed", ring, {});
	time("a look ringed, ground seen", ring, half);
	std::vector<Foe> gap = Ring(30, 8, [](int i) { return i < 8; });
	time("a look with a gap", gap, half);
}
}

int main() {
	SpokenDirection::SetStyle(SpokenDirection::Style::Arrows);
	Gaps();
	Cuts();
	Walls();
	SeenGround();
	Chases();
	Anywhere();
	Quick();
	Passed();
}
