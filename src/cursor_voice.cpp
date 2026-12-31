#include "cursor_voice.h"

#include "async_log.h"
#include "screen_reader.h"

#include <utility>

namespace D2RAccess::CursorVoice {
namespace {
constexpr uint64_t SilenceMs = 450; // Policy: a place no reader has named by then is named here

uint64_t g_since = 0;    // when the cursor came to where it is, 0 with nothing to wait for
std::string g_toSay;
bool g_tab = false;      // the wait is for a tab, not for a place
uint32_t g_headings = 0; // how many headings had been said when it was turned to
std::string g_said;
}

void Expect(uint64_t now, std::string name) {
	g_since = now;
	g_toSay = std::move(name);
	g_tab = false;
}

void ExpectTab(uint64_t now, std::string name) {
	Expect(now, std::move(name));
	g_tab = true;
	g_headings = PlaceSpeech::Shared().Headings();
}

void Hold(uint64_t now) { if (g_since) g_since = now; }

void Settled() {
	g_since = 0;
	g_toSay.clear();
}

bool ExpectsTab() { return g_since && g_tab && PlaceSpeech::Shared().Headings() == g_headings; }

void Say(const PlaceSpeech::Place& place, const std::string& words, const std::string& heading, bool interrupt) {
	const auto line = PlaceSpeech::Shared().Name(PlaceSpeech::By::Cursor, place, heading.empty() ? words : heading + ". " + words, interrupt, words);
	if (!line.text.empty()) ScreenReader::Speak(line.text, line.interrupt);
	g_said = words;
}

const std::string& Said() { return g_said; }
void SetSaid(std::string words) { g_said = std::move(words); }

void Forget() {
	Settled();
	g_said.clear();
}

void Tick(const D2RL::PluginContext* context, uint64_t now, const PlaceSpeech::Place& place) {
	if (!g_since || now < g_since || now - g_since < SilenceMs) return;
	const auto& book = PlaceSpeech::Shared();
	if (!g_toSay.empty() && (g_tab ? book.Headings() == g_headings : !book.Named(place))) {
		AsyncLog::InfoF(context, "[cursor] no reader named it; said \"%s\"", g_toSay.c_str());
		if (g_tab) {
			ScreenReader::Speak(g_toSay, true);
			g_said = g_toSay;
		} else Say(place, g_toSay);
	}
	Settled();
}
}
