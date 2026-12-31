#pragma once

#include "key_default.h"

#include <cstddef>

// The keys registered outside keyboard play (key_bindings.h has that one's). The services answer
// them themselves; the defaults are together here so that a test can see two that clash.
namespace D2RAccess::ServiceKeys {
using D2RL::Input::Key;
using D2RL::Input::Modifier;

inline constexpr KeyDefault RouteDescribe{"route-describe", "Describe the route to the current target", Key::E, Modifier::Control};
inline constexpr KeyDefault NpcToggle{"npc-toggle", "Toggle NPC announcer", Key::N, Modifier::Control};
inline constexpr KeyDefault ItemSpeech{"item-speech", "Toggle nearby item speech", Key::I, Modifier::Control};
inline constexpr KeyDefault ExitSounds{"exit-sounds", "Toggle level exit loops", Key::P, Modifier::Control};
inline constexpr KeyDefault SurveyRepeat{"survey-repeat", "Repeat the current map object", Key::Backslash, Modifier::None};
inline constexpr KeyDefault SurveyReachFilter{"survey-reach-filter", "Scanner: list only what can be reached", Key::U, Modifier::Control};
inline constexpr KeyDefault RoomsToggle{"rooms-toggle", "Toggle room exit announcements", Key::M, Modifier::Control};
inline constexpr KeyDefault TerrainOverview{"terrain-overview", "Read the terrain overview", Key::O, Modifier::Control};
inline constexpr KeyDefault ForgetExploration{"forget-exploration", "Forget this area's exploration (press twice)", Key::O, Modifier::Shift};
inline constexpr KeyDefault TutorialPrevious{"tutorial-previous-message", "Tutorial: previous message", Key::K, Modifier::Alt};
inline constexpr KeyDefault TutorialNext{"tutorial-next-message", "Tutorial: next message", Key::L, Modifier::Alt};
inline constexpr KeyDefault TutorialFirst{"tutorial-first-message", "Tutorial: first message", Key::J, Modifier::Alt};
inline constexpr KeyDefault VitalsLife{"vitals-life", "Say life", Key::Z, Modifier::None};
inline constexpr KeyDefault VitalsMana{"vitals-mana", "Say mana", Key::X, Modifier::None};

// Every one above. A key registered from anywhere else escapes the test, which searches src/ for that.
inline constexpr const KeyDefault* All[] = {&RouteDescribe, &NpcToggle, &ItemSpeech, &ExitSounds, &SurveyRepeat,
	&SurveyReachFilter, &RoomsToggle, &TerrainOverview, &ForgetExploration, &TutorialPrevious, &TutorialNext, &TutorialFirst, &VitalsLife, &VitalsMana};
}
