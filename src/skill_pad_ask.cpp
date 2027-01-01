#include "skill_pad_ask.h"

#include "async_log.h"
#include "menu_model.h"
#include "menu_parts.h"
#include "native_skill_icons.h"
#include "native_ui.h"
#include "native_widgets.h"
#include "pad_filter.h"
#include "panel_state.h"
#include "place_here.h"
#include "screen_reader.h"
#include "skill_tree_lists.h"
#include "skill_tree_part.h"
#include "speech_strings.h"

#include <windows.h>
#include <optional>
#include <string>

namespace D2RAccess::SkillPadAsk {
namespace {
using PadAskGate::Mode;

// Where the buttons that can take a point are; the tree's other icons (attack, what items give) are none of them.
constexpr std::string_view Panel = "SkillsTreePanel", PointButtons = "SkillButtonContainer";

MenuOrder::Id g_asked = 0; // the skill the controller's question is about, 0 when it has none

// The skill the game's focus is on, as the tree's part knows it.
struct Skill {
	MenuView::Control control;
	MenuOrder::Id stop = 0;
	MenuPart::Check check;
	bool asks = false;
};

std::optional<Skill> Focused(const D2RL::PluginContext* context, uintptr_t panel, uint64_t now) {
	const auto focus = NativeUi::CurrentFocus();
	if (focus.panel != panel || !NativeSkillIcons::InTree(focus.widget)) return std::nullopt;
	const uintptr_t container = NativeUi::Parent(focus.widget);
	const auto id = NativeSkillIcons::Skill(focus.widget);
	if (!id || NativeWidgets::ReadName(container) != PointButtons) return std::nullopt;
	MenuModel::Entry entry;
	entry.widget = focus.widget, entry.panel = panel, entry.tab = NativeUi::Parent(container);
	entry.name = NativeWidgets::ReadName(focus.widget), entry.kind = UiText::Kind::Button;
	Skill skill;
	auto& control = skill.control;
	control.panel = Panel, control.name = entry.name, control.kind = entry.kind, control.skill = *id;
	control.disabled = NativeUi::Enabled(focus.widget) == false || NativeUi::ButtonDisabled(focus.widget) == true;
	SkillTreePart::Fill(context, control, entry);
	skill.stop = SkillTreeLists::StopOf(*id);
	const MenuPart::List list{};
	const MenuPart::Stop stop{.id = skill.stop, .control = 0};
	skill.check = SkillTreeLists::Check({{&control, 1}, list, stop}, {context, now});
	skill.asks = skill.check.kind == MenuPart::Check::Kind::Ask && control.points != 0;
	return skill;
}

void Say(const std::string& words) {
	ScreenReader::Speak(words, true);
	PlaceSpeech::Shared().SpokenFor(PlaceSpeech::Here()); // the readers do not name the skill over it
}

void Drop() {
	if (g_asked && MenuParts::Standing(g_asked)) MenuParts::Unask();
	g_asked = 0;
}
}

void Tick(const D2RL::PluginContext* context) {
	const uint64_t now = GetTickCount64();
	const auto seen = PadFilter::TakeAsk();
	// Anything else of the pad ends a question, the keyboard's too.
	if (seen.other) MenuParts::Unask(), g_asked = 0;
	const uintptr_t panel = PadFilter::Filtering() && SkillTreeLists::Ask() ? NativeWidgets::FindPanel(Panel) : 0;
	if (!panel || !NativeUi::Visible(panel)) {
		Drop();
		PadFilter::SetAsk(Mode::Off);
		return;
	}
	const auto& open = PanelState::OpenPanels();
	MenuParts::Over(open);
	const auto skill = Focused(context, panel, now);
	if (g_asked && (!skill || skill->stop != g_asked)) Drop();

	// It answers the question, Enter's too, and the game does the spending.
	if (seen.passed && skill && MenuParts::Standing(skill->stop)) {
		AsyncLog::Info(context, "[pad] A went to the game to spend the point");
		MenuParts::Unask();
		g_asked = 0;
	}
	if (seen.kept) {
		// Kept, though it would not ask now: it was decided before the focus or the question was looked at.
		const bool answer = skill && skill->asks && MenuParts::Answerable(skill->stop, skill->check.state, now);
		if (skill && skill->asks && !answer) {
			const auto acted = MenuParts::Asked(skill->stop, skill->check, now, skill->check.more, open);
			if (acted.kind == MenuLayer::Acted::Kind::Say) {
				AsyncLog::InfoF(context, "[pad] A asks first: \"%s\"", acted.say.c_str());
				g_asked = skill->stop;
				Say(acted.say);
			}
		} else {
			AsyncLog::Info(context, "[pad] A kept from the game before the skill was looked at");
			Say(Strings::Current().notYet);
		}
	}
	// The rest of the question, once the game has drawn the tooltip it comes from.
	if (g_asked && skill && MenuParts::MoreOwed(g_asked)) {
		const MenuPart::List list{};
		const MenuPart::Stop stop{.id = g_asked, .control = 0};
		if (const auto rest = SkillTreePart::Tree.more({{&skill->control, 1}, list, stop}, now); !rest.empty()) {
			AsyncLog::InfoF(context, "[pad] the rest of the question: \"%s\"", rest.c_str());
			ScreenReader::Speak(rest, false);
			MenuParts::Told();
		}
	}
	const bool keeps = skill && skill->asks && !MenuParts::Answerable(skill->stop, skill->check.state, now);
	PadFilter::SetAsk(keeps ? Mode::Keep : Mode::Pass);
}
}
