#pragma once

#include "native_ui.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

// What the highlighted thing holds for the asking, and the gestures that ask for it: right stick
// up its detail, down its controls, right its size or choices, left a skill's lines; the left stick
// under Y the comparison; Ctrl or Shift with an arrow the tooltip a line at a time. The reader
// of the focus offers these as it reads (interaction_reader.h); nothing here speaks unasked.
// docs/native-tooltips.md, docs/keyboard-play.md. UI thread.
namespace D2RAccess::OnDemandReader {
// See interaction_reader.h.
void OfferDetail(std::string_view owner, std::string detail);
// Widget 0 while neither an item nor a skill has focus.
void OfferAside(uintptr_t widget, std::string text);
// The place whose lines OfferLines takes: a widget, and the cell of it.
std::string LinesOwner(uintptr_t widget, uint64_t selection);
void OfferLines(const std::string& owner, std::vector<std::string> lines);
// The focused skill's lines, widget 0 while no skill has focus.
void OfferSkillLines(uintptr_t widget, std::vector<std::string> lines);

// Takes one gesture and answers it; false when there was none for it.
bool Tick(const D2RL::PluginContext* context, NativeUi::Focus focus, uint64_t now);

void SpeakDetail(const D2RL::PluginContext* context);
// A push down on the right stick while a menu is up: the controls the
// highlighted thing offers, which are only spoken unasked with autodetail and
// control tooltips both on (control_hints.h). In play the stick belongs to the
// scan, the pathfinder and the exit finder.
bool ReadHints(const D2RL::PluginContext* context);
void Reset();
}
