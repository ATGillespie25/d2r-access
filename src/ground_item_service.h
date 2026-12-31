#pragma once
#include <D2RLPlugin/api.h>
#include <string>
#include <string_view>

namespace D2RAccess::GroundItemService {
bool Register(const D2RL::PluginContext* context);
void Tick(const D2RL::PluginContext* context, bool uiOwnsSpeech);
void Unregister();
// The shared tooltip reader defers only matching nearby ground labels, so the
// proximity service announces them once. Inventory/NPC speech is unchanged.
bool OwnsWorldLabel(std::string_view label);
// What lands on screen and is worth stopping for, a Drops::Level; rare equipment and up unless changed.
int DropSpeech();
void SetDropSpeech(int level);
// The gold picked up, in one sum since it was last told.
bool GoldSpeech();
// "4 gold"; nothing for none.
std::string GoldText(int amount);
// So much of it was told as the outcome of a key.
void GoldTold(int amount);
void SetGoldSpeech(bool enabled);
// A loop for every usable shrine and well nearby (a tester), on by default.
bool ShrineSounds();
void SetShrineSounds(bool enabled);
// "You feel a cool draft" passing a shut secret door, on by default (docs/secret-doors.md).
bool SecretDrafts();
void SetSecretDrafts(bool enabled);
// A creak at each doorway with no door (Doorways::Find; a tester, 2026-10-20), on by default.
bool DoorwaySounds();
void SetDoorwaySounds(bool enabled);
// A loop at each teleport pad, by where it leads (LevelMemory::PadLeads).
bool PadSounds();
void SetPadSounds(bool enabled);
// Opened doors keep their loop (a tester, 2026-10-20), off by default.
bool OpenDoorSounds();
void SetOpenDoorSounds(bool enabled);
// A click every StepCounter::Intervals[interval] units walked (a tester, 2026-10-20), off by default.
bool StepClicks();
void SetStepClicks(bool enabled);
int StepInterval();
void SetStepInterval(int interval);
// Every distance said in steps of the click's interval, one click a step (a tester, 2026-10-22).
bool DistanceSteps();
void SetDistanceSteps(bool enabled);
// The walked distance sound: the first beep, or the click (default; a tester, 2026-10-21).
bool StepBeep();
void SetStepBeep(bool beep);
// For the keyboard's settings list (settings_list.h): the switch as it stands,
// and its change.
enum class Switch { Speech, Sounds, Exits, Chests, Doors, Quests, Stash };
bool Enabled(Switch which);
void SetEnabled(Switch which, bool enabled);
// Drops that landed are still to be said.
bool Owes();
}
