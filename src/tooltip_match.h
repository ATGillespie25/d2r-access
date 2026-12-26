#pragma once

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <string>

// The game goes on drawing the tooltip of the place the pointer left for a
// while after it moves (MEASURED 2026-09-28: the helmet's, 200 ms after the
// cursor came to the torso, read as "Torso. Skull Cap"). An item's tooltip is
// taken for the item under the cursor once it names that item; one that never
// does is taken after NamesItemMs all the same, so a name this misjudges can
// delay a readout but never silence it.
// A skill's tooltip is taken only when its own first lines name the skill
// under the cursor, with no time limit: the game went on drawing Prayer's,
// the skill last clicked, and every skill after was read as Prayer (MEASURED
// 2026-09-28 03:25:57 on). The first lines, because a tooltip names other
// skills lower down among what it gains from.
namespace D2RAccess::TooltipMatch {
bool NamesSkill(const D2RL::PluginContext* context, const std::string& body, uintptr_t widget);
bool NamesItem(const D2RL::PluginContext* context, const std::string& body, uintptr_t item, uintptr_t widget, uint64_t selection, uint64_t now);
}
