#include "skill_text_probe.h"

#include "async_log.h"
#include "native_skill_bar.h"
#include "native_skill_icons.h"
#include "native_skill_text.h"
#include "native_tooltips.h"
#include "play_screen.h"
#include "tooltip_text.h"

#include <windows.h>
#include <psapi.h>

#include <charconv>
#include <chrono>
#include <map>
#include <mutex>
#include <string>
#include <string_view>
#include <utility>

namespace D2RAccess::SkillTextProbe {
namespace {
using NativeSkillText::Form;
// A point spent changes the game's numbers and the tooltip in different updates, so a difference is one only when it stays.
constexpr int LastingUpdates = 20; // policy
constexpr int CallsAnUpdate = 200; // policy: 5 ms or so of an update, at 0.02 to 0.03 ms a call (MEASURED 2027-01-01)
constexpr int MostCalls = 100000;  // policy

enum class Order { None, One, Watch, Stop, Compare, Forget, Soak };
struct Asked { Order order = Order::None; int number = 0; };
std::mutex g_mutex;
Asked g_asked; // the console may be on another thread

struct Drawn { std::string body; Form form = Form::Tree; };
std::map<int, Drawn> g_drawn; // the last tooltip the game drew for each skill
bool g_watching = false;
std::string g_judged; // the tooltip already judged, with its skill
int g_differs = 0;
struct Soak { int left = 0, done = 0, empty = 0; size_t bytesBefore = 0; double ms = 0, worst = 0; } g_soak;

const char* Name(Form form) {
	return form == Form::Tree ? "tree" : form == Form::TreeLocked ? "tree-locked" : "bar";
}

size_t PrivateBytes() {
	PROCESS_MEMORY_COUNTERS_EX counters{.cb = sizeof(counters)};
	return GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters), sizeof(counters)) ? counters.PrivateUsage : 0;
}

void LogLines(const D2RL::PluginContext* context, const char* what, std::string_view body) {
	int number = 0;
	for (const auto& line : TooltipText::Read(body).lines) AsyncLog::InfoF(context, "[skill-text] %s %d: %s", what, ++number, line.c_str());
}

void LogOne(const D2RL::PluginContext* context, int skill) {
	const auto level = NativeSkillText::LevelOf(skill);
	const auto form = NativeSkillText::TreeForm(skill);
	if (!level || !form) {
		AsyncLog::WarnF(context, "[skill-text] skill %d can't be read", skill);
		return;
	}
	AsyncLog::InfoF(context, "[skill-text] skill %d %s: points %d, level %d, %s, in play %d", skill, NativeSkillBar::SkillName(skill).c_str(),
		level->points, level->total, Name(*form), PlayScreen::InPlay());
	LogLines(context, Name(*form), NativeSkillText::Build(skill, *form));
	LogLines(context, Name(Form::Bar), NativeSkillText::Build(skill, Form::Bar));
}

// True when the two are the same bytes. What differs is written line by line.
bool Same(const D2RL::PluginContext* context, int skill, const Drawn& drawn, const std::string& built, const char* where) {
	const auto level = NativeSkillText::LevelOf(skill).value_or(NativeSkillText::Level{});
	const bool same = !built.empty() && built == drawn.body;
	AsyncLog::InfoF(context, "[skill-text] %s: %s skill %d %s, points %d, level %d, %s, %zu lines, %zu bytes", where, same ? "same" : "DIFFERS", skill,
		NativeSkillBar::SkillName(skill).c_str(), level.points, level.total, Name(drawn.form), TooltipText::Read(built).lines.size(), built.size());
	if (!same) {
		LogLines(context, "drawn", drawn.body);
		LogLines(context, "built", built);
	}
	return same;
}

void Watch(const D2RL::PluginContext* context, uint64_t now) {
	const auto tooltip = NativeTooltips::Latest(now);
	const auto skill = tooltip.body.empty() ? std::nullopt : NativeSkillIcons::Skill(tooltip.widget);
	if (!skill) return;
	const auto key = std::to_string(*skill) + ' ' + tooltip.body;
	if (key == g_judged) return;
	const auto form = NativeSkillIcons::InList(tooltip.widget) ? std::optional(Form::Bar) : NativeSkillText::TreeForm(*skill);
	if (!form) return;
	const Drawn drawn{tooltip.body, *form};
	const auto built = NativeSkillText::Build(*skill, *form);
	if (built != tooltip.body && ++g_differs < LastingUpdates) return;
	g_judged = key;
	g_differs = 0;
	(void)Same(context, *skill, drawn, built, "window");
	g_drawn[*skill] = drawn;
}

