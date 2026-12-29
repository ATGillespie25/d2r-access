#pragma once

#include "tutorial.h"
#include "tutorial_player.h"
#include "tutorial_text.h"

#include <string>
#include <vector>

// A step's or a lesson's words for the device in use, with the game's own names in them, and its sounds.
namespace D2RAccess::TutorialService {
// Levels.txt rows (src/generated/level_flags.h): Act 1 - Town; Act 1 - Wilderness 1, the
// Blood Moor; Act 1 - Wilderness 2, the Cold Plains; Act 1 - Cave 1, the Den of Evil.
inline constexpr int RogueEncampment = 1, BloodMoor = 2, ColdPlains = 3, DenOfEvil = 8;

const TutorialText::Texts& Texts();
// The device the steps are given for, taken when one is given: a controller that falls asleep must not
// turn the lesson under way into the other device's.
void TakeDevice();
bool ForPad();
// The pad button the town portal is on, as the tester has it (LT X on a new character); empty when unbound.
std::string PortalButton();
// The pad's words or the keyboard's; places and things by the game's own names.
std::string RenderFor(bool pad, const TutorialText::Lines& lines);
// For the device in the player's hands now, whichever the steps are given for.
std::string Render(const TutorialText::Lines& lines);
std::string StepWords(Tutorial::Step step);
// A step's words; one that plays sounds also says how to hear them again.
std::string StepText(Tutorial::Step step);
// The sounds a step teaches, in the order of TutorialText::Texts::worldCues and enemyCues.
std::vector<Cue> SoundsOf(Tutorial::Step step);
// What to do once a step's sounds are heard.
const TutorialText::Lines* TaskAfterSounds(Tutorial::Step step);
}
