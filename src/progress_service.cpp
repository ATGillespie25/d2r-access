#include "progress_service.h"

#include "async_log.h"
#include "character_stats_reader.h"
#include "game_session.h"
#include "menu_mouse.h"
#include "native_skill_bar.h"
#include "native_skill_icons.h"
#include "native_status.h"
#include "native_ui.h"
#include "native_widgets.h"
#include "news.h"
#include "phrase.h"
#include "place_here.h"
#include "play_screen.h"
#include "progress_watch.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "ui_text.h"

#include <atomic>
#include <cstdio>
#include <string>

namespace D2RAccess::ProgressService {
namespace {
constexpr std::string_view SkillsTreePanel = "SkillsTreePanel";
constexpr uint64_t LevelPollMs = 200;  // a level is news, not an answer

Progress::Levels g_levels;
Progress::Spending g_spending;
// The skill spent on, by its button's name: a widget is found anew each time.
std::string g_button, g_name;
int g_lastSpent = -1; // the skill that last took a point, in the game `g_spentIn`
uint64_t g_spentIn = 0;
uint64_t g_levelRead = 0;
std::atomic<bool> g_levelNews{true};

int ShownLevel(int skill) {
	const auto panel = NativeWidgets::FindPanel(SkillsTreePanel);
	const auto button = panel && NativeUi::Visible(panel) ? NativeWidgets::FindChild(panel, g_button) : 0;
	return button && NativeUi::Visible(button) && NativeSkillIcons::Skill(button) == skill ? NativeSkillIcons::Level(button) : 0;
}

void Note(uintptr_t widget) {
	g_button = NativeWidgets::ReadName(widget);
	g_name = NativeSkillIcons::Name(widget);
}

// "Level 3. Stat points: 10, skill points: 1", or the level alone with nothing left to spend.
std::string LevelNow() {
	const auto experience = NativeStatus::PlayerExperience();
	if (!experience) return {};
	const auto points = NativeStatus::PlayerUnspent().value_or(NativeStatus::Unspent{});
	std::string format = Strings::Current().levelGained;
	if (!points.attributes && !points.skills) format.resize(format.find("%d") + 2);
	char text[200]{};
	std::snprintf(text, sizeof(text), format.c_str(), experience->level, points.attributes, points.skills);
	return text;
}

void WatchLevel(const D2RL::PluginContext* context, uint64_t now) {
	if (now - g_levelRead < LevelPollMs) return;
	g_levelRead = now;
	const auto state = GameSession::Now();
	if (!state.ready) return;
	const auto experience = NativeStatus::PlayerExperience();
	if (!experience) return;
	// The level and the experience are stats of their own, and agree once both are in.
	const bool whole = !PlayScreen::Loading() && (experience->maximum || (experience->total >= experience->levelStart && experience->total < experience->nextLevel));
	if (!g_levels.Update(state.session, experience->level, whole, now)) return;
	const auto points = NativeStatus::PlayerUnspent().value_or(NativeStatus::Unspent{});
	AsyncLog::InfoF(context, "[progress] level %d, %d stat and %d skill point(s) to spend", experience->level, points.attributes, points.skills);
	if (g_levelNews.load()) News::Note({.kind = News::Kind::Level, .words = LevelNow});
	else ScreenReader::Withhold({}, "level", "switched off");
}

void WatchPoint(const D2RL::PluginContext* context, uint64_t now) {
	const auto skill = g_spending.Skill();
	if (!skill) return;
	const auto points = NativeStatus::PlayerUnspent();
	if (!points) return;
	const int level = ShownLevel(*skill);
	if (MenuMouse::Busy()) g_spending.Held(now);
	const auto answer = g_spending.Update(points->skills, level, now);
	if (answer == Progress::Spending::Answer::None) return;
	const bool spent = answer == Progress::Spending::Answer::Spent;
	std::string text;
	if (spent) {
		text = g_name;
		char words[60]{};
		if (level) std::snprintf(words, sizeof(words), Strings::Current().characterLevel, level);
		if (level) text += (text.empty() ? "" : ", ") + std::string(words);
	}
	// With nothing to spend that is the reason; else the skill can't be raised yet, and its description says why.
	if (spent || points->skills == 0) Phrase::Append(text, CharacterStatsReader::SkillChoicesLeft(points->skills));
	if (text.empty()) text = Strings::Current().unavailable;
	AsyncLog::InfoF(context, "[progress] skill point %s: skill %d shows %d, %d left -> \"%s\"", spent ? "spent" : "not spent", *skill, level,
		points->skills, text.c_str());
	if (spent) {
		g_lastSpent = *skill;
		g_spentIn = GameSession::Now().session;
	}
	g_spending.Clear();
	ScreenReader::Speak(text, true);
	PlaceSpeech::Shared().SpokenFor(PlaceSpeech::Here()); // the skill's description changes with it, and would cut it off
}
}

void Tick(const D2RL::PluginContext* context, uint64_t now) {
	WatchLevel(context, now);
	WatchPoint(context, now);
}

void Clicked(uintptr_t widget, uint64_t now) {
	const auto skill = NativeSkillIcons::Skill(widget);
	const auto points = NativeStatus::PlayerUnspent();
	if (!skill || !points) return;
	Note(widget);
	g_spending.Clicked(*skill, points->skills, now);
}

void Sent(uint64_t now) {
	const auto focus = NativeUi::CurrentFocus();
	const auto skill = NativeSkillIcons::InTree(focus.widget) ? NativeSkillIcons::Skill(focus.widget) : std::nullopt;
	const auto points = NativeStatus::PlayerUnspent();
	if (!skill || !points) return;
	Note(focus.widget);
	g_spending.Sent(*skill, points->skills, now);
}

// The next game may be another character's.
int LastSpent() { return GameSession::Now().session == g_spentIn ? g_lastSpent : -1; }
bool LevelNews() { return g_levelNews.load(); }
void SetLevelNews(bool enabled) { g_levelNews.store(enabled); }

void Reset() noexcept {
	g_levels = {};
	g_spending.Clear();
	g_lastSpent = -1;
}
bool Owes() { return g_spending.Skill().has_value(); }
}
