#pragma once

#include "minion_report.h"
#include "native_status.h"
#include "vitals.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// What VitalsService is made of. Each part owns its own state and settings (the
// setters of vitals_service.h are defined with it); vitals_service.cpp registers,
// ticks and resets them, in the order their news is spoken.
namespace D2RAccess::VitalsService {
constexpr const char* HudPanel = "HUDPanel";

// The game's status reads resolved at Register.
bool StatusSupported();

// Life and mana: the orbs, their alerts and the low-life heartbeat.
namespace Orbs {
std::optional<Vitals::Orb> Life();
std::optional<Vitals::Orb> Mana();
int PercentOf(const std::optional<Vitals::Orb>& orb);
// Once a game: what each source says.
void LogSources(const D2RL::PluginContext* context);
Vitals::Alert Update(int life, int mana);
// Says which orb value is unavailable, after persistent absence or an explicit request.
void HintOrbText(const D2RL::PluginContext* context, unsigned missing, bool force = false);
void HintUnavailable(const D2RL::PluginContext* context, int life, int mana);
void SoundLowLife(const D2RL::PluginContext* context, int life, bool cuesHeard);
void Announce(const D2RL::PluginContext* context, const Vitals::Alert& alert, const Vitals::MercenaryMeter::Alert& mercenary);
void Pause();   // the announcements are off or the game's widgets are gone
void HudGone();
void Reset();
}

// Conditions and curses, timed buffs, shrines and potions.
namespace Status {
// What the enemies have put on the player, as the reports say it.
std::string ActiveEffects();
void CheckBuffs(const D2RL::PluginContext* context, uint64_t now);
void Watch(const D2RL::PluginContext* context, uint64_t now);
void SayFortified(const D2RL::PluginContext* context, uint64_t now);
void Pause();
void Reset();
}

// The charge-up skills, and the skills the game keeps running.
namespace Charges {
std::string RunningSkills();
void Watch(const D2RL::PluginContext* context, uint64_t now, bool cuesHeard);
void Pause();
void HudGone();
void Reset();
}

// Walk and run, and stamina.
namespace Movement {
int StaminaPercent(const NativeStatus::Movement& movement);
void Toggled(); // L3 pressed in play
void Watch(const D2RL::PluginContext* context);
void Pause();
void Reset();
}

// Ammunition in hand and the wear of what is worn.
namespace Equipment {
// The stacks in hand right now, "Arrows: 120 left".
std::string AmmoReport(const D2RL::PluginContext* context);
// The worn items the game's doll warns of right now.
std::string DurabilityReport(const D2RL::PluginContext* context);
void Sweep(const D2RL::PluginContext* context);
void Reset();
}

// The party, the player's summons and the mercenary.
namespace Party {
std::string MercenaryName();
// "Level 12", in the game's own words; "" when the label cannot be read.
std::string LevelWords(int level);
std::string MercenaryLevel(int level);
bool LocalPlayer(uint32_t& id);
// The local player's summons as the party portraits show them; `ids` holds the pets' unit ids.
std::vector<MinionReport::Entry> Summons(uint32_t player, std::vector<uint32_t>& ids);
void StepCompanions(const D2RL::PluginContext* context);
Vitals::MercenaryMeter::Alert WatchMercenary(const D2RL::PluginContext* context);
void Watch(const D2RL::PluginContext* context, uint64_t now);
void HudGone();
void Reset();
}

// The answers to the life and mana keys and to BACK+X.
enum class Asked { All, Life, Mana };
void Report(const D2RL::PluginContext* context, Asked what = Asked::All);
}
