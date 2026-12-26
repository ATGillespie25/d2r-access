#pragma once

#include "key_default.h"

#include <cstddef>

// The keys registered outside keyboard play (key_bindings.h has that one's). The services answer
// them themselves; the defaults are together here so that a test can see two that clash.
namespace D2RAccess::ServiceKeys {
using D2RL::Input::Key;
using D2RL::Input::Modifier;

inline constexpr KeyDefault AutomapWatch{"automap-watch", "Toggle the automap diagnostic watch", Key::J, Modifier::Control};
inline constexpr KeyDefault ControlTooltips{"control-tooltips", "Toggle reading the controls with autodetail", Key::H, Modifier::Control};
inline constexpr KeyDefault BeaconToggle{"beacon-toggle", "Follow or release the scanned target", Key::B, Modifier::Control};
inline constexpr KeyDefault RouteDescribe{"route-describe", "Describe the route to the scanned target", Key::E, Modifier::Control};
inline constexpr KeyDefault BeaconFollowScan{"beacon-follow-scan", "Guidance follows the scanner, or stops following it", Key::B, Modifier::Alt};
inline constexpr KeyDefault NpcToggle{"npc-toggle", "Toggle NPC announcer", Key::N, Modifier::Control};
inline constexpr KeyDefault FootstepsToggle{"footsteps-toggle", "Toggle stalled footstep filter", Key::F, Modifier::Control};
inline constexpr KeyDefault ItemSpeech{"item-speech", "Toggle nearby item speech", Key::I, Modifier::Control};
inline constexpr KeyDefault ItemSounds{"item-sounds", "Toggle spatial item loops", Key::L, Modifier::Control};
inline constexpr KeyDefault ExitSounds{"exit-sounds", "Toggle level exit loops", Key::P, Modifier::Control};
inline constexpr KeyDefault ChestSounds{"chest-sounds", "Toggle container loops", Key::K, Modifier::Control};
inline constexpr KeyDefault SurveyRepeat{"survey-repeat", "Repeat the current map object", Key::Backslash, Modifier::None};
inline constexpr KeyDefault SurveyStickUp{"survey-stick-up", "Scanner: previous category", Key::Numpad8, Modifier::Control};
inline constexpr KeyDefault SurveyStickDown{"survey-stick-down", "Scanner: next category", Key::Numpad2, Modifier::Control};
inline constexpr KeyDefault SurveyStickLeft{"survey-stick-left", "Scanner: previous object", Key::Numpad4, Modifier::Control};
inline constexpr KeyDefault SurveyStickRight{"survey-stick-right", "Scanner: next object", Key::Numpad6, Modifier::Control};
inline constexpr KeyDefault SurveyReachFilter{"survey-reach-filter", "Scanner: list only what can be reached", Key::U, Modifier::Control};
inline constexpr KeyDefault RadarStatus{"radar-status", "Read navigation radar", Key::T, Modifier::Control};
inline constexpr KeyDefault RoomsToggle{"rooms-toggle", "Toggle room exit announcements", Key::M, Modifier::Control};
inline constexpr KeyDefault TerrainOverview{"terrain-overview", "Read the terrain overview", Key::O, Modifier::Control};
inline constexpr KeyDefault ForgetExploration{"forget-exploration", "Forget this area's exploration (press twice)", Key::O, Modifier::Shift};
inline constexpr KeyDefault TutorialPrevious{"tutorial-previous-message", "Tutorial: previous message", Key::K, Modifier::Alt};
inline constexpr KeyDefault TutorialNext{"tutorial-next-message", "Tutorial: next message", Key::L, Modifier::Alt};
inline constexpr KeyDefault TutorialFirst{"tutorial-first-message", "Tutorial: first message", Key::J, Modifier::Alt};
inline constexpr KeyDefault VitalsLife{"vitals-life", "Say life", Key::Z, Modifier::None};
inline constexpr KeyDefault VitalsMana{"vitals-mana", "Say mana", Key::X, Modifier::None};

// Every one above. A key registered from anywhere else escapes the test, which searches src/ for that.
inline constexpr const KeyDefault* All[] = {&AutomapWatch, &ControlTooltips, &BeaconToggle, &RouteDescribe, &BeaconFollowScan,
	&NpcToggle, &FootstepsToggle, &ItemSpeech, &ItemSounds, &ExitSounds, &ChestSounds, &SurveyRepeat, &SurveyStickUp,
	&SurveyStickDown, &SurveyStickLeft, &SurveyStickRight, &SurveyReachFilter, &RadarStatus, &RoomsToggle, &TerrainOverview,
	&ForgetExploration, &TutorialPrevious, &TutorialNext, &TutorialFirst, &VitalsLife, &VitalsMana};
}
