#include "tutorial_player.h"
#include "news.h"
#include "tutorial_service.h"

#include "async_log.h"
#include "item_audio.h"
#include "screen_reader.h"
#include "speech_pace.h"
#include "speech_strings.h"
#include "tutorial.h"
#include "tutorial_text.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <deque>
#include <map>
#include <utility>

namespace D2RAccess::TutorialService {
namespace {
using Tutorial::ChimeMs;
// A message waits for the fight to be over, then for QuietMs without speech. That may never come: it waits PatienceMs at most, then
// goes in line behind it (a tester, 2026-10-21: the Den's messages never came).
using SpeechPace::QuietMs, SpeechPace::PatienceMs, SpeechPace::MsPerCharacter;
// What the tutorial says lasts until the screen reader says it is over (ScreenReader::Speaking:
// NVDA's controller tells, through PRISM); a reader that cannot tell is guessed at MsPerCharacter,
// which news waits out. A lesson's sounds wait for the words before them guessed a little faster (the
// user, 2026-10-21: the wait before the sounds was long), at least CueAfterNameMs; then
// CueGapMs to the next. The guess alone made the wait some 20 s and more (the user,
// 2026-11-02: "30 seconds or more"), as a blind player's reader runs far faster.
constexpr uint64_t ReadMsPerCharacter = 45, CueAfterNameMs = 1200, CueGapMs = 1400;
// The screen reader has said all of it, by its own word; false when it cannot tell.
bool Silent() {
	const auto speaking = ScreenReader::Speaking();
	return speaking && !*speaking && !News::Waits(News::Kind::Tutorial);
}

// A lesson's sounds wait for the player after each one (tutorial-sound-wait, a tester, 2026-10-21);
// off, they play in turn, as the user chose, and "again" holds them.
std::atomic<bool> g_waitSounds{false};

Tutorial::History g_history;
std::map<size_t, std::function<void()>> g_sounds; // a history message's sound, played when it is read back
Tutorial::Audition g_audition;
size_t g_named = 0; // the audition's names kept in the history, so one said again is kept once
struct Later { uint64_t due = 0; std::function<void()> play; };
Later g_browseSound; // a message read back plays its sound after its words
std::deque<Action> g_queue;
uint64_t g_due = 0;
uint64_t g_speechEnd = 0; // when what the tutorial said should be over, guessed
SpeechPace::Pause g_pause{QuietMs, PatienceMs}; // a message waits for a pause in speech
// The peace after the last blow or skill before the next words: a step may be about the very enemy in sight, so they
// can't wait for it to be gone. docs/time-limits.md, 3
constexpr uint64_t FightMs = 3000;
bool g_hurry = false; // the player asked for the message to come: it does not wait for a pause in speech

// The front action's sounds at their own pace, each name kept for reading back; true once all are heard.
bool Audit(Action& action, uint64_t now) {
	if (g_audition.Idle()) {
		std::vector<uint64_t> reads;
		for (const auto& cue : action.cues) reads.push_back(ReadMs(cue.name));
		g_audition.Start(std::move(reads), now, CueGapMs, g_waitSounds);
		g_named = 0;
	}
	const auto due = g_audition.Tick(now, Silent());
	if (due.cue == Tutorial::Audition::Cue::Name) {
		const auto& cue = action.cues[due.index];
		News::Note(News::Kind::Tutorial, cue.name);
		g_speechEnd = std::max(g_speechEnd, now) + cue.name.size() * MsPerCharacter;
		if (due.index == g_named) { KeepCue(cue); ++g_named; }
	}
	if (due.cue == Tutorial::Audition::Cue::Sound) action.cues[due.index].play();
	if (!g_audition.Done()) return false;
	g_audition.Reset();
	return true;
}

void Perform(const Action& action) {
	switch (action.kind) {
	case ActionKind::Chime: ItemAudio::PlayTutorialMessage(); g_history.Add(action.text); break;
	case ActionKind::Keep: g_history.Add(action.text); break;
	case ActionKind::Say:
		News::Note(News::Kind::Tutorial, action.text);
		g_speechEnd = std::max(g_speechEnd, GetTickCount64()) + action.text.size() * MsPerCharacter;
		break;
	case ActionKind::Do: if (action.run) action.run(); break;
	case ActionKind::StepDone: ItemAudio::PlayTutorialStep(); break;
	}
}
}

uint64_t ReadMs(std::string_view text) { return std::max<uint64_t>(CueAfterNameMs, text.size() * ReadMsPerCharacter); }
bool Said(uint64_t now, uint64_t due) { return Silent() || (now >= due && !News::Waits(News::Kind::Tutorial)); }

void Push(Action action) {
	if (g_queue.empty()) g_due = GetTickCount64() + action.delay;
	g_queue.push_back(std::move(action));
}
void MenuMessage(std::string text, bool (*shown)(), std::function<void()> said) {
	if (said) g_queue.push_front({ActionKind::Do, 0, {}, std::move(said), true, {}, false, shown});
	g_queue.push_front({ActionKind::Say, ChimeMs, text, {}, true, {}, false, shown});
	g_queue.push_front({ActionKind::Chime, 0, std::move(text), {}, true, {}, false, shown});
	g_due = GetTickCount64();
}
void Message(std::string text, uint64_t delay, bool chime, bool (*holds)()) {
	Push({chime ? ActionKind::Chime : ActionKind::Keep, delay, text, {}, false, {}, false, holds});
	Push({ActionKind::Say, chime ? ChimeMs : 0, std::move(text), {}, false, {}, false, holds});
}

void Keep(std::string text) { g_history.Add(std::move(text)); }
void KeepCue(Cue cue) {
	g_history.Add(std::move(cue.name));
	g_sounds[g_history.Size() - 1] = std::move(cue.play);
}

bool Queued() { return !g_queue.empty(); }
bool Auditioning() { return !g_queue.empty() && g_queue.front().kind == ActionKind::Audition && !g_audition.Idle(); }
bool Spoken(uint64_t now) { return Said(now, g_speechEnd); }
bool AtNewest() { return g_history.AtNewest(); }

void Steer(Command command, uint64_t now) {
	if (command == Command::Next) { g_audition.Next(now); return; }
	const auto heard = g_audition.Again();
	if (!heard) return;
	ScreenReader::Stop();
	g_queue.front().cues[*heard].play();
}

void Browse(Command command) {
	const auto reading = command == Command::Previous ? g_history.Previous()
		: command == Command::Next ? g_history.Next() : g_history.First();
	if (!reading) return;
	const auto& texts = TutorialText::For(Strings::Selected());
	std::string text;
	if (reading->edge == Tutorial::History::Edge::First) text = std::string(texts.firstMessage) + ". ";
	if (reading->edge == Tutorial::History::Edge::Last) text = std::string(texts.lastMessage) + ". ";
	text += reading->text;
	ScreenReader::Speak(text, true);
	const uint64_t now = GetTickCount64();
	g_speechEnd = now + text.size() * MsPerCharacter;
	const auto sound = g_sounds.find(reading->at);
	g_browseSound = sound == g_sounds.end() ? Later{} : Later{now + ReadMs(text), sound->second};
}

void CutShort(uint64_t now) {
	ScreenReader::Stop();
	g_speechEnd = now;
}
void Hurry(uint64_t now) {
	g_due = now;
	g_hurry = true;
}
void SetHurry(bool hurry) { g_hurry = hurry; }

void DropMessages() {
	g_queue.clear();
	g_audition.Reset();
}
void ForgetSpeech() { g_speechEnd = g_pause.heldSince = 0; }
void ClearHistory() {
	g_history.Clear();
	g_sounds.clear();
	g_browseSound = {};
}

void PlayBrowsed(uint64_t now, bool inPlay) {
	if (g_browseSound.play && Said(now, g_browseSound.due)) {
		if (inPlay) g_browseSound.play();
		g_browseSound = {};
	}
}

void PlayMessages(const D2RL::PluginContext* context, uint64_t now, bool inPlay, bool uiOwnsSpeech) {
	// New words wait for play, the lesson's for its menu. In play they wait while the game's own text
	// is read; in a menu the reader of what has focus always owns speech (GameTextReader::Tick), so
	// there they wait only for a pause, as every new message does (the lesson was never said: the
	// user, 2026-10-21).
	const auto due = [&] { return g_queue.front().afterWords ? Said(now, g_due) : now >= g_due; };
	while (!g_queue.empty() && due() && (inPlay ? !uiOwnsSpeech : g_queue.front().menu)) {
		// Words for a menu already shut are dropped: they would point at what is no longer there.
		const auto& front = g_queue.front();
		if ((front.menu && inPlay) || (front.holds && !front.holds())) {
			g_queue.pop_front();
			if (!g_queue.empty()) g_due = now + g_queue.front().delay;
			continue;
		}
		if (g_queue.front().kind == ActionKind::Audition) {
			if (!Audit(g_queue.front(), now)) break;
			g_queue.pop_front();
			if (!g_queue.empty()) g_due = now + g_queue.front().delay;
			continue;
		}
		const auto kind = g_queue.front().kind;
		if (kind == ActionKind::Chime || kind == ActionKind::Keep) {
			uint64_t waited = 0;
			if (!g_hurry && ((inPlay && now - News::LastFought() < FightMs) || !g_pause.Due(now, ScreenReader::LastSpoken(), &waited))) break;
			if (waited) AsyncLog::InfoF(context, "[tutorial] no pause in speech for %llu ms: the message goes in line",
				static_cast<unsigned long long>(waited));
		}
		if (kind != ActionKind::StepDone) g_hurry = false;
		g_pause.heldSince = 0;
		const Action action = std::move(g_queue.front());
		g_queue.pop_front();
		Perform(action);
		if (!g_queue.empty()) g_due = now + g_queue.front().delay;
	}
}

bool WaitForSounds() { return g_waitSounds; }
void SetWaitForSounds(bool on) { g_waitSounds = on; }
}
