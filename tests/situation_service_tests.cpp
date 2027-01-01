// One set-up from asking to showing (situation_service.h), with stand-ins for the game, the loader's console and its
// items. The game's thread runs when an update is made.
#include "game_session.h"
#include "loader_console.h"
#include "situation_items.h"
#include "situation_look.h"
#include "situation_service.h"
#include "test_mode.h"
#include "test_support.h"

#include <windows.h>

#include <functional>
#include <string>
#include <utility>
#include <vector>

using namespace D2RAccess;
using SituationFacts::Facts;
using SituationFacts::Thing;
using SituationService::Outcome;
using SituationService::Result;
using SituationService::Why;

namespace {
Play::Lifecycle g_game{.ready = true, .player = 1, .session = 5};
Facts g_facts;
std::vector<std::function<void()>> g_queue;
std::vector<std::string> g_sent;
std::vector<TestCommand::Item> g_items;
std::function<void(const std::string&)> g_effect; // what the game does with a line
std::optional<SituationItems::Outcome> g_made;
std::function<void()> g_onItem;
bool g_host = true, g_playing = true, g_alone = true, g_loading = false;
std::optional<std::pair<int, int>> g_spot = std::pair{110, 90};

D2RL::Threads::Result __cdecl OnGame(const D2RL::PluginContext* context, D2RL::Threads::Callback callback, void* data) noexcept {
	if (!g_host) return D2RL::Threads::Result::Unavailable;
	g_queue.push_back([=] { callback(context, data); });
	return D2RL::Threads::Result::Success;
}
const D2RL::ThreadService threads{D2RL::ThreadServiceSize, D2RL::ThreadService::AbiVersion, nullptr, OnGame};
D2RL::ServiceQueryResult __cdecl Query(const D2RL::PluginContext*, D2RL::ServiceId, uint32_t, const void** service) noexcept {
	*service = &threads;
	return D2RL::ServiceQueryResult::Success;
}
const D2RL::PluginApi api{.apiSize = D2RL::PluginApiSize, .queryService = Query};
const D2RL::PluginContext context{.contextSize = D2RL::PluginContextSize, .api = &api, .activeMod = "d2ra-test"};

void Fresh() {
	g_facts = {};
	g_facts.level = 2;
	g_facts.player = Thing{.x = 100, .y = 100};
	g_facts.mode = 1;
	g_facts.life = SituationFacts::Meter{93, 93};
	g_facts.skills = 0;
	g_facts.enemies.emplace();
	g_facts.ground.emplace();
	g_facts.bag.emplace();
	g_sent.clear();
	g_items.clear();
	g_effect = nullptr;
	g_onItem = nullptr;
	g_host = g_playing = g_alone = true;
	g_loading = false;
}
void Update() {
	for (auto& each : std::exchange(g_queue, {})) each();
	SituationService::Tick(&context);
	SituationService::Act(&context);
}
// The updates a set-up takes to have an outcome.
std::pair<Outcome, unsigned> Run(const std::string& text) {
	Check(SituationService::Ask(&context, *SituationCommand::Parse(text)), "asked: " + text);
	for (unsigned update = 0; update < 10000; ++update) {
		if (auto outcome = SituationService::Take()) return {*outcome, update};
		Update();
	}
	Check(false, "no outcome: " + text);
	return {};
}
}
namespace D2RAccess {
namespace GameSession { Play::Lifecycle Now() { return g_game; } }
namespace AsyncLog { void InfoF(const D2RL::PluginContext*, const char*, ...) noexcept {} }
namespace LoaderConsole {
Sent Run(const D2RL::PluginContext*, const std::string& line) {
	g_sent.push_back(line);
	if (g_effect) g_effect(line);
	return {.accepted = true};
}
}
namespace SituationItems {
const char* Ask(const D2RL::PluginContext*, const TestCommand::Item& item) {
	g_items.push_back(item);
	g_made = SituationItems::Outcome{true, "id=5"};
	if (g_onItem) g_onItem();
	return nullptr;
}
const char* AskEmpty(const D2RL::PluginContext*) {
	g_made = SituationItems::Outcome{true, "2 items removed"};
	if (g_onItem) g_onItem();
	return nullptr;
}
std::optional<Outcome> Take() { return std::exchange(g_made, std::nullopt); }
void Forget() { g_made.reset(); }
}
namespace SituationLook {
Facts Read(const D2RL::PluginContext*) { return g_facts; }
bool Playing() { return g_playing; }
std::string LevelName(int level) {
	return level == 2 ? "Blood Moor" : level == 1 ? "Rogue Encampment" : level == 66 || level == 67 ? "Tal Rasha's Tomb" : "";
}
bool KnownItem(const std::string& code) { return code != "zzz"; }
std::optional<std::pair<int, int>> Spot(const D2RL::PluginContext*, SituationCommand::Way, int) { return g_spot; }
bool Loading() { return g_loading; }
bool Alone() { return g_alone; }
}
}

