#pragma once

#include <string>
#include <string_view>

namespace D2RL {
struct PluginContext;
}

// The title screen: what the mod says of itself, "Press Any Key" once it is shown, and a pad press the title did not
// take sent on as a key. ModalReader drives it.
namespace D2RAccess::TitleScreen {
inline constexpr std::string_view Panel = "TitleScreenPanel";

// Said once, queued behind the title's "Press Any Key" (or on leaving it), as two phrases: `off` is what failed
// checks switched off (feature_report.h), empty for nothing. Needs no native reads.
void SetAnnouncement(std::string loaded, std::string off = {});

void Opened(const D2RL::PluginContext* context);
void Tick(const D2RL::PluginContext* context);
// `now`: the panel on top since.
void Left(const D2RL::PluginContext* context, std::string_view now);
// A pad press at the title may still be answered with a key.
bool Owes();
}