void Compare(const D2RL::PluginContext* context) {
	size_t same = 0;
	for (const auto& [skill, drawn] : g_drawn) same += Same(context, skill, drawn, NativeSkillText::Build(skill, drawn.form), "again");
	AsyncLog::InfoF(context, "[skill-text] compared %zu, same %zu, in play %d", g_drawn.size(), same, PlayScreen::InPlay());
}

void SoakSome(const D2RL::PluginContext* context) {
	if (g_drawn.empty()) g_soak.left = 0;
	for (int call = 0; call < CallsAnUpdate && g_soak.left > 0; ++call, --g_soak.left) {
		const auto& [skill, drawn] = *std::next(g_drawn.begin(), g_soak.done++ % static_cast<int>(g_drawn.size()));
		const auto start = std::chrono::steady_clock::now();
		g_soak.empty += NativeSkillText::Build(skill, drawn.form).empty();
		const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
		g_soak.ms += ms;
		g_soak.worst = (std::max)(g_soak.worst, ms);
	}
	if (g_soak.left > 0) return;
	AsyncLog::InfoF(context, "[skill-text] soak: %d calls, %d empty, %.3f ms each, %.3f ms at most, private bytes %zu -> %zu, in play %d", g_soak.done,
		g_soak.empty, g_soak.done ? g_soak.ms / g_soak.done : 0, g_soak.worst, g_soak.bytesBefore, PrivateBytes(), PlayScreen::InPlay());
	g_soak = {};
}

std::optional<Asked> Parse(std::string_view args) {
	const size_t space = args.find(' ');
	const auto word = args.substr(0, space);
	const auto rest = space == std::string_view::npos ? std::string_view{} : args.substr(space + 1);
	if (word == "watch" && rest.empty()) return Asked{Order::Watch};
	if (word == "stop" && rest.empty()) return Asked{Order::Stop};
	if (word == "compare" && rest.empty()) return Asked{Order::Compare};
	if (word == "forget" && rest.empty()) return Asked{Order::Forget};
	const auto digits = word == "soak" ? rest : args;
	int number = -1;
	const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), number);
	if (error != std::errc{} || end != digits.data() + digits.size() || number < 0 || number > MostCalls) return std::nullopt;
	return Asked{word == "soak" ? Order::Soak : Order::One, number};
}

auto Command(D2R::Game::Client*, const D2RL::ConsoleCommandContext* command, void*) noexcept -> D2RL::ConsoleCommandResult {
	if (!command || !command->plugin) return D2RL::ConsoleCommandResult::Failed;
	try {
		const auto asked = Parse({command->args ? command->args : "", command->args ? command->argsLength : 0});
		if (!asked) return D2RL::ConsoleCommandResult::InvalidArguments;
		std::lock_guard lock(g_mutex);
		g_asked = *asked;
		return D2RL::ConsoleCommandResult::Handled;
	} catch (...) { return D2RL::ConsoleCommandResult::Failed; }
}
}

bool Register(const D2RL::PluginContext* context) {
	if (!NativeSkillText::Initialize(context)) return false;
	(void)context->RegisterConsoleCommand("access-skill-text", Command,
		"Hold our skill texts against the game's tooltips: <skill id>|watch|stop|compare|soak <calls>|forget.");
	return true;
}

void Tick(const D2RL::PluginContext* context, uint64_t now) {
	Asked asked;
	{
		std::lock_guard lock(g_mutex);
		asked = std::exchange(g_asked, {});
	}
	switch (asked.order) {
	case Order::None: break;
	case Order::One: LogOne(context, asked.number); break;
	case Order::Watch: g_watching = true; g_judged.clear(); g_differs = 0; break;
	case Order::Stop: g_watching = false; break;
	case Order::Compare: Compare(context); break;
	case Order::Forget: g_drawn.clear(); g_judged.clear(); break;
	case Order::Soak: g_soak = {.left = asked.number, .bytesBefore = PrivateBytes()}; break;
	}
	if (g_watching) Watch(context, now);
	if (g_soak.left > 0) SoakSome(context);
}
}
