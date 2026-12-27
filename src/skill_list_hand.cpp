#include "skill_list_hand.h"

#include "async_log.h"
#include "localization.h"
#include "native_skill_hand.h"
#include "native_skill_hotkeys.h"
#include "native_widgets.h"
#include "screen_reader.h"
#include "ui_text.h"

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
}

void Watch(const D2RL::PluginContext* context, uint64_t now, const std::string& menu) {
	const bool open = (' ' + menu).find(' ' + std::string(Panel) + ' ') != std::string::npos;
	const Hand hand = open ? NativeSkillHand::Chosen() : Hand::None;
	if (hand == g_said) return;
	g_said = hand;
	if (hand == Hand::None) return;
	const std::string words = UiText::Clean(Localization::Text(hand == Hand::Left ? LeftHandKey : RightHandKey));
	AsyncLog::InfoF(context, "[cursor] the list of skills is open for the %s hand; said \"%s\"", hand == Hand::Left ? "left" : "right", words.c_str());
	if (!words.empty()) ScreenReader::Urge(words, now + HoldMs);
	if (NativeSkillHotkeys::CanAssign()) return;
	// Our own keys can't assign: the game's are the only way left, and only its hint names them.
	const uintptr_t panel = NativeWidgets::FindPanel(Panel);
	const uintptr_t hint = panel ? NativeWidgets::FindChild(panel, BindHint) : 0;
	ScreenReader::Tell(UiText::Clean(hint ? NativeWidgets::ReadText(hint) : std::string{}), {"hint"});
}

void Reset() { g_said = Hand::None; }
}
