#include "settings_groups.h"

#include "settings_rows.h"
#include "speech_strings.h"
#include "boss_life_service.h"
#include "descriptions.h"
#include "entity_cue_audio.h"
#include "entity_cue_service.h"
#include "entity_radar.h"
#include "entity_radar_service.h"
#include "ground_item_service.h"
#include "known_ground_service.h"
#include "map_survey_service.h"
#include "movement_service.h"
#include "native_entities.h"
#include "navigation_mode.h"
#include "navigation_mode_service.h"
#include "place_service.h"
#include "room_service.h"
#include "target_service.h"
#include "terrain_service.h"
#include "walk_orders.h"
#include "wall_slide_service.h"

// Enemies and NPCs, and finding the way.
namespace D2RAccess::SettingsMenu {
SettingsList::Group EnemiesGroup() {
	using T = Strings::Table;
	const auto phrase = [](const char* T::* on, const char* T::* off) {
		return [on, off](bool state) { return std::string(Strings::Current().*(state ? on : off)); };
	};
	using Cue = EntityCueService::Cue;
	const auto cue = [](Cue which) { return [which] { return EntityCueService::Enabled(which); }; };
	const auto setCue = [](Cue which) { return [which](bool on) { EntityCueService::SetEnabled(which, on); }; };
	auto strengths = Strengths(); // enemy pan, enemy pitch, item pan
	return {GroupName(SettingsGroup::Enemies), {
		{cue(Cue::All), setCue(Cue::All), phrase(&T::entityCuesEnabled, &T::entityCuesDisabled), true, "entity-cues"},
		{cue(Cue::Enemies), setCue(Cue::Enemies), phrase(&T::entityCueEnemiesEnabled, &T::entityCueEnemiesDisabled), true, "entity-cues-enemies"},
		{cue(Cue::Ordinary), setCue(Cue::Ordinary), phrase(&T::entityCueOrdinaryEnabled, &T::entityCueOrdinaryDisabled), true, "enemy-growls"},
		{TargetService::NearestAfterKill, TargetService::SetNearestAfterKill, phrase(&T::nearestAfterKillOn, &T::nearestAfterKillOff), false, "after-kill-nearest"},
		{TargetService::KeepsDistance, TargetService::SetKeepsDistance, phrase(&T::keepDistanceOn, &T::keepDistanceOff), false, "keep-distance"},
		{EntityCueAudio::ClassLayers, EntityCueAudio::SetClassLayers, phrase(&T::enemyClassSoundsOn, &T::enemyClassSoundsOff), false, "enemy-class-sounds"},
		std::move(strengths[0]),
		std::move(strengths[1]),
		{cue(Cue::Ranged), setCue(Cue::Ranged), phrase(&T::entityCueRangedEnabled, &T::entityCueRangedDisabled), true, "entity-cues-ranged"},
		{cue(Cue::Reach), setCue(Cue::Reach), phrase(&T::entityCueReachEnabled, &T::entityCueReachDisabled), true, "attack-reach"},
		{cue(Cue::Crosshair), setCue(Cue::Crosshair), phrase(&T::crosshairOn, &T::crosshairOff), true, "crosshair"},
		{BossLifeService::Enabled, BossLifeService::SetEnabled, phrase(&T::bossLifeEnabled, &T::bossLifeDisabled), true, "boss-life"},
		{cue(Cue::Npcs), setCue(Cue::Npcs), phrase(&T::entityCueNpcsEnabled, &T::entityCueNpcsDisabled), true, "entity-cues-npcs"},
		{EntityRadarService::NpcEnabled, EntityRadarService::SetNpcEnabled, phrase(&T::npcEnabled, &T::npcDisabled), true, "npc-announcer"},
		{EntityCueService::NpcAlerts, EntityCueService::SetNpcAlerts, phrase(&T::npcAlertOn, &T::npcAlertOff), false, "npc-alerts"},
		{EntityCueService::CorpseCue, EntityCueService::SetCorpseCue, phrase(&T::corpseCueOn, &T::corpseCueOff), false, "corpse-cue"},
		{EntityCueService::OwnCorpseCue, EntityCueService::SetOwnCorpseCue, phrase(&T::ownCorpseCueOn, &T::ownCorpseCueOff), false, "own-corpse-cue"},
	}};
}

SettingsList::Group NavigationGroup() {
	using T = Strings::Table;
	const auto phrase = [](const char* T::* on, const char* T::* off) {
		return [on, off](bool state) { return std::string(Strings::Current().*(state ? on : off)); };
	};
	return {GroupName(SettingsGroup::Navigation), {
		DirectionStyle(),
		{GroundItemService::DistanceSteps, GroundItemService::SetDistanceSteps, phrase(&T::distanceStepsOn, &T::distanceStepsOff), false, "distance-steps"},
		{EntityRadar::Yards, EntityRadar::SetYards, phrase(&T::distanceYardsOn, &T::distanceYardsOff), false, "distance-yards"},
		{WalkOrders::Runs, WalkOrders::SetRuns, phrase(&T::gaitRunning, &T::gaitWalking), false, "run"},
		{KnownGroundService::WalksUnseen, KnownGroundService::SetWalksUnseen, phrase(&T::walkUnseenOn, &T::walkUnseenOff), false, "walk-unseen"},
		{MovementService::RetreatWay, MovementService::SetRetreatWay, phrase(&T::retreatWayOn, &T::retreatWayOff), false, "retreat-direction"},
		{[] { return WallSlideService::Enabled(); }, [](bool on) { WallSlideService::SetEnabled(on); }, phrase(&T::movementEnabled, &T::movementDisabled), true, "wall-slide"},
		{WallSlideService::NarrowSlide, WallSlideService::SetNarrowSlide, phrase(&T::narrowSlideOn, &T::narrowSlideOff), false, "narrow-slide"},
		{NavigationMode::FullAssistance, NavigationModeService::Set, phrase(&T::navigationFullAssistance, &T::navigationExploration), true, "full-assistance"},
		{[] { return RoomService::Enabled(); }, [](bool on) { RoomService::SetEnabled(on); }, phrase(&T::roomsEnabled, &T::roomsDisabled), true, "rooms"},
		{RoomService::MapSides, RoomService::SetMapSides, phrase(&T::mapSidesOn, &T::mapSidesOff), false, "passage-map-sides"},
		{PlaceService::Enabled, PlaceService::SetEnabled, phrase(&T::placesEnabled, &T::placesDisabled), true, "places"},
		{Descriptions::Enabled, Descriptions::SetEnabled, phrase(&T::descriptionsOn, &T::descriptionsOff), false, "descriptions"},
		{Descriptions::HintEnabled, Descriptions::SetHintEnabled, phrase(&T::descriptionHintOn, &T::descriptionHintOff), false, "description-hint"},
		{TerrainService::PlaceAlerts, TerrainService::SetPlaceAlerts, phrase(&T::discoveriesOn, &T::discoveriesOff), false, "discoveries"},
		{MapSurveyService::ReachFilter, MapSurveyService::SetReachFilter, phrase(&T::reachFilterOn, &T::reachFilterOff), false, "reach-filter"},
		{MapSurveyService::PadLeads, MapSurveyService::SetPadLeads, phrase(&T::padLeadsOn, &T::padLeadsOff), false, "pad-leads"},
		{MapSurveyService::PadSteps, MapSurveyService::SetPadSteps, phrase(&T::padStepsOn, &T::padStepsOff), false, "pad-steps"},
		{MapSurveyService::TownNpcsEverywhere, MapSurveyService::SetTownNpcsEverywhere, phrase(&T::townNpcsEverywhereOn, &T::townNpcsEverywhereOff), false, "town-npcs-everywhere"},
		{NativeEntities::QuestBossesListed, NativeEntities::SetQuestBossesListed, phrase(&T::questBossesOn, &T::questBossesOff), false, "quest-bosses"},
		{NativeEntities::QuestBossesEverywhere, NativeEntities::SetQuestBossesEverywhere, phrase(&T::questBossesEverywhereOn, &T::questBossesEverywhereOff), false, "quest-bosses-everywhere"},
		{MapSurveyService::UnexploredSpread, MapSurveyService::SetUnexploredSpread, phrase(&T::unexploredSpreadOn, &T::unexploredSpreadOff), false, "unexplored-spread"},
		{MapSurveyService::UnexploredEverywhere, MapSurveyService::SetUnexploredEverywhere, phrase(&T::unexploredEverywhereOn, &T::unexploredEverywhereOff), false, "unexplored-everywhere"},
		{MapSurveyService::DoorwaysListed, MapSurveyService::SetDoorwaysListed, phrase(&T::doorwaysListedOn, &T::doorwaysListedOff), false, "doorways-listed"},
		{MapSurveyService::RememberItems, MapSurveyService::SetRememberItems, phrase(&T::rememberItemsOn, &T::rememberItemsOff), false, "remember-items"},
		{MapSurveyService::CountedMonsters, MapSurveyService::SetCountedMonsters, phrase(&T::countedMonstersOn, &T::countedMonstersOff), false, "counted-monsters"},
	}};
}
}
