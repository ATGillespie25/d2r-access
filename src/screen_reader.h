#pragma once


#include <D2RLPlugin/api.h>

#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

// Single speech sink for the whole plugin. Wraps the PRISM C API loaded
// dynamically from prism.dll next to the plugin (see prism-prebuilt.md).
// Speech runs on its own thread: Speak/Stop only queue, so the caller (the
// game's UI thread) never waits for the screen reader.
namespace D2RAccess::ScreenReader {

// Loads prism.dll from the given directory and acquires the best backend.
// Returns false (and leaves the sink silent) when PRISM is unavailable.
bool Initialize(const wchar_t* pluginDirectory);
void Shutdown();

bool IsAvailable();

// Why the last Initialize failed (empty when it succeeded).
const char* LastError();

// Name of the backend PRISM picked (NVDA, JAWS, SAPI, ...), or "" if none.
const char* BackendName();

// interrupt=true only on context changes (new screen / panel) and answers to a
// key; false for what follows on from one, so previous speech is not cut off.
// The next interrupting phrase drops what has not been said yet: anything the
// player did not ask for and would miss goes through Tell instead.
void Speak(std::string_view text, bool interrupt);
// An answer to a key that takes over news of `kind`. It cuts in as Speak does; of that news what has not been heard is not
// said behind it, and the newest with News::overtaken follows in the same phrase: "Zombie, left, 4. Last one dead."
void SpeakOver(std::string_view text, std::string_view kind);
// News: something that happened, unasked. It waits until the reader has finished
// (SpeechQueue), one phrase at a time, and an interruption that comes before it
// has begun leaves it waiting, SpeechQueue::NewsExpiryMs at most.
struct News {
	std::string_view kind;       // a literal, for the log and for what replaces what
	// What it is about, numbered as its kind likes: while it waits, newer news of
	// its kind about all the same replaces it. Empty: nothing does.
	std::vector<uint32_t> about{};
	bool interrupt = false;      // cuts in instead of waiting; if it cannot, it waits
	bool danger = false;         // with `interrupt`: nothing held keeps it waiting
	bool first = false;          // the same, danger excepted: the tutorial's (the user, 2026-11-02)
	unsigned long long holdMs = 0; // interruptions wait this long behind it; cut off by danger, it is said again
	unsigned long long lifeMs = 0; // dropped when it has waited this long; 0 for SpeechQueue::NewsExpiryMs
	std::string_view overtaken{};  // what an answer that takes it over unheard says in its place (SpeakOver)
};
void Tell(std::string_view text, const News& news);
// Drops the news still waiting: the game it was about is over.
void ForgetNews();
// When anything was last given to Speak, as GetTickCount64 counts; 0 before
// the first. For a reader of last resort that speaks only if no other did.
unsigned long long LastSpoken();
// Whether the screen reader is still saying what it was given: true from a Speak until the backend
// reports silence and no news waits. Empty while the backend cannot tell (PRISM's is_speaking unsupported, as with an
// NVDA older than its controller's third interface) or before anything was said.
std::optional<bool> Speaking();
// 1 once the backend has answered whether it talks, 0 if it cannot, -1 before it was asked.
int TellsSpeaking();
// One saying of exactly `text` before `untilMs` (GetTickCount64) is dropped:
// a switch put back at start as it was saved says its own change, which is
// not news to the player.
void Swallow(std::string_view text, unsigned long long untilMs);
// How long Urge and Lead hold off what follows, at most: the hold ends as the reader falls silent, so they count in full
// only where it cannot tell. Guesses: a heading, a window's title or a question, for long enough to be known by, and a
// sentence of news for about its length.
inline constexpr unsigned long long HeadingHoldMs = 700, LeadHoldMs = 2500;
// Speaks `text` queued and keeps it from being cut off: until `untilMs`
// (GetTickCount64) an interrupting phrase queues behind it and Stop does nothing;
// only danger cuts in, and then it is said again. Unlike Tell's news it does not
// wait for a silence, so it keeps its place before what follows. For news that comes with a change the game makes in the same moment (the Cairn
// scroll's order, as the game moves the inventory cursor beside it).
void Lead(std::string_view text, unsigned long long untilMs);
// As Lead, but cutting in on what is being said, and not repeated if danger cuts it off:
// for a window's name. News that must be heard whole is Tell with `interrupt` and `holdMs`.
void Urge(std::string_view text, unsigned long long untilMs);
// A phrase deliberately not spoken: logged as "[speech] silent, <reason>, <kind>: <text>", the
// reason one of the closed set in docs/speech-design.md, section 7. The caller says it once.
// The review buffer planned there (section 6) takes what is held back from here.
void Withhold(std::string_view text, std::string_view kind, std::string_view reason);
// Silences the reader and drops what follows on; news still waits its turn after it.
void Stop();
// Every phrase given to Speak is logged through this context from now on, and
// every one held back, dropped, replaced or gone stale before the reader was
// given it, so a test's log says what the player heard.
void LogTo(const D2RL::PluginContext* context);

}
