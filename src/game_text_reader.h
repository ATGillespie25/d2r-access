#pragma once

#include <D2RLPlugin/api.h>

#include <string>

namespace D2RAccess::GameTextReader {
bool Register(const D2RL::PluginContext* context);
void Unregister();
// True while this reader owns the text/menu context; prevents the old indicator
// reader from speaking a control behind a conversation or tutorial.
bool Tick(const D2RL::PluginContext* context);
void SetEnabled(bool enabled);
void RequestRepeat();
void RequestDump();
// For the keyboard's settings list (settings_list.h): the switch as it stands,
// and the same change the console command makes.
bool Enabled();
// "Mercenary says:" before the mercenary's level-up line.
bool MercenaryBark();
void SetMercenaryBark(bool on);
// Whether dialogue the game speaks aloud is read as well; off by default (dialogue_voice.h).
// Held back, it is still what RequestRepeat says while the dialogue is open.
bool VoicedDialogue();
void SetVoicedDialogue(bool on);
// `text` with "Mercenary says:" before it when it holds that line and the switch is on.
// The line reaches the notices and, live, the world target tooltip (2026-10-13 log).
std::string NameSpeaker(std::string text);
// A townsperson's box beside the shop may still answer a click.
bool Owes();
// Such a box stands, with words said and a row to answer with.
bool BesideShop();
}
