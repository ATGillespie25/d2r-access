#pragma once

#include "map_survey.h"
#include "navigation_grid.h"
#include "play_lifecycle.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <vector>

// Everything known of the level the player is on, and of those before it: what was found, what is there now, and
// what is remembered of both. Fed by Keep as the player walks, and afresh by every question.
namespace D2RAccess::MapSurveyService {
// As wide as the graph can be built, which is as wide as the game keeps
// collision around the player. Taken from the cap rather than written out: a
// larger number does not widen the catalogue, it empties it -- Build returns
// an empty grid above the cap, and every object then reads as "no route".
inline constexpr int SurveyRadius = Navigation::MaxRadius;

// False when nothing can be read; then nothing is ever listed.
bool StartCatalogue(const D2RL::PluginContext* context);
void EndCatalogue();
bool CatalogueSupported();
// Takes over a switch between exploration and full assistance, which clears the list.
void ApplyMode();
// The mode as the catalogue last took it over.
bool FullAssistance();
// Reads the world fresh: the answer must reflect where the player is standing
// now, not where they were when the registry was last fed. `jump`: for the keys
// that name a target, only what is there now, with what is on screen and the open
// seals, and false when the things round the player could not be read.
bool CurrentSurvey(std::vector<MapSurvey::Landmark>& landmarks, bool jump = false);
// Keeps the catalogue fed while walking, so an object seen once is still
// known after it leaves the window; less often standing still: on a slow machine one pass took
// 25-53 ms of the game's update (a tester's log, 2026-10-12). A question
// always reads the world afresh (CurrentSurvey).
void Keep(const Play::Lifecycle& state, uint64_t now);
}
