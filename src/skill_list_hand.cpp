#include "skill_list_hand.h"

#include "async_log.h"
#include "localization.h"
#include "menu_mouse.h"
#include "native_actions.h"
#include "native_skill_bar.h"
#include "native_skill_hand.h"
#include "native_skill_hotkeys.h"
#include "native_skill_icons.h"
#include "native_widgets.h"
#include "panel_state.h"
#include "play_scene.h"
#include "screen_reader.h"
#include "skill_choice.h"
#include "skill_facts.h"
#include "speech_strings.h"
#include "ui_text.h"

#include <algorithm>
#include <string_view>

namespace D2RAccess::SkillListHand {
namespace {
using NativeSkillHand::Hand;

// The game's own words for each hand: the lines of its help screen for the two mouse buttons.
constexpr const char* LeftHandKey = "StrHDHelpLeftMouse";
constexpr const char* RightHandKey = "StrHDHelpRightMouse";
constexpr std::string_view Panel = "SkillSelect";
constexpr std::string_view BindHint = "SkillBindText"; // "Press F1-F8 to bind a skill"
constexpr uint64_t HoldMs = 700; // Policy, as for a panel's title: the first skill waits behind the hand this long

Hand g_said = Hand::None;
SkillChoice::Request g_choice;
Hand g_choiceHand = Hand::None;

std::string Words(Hand hand) { return UiText::Clean(Localization::Text(hand == Hand::Left ? LeftHandKey : RightHandKey)); }
int Held(Hand hand) { return NativeActions::SelectedSkill(hand == Hand::Left ? NativeActions::Hand::Left : NativeActions::Hand::Right); }
}

void Watch(const D2RL::PluginContext* context, uint64_t now, const std::string& menu) {
	const bool open = (' ' + menu).find(' ' + std::string(Panel) + ' ') != std::string::npos;
	const Hand hand = open ? NativeSkillHand::Chosen() : Hand::None;
	if (hand == g_said) return;
	g_said = hand;
	if (hand == Hand::None) return;
	const std::string words = Words(hand);
	AsyncLog::InfoF(context, "[cursor] the list of skills is open for the %s hand; said \"%s\"", hand == Hand::Left ? "left" : "right", words.c_str());
	if (!words.empty()) ScreenReader::Urge(words, now + HoldMs);
	if (NativeSkillHotkeys::CanAssign()) return;
	// Our own keys can't assign: the game's are the only way left, and only its hint names them.
	const uintptr_t panel = NativeWidgets::FindPanel(Panel);
	const uintptr_t hint = panel ? NativeWidgets::FindChild(panel, BindHint) : 0;
	ScreenReader::Tell(UiText::Clean(hint ? NativeWidgets::ReadText(hint) : std::string{}), {"hint"});
}

void Clicked(const D2RL::PluginContext* context, uintptr_t icon, uint64_t now) {
	const auto skill = NativeSkillIcons::Skill(icon);
	g_choiceHand = NativeSkillHand::Chosen();
	if (!skill || g_choiceHand == Hand::None || Held(g_choiceHand) < 0) return; // a hand that cannot be read cannot answer
	AsyncLog::InfoF(context, "[skill-choice] asked: skill %d for the %s hand, which has %d", *skill, g_choiceHand == Hand::Left ? "left" : "right", Held(g_choiceHand));
	g_choice.Ask(*skill, now);
}

void Tick(const D2RL::PluginContext* context, uint64_t now) {
	if (!g_choice.Active()) return;
	const auto& open = PanelState::OpenPanels();
	const int skill = g_choice.Skill();
	const auto answer = g_choice.Tick(SkillFacts::Same(Held(g_choiceHand), skill), std::ranges::find(open, Panel) != open.end(), MenuMouse::Busy(), now);
	if (answer == SkillChoice::Answer::None) return;
	const bool held = answer == SkillChoice::Answer::Held;
	const auto& strings = Strings::Current();
	const std::string name = NativeSkillBar::SkillName(skill);
	AsyncLog::InfoF(context, "[skill-choice] skill %d: %s; the hand has %d", skill, held ? "in the hand" : "refused", Held(g_choiceHand));
	ScreenReader::Speak(held ? name + strings.listSeparator + Words(g_choiceHand) : Play::Format(strings.outcomeRefused, name.c_str()), true);
}

void Reset() { g_said = Hand::None; }
}
