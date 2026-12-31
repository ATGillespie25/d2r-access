#include "skill_branch_reader.h"

#include "async_log.h"
#include "character_stats.h"
#include "control_phrase.h"
#include "menu_parts.h"
#include "native_widgets.h"
#include "phrase.h"
#include "place_speech.h"
#include "progress_watch.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "ui_text.h"

#include <algorithm>
#include <iterator>
#include <string_view>

#include <windows.h>

namespace D2RAccess::SkillBranchReader {
namespace {
using Phrase::Append;

// The skill-tree branch last read: its tabs are separate widgets, so TabReader
// never sees a branch change and the skill readout has to name it itself.
// Forgotten once the focus leaves the tree's panel, so a reopened tree names it again.
uintptr_t g_skillTab = 0;
uintptr_t g_skillTabPanel = 0;
// The branch tab the keyboard cursor stood on and read aloud, so its first skill does not
// name the branch again ("Warcries", then "Warcries. Howl", measured 2026-11-16).
uintptr_t g_tabSaid = 0, g_tabSaidPanel = 0;
std::string g_tabSaidTitle;
uintptr_t g_branchShown = 0; // the branch the open tree showed last, whatever had focus
Progress::TreeChoices g_choices;

constexpr std::string_view SkillsTreePanel = "SkillsTreePanel";
constexpr const char* SkillContainers[] = {"SkillButtonContainer", "CommonSkillsContainer", "ItemSkillsContainer"};
constexpr std::string_view SkillCounter = "SkillCounter";
// The tab of the branch the tree shows, 0 if none is; `classTree` is set when it is a class's own.
uintptr_t OpenBranch(uintptr_t panel, bool* classTree = nullptr) {
	for (const uintptr_t tab : NativeUi::FindControls(panel, UiText::Kind::TabButton)) {
		if (!NativeUi::Visible(tab)) continue;
		for (const uintptr_t child : NativeUi::Children(tab)) {
			const auto name = NativeWidgets::ReadName(child);
			const auto known = std::find(std::begin(SkillContainers), std::end(SkillContainers), name);
			if (known == std::end(SkillContainers) || !NativeUi::Visible(child)) continue;
			if (classTree) *classTree = known == std::begin(SkillContainers);
			return tab;
		}
	}
	return 0;
}
}

void Tick(const D2RL::PluginContext* context, uint64_t now) {
	const uintptr_t panel = NativeWidgets::IsAvailable() ? NativeWidgets::FindPanel(SkillsTreePanel) : 0;
	if (!panel || !NativeUi::Visible(panel)) { g_branchShown = 0; g_choices.Closed(); return; }
	// With the tree in lists the list's name and its first words say all this (skill_tree_lists.cpp).
	if (MenuParts::Holds()) {
		g_choices.Named();
		g_choices.Said();
		g_branchShown = OpenBranch(panel);
		return;
	}
	const auto points = UiText::Clean(NativeWidgets::ReadText(NativeWidgets::FindChild(panel, SkillCounter)));
	const bool some = CharacterStats::HasPoints(points);
	if (g_choices.Due(some, now)) {
		AsyncLog::InfoF(context, "[skill-tree] choices left on opening -> \"%s\"", points.c_str());
		ScreenReader::Speak(points, false);
	}
	bool classTree = false;
	const uintptr_t open = OpenBranch(panel, &classTree);
	if (!open || open == g_branchShown) return;
	const bool first = !g_branchShown;
	g_branchShown = open;
	if (first || open == g_skillTab) return;
	std::string title = UiText::Clean(NativeUi::TabLabel(open));
	if (title.empty()) return;
	PlaceSpeech::Shared().Under(title);
	g_skillTab = open;
	g_skillTabPanel = panel;
	if (classTree && some) { Append(title, points); g_choices.Said(); }
	D2RAccess::AsyncLog::InfoF(context, "[skill-tree] branch shown -> \"%s\"", title.c_str());
	ScreenReader::Speak(title, true);
}

void Follow(NativeUi::Focus focus) {
	if (focus.panel != g_skillTabPanel) g_skillTab = g_skillTabPanel = 0;
	if (focus.panel != g_tabSaidPanel) g_tabSaid = g_tabSaidPanel = 0;
}

void NoteTab(NativeUi::Focus focus, const NativeProgression::Details& progression, std::string& text) {
	if (!progression.skill && focus.widget && NativeWidgets::ReadName(focus.panel) == SkillsTreePanel
		&& NativeUi::Classify(focus.widget).kind == UiText::Kind::TabButton) {
		g_choices.Named();
		g_tabSaid = focus.widget;
		g_tabSaidPanel = focus.panel;
		g_tabSaidTitle = text;
		// The arrows reach the branch tabs above the skills, and a tab said by its name alone
		// sounded like the branch changing under the player (a tester, 2026-11-16: "when I
		// am on one branch, it likes to move to another branch"). It says whether it is shown.
		if (const uintptr_t open = OpenBranch(focus.panel))
			text = ControlPhrase::Say({.name = text, .states = {open == focus.widget ? Strings::Current().selected : Strings::Current().notSelected}});
	}
}

void Lead(const D2RL::PluginContext* context, NativeUi::Focus focus, const NativeProgression::Details& progression,
	const std::string& branch, std::string& text) {
	if (MenuParts::Holds()) return;
	if (progression.skill && progression.tab && progression.tab != g_skillTab && progression.tab == g_tabSaid) {
		g_skillTab = progression.tab;
		g_skillTabPanel = focus.panel;
		if (text.starts_with(g_tabSaidTitle + ". ")) text.erase(0, g_tabSaidTitle.size() + 2);
	}
	if (progression.skill && progression.tab) {
		g_choices.Named();
		// The branch leads, as the tree opens and on each LT/RT change, with the skill
		// choices left in a class tree (a tester, 2026-10-13: "Defensive Auras, 1 Skill
		// choice"); General Skills has none of its own. On opening it queues behind the
		// window's title; a change interrupts.
		if (g_skillTab != progression.tab && !branch.empty()) {
			const bool opened = !g_skillTab;
			PlaceSpeech::Shared().Under(branch);
			std::string title = branch;
			if (progression.classTree && CharacterStats::HasPoints(progression.points)) {
				Append(title, progression.points);
				g_choices.Said();
			}
			AsyncLog::InfoF(context, "[skill-tree] branch %s -> \"%s\"", opened ? "opened" : "changed", title.c_str());
			ScreenReader::Speak(title, !opened);
		}
		g_skillTab = progression.tab;
		g_skillTabPanel = focus.panel;
	}
}

bool OpeningSaid(uint64_t now) { return g_choices.Follows(now); }

void Reset() {
	g_skillTab = 0;
	g_skillTabPanel = 0;
	g_tabSaid = g_tabSaidPanel = 0;
	g_tabSaidTitle.clear();
	g_choices.Closed();
}
bool Owes() { return g_choices.Waits(GetTickCount64()); }
}
