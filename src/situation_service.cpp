#include "situation_service.h"

#include "async_log.h"
#include "body_state.h"
#include "game_session.h"
#include "generated/item_sizes.h"
#include "loader_console.h"
#include "situation_gate.h"
#include "situation_items.h"
#include "situation_look.h"

#include <algorithm>
#include <atomic>
#include <utility>

namespace D2RAccess::SituationService {
namespace {
using SituationCommand::Kind;
using SituationCommand::Setup;

constexpr int BagColumns = 10, BagRows = 4; // the bag of Lord of Destruction and after
constexpr int LastLevel = 150;              // above the highest id of levels.txt

enum class Phase : uint8_t {
	Idle,
	First,   // waiting for the game's thread to answer once, which it does not for a guest
	Ready,   // to be done by Act
	Item,    // waiting for createItem
	Watching,
	Done,
};

struct Work {
	Phase phase = Phase::Idle;
	Outcome outcome;
	uint64_t session = 0;
	SituationCommand::Where where;
	SituationFacts::Facts before;
	bool back = false; // Clear's second line
	unsigned updates = 0, turns = 0;
	int made = 0; // items into a full bag
};
Work g_work;
// The turns of the game's thread. `g_generation` tells a late one of an earlier set-up from ours.
std::atomic<uint64_t> g_turns{0};
std::atomic<uint64_t> g_generation{0};
std::atomic<bool> g_turnAsked{false};

void __cdecl OnTurn(const D2RL::PluginContext*, void* generation) noexcept {
	if (reinterpret_cast<uint64_t>(generation) != g_generation.load()) return;
	++g_turns;
	g_turnAsked = false;
}
bool AskTurn(const D2RL::PluginContext* context) {
	if (g_turnAsked) return true;
	const D2RL::ThreadService* threads = nullptr;
	if (context->QueryService(&threads) != D2RL::ServiceQueryResult::Success || !D2RL::HasThreadServiceField(threads, D2RL::ThreadServiceRequiredSize)) return false;
	g_turnAsked = true; // before the call: the other thread may be faster
	if (threads->runOnGameThread(context, OnTurn, reinterpret_cast<void*>(g_generation.load())) == D2RL::Threads::Result::Success) return true;
	g_turnAsked = false;
	return false;
}

void Done(const D2RL::PluginContext* context, Result result, Why why = Why::None, std::string said = {}) {
	SituationItems::Forget();
	g_work.outcome.result = result;
	g_work.outcome.why = why;
	g_work.outcome.said = std::move(said);
	g_work.phase = Phase::Done;
	AsyncLog::InfoF(context, "[make] result=%d why=%d read before=%d now=%d after %u updates and %u turns %s", static_cast<int>(result), static_cast<int>(why),
		g_work.outcome.verdict.before, g_work.outcome.verdict.now, g_work.updates, g_work.turns, g_work.outcome.said.c_str());
}

bool Dead(const SituationFacts::Facts& facts) {
	return facts.mode && BodyState::BodyOf(static_cast<uint32_t>(*facts.mode)) == BodyState::Body::Down;
}

// Why nothing may be done now, asked when a set-up is asked for and again right before it acts.
std::optional<std::pair<Why, std::string>> Shut(const D2RL::PluginContext* context, const SituationFacts::Facts& facts) {
	if (const char* why = SituationGate::Refusal(context)) return std::pair{Why::Gate, std::string(why)};
	if (!SituationLook::Playing()) return std::pair{Why::NotPlaying, std::string()};
	if (!facts.level || !facts.player) return std::pair{Why::NoWorld, std::string()};
	if (Dead(facts)) return std::pair{Why::Dead, std::string()};
	if (!SituationLook::Alone()) return std::pair{Why::Others, std::string()};
	const auto kind = g_work.outcome.setup.kind;
	if ((kind == Kind::Monster || kind == Kind::Clear) && SituationCommand::Town(*facts.level)) return std::pair{Why::Town, std::string()};
	return std::nullopt;
}

// The level a set-up names, or why there is none.
std::optional<Why> Resolve(const std::string& name) {
	if (std::ranges::all_of(name, [](char c) { return c >= '0' && c <= '9'; })) {
		g_work.where.level = name.size() < 4 ? std::stoi(name) : 0;
		return g_work.where.level && !SituationLook::LevelName(g_work.where.level).empty() ? std::nullopt : std::optional(Why::UnknownLevel);
	}
	auto& levels = g_work.outcome.levels;
	for (int level = 1; level <= LastLevel; ++level) if (SituationCommand::Slug(SituationLook::LevelName(level)) == name) levels.push_back(level);
	if (levels.size() != 1) return levels.empty() ? Why::UnknownLevel : Why::SharedName;
	g_work.where.level = levels.front();
	return std::nullopt;
}

int Taken(const std::vector<SituationFacts::Thing>& bag) {
	int cells = 0;
	for (const auto& item : bag) {
		uint32_t code = 0x20202020;
		for (size_t i = 0; i < item.code.size() && i < 4; ++i) code = (code & ~(0xFFu << 8 * i)) | static_cast<uint32_t>(static_cast<unsigned char>(item.code[i])) << 8 * i;
		const auto size = Generated::ItemSizeFor(code);
		cells += size.width * size.height;
	}
	return cells;
}

bool Full(const std::optional<std::vector<SituationFacts::Thing>>& bag) { return bag && Taken(*bag) >= BagColumns * BagRows; }

void Watch() {
	g_work.phase = Phase::Watching;
	g_work.updates = 0;
	g_work.turns = 0;
	g_turns = 0;
}

void AskItem(const D2RL::PluginContext* context) {
	const auto& setup = g_work.outcome.setup;
	TestCommand::Item item{.quality = setup.quality};
	item.code.fill(' ');
	std::ranges::copy_n(setup.name.begin(), (std::min)(setup.name.size(), item.code.size()), item.code.begin());
	if (const char* why = SituationItems::Ask(context, item)) return Done(context, Result::Refused, Why::Item, why);
	g_work.phase = Phase::Item;
}

void Send(const D2RL::PluginContext* context, const std::string& line) {
	const auto sent = LoaderConsole::Run(context, line);
	AsyncLog::InfoF(context, "[make] console \"%s\": %s", line.c_str(), sent.refused ? sent.refused : sent.accepted ? "accepted" : "not accepted");
	if (sent.refused) return Done(context, g_work.back ? Result::NotSeen : Result::Refused, Why::Console, sent.refused);
	if (!sent.accepted) return Done(context, g_work.back ? Result::NotSeen : Result::Refused, Why::Console, "not accepted");
	Watch();
}

// The next item into the bag, or the end once it is full.
void Fill(const D2RL::PluginContext* context) {
	g_work.before = SituationLook::Read(context);
	g_work.outcome.verdict.now = g_work.made;
	if (!g_work.before.bag) return Done(context, Result::Refused, Why::NoWorld);
	if (Full(g_work.before.bag)) return Done(context, Result::Made);
	if (g_work.made >= BagColumns * BagRows) return Done(context, Result::NotSeen);
	AskItem(context);
}

void Judge(const D2RL::PluginContext* context) {
	auto& work = g_work;
	const auto& setup = work.outcome.setup;
	const bool due = work.turns >= LeastTurns && work.updates >= LeastUpdates, over = work.turns >= MostTurns && work.updates >= MostUpdates;
	if (!due) return;
	const auto now = SituationLook::Read(context);
	if (setup.kind == Kind::BagFull) {
		if (work.before.bag && now.bag && now.bag->size() > work.before.bag->size()) {
			++work.made;
			work.phase = Phase::Ready;
		} else if (over) Done(context, Result::NotSeen);
		return;
	}
	work.outcome.verdict = SituationCommand::Judge(setup, work.where, work.before, now, work.back);
	if (!work.outcome.verdict.shows) {
		if (over) Done(context, Result::NotSeen);
		return;
	}
	if (setup.kind == Kind::Clear && !work.back) {
		work.back = true;
		work.phase = Phase::Ready;
		return;
	}
	Done(context, Result::Made);
}
}

bool Ask(const D2RL::PluginContext* context, const Setup& setup) {
	if (Underway()) return false;
	++g_generation;
	g_turnAsked = false; // a change of game drops what was asked, and it would never come
	g_work = {};
	g_work.outcome.setup = setup;
	g_work.session = GameSession::Now().session;
	AsyncLog::InfoF(context, "[make] asked: kind=%d name=%s number=%d", static_cast<int>(setup.kind), setup.name.c_str(), setup.number);
	const auto facts = SituationLook::Read(context);
	const auto refuse = [&](Why why, std::string said = {}) {
		Done(context, Result::Refused, why, std::move(said));
		return true;
	};
	if (auto shut = Shut(context, facts)) return refuse(shut->first, std::move(shut->second));
	if (setup.kind == Kind::Place) {
		if (const auto why = Resolve(setup.name)) return refuse(*why);
	}
	const bool item = setup.kind == Kind::ItemGround || setup.kind == Kind::ItemBag || setup.kind == Kind::BagFull;
	if (item && !SituationLook::KnownItem(setup.name)) return refuse(Why::UnknownItem);
	if (!AskTurn(context)) return refuse(Why::Guest);
	g_work.phase = Phase::First;
	return true;
}

bool Underway() { return g_work.phase != Phase::Idle && g_work.phase != Phase::Done; }

std::optional<Outcome> Take() {
	if (g_work.phase != Phase::Done) return std::nullopt;
	g_work.phase = Phase::Idle;
	return std::move(g_work.outcome);
}

void Tick(const D2RL::PluginContext* context) {
	if (!Underway()) return;
	if (GameSession::Now().session != g_work.session) return Done(context, Result::Unknown);
	if (g_work.phase == Phase::First) {
		if (g_turns) g_work.phase = Phase::Ready;
		else AskTurn(context);
		return;
	}
	if (g_work.phase == Phase::Item) {
		const auto made = SituationItems::Take();
		if (!made) return;
		if (made->made) return Watch();
		if (g_work.outcome.setup.kind == Kind::BagFull && Full(SituationLook::Read(context).bag)) return Done(context, Result::Made);
		return Done(context, Result::Refused, Why::Item, made->text);
	}
	// A loading screen has no end of its own to count towards.
	if (g_work.phase != Phase::Watching || SituationLook::Loading()) return;
	++g_work.updates;
	g_work.turns = static_cast<unsigned>(g_turns.load());
	Judge(context);
	if (g_work.phase == Phase::Watching) AskTurn(context);
}

void Act(const D2RL::PluginContext* context) {
	if (g_work.phase != Phase::Ready) return;
	auto& work = g_work;
	const auto& setup = work.outcome.setup;
	const auto facts = SituationLook::Read(context);
	// A warp that Clear has begun must be finished, wherever it was begun.
	if (auto shut = Shut(context, facts)) return Done(context, work.back ? Result::NotSeen : Result::Refused, shut->first, std::move(shut->second));
	if (setup.kind == Kind::BagFull) return Fill(context);
	work.before = facts;
	const std::pair here{facts.player->x, facts.player->y};
	switch (setup.kind) {
	case Kind::Clear:
		if (!work.back) {
			work.where.level = *facts.level;
			work.where.spot = here;
		}
		break;
	case Kind::Monster: {
		const auto spot = SituationLook::Spot(context, setup.way, setup.distance);
		if (!spot) return Done(context, Result::Refused, Why::NoSpot);
		work.where.spot = *spot;
		break;
	}
	case Kind::Life:
		if (!facts.life || facts.life->most <= 0) return Done(context, Result::Refused, Why::NoWorld);
		work.where.points = SituationCommand::LifePoints(facts.life->most, setup.number);
		break;
	case Kind::ItemBag: return AskItem(context);
	default: break;
	}
	Send(context, SituationCommand::Line(setup, work.where, work.back));
}

void Forget() {
	++g_generation;
	g_turnAsked = false;
	SituationItems::Forget();
	g_work = {};
}
}
