#include "settings_groups.h"

#include "settings_rows.h"
#include "speech_strings.h"
#include "audio_description.h"
#include "auto_detail.h"
#include "character_stats_reader.h"
#include "describe_service.h"
#include "focus_tracker.h"
#include "game_text_reader.h"
#include "grid_edge_service.h"
#include "ground_item_service.h"
#include "ground_item_text.h"
#include "interaction_reader.h"
#include "inventory_arrival_service.h"
#include "keyboard_menu.h"
#include "modal_reader.h"
#include "progress_service.h"
#include "quest_service.h"
#include "skill_bar_service.h"
#include "skill_hotkey_service.h"
#include "skill_navigation.h"
#include "trade_service.h"
#include "tutorial_service.h"
#include "vitals_service.h"
#include "weapon_swap_service.h"
#include "menu_parts.h"
#include "skill_tree_lists.h"

#include <string>

// Items and menus, and what is said unasked.
namespace D2RAccess::SettingsMenu {
SettingsList::Group ItemsGroup() {
	using T = Strings::Table;
	const auto phrase = [](const char* T::* on, const char* T::* off) {
		return [on, off](bool state) { return std::string(Strings::Current().*(state ? on : off)); };
	};
	using Item = GroundItemService::Switch;
	const auto item = [](Item which) { return [which] { return GroundItemService::Enabled(which); }; };
	const auto setItem = [](Item which) { return [which](bool on) { GroundItemService::SetEnabled(which, on); }; };
	return {GroupName(SettingsGroup::Items), {
		DropSpeech(),
		{GroundItemService::GoldSpeech, GroundItemService::SetGoldSpeech, phrase(&T::goldSpeechOn, &T::goldSpeechOff), false, "gold-speech"},
		{item(Item::Speech), setItem(Item::Speech), [](bool on) { return std::string(GroundItemText::Enabled(on)); }, true, "item-speech"},
		{GroundItemText::SilverEnabled, GroundItemText::SetSilverEnabled, phrase(&T::greyItemsOn, &T::greyItemsOff), true, "silver-items"},
		{AutoDetail::Enabled, AutoDetail::SetEnabled, phrase(&T::autoDetailEnabled, &T::autoDetailDisabled), true, "auto-detail"},
		{AutoDetail::ControlTooltips, AutoDetail::SetControlTooltips, phrase(&T::controlTooltipsEnabled, &T::controlTooltipsDisabled), true, "control-tooltips"},
		{InteractionReader::HandSpeech, InteractionReader::SetHandSpeech, phrase(&T::handSpeechOn, &T::handSpeechOff), false, "hand-speech"},
		{InteractionReader::CompareAloud, InteractionReader::SetCompareAloud, phrase(&T::compareAloudOn, &T::compareAloudOff), false, "compare-aloud"},
		{InteractionReader::ItemCells, InteractionReader::SetItemCells, phrase(&T::itemCellsOn, &T::itemCellsOff), false, "item-cells"},
		{InteractionReader::CompareHint, InteractionReader::SetCompareHint, phrase(&T::compareHintOn, &T::compareHintOff), false, "compare-hint"},
		{GridEdgeService::Enabled, GridEdgeService::SetEnabled, phrase(&T::gridEdgeOn, &T::gridEdgeOff), false, "inventory-edge"},
		{InventoryArrivalService::StashNotice, InventoryArrivalService::SetStashNotice, phrase(&T::stashNoticeOn, &T::stashNoticeOff), false, "stash-notice"},
		{CharacterStatsReader::FocusPoints, CharacterStatsReader::SetFocusPoints, phrase(&T::statPointsFocusOn, &T::statPointsFocusOff), false, "stat-points-focus"},
		{CharacterStatsReader::ZeroPoints, CharacterStatsReader::SetZeroPoints, phrase(&T::zeroPointsOn, &T::zeroPointsOff), false, "zero-points"},
		{SkillNavigation::Enabled, SkillNavigation::SetEnabled, phrase(&T::skillGridOn, &T::skillGridOff), false, "skill-grid"},
		{[] { return SkillBarService::Enabled(); }, [](bool on) { SkillBarService::SetEnabled(on); }, phrase(&T::skillBarReaderOn, &T::skillBarReaderOff), false, "skill-bar"},
		{FocusTracker::ScreenHints, FocusTracker::SetScreenHints, phrase(&T::screenHintsOn, &T::screenHintsOff), false, "screen-hints"},
		{GameTextReader::Enabled, GameTextReader::SetEnabled, phrase(&T::gameTextEnabled, &T::gameTextDisabled), true, "game-text"},
		{GameTextReader::VoicedDialogue, GameTextReader::SetVoicedDialogue, phrase(&T::voicedDialogueOn, &T::voicedDialogueOff), false, "voiced-dialogue"},
		{KeyboardMenu::ArrowRepeat, KeyboardMenu::SetArrowRepeat, phrase(&T::menuArrowRepeatOn, &T::menuArrowRepeatOff), false, "menu-arrow-repeat"},
		{KeyboardMenu::ArrowGuard, KeyboardMenu::SetArrowGuard, phrase(&T::menuArrowGuardOn, &T::menuArrowGuardOff), false, "menu-arrow-guard"},
		{KeyboardMenu::ArrowReturn, KeyboardMenu::SetArrowReturn, phrase(&T::menuArrowReturnOn, &T::menuArrowReturnOff), false, "menu-arrow-return"},
		{KeyboardMenu::TabList, KeyboardMenu::SetTabList, phrase(&T::menuTabListOn, &T::menuTabListOff), false, "menu-tab-list"},
		{MenuParts::Enabled, MenuParts::SetEnabled, phrase(&T::menuOrderOn, &T::menuOrderOff), false, "menu-order"},
		{MenuParts::Wrap, MenuParts::SetWrap, phrase(&T::menuWrapOn, &T::menuWrapOff), false, "menu-wrap"},
		{SkillTreeLists::Ask, SkillTreeLists::SetAsk, phrase(&T::skillSpendAskOn, &T::skillSpendAskOff), false, "skill-spend-ask"},
		{DescribeService::Enabled, DescribeService::SetEnabled, phrase(&T::describeKeyOn, &T::describeKeyOff), false, "describe-key"},
	}};
}

SettingsList::Group AlertsGroup() {
	using T = Strings::Table;
	const auto phrase = [](const char* T::* on, const char* T::* off) {
		return [on, off](bool state) { return std::string(Strings::Current().*(state ? on : off)); };
	};
	return {GroupName(SettingsGroup::Alerts), {
		{[] { return VitalsService::Enabled(); }, [](bool on) { VitalsService::SetEnabled(on); }, phrase(&T::vitalsEnabled, &T::vitalsDisabled), true, "vitals"},
		ManaAlerts(),
		{VitalsService::ExperienceReport, VitalsService::SetExperienceReport, phrase(&T::experienceReportOn, &T::experienceReportOff), false, "experience-report"},
		{ProgressService::LevelNews, ProgressService::SetLevelNews, phrase(&T::levelNewsOn, &T::levelNewsOff), false, "level-news"},
		{VitalsService::LifeExperience, VitalsService::SetLifeExperience, phrase(&T::lifeExperienceOn, &T::lifeExperienceOff), false, "life-experience"},
		{VitalsService::StatusAlerts, VitalsService::SetStatusAlerts, phrase(&T::statusAlertsOn, &T::statusAlertsOff), false, "status-alerts"},
		{VitalsService::StatusEnds, VitalsService::SetStatusEnds, phrase(&T::statusEndsOn, &T::statusEndsOff), false, "status-end-alerts"},
		BuffEndAlert(),
		{VitalsService::LowLifeSound, VitalsService::SetLowLifeSound, phrase(&T::lowLifeOn, &T::lowLifeOff), false, "low-life-sound"},
		LowLifeThreshold(),
		{VitalsService::MinionsReported, VitalsService::SetMinionsReported, phrase(&T::minionReportOn, &T::minionReportOff), false, "minion-report"},
		{VitalsService::MercenaryReported, VitalsService::SetMercenaryReported, phrase(&T::mercenaryReportOn, &T::mercenaryReportOff), false, "mercenary-report"},
		{VitalsService::PartyFirst, VitalsService::SetPartyFirst, phrase(&T::partyFirstOn, &T::partyFirstOff), false, "party-first"},
		{VitalsService::PartyAlerts, VitalsService::SetPartyAlerts, phrase(&T::partyLifeOn, &T::partyLifeOff), false, "party-life-alerts"},
		{VitalsService::SkillsReported, VitalsService::SetSkillsReported, phrase(&T::skillReportOn, &T::skillReportOff), false, "skill-report"},
		{VitalsService::ChargeAlerts, VitalsService::SetChargeAlerts, phrase(&T::chargeAlertsOn, &T::chargeAlertsOff), false, "charge-alerts"},
		ChargeChordMode(),
		{VitalsService::MovementAlerts, VitalsService::SetMovementAlerts, phrase(&T::movementAlertsOn, &T::movementAlertsOff), false, "movement-alerts"},
		{VitalsService::AmmoAlerts, VitalsService::SetAmmoAlerts, phrase(&T::ammoAlertsOn, &T::ammoAlertsOff), false, "ammo-alerts"},
		{VitalsService::DurabilityAlerts, VitalsService::SetDurabilityAlerts, phrase(&T::durabilityAlertsOn, &T::durabilityAlertsOff), false, "durability-alerts"},
		{[] { return QuestService::Enabled(); }, [](bool on) { QuestService::SetEnabled(on); }, phrase(&T::questAlertsEnabled, &T::questAlertsDisabled), true, "quest-alerts"},
		{GameTextReader::MercenaryBark, GameTextReader::SetMercenaryBark, phrase(&T::mercenaryBarkOn, &T::mercenaryBarkOff), false, "mercenary-bark"},
		{[] { return TradeService::Enabled(); }, [](bool on) { TradeService::SetEnabled(on); }, phrase(&T::tradeAlertsOn, &T::tradeAlertsOff), false, "trade-alerts"},
		{[] { return WeaponSwapService::Enabled(); }, [](bool on) { WeaponSwapService::SetEnabled(on); }, phrase(&T::weaponSwapAlertsOn, &T::weaponSwapAlertsOff), false, "weapon-swap-alerts"},
		{SkillHotkeyService::Enabled, SkillHotkeyService::SetEnabled, phrase(&T::skillHotkeysOn, &T::skillHotkeysOff), false, "skill-hotkeys"},
		{SkillHotkeyService::QuickCastNames, SkillHotkeyService::SetQuickCastNames, phrase(&T::quickCastNamesOn, &T::quickCastNamesOff), false, "quick-cast-names"},
		{AudioDescription::Enabled, AudioDescription::SetEnabled, phrase(&T::audioDescriptionOn, &T::audioDescriptionOff), false, "audio-description"},
		{TutorialService::Enabled, TutorialService::SetEnabled, phrase(&T::tutorialOn, &T::tutorialOff), false, "tutorial"},
		{TutorialService::WaitForSounds, TutorialService::SetWaitForSounds, phrase(&T::tutorialSoundWaitOn, &T::tutorialSoundWaitOff), false, "tutorial-sound-wait"},
		{WeaponSwapService::SetNumber, WeaponSwapService::SetSetNumber, phrase(&T::weaponSetNumberOn, &T::weaponSetNumberOff), false, "weapon-set-number"},
		{ModalReader::MenuNews, ModalReader::SetMenuNews, phrase(&T::menuNewsOn, &T::menuNewsOff), false, "main-menu-news"},
	}};
}
}
