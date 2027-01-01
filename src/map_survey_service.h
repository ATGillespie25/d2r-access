#pragma once

#include "current_target.h"
#include "map_survey.h"

#include <D2RLPlugin/api.h>

#include <string>
#include <vector>

// Live wiring for the level scanner (map_survey.h): keeps the registry fed
// from the world and answers the right stick during play -- up/down through
// categories, left/right through the objects in one. Keys: the page keys mirror
// the stick, with Ctrl through categories; Home and \ repeat.
namespace D2RAccess::MapSurveyService {

bool Register(const D2RL::PluginContext* context);
void Tick(const D2RL::PluginContext* context, bool uiOwnsSpeech);
void Unregister();
// Says the object the scanner stands on again, as the backslash key does.
void Repeat();
// For the jump keys (jump_service.h): everything known of the level, nearest first, as it is now --
// with what is on screen though not charted, and without what stood near and is gone. False when
// the level cannot be read. Unlike the scanner's list it has the Chaos Sanctuary's open seals.
bool Known(std::vector<MapSurvey::Landmark>& landmarks);
// Makes a listed thing the current target and says it, `before` first, over any speech; what was
// said is returned for the log. The scanner and the jump keys share it.
std::string ChooseAndSay(const MapSurvey::Landmark& landmark, CurrentTarget::Source source, const std::string& before);
// The words for a listed thing, as the jump keys and the scanner say it, or as the repeat key does with `asked`.
// Chooses nothing.
std::string Worded(const MapSurvey::Landmark& landmark, bool asked = false);
// The filter for what cannot be reached, Ctrl+U: on, the scanner lists only
// what the player can get to on foot from where they stand, as far as the game
// has shown the level (LevelMemory::CutOff). Off until switched on.
bool ReachFilter();
void SetReachFilter(bool on);
// Every town NPC listed and led to from anywhere in town, seen or not; on by
// default (the user, 2026-10-12). Off keeps the 2026-09-28 rule: only those seen.
bool TownNpcsEverywhere();
void SetTownNpcsEverywhere(bool on);
bool UnexploredSpread();
void SetUnexploredSpread(bool on);
// Every unexplored area of the level listed in exploration mode, not only those at the
// edge of known ground; on by default (a tester, 2026-10-25; the user, 2026-10-26). docs/entity-scan.md
bool UnexploredEverywhere();
void SetUnexploredEverywhere(bool on);
// A teleport pad says whether it leads where the player has stood.
bool PadLeads();
void SetPadLeads(bool on);
// An unexplored room past teleport pads is as far as the way through them.
bool PadSteps();
void SetPadSteps(bool on);
// Ground items kept with their level and listed again on a return, in either mode; on by
// default (a tester, 2026-11-16). Off drops them on leaving the level. docs/ground-items.md
bool RememberItems();
void SetRememberItems(bool on);
// While the quest log counts monsters left on the level (Den of Evil), the scanner lists every
// loaded enemy and keeps them on leaving it; on by default. docs/entity-scan.md#counted-monsters-2026-11-16
bool CountedMonsters();
void SetCountedMonsters(bool on);
// Doorways listed with the doors, on by default (docs/ground-items.md#doorways-2026-10-20).
bool DoorwaysListed();
void SetDoorwaysListed(bool on);

}
