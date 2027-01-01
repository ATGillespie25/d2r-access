// The table behind test mode's `settle`: each row asks its own service, and is over when that says so. What each
// service tells from is tested with the service's own logic.
#include "act_watch.h"
#include "character_stats_reader.h"
#include "cursor_voice.h"
#include "failure_reader.h"
#include "game_session.h"
#include "game_text_reader.h"
#include "belt_fill.h"
#include "gold_moved.h"
#include "gold_part.h"
#include "ground_item_service.h"
#include "hire_stats.h"
#include "inventory_arrival_service.h"
#include "inventory_place.h"
#include "item_hand_reader.h"
#include "keyboard_menu.h"
#include "keyboard_service.h"
#include "legacy_graphics.h"
#include "menu_controls.h"
#include "menu_nearest.h"
#include "menu_parts.h"
#include "menu_scroll.h"
#include "modal_reader.h"
#include "multiplayer_part.h"
#include "news.h"
#include "owed_answers.h"
#include "panel_state.h"
#include "progress_service.h"
#include "quest_pane.h"
#include "quest_service.h"
#include "question_reader.h"
#include "settings_persist.h"
#include "skill_assign_service.h"
#include "skill_branch_reader.h"
#include "skill_key_service.h"
#include "skill_list_hand.h"
#include "sort_report.h"
#include "test_support.h"
#include "text_entry.h"
#include "title_screen.h"
#include "tutorial_offer.h"
#include "weapon_swap_order.h"
#include "weapon_swap_service.h"

#include <string>
#include <string_view>

namespace {
std::string_view g_on; // the one row that is owed something
bool g_ready = true;
D2RAccess::WaitingOrder g_order;
bool Owing(std::string_view row) { return g_on == row; }
}

namespace D2RAccess {
namespace ActWatch { bool Owes() { return Owing("act"); } bool OwesHop() { return Owing("hop"); } }
namespace KeyboardService { WaitingOrder& Waiting() { return g_order; } }
namespace HireNews { bool Holds() { return Owing("hired"); } }
namespace WeaponSwapOrder { bool Owes() { return Owing("swap"); } }
namespace SkillKeyService { bool Restoring() { return Owing("hand-restore"); } }
namespace GoldMoved { bool Owes() { return Owing("gold"); } }
namespace BeltFill { bool Owes() { return Owing("belt-fill"); } }
namespace GameSession { Play::Lifecycle Now() { return {.ready = g_ready}; } }
namespace InventoryArrivalService { bool Waits() { return Owing("bag-move"); } }
namespace ItemHandReader { bool Settles() { return Owing("item-hand"); } bool Equips() { return Owing("equip"); } }
namespace SortReport { bool Owes() { return Owing("sort"); } }
namespace InventoryPlace { bool Owes() { return Owing("stash"); } }
namespace GameTextReader { bool Owes() { return Owing("shop-box"); } }
namespace WeaponSwapService { bool Owes() { return Owing("weapon-set"); } }
namespace SkillAssignService { bool Owes() { return Owing("skill-assign"); } }
namespace SkillListHand { bool Owes() { return Owing("skill-choice"); } }
namespace ProgressService { bool Owes() { return Owing("skill-point"); } }
namespace CharacterStatsReader { bool Owes() { return Owing("stat-points"); } }
namespace SkillBranchReader { bool Owes() { return Owing("skill-tree"); } }
namespace QuestService { bool Owes() { return Owing("quest-alert"); } }
namespace CursorVoice { bool Owes() { return Owing("cursor"); } }
namespace MenuParts { bool Turning() { return Owing("menu-tab"); } }
namespace MenuNearest { bool AtEdge() { return false; } }
namespace MenuScroll { const MenuCursor::Place& Row() { static MenuCursor::Place row; row.widget = Owing("menu-scroll") ? 1 : 0; return row; } }
namespace PanelState { bool Unsettled(uint64_t) { return Owing("panels"); } }
namespace KeyboardMenu { bool Landing() { return Owing("dialog"); } }
namespace QuestionReader { bool Owes() { return Owing("question"); } }
namespace ModalReader { bool Owes() { return Owing("modal"); } bool OwesFall() { return Owing("fall"); } }
namespace FailureReader { bool Owes() { return Owing("failure"); } }
namespace MenuControls { bool Owes() { return Owing("class-choice"); } }
namespace TextEntry { bool Owes() { return Owing("typing"); } }
namespace GoldPart { bool Owes() { return Owing("gold-step"); } }
namespace MultiplayerPart { bool Owes() { return Owing("multiplayer"); } }
namespace HireStats { bool Owes() { return Owing("hire"); } }
namespace LegacyGraphics { bool Owes() { return Owing("graphics"); } }
namespace TitleScreen { bool Owes() { return Owing("title-pad"); } }
namespace TutorialOffer { bool Owes() { return Owing("tutorial-offer"); } }
namespace SettingsPersist { bool Owes() { return Owing("settings"); } }
namespace GroundItemService { bool Owes() { return Owing("drops"); } }
namespace PackService { bool Owes() { return Owing("pack"); } }
namespace News { bool WaitsForGap() { return Owing(OwedAnswers::News); } }
}

int main() {
	using namespace D2RAccess;
	Check(!OwedAnswers::First(), "with nothing under way nothing is owed");
	for (const auto& row : OwedAnswers::Rows()) {
		const std::string_view name = row.name;
		Check(name.find(' ') == std::string_view::npos, "a name is one word of `status`");
		g_on = name;
		if (name == "order") {
			WaitingOrder::Order replaced;
			(void)g_order.WaitForWay(1, 1, replaced);
		}
		if (name == "quest-pane") QuestPane::Shared().Clicked();
		const char* first = OwedAnswers::First();
		Check(first && first == name, std::string(name) + " is named while it is owed");
		for (const auto& other : OwedAnswers::Rows())
			Check(&other == &row || !other.owed(), std::string(name) + " is owed by one row alone");
		g_on = {};
		g_order = {};
		QuestPane::Shared().Reset();
		Check(!OwedAnswers::First(), std::string(name) + " is over once its service says so");
	}
	for (const std::string_view name : {"bag-move", "skill-point"}) {
		g_on = name;
		g_ready = false;
		Check(!OwedAnswers::First(), "a game that was left owes nothing");
		g_ready = true;
	}
	Check(std::string_view(OwedAnswers::Rows().back().name) == OwedAnswers::News, "news comes last, so that all else is named before it");
	Passed();
}
