#pragma once

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <string_view>

// Who says a panel as it opens: its title (WindowAnnouncer) and what stands in it (ModalReader and the readers of
// their own). A panel not listed has its layout's title said and its texts read when nothing in it has the focus. Pure.
namespace D2RAccess::PanelReaders {
enum class Title : uint8_t {
	Layout,  // the layout's, or for a dialog without one its name in words
	Runtime, // the game sets it as the panel opens, and it is read from the panel then
	None,    // the panel opens with its own words
};
enum class Body : uint8_t {
	Whole,     // ModalReader, from the live tree
	Own,       // a reader of the panel's own
	Focus,     // the readers of the focus; ModalReader keeps the pad's button legends and says nothing else
	Sentences, // ModalReader, whole sentences once their boxes are filled (SelfReadScreens)
	Death,     // ModalReader: who killed the player, then the screen's sentences, the last as the character lies dead. The cursor waits for it as for a question
	Question,  // QuestionReader: the question, then the keyboard's cursor on its first answer
};
struct Panel { std::string_view name; Title title = Title::Layout; Body body = Body::Whole; };

inline constexpr Panel Panels[] = {
	// The prompt is TitleScreen's; read whole, the copyright and the loader's name came before it.
	{"TitleScreenPanel", Title::Layout, Body::Own},
	// The skill tree says its branch and the choices left through the interaction reader; read whole it was each
	// assigned skill's level and hotkey, "1, X, 1, B", ahead of them (a tester, 2026-11-02).
	{"SkillsTreePanel", Title::Layout, Body::Own},
	// The "Help (H)" label that comes back whenever a menu closes in mouse mode. It has no title either: its Layout is
	// no different from None.
	{"HelpButtonPanel", Title::Layout, Body::Own},
	// The list of skills: the hand and the skill under the cursor say it (skill_list_hand.h), not the numbers on its
	// icons and the F keys ("1, 1, Press F1-F8 to bind a skill", 2026-12-27). No title in the layouts, as above.
	{"SkillSelect", Title::Layout, Body::Own},
	// A waypoint's acts and places are the focus's: read whole they were "Waypoint, Close, Rogue Encampment, ..."
	// in one breath (2026-12-27).
	{"WaypointsPanelExpansion", Title::Layout, Body::Own},
	{"WaypointsPanelOriginal", Title::Layout, Body::Own},
	// The act and the quest are said as the cursor or the pad's focus comes to them (GameTextReader): read whole it was
	// the title again and two buttons, "Quest Log, Close, Play Quest Dialogue" (2026-12-29).
	{"QuestLogPanelExpansion", Title::Layout, Body::Focus},
	{"QuestLogPanelOriginal", Title::Layout, Body::Focus},
	// The death and end screens say themselves, "You have died" first; the layout name only delayed that (a tester,
	// 2026-10-23).
	{"YouDiedModal", Title::None, Body::Death},
	{"EndScreenPanel", Title::None, Body::Sentences},
	{"EndScreenPanelExpansion", Title::None, Body::Sentences},
	// Drop Gold, Deposit, Withdraw or Offer by what else is open; the layout's own is always Drop Gold (a tester,
	// 2026-10-20). The Imbue panel is also the Orifice of Tal Rasha's Chamber and Larzuk's sockets (2026-11-29).
	{"DropGoldModal", Title::Runtime, Body::Whole},
	{"ImbueItemsPanel", Title::Runtime, Body::Whole},
	// Opened anew in every frame while it shows, and read as one (failure_reader.h).
	{"FatalErrorPanel", Title::None, Body::Own},
	{"ConfirmationModal", Title::None, Body::Question},
	{"DismissableModal", Title::None, Body::Question},
	{"DeleteCharacterModal", Title::None, Body::Question},
};

constexpr Panel Of(std::string_view name) {
	const auto found = std::ranges::find(Panels, name, &Panel::name);
	return found == std::end(Panels) ? Panel{name} : *found;
}
// Words and their answers, with no title of its own on screen: the cursor lands on the first answer once they are said.
constexpr bool Question(std::string_view name) { return Of(name).body == Body::Question || Of(name).body == Body::Death; }

// Controls the game names itself through a message that carries the selection (CharacterCreate:Hover <class>), where
// the focus tracker would say their panel's title.
inline constexpr std::string_view NamedByMessage[] = {"HDCharacterSelectorWidget"};
constexpr bool FocusQuiet(std::string_view type) { return std::ranges::find(NamedByMessage, type) != std::end(NamedByMessage); }
}
