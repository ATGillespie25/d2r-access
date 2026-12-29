#pragma once

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

// The tutorial's messages: queued, given each at its moment with its sounds, and kept for reading back.
// UI thread only.
namespace D2RAccess::TutorialService {
enum class Command { None, On, Off, Previous, Next, First };
// Chime plays the message sound and keeps the text, Keep only keeps it; Say speaks it; Do runs `run`:
// the world's sounds let in, a step's own signal. Audition plays a lesson's `cues`, each after its name.
enum class ActionKind { Chime, Keep, Say, Do, StepDone, Audition };
struct Cue { std::string name; std::function<void()> play; };
// A `menu` action is said in the menu it is about; the rest wait for play. Either is dropped once
// `holds` says it no longer does: a menu message's menu shut, a prompt already answered. An
// `afterWords` action waits for the words before it to be over: the screen reader's word when it
// gives one, else `delay` as a guess.
struct Action {
	ActionKind kind;
	uint64_t delay = 0;
	std::string text;
	std::function<void()> run;
	bool menu = false;
	std::vector<Cue> cues;
	bool afterWords = false;
	bool (*holds)() = nullptr;
};

// The step-done sound, then the next message; a message's chime, then its words.
inline constexpr uint64_t AfterStepMs = 1500;

// How long words take to say, guessed for the sounds that follow them.
uint64_t ReadMs(std::string_view text);
// Words given with `due` as their guessed end are over.
bool Said(uint64_t now, uint64_t due);

void Push(Action action);
// Said in the menu `shown` tells is up, ahead of whatever waits for play; `said` runs once it is, and
// is dropped with it if that menu shuts first (the sheet's words were said in the skill tree after
// it: 2026-11-02 log).
void MenuMessage(std::string text, bool (*shown)(), std::function<void()> said = {});
// Without the chime when it follows a message straight on, so no sound falls on its words.
void Message(std::string text, uint64_t delay, bool chime = true, bool (*holds)() = nullptr);
// Kept unspoken for reading back; a cue's sound with its name.
void Keep(std::string text);
void KeepCue(Cue cue);

bool Queued();
// A lesson's sounds are playing.
bool Auditioning();
// All that was said here is over.
bool Spoken(uint64_t now);
// The player is on the newest message.
bool AtNewest();
// "Previous" plays the last sound again and holds the lesson; "next" goes on.
void Steer(Command command, uint64_t now);
void Browse(Command command);
// The message being said is done with, and the next would wait behind it.
void CutShort(uint64_t now);
// The message that waits comes at once.
void Hurry(uint64_t now);
// On, the next message does not wait for a pause in speech.
void SetHurry(bool hurry);

void DropMessages();
// Nothing said so far is waited for.
void ForgetSpeech();
void ClearHistory();
// What is due this tick: the sound of a message read back, then the queue.
void PlayBrowsed(uint64_t now, bool inPlay);
void PlayMessages(const D2RL::PluginContext* context, uint64_t now, bool inPlay, bool uiOwnsSpeech);
}
