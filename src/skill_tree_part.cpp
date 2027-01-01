#include "skill_tree_part.h"

#include "async_log.h"
#include "character_stats_reader.h"
#include "localization.h"
#include "native_skill_bar.h"
#include "native_skill_icons.h"
#include "native_skill_text.h"
#include "native_status.h"
#include "native_tooltips.h"
#include "native_ui.h"
#include "native_widgets.h"
#include "progress_service.h"
#include "progression_text.h"
#include "skill_assign_service.h"
#include "skill_tree_lists.h"
#include "ui_text.h"

#include <algorithm>
#include <string>

namespace D2RAccess::SkillTreePart {
namespace {
// The game's strings around what a skill's tooltip says of the next point (skills.json; skillTree, 3.3.93787).
constexpr std::string_view NextLevel = "StrSkill1", FirstLevel = "StrSkill17", Synergies = "Sksyn";
constexpr size_t NameLines = 3; // a tooltip's name is in its first lines, under whether it is learned

const D2RL::PluginContext* g_context = nullptr;
int g_noBlock = -1; // the skill whose tooltip was last logged as saying nothing of the next point

bool Disabled(uintptr_t widget) { return NativeUi::Enabled(widget) == false || NativeUi::ButtonDisabled(widget) == true; }

// As the tree first opens, a button under another tab has no number drawn on it yet, and would count as level 0.
int LevelOf(int skill, uintptr_t button) {
	const auto level = NativeSkillText::LevelOf(skill);
	return level ? level->total : NativeSkillIcons::Level(button);
}

// The skills under a tab, open or not: its buttons are there either way.
void ReadTab(MenuView::Control& control, uintptr_t tab) {
	for (const uintptr_t container : NativeUi::Children(tab))
		for (const uintptr_t button : NativeUi::Children(container)) {
			if (!NativeSkillIcons::InTree(button)) continue;
			control.chosen = control.chosen || NativeUi::Visible(container);
			const auto skill = NativeSkillIcons::Skill(button);
			if (!skill) continue;
			const auto place = ProgressionText::ParseSkillButton(NativeWidgets::ReadName(button));
			control.skills.push_back({*skill, place.cell.y, place.cell.x, LevelOf(*skill, button), Disabled(button)});
		}
}

MenuPart::Layout Read(MenuPart::Controls controls, const MenuPart::Hand&) {
	return SkillTreeLists::Read(controls, {.lastSpent = ProgressService::LastSpent()});
}

// The tooltip drawn for the skill, once it is there.
std::string More(const MenuPart::At& at, uint64_t now) {
	if (at.stop.control < 0) return {};
	const auto& button = at.controls[static_cast<size_t>(at.stop.control)];
	const auto tooltip = NativeTooltips::Latest(now);
	if (!tooltip.widget || NativeSkillIcons::Skill(tooltip.widget) != button.skill) return {};
	const auto lines = ProgressionText::SkillLines(tooltip.body);
	const auto names = lines.begin() + static_cast<std::ptrdiff_t>(std::min(lines.size(), NameLines));
	if (button.text.empty() || std::none_of(lines.begin(), names, [&](const std::string& line) { return line.find(button.text) != std::string::npos; }))
		return {};
	const auto text = [](std::string_view key) { return UiText::Clean(Localization::Text(key)); };
	auto gain = SkillTreeLists::Gain(lines, text(NextLevel), text(FirstLevel), text(Synergies));
	if (gain.empty() && g_noBlock != button.skill) {
		g_noBlock = button.skill;
		AsyncLog::WarnF(g_context, "[skill tree] no next level in the tooltip of skill %d", button.skill);
	}
	return gain;
}
}

const MenuPart::Part Tree{.name = "skill tree", .owns = SkillTreeLists::Owns, .read = Read, .line = SkillTreeLists::Line,
	.where = SkillTreeLists::Where, .room = SkillTreeLists::Nothing, .check = SkillTreeLists::Check, .more = More,
	.takes = SkillTreeLists::Takes, .enterAtOnce = true};

void Fill(const D2RL::PluginContext* context, MenuView::Control& control, const MenuModel::Entry& entry) {
	g_context = context;
	const auto points = NativeStatus::PlayerUnspent();
	control.points = points ? points->skills : -1;
	if (control.kind == UiText::Kind::TabButton) {
		control.text = UiText::Clean(NativeUi::TabLabel(entry.widget));
		ReadTab(control, entry.widget);
		if (points) control.remaining = CharacterStatsReader::SkillChoicesLeft(points->skills);
		control.saysNone = CharacterStatsReader::ZeroPoints();
	} else if (control.skill >= 0) {
		const auto experience = NativeStatus::PlayerExperience();
		control.characterLevel = experience ? experience->level : 0;
		control.text = NativeSkillBar::SkillName(control.skill);
		control.tab = NativeWidgets::ReadName(entry.tab);
		control.level = NativeSkillIcons::Level(entry.widget);
		control.key = SkillAssignService::KeyFor(control.skill);
	}
}
}
