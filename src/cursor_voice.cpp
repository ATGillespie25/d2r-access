#include "cursor_voice.h"

#include "async_log.h"
#include "screen_reader.h"

#include <utility>

namespace D2RAccess::CursorVoice {
namespace {
// The readers look in each update, and the game draws what the pointer came to before the next one, so the second look
// is the first that can have its words.
constexpr int QuietLooks = 2;
// A wait for the game's own answer: nothing tells of a tooltip that is not coming. Both have to pass, for at 7 updates a
// second the time alone is three looks, and at 144 the looks alone are a tenth of a second. In 107 items the slowest
// came with the second update after the landing (2026-12-30), at 7 updates a second and at 60.
constexpr int MostLooks = 15;
constexpr uint64_t MostMs = 500;

bool g_expects = false;
std::string g_tabName;
bool g_tab = false;      // the wait is for a tab, not for a place
uint32_t g_headings = 0; // how many headings had been said when it was turned to
bool g_looked = false, g_waits = false; // this update
bool g_watched = false; // the readers looked in the last one
int g_quiet = 0, g_owed = 0;
uint64_t g_owedSince = 0;
std::string g_said;
}

void Expect() {
	g_expects = true;
	g_tab = false;
	Hold();
}

bool Expects() { return g_expects; }
bool Owes() { return g_expects && g_watched; }

void ExpectTab(std::string name) {
	Expect();
	g_tab = true;
	g_tabName = std::move(name);
	g_headings = PlaceSpeech::Shared().Headings();
}

void Hold() { g_quiet = g_owed = 0; }

void Settled() { g_expects = false; }

bool ExpectsTab() { return g_expects && g_tab && PlaceSpeech::Shared().Headings() == g_headings; }

void Looked() { g_looked = true; }
void Waits() { g_looked = g_waits = true; }

void Say(const PlaceSpeech::Place& place, const std::string& words, bool interrupt) {
	const auto line = PlaceSpeech::Shared().Name(PlaceSpeech::By::Cursor, place, words, interrupt);
	if (!line.text.empty()) ScreenReader::Speak(line.text, line.interrupt);
	g_said = words;
}

const std::string& Said() { return g_said; }
void SetSaid(std::string words) { g_said = std::move(words); }

void Forget() {
	Settled();
	g_said.clear();
}

void Tick(const D2RL::PluginContext* context, uint64_t now, const PlaceSpeech::Place& place, const std::function<std::string()>& name) {
	auto& book = PlaceSpeech::Shared();
	const bool looked = std::exchange(g_looked, false), waits = std::exchange(g_waits, false);
	g_watched = looked;
	if (g_expects && (g_tab ? book.Headings() != g_headings : book.Named(place))) Settled();
	if (!g_expects) {
		// The place was named before its heading was known.
		if (const auto heading = book.TakeOwed(); !heading.empty()) ScreenReader::Speak(heading, false);
		return;
	}
	if (!looked) return;
	// The branch a key turned to is read once the game has turned it, and nothing says when that is.
	if (waits || g_tab) {
		if (!g_owed++) g_owedSince = now;
		if (g_owed < MostLooks || now - g_owedSince < MostMs) return;
	} else if (++g_quiet < QuietLooks) return;
	const std::string words = g_tab ? g_tabName : name();
	Settled();
	if (words.empty()) {
		AsyncLog::Warn(context, "[cursor] no reader named it, and it has no name");
		return;
	}
	AsyncLog::InfoF(context, "[cursor] no reader named it; said \"%s\"", words.c_str());
	if (!g_tab) return Say(place, words);
	ScreenReader::Speak(words, true);
	g_said = words;
}
}
