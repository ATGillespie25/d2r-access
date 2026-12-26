#pragma once

#include "dialogue_voice.h"

// The game's own NPC Speech option (Sound options: audio only, text only, or
// audio and text), which decides whether townsfolk speak aloud.
namespace D2RAccess::NpcSpeech {

// The option as it stands: Settings.json, then the changes made in the options menu
// (control_state.h). Unknown when neither tells.
DialogueVoice::Option Current();

}
