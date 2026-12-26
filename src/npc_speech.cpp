#include "npc_speech.h"

#include "control_state.h"
#include "generated/panel_widgets.h"

#include <cstring>
#include <string>

namespace D2RAccess::NpcSpeech {
namespace {
// SoundOptionsPanelHD.json: the NPCSpeech carousel's command.
constexpr const char* Command = "SetNPCSpeech";
}

DialogueVoice::Option Current() {
	for (const auto& panel : Generated::PanelCatalog) {
		for (uint32_t i = 0; i < panel.count; ++i) {
			const auto& widget = panel.widgets[i];
			if (!widget.updateCommand || std::strcmp(widget.updateCommand, Command) != 0 || !widget.states) continue;
			const auto index = ControlState::Index(widget, std::string(panel.panel) + "/" + widget.name);
			if (!index || *index < 0 || static_cast<uint32_t>(*index) >= widget.stateCount) return DialogueVoice::Option::Unknown;
			return DialogueVoice::FromState(widget.states[*index]);
		}
	}
	return DialogueVoice::Option::Unknown;
}

}