int main() {
	SetEnvironmentVariableW(TestMode::Variable, nullptr);
	TestMode::Read();
	Fresh();
	auto [outcome, updates] = Run("dead");
	Check(outcome.result == Result::Refused && outcome.why == Why::Gate && g_sent.empty() && g_queue.empty(), "outside test mode a set-up asked of the service itself is refused");
	SetEnvironmentVariableW(TestMode::Variable, L"d2ra-test/0123456789abcdef0123456789abcdef");
	TestMode::Read();

	Fresh();
	g_effect = [](const std::string&) { g_facts.life = SituationFacts::Meter{45, 93}; };
	std::tie(outcome, updates) = Run("life 48");
	Check(outcome.result == Result::Made && g_sent == std::vector<std::string>{"cheat sethealth 45"}, "made, by one line");
	Check(updates >= SituationService::LeastUpdates && updates < SituationService::MostUpdates, "and no sooner than it can be told apart from what was");

	Fresh();
	g_effect = [](const std::string&) { g_facts.mode = 17; g_playing = false; };
	Check(Run("dead").first.result == Result::Made, "death is seen though the death screen ends the playing");

	Fresh();
	g_loading = false;
	g_effect = [](const std::string&) { g_loading = true; };
	Check(SituationService::Ask(&context, *SituationCommand::Parse("dead")), "asked");
	for (unsigned i = 0; i < 3 * SituationService::MostUpdates; ++i) Update();
	Check(SituationService::Underway(), "a loading screen is waited out, however long");
	SituationService::Forget();

	Fresh();
	std::tie(outcome, updates) = Run("life 48");
	Check(outcome.result == Result::NotSeen && outcome.verdict.now == 93 && updates >= SituationService::MostUpdates, "what never shows is given up, with what was read");

	Fresh();
	g_effect = [](const std::string&) { g_facts.enemies->push_back({.id = 7, .x = 111, .y = 91}); };
	std::tie(outcome, updates) = Run("monster brute1 up 10 still");
	Check(outcome.result == Result::Made && outcome.verdict.ids == std::vector<uint32_t>{7} && g_sent.at(0) == "cheat mspawn brute1,1,Idle @ 110,90", "a monster at the spot");
	Fresh();
	g_effect = [](const std::string&) { g_facts.enemies->push_back({.id = 7, .x = 150, .y = 91}); };
	Check(Run("monster brute1 up 10").first.result == Result::NotSeen, "one that came elsewhere is not it");
	g_spot = std::nullopt;
	Fresh();
	std::tie(outcome, updates) = Run("monster brute1 up 10");
	Check(outcome.why == Why::NoSpot && g_sent.empty(), "no open ground, nothing sent");
	g_spot = std::pair{110, 90};

	Fresh();
	g_facts.enemies->push_back({.id = 3, .x = 102, .y = 100});
	g_effect = [](const std::string& line) { if (line.starts_with("cheat")) g_facts.enemies->clear(); };
	std::tie(outcome, updates) = Run("clear");
	Check(outcome.result == Result::Made && g_sent == std::vector<std::string>{"cheat skillTestCleanup", "goto 2,100,100"}, "cleared, and then put back in its place");

	Fresh();
	g_facts.level = 1;
	g_effect = [](const std::string&) { g_facts.level = 2; };
	Check(Run("place blood-moor").first.result == Result::Made && g_sent.at(0) == "goto 2", "a place by its name");
	Fresh();
	std::tie(outcome, updates) = Run("place tal-rashas-tomb");
	Check(outcome.why == Why::SharedName && outcome.levels == std::vector<int>{66, 67} && g_sent.empty(), "a name of two levels is refused with their ids");
	Check(Run("place moon").first.why == Why::UnknownLevel && Run("place 99").first.why == Why::UnknownLevel, "and one of none");

	Fresh();
	g_onItem = [] { g_facts.bag->push_back({.id = 5, .code = "cst"}); };
	Check(Run("item cst bag").first.result == Result::Made && g_sent.empty() && g_items.size() == 1, "an item in the bag comes by createItem");
	Fresh();
	g_effect = [](const std::string&) { g_facts.ground->push_back({.id = 6, .x = 102, .y = 100, .code = "gcv"}); };
	Check(Run("item gcv ground").first.result == Result::Made && g_items.empty() && g_sent.at(0) == "cheat spawn gcv,num=1", "one on the ground never does");
	Fresh();
	Check(Run("item zzz ground").first.why == Why::UnknownItem && g_sent.empty(), "a code the game has not");

	Fresh();
	g_onItem = [] {
		if (g_facts.bag->size() < 40) g_facts.bag->push_back({.id = static_cast<uint32_t>(g_facts.bag->size() + 1), .code = "gcv"});
	};
	Check(Run("bag full").first.result == Result::Made && g_items.size() == 40, "a full bag is every cell taken");
	g_items.clear();
	Check(Run("bag full").first.result == Result::Made && g_items.empty(), "and one that is full needs nothing");
	g_onItem = [] { g_facts.bag->clear(); };
	Check(Run("bag empty").first.result == Result::Made && g_items.empty() && g_sent.empty(), "a bag is emptied without the console");
	Fresh();
	g_onItem = [] { g_made = SituationItems::Outcome{false, "createItem answered 9"}; };
	std::tie(outcome, updates) = Run("bag full");
	Check(outcome.result == Result::Refused && outcome.why == Why::Item && outcome.said == "createItem answered 9", "the loader's no with room left is told");

	Fresh();
	g_host = false;
	std::tie(outcome, updates) = Run("dead");
	Check(outcome.why == Why::Guest && g_sent.empty(), "a guest makes nothing");
	const std::pair<const char*, std::function<void()>> shut[] = {{"a menu", [] { g_playing = false; }}, {"others", [] { g_alone = false; }},
		{"dead", [] { g_facts.mode = 17; }}, {"unread", [] { g_facts.player.reset(); }}};
	for (const auto& [what, shutIt] : shut) {
		Fresh();
		shutIt();
		Check(Run("dead").first.result == Result::Refused && g_sent.empty(), std::string("refused: ") + what);
		Fresh();
		Check(SituationService::Ask(&context, *SituationCommand::Parse("dead")), "asked while open");
		shutIt();
		std::optional<Outcome> late;
		for (int i = 0; i < 500 && !late; ++i) { Update(); late = SituationService::Take(); }
		Check(late && late->result == Result::Refused && g_sent.empty(), std::string("and shut before it acts: ") + what);
	}
	Fresh();
	g_facts.level = 1;
	Check(Run("clear").first.why == Why::Town && Run("monster brute1 up 10").first.why == Why::Town && g_sent.empty(), "nothing to fight in a town");

	Fresh();
	Check(SituationService::Ask(&context, *SituationCommand::Parse("dead")), "one");
	Check(!SituationService::Ask(&context, *SituationCommand::Parse("life 3")) && SituationService::Underway(), "one at a time");
	g_game.session = 6;
	Update();
	outcome = *SituationService::Take();
	Check(outcome.result == Result::Unknown && g_sent.empty(), "the game ends first");

	Fresh();
	Check(SituationService::Ask(&context, *SituationCommand::Parse("dead")), "asked");
	SituationService::Forget();
	for (int i = 0; i < 20; ++i) Update();
	Check(!SituationService::Underway() && !SituationService::Take() && g_sent.empty(), "what is dropped does nothing");
	Passed();
	return 0;
}
