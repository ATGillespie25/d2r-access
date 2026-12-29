#include "tutorial_level_up.h"
#include "tutorial_player.h"
#include "tutorial_records.h"
#include "tutorial_start.h"
#include "tutorial_words.h"

#include "async_log.h"
#include "native_status.h"
#include "play_screen.h"

#include <string_view>

namespace D2RAccess::TutorialService {
namespace {
// The level-up lesson (the user, 2026-10-21): the character sheet, its attribute points and its
// lines, then the skill tree and its point, once the character has gone up a level and no monster
// has been near for CalmMs. The game's own prompts name the pad's Menu button for both
// ("Press Menu to assign Stat Points" / "Skill Points", LevelUpStatsNotificationController and
// LevelUpNotificationController). Given once per character, kept as <key>#levelup=1.
constexpr int FirstLevelUp = 2;
constexpr std::string_view CharacterPanel = "CharacterStatsPanel", SkillTreePanel = "SkillsTreePanel";
constexpr std::string_view LevelUpSuffix = "#levelup";

// The level-up lesson: waiting for its moment; said, waiting for the sheet or the tree; following the
// player through them; given.
enum class Lesson { Waiting, Told, Following, Given };
Lesson g_lesson = Lesson::Waiting;
// What the lesson has said: the sheet's and the tree's words, the way from one to the other, how to
// bind a skill, the points left named back in play; and whether a skill point was there to spend.
bool g_toldSheet = false, g_toldTree = false, g_toldSwitch = false, g_toldToSheet = false, g_toldBind = false;
bool g_reminded = false, g_hadSkillPoint = false;

bool SheetShown() { return PanelOpen(CharacterPanel); }
bool TreeShown() { return PanelOpen(SkillTreePanel); }
// The lesson's words in play hold while it waits for the menus: opened, they are dropped.
bool LessonPrompt() { return g_lesson == Lesson::Told; }
}

void ResetLevelUp() {
	g_lesson = TutorialRecords::Given(Who().key, LevelUpSuffix) ? Lesson::Given : Lesson::Waiting;
	g_toldSheet = g_toldTree = g_toldSwitch = g_toldToSheet = g_toldBind = false;
	g_reminded = g_hadSkillPoint = false;
}

// Waiting: how long it has been calm since the first level up, or until the sheet or the tree opens.
// Then it follows the points left, read from the character's stats, through the sheet and the tree
// in whichever order the player opens them (the user, 2026-11-02: the tree opened first and shut
// ended the lesson, the attribute points never taught): each menu's words as it opens; the skill
// point spent, how to put a skill on a button, then the attribute points if any are left; the
// attribute points spent, the way on to the tree if the skill point is left. Back in play with points
// left, they are named once and the lesson waits for the menus again; with none, or the second time,
// it is given and the step it interrupted said again.
void WatchLevelUp(const Poll& poll) {
	if (g_lesson == Lesson::Given) return;
	const bool tree = TreeShown(), sheet = SheetShown();
	if (g_lesson == Lesson::Waiting) {
		// Opened before the calm came, as the game's own prompt asks: the lesson begins there (the user,
		// 2026-11-02: in the Den of Evil the calm took over a minute).
		if (!tree && !sheet) return;
		const auto experience = NativeStatus::PlayerExperience();
		if (!experience || experience->level < FirstLevelUp) return;
		g_lesson = Lesson::Told;
		AsyncLog::InfoF(poll.context, "[tutorial] level-up lesson begins in its menu for %s", Who().name.c_str());
	}
	const auto points = NativeStatus::PlayerUnspent();
	if (!points) return;
	const auto& texts = Texts();
	if (points->skills > 0) g_hadSkillPoint = true;
	// Both open (the keyboard's T opens the tree beside the sheet): the one with points left.
	if (tree && (!sheet || points->skills > 0 || points->attributes == 0)) {
		g_lesson = Lesson::Following;
		if (!g_toldTree) { g_toldTree = true; MenuMessage(Render(texts.levelUpTree), TreeShown); }
		if (points->skills > 0 || !g_hadSkillPoint) return;
		if (!g_toldBind) { g_toldBind = true; MenuMessage(Render(texts.levelUpBind), TreeShown); }
		if (points->attributes > 0 && !sheet && !g_toldToSheet) {
			g_toldToSheet = true;
			MenuMessage(Render(texts.levelUpToSheet), TreeShown);
		}
		return;
	}
	if (sheet) {
		g_lesson = Lesson::Following;
		if (!g_toldSheet) { g_toldSheet = true; MenuMessage(Render(texts.levelUpSheet), SheetShown); }
		if (points->attributes == 0 && points->skills > 0 && !tree && !g_toldSwitch) {
			g_toldSwitch = true;
			MenuMessage(Render(texts.levelUpSwitch), SheetShown);
		}
		return;
	}
	// Between two menus neither may show for a moment: only play counts as shut.
	if (g_lesson != Lesson::Following || !PlayScreen::InPlay()) return;
	if ((points->attributes > 0 || points->skills > 0) && !g_reminded) {
		g_reminded = true;
		g_lesson = Lesson::Told;
		Message(Render(points->attributes > 0 ? texts.levelUpSheetLater : texts.levelUpTreeLater), AfterStepMs, true, LessonPrompt);
		AsyncLog::InfoF(poll.context, "[tutorial] level-up lesson: %d attribute and %d skill point(s) left", points->attributes,
			points->skills);
		return;
	}
	g_lesson = Lesson::Given;
	TutorialRecords::Give(Who().key, LevelUpSuffix);
	// Not said in the tree (the point spent elsewhere, or not at all): said now, before the lesson ends.
	if (!g_toldBind) Message(Render(texts.levelUpBind), AfterStepMs);
	Message(Render(texts.levelUpDone), AfterStepMs);
	if (poll.step != Tutorial::Step::Finished) Message(StepWords(poll.step), 0, false);
	AsyncLog::InfoF(poll.context, "[tutorial] level-up lesson given to %s", Who().name.c_str());
}

bool LevelUpWaits() {
	const auto experience = NativeStatus::PlayerExperience();
	return g_lesson == Lesson::Waiting && experience && experience->level >= FirstLevelUp;
}
bool LevelUpUnderWay() { return g_lesson == Lesson::Following; }

void TellLevelUp(const D2RL::PluginContext* context) {
	g_lesson = Lesson::Told;
	Message(Render(Texts().levelUp), 0, true, LessonPrompt);
	AsyncLog::InfoF(context, "[tutorial] level-up lesson begins for %s", Who().name.c_str());
}
}
