#include "answer_log.h"

#include "async_log.h"
#include "game_session.h"
#include "game_turns.h"
#include "look_cost.h"
#include "menu_cursor_service.h"
#include "native_actions.h"
#include "native_tooltips.h"
#include "native_ui.h"
#include "native_weapon_set.h"
#include "native_widgets.h"
#include "panel_state.h"
#include "player_items.h"
#include "situation_look.h"
#include "stopwatch.h"
#include "test_command.h"
#include "test_mode.h"

#include <algorithm>
#include <map>
#include <string>
#include <utility>

namespace D2RAccess::AnswerLog {
namespace {
constexpr double PaceMs = 5000;
// By name and what is known of it. An unreadable one is left out, and is no change.
using Facts = std::map<std::string, std::string>;
Facts g_last;
struct Pace { double since = 0, longest = 0, spent = 0; uint64_t turns = 0; unsigned updates = 0; } g_pace;

void Read(const D2RL::PluginContext* context, Facts& facts) {
	const auto put = [&](const char* name, const auto& value) { if (value) facts[name] = std::to_string(*value); };
	std::string panels;
	for (const auto& panel : PanelState::OpenPanels()) panels += panel + " ";
	facts["panels"] = panels;
	const auto focus = NativeUi::CurrentFocus();
	const auto cursor = MenuCursorService::At().widget;
	// Names of the layout's controls; what is written in one is not read.
	facts["focus"] = focus.widget ? NativeWidgets::ReadName(focus.widget) + " " + std::to_string(NativeUi::FocusSelection(focus.widget)) : "none";
	facts["cursor"] = cursor ? NativeWidgets::ReadName(cursor) : "none";
	facts["tooltip"] = std::to_string(NativeTooltips::Drawn());
	if (!GameSession::Now().ready) return;
	const auto world = SituationLook::Read(context);
	put("level", world.level);
	put("mode", world.mode);
	put("rank", world.rank);
	put("stat-points", world.attributes);
	put("skill-points", world.skills);
	put("gold", world.gold);
	if (world.life) facts["life"] = std::to_string(world.life->now);
	if (world.mana) facts["mana"] = std::to_string(world.mana->now);
	if (world.enemies) for (const auto& enemy : *world.enemies) facts["enemy " + std::to_string(enemy.id)] = std::to_string(enemy.life) + "%";
	if (world.ground) for (const auto& item : *world.ground) facts["ground " + std::to_string(item.id)] = item.code;
	put("weapon-set", NativeWeaponSet::SecondSet());
	facts["left-skill"] = std::to_string(NativeActions::SelectedSkill(NativeActions::Hand::Left));
	facts["right-skill"] = std::to_string(NativeActions::SelectedSkill(NativeActions::Hand::Right));
	facts["skill-orders"] = std::to_string(NativeActions::Skills().taken);
	if (const auto items = PlayerItems::Read(context, D2RL::Items::AllItemContainers))
		for (const auto& item : *items)
			facts["item " + std::to_string(item.id)] = std::to_string(static_cast<unsigned>(item.container)) + "@" + std::to_string(item.x) + "," + std::to_string(item.y);
}

// Ids come and go with the things themselves; a fact that can't be read for an update would seem to do so too.
bool IsThing(const std::string& name) { return name.find(' ') != std::string::npos; }

void Compare(const D2RL::PluginContext* context, const Facts& now) {
	const auto moment = Stopwatch::Now();
	const auto tell = [&](const std::string& name, const std::string& from, const std::string& to) {
		Stopwatch::Mark(context, ("saw " + name + ": " + from + " -> " + to).c_str(), moment);
	};
	for (const auto& [name, value] : now) {
		const auto before = g_last.find(name);
		if (before == g_last.end()) { if (IsThing(name)) tell(name, "none", value); }
		else if (before->second != value) tell(name, before->second, value);
	}
	for (const auto& [name, value] : g_last) if (IsThing(name) && !now.contains(name)) tell(name, value, "none");
}

void TellPace(const D2RL::PluginContext* context, double now, double spent) {
	auto& pace = g_pace;
	++pace.updates;
	pace.spent += spent;
	pace.longest = (std::max)(pace.longest, spent);
	if (now - pace.since < PaceMs) return;
	const uint64_t turns = GameTurns::Count();
	if (pace.since > 0) AsyncLog::InfoF(context, "[measure] pace: %u updates and %llu turns in %.0f ms; this log takes %.2f ms an update, %.1f at most", pace.updates,
		static_cast<unsigned long long>(turns - pace.turns), now - pace.since, pace.spent / pace.updates, pace.longest);
	pace = {.since = now, .turns = turns};
	for (size_t part = 0; part < LookCost::Names.size(); ++part) {
		auto& sum = LookCost::g_sums[part];
		if (sum.count) AsyncLog::InfoF(context, "[measure] look %s n=%u mean=%.3f worst=%.3f", LookCost::Names[part], sum.count, sum.spent / sum.count, sum.longest);
		sum = {};
	}
}
}

void Tick(const D2RL::PluginContext* context) {
	if (!TestMode::On()) return;
	const auto begun = Stopwatch::Now();
	// Over a window that leads to other people nothing is read.
	if (TestCommand::Near(PanelState::OpenPanels(), {}, {}, false) == TestCommand::Others::None) {
		Facts now;
		Read(context, now);
		// Entering a level brings all of its things at once, and they are no answer to anybody.
		const bool same = g_last.contains("level") == now.contains("level") && (!now.contains("level") || g_last["level"] == now["level"]);
		if (!same) std::erase_if(g_last, [&](const auto& fact) { return IsThing(fact.first); });
		if (same) Compare(context, now);
		else for (const char* name : {"level", "panels"}) if (now.contains(name)) Compare(context, Facts{{name, now[name]}});
		g_last = std::move(now);
	}
	if (GameSession::Now().ready) (void)GameTurns::Ask(context);
	const double end = Stopwatch::Now().ms;
	TellPace(context, end, end - begun.ms);
	Stopwatch::NextUpdate();
}
}
