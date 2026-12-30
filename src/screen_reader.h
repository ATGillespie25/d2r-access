#pragma once

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <optional>
#include <string_view>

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
// Once the screen reader has been given a phrase we are done with it: cut off,
// it is not said again (the owner, 2026-12-30). What nobody asked for is a fact
// for News::Note (news.h), never a line for here.
void Speak(std::string_view text, bool interrupt);
// The player's life running out: cuts in whatever holds, and other lines of ours let it finish.
void Danger(std::string_view text);
// Whether nothing is being said or about to be: the moment for News to say something.
bool Quiet();
// Whether the last line given began with `name`, and hardly any time has passed: what is said next can leave it out.
bool JustSaid(std::string_view name);
inline constexpr unsigned long long JustSaidMs = 2000; // docs/speech-design.md, 10.2
// When anything was last given to Speak, as GetTickCount64 counts; 0 before
// the first. For a reader of last resort that speaks only if no other did.
unsigned long long LastSpoken();
// Whether the screen reader is still saying what it was given: true from a Speak until the backend
// reports silence. Empty while the backend cannot tell (PRISM's is_speaking unsupported, as with an
// NVDA older than its controller's third interface) or before anything was said.
std::optional<bool> Speaking();
// 1 once the backend has answered whether it talks, 0 if it cannot, -1 before it was asked.
int TellsSpeaking();
// One saying of exactly `text` before `untilMs` (GetTickCount64) is dropped:
// a switch put back at start as it was saved says its own change, which is
// not news to the player.
void Swallow(std::string_view text, unsigned long long untilMs);
// The player pressed a key or a button: what comes now is the answer, and no hold keeps it waiting.
void Pressed();
// How long Urge and Lead hold off what follows, at most: the hold ends as the reader falls silent, so they count in full
// only where it cannot tell. Guesses: a heading, a window's title or a question, for long enough to be known by, and a
// sentence of news for about its length.
inline constexpr unsigned long long HeadingHoldMs = 700, LeadHoldMs = 2500;
// Speaks `text` queued and keeps what we say of the same moment behind it: until `untilMs` (GetTickCount64), or the
// player's next key, an interrupting phrase lines up and Stop does nothing; only danger cuts in. So it keeps its place
// before what follows: a notice that comes with a change the game makes in the same moment
// (the Cairn scroll's order, as the game moves the inventory cursor beside it). For a menu alone.
void Lead(std::string_view text, unsigned long long untilMs);
// As Lead, but cutting in on what is being said: for a window's name.
void Urge(std::string_view text, unsigned long long untilMs);
// A phrase deliberately not spoken: logged as "[speech] silent, <reason>, <kind>: <text>", the
// reason one of the closed set in docs/speech-design.md, section 7. The caller says it once.
// The review buffer planned there (section 6) takes what is held back from here.
void Withhold(std::string_view text, std::string_view kind, std::string_view reason);
// Silences the reader and drops what follows on.
void Stop();
// Every phrase given to Speak is logged through this context from now on, and
// every one held back or dropped before the reader was
// given it, so a test's log says what the player heard.
void LogTo(const D2RL::PluginContext* context);

}
