#include "belt_fill.h"
#include "owed_answers.h"

#include "act_watch.h"
#include "character_stats_reader.h"
#include "cursor_voice.h"
#include "failure_reader.h"
#include "game_session.h"
#include "game_text_reader.h"
#include "gold_moved.h"
#include "gold_part.h"
#include "hire_news_service.h"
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
#include "pack_service.h"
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
#include "text_entry.h"
#include "title_screen.h"
#include "tutorial_offer.h"
#include "weapon_swap_order.h"
#include "weapon_swap_service.h"

#include <windows.h>

namespace D2RAccess::OwedAnswers {
namespace {
constexpr Row Table[] = {
	// Orders given in play.
	{"act", ActWatch::Owes},
	{"hop", ActWatch::OwesHop},
	{"order", [] { return KeyboardService::Waiting().What() != WaitingOrder::Behind::Nothing; }},
	{"swap", WeaponSwapOrder::Owes},
	{"hand-restore", SkillKeyService::Restoring},
	// Items and gold.
	{"gold", GoldMoved::Owes},
	{"hired", HireNews::Holds},
	{"belt-fill", BeltFill::Owes},
	{"bag-move", [] { return GameSession::Now().ready && InventoryArrivalService::Waits(); }},
	{"item-hand", ItemHandReader::Settles},
	{"equip", ItemHandReader::Equips},
	{"sort", SortReport::Owes},
	{"stash", InventoryPlace::Owes},
	{"shop-box", GameTextReader::Owes},
	{"weapon-set", WeaponSwapService::Owes},
	// Skills, points and quests.
	{"skill-assign", SkillAssignService::Owes},
	{"skill-choice", SkillListHand::Owes},
	{"skill-point", [] { return GameSession::Now().ready && ProgressService::Owes(); }},
	{"stat-points", CharacterStatsReader::Owes},
	{"skill-tree", SkillBranchReader::Owes},
	{"quest-pane", [] { return QuestPane::Shared().Owes(); }},
	{"quest-alert", QuestService::Owes},
	// Menus and dialogs.
	{"cursor", CursorVoice::Owes},
	{"menu-tab", MenuParts::Turning},
	{"menu-scroll", [] { return MenuScroll::Row().widget != 0 || MenuNearest::AtEdge(); }},
	{"panels", [] { return PanelState::Unsettled(GetTickCount64()); }},
	{"dialog", KeyboardMenu::Landing},
	{"question", QuestionReader::Owes},
	{"modal", ModalReader::Owes},
	{"fall", ModalReader::OwesFall},
	{"failure", FailureReader::Owes},
	{"class-choice", MenuControls::Owes},
	{"typing", TextEntry::Owes},
	{"gold-step", GoldPart::Owes},
	{"multiplayer", MultiplayerPart::Owes},
	{"hire", HireStats::Owes},
	{"graphics", LegacyGraphics::Owes},
	{"title-pad", TitleScreen::Owes},
	{"tutorial-offer", TutorialOffer::Owes},
	{"settings", SettingsPersist::Owes},
	{"drops", GroundItemService::Owes},
	{"pack", PackService::Owes},
	{News, D2RAccess::News::WaitsForGap},
};
}

std::span<const Row> Rows() { return Table; }

const char* First() {
	for (const auto& row : Table)
		if (row.owed()) return row.name;
	return nullptr;
}
}
