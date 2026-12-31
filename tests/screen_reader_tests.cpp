// The speech sink end to end, its thread included, on tests/fake_prism.cpp.
#include "async_log.h"
#include "screen_reader.h"
#include "test_support.h"

#include <windows.h>

#include <algorithm>
#include <functional>
#include <mutex>
#include <string>
#include <vector>

using namespace D2RAccess;

namespace {
std::mutex g_logMutex;
std::vector<std::string> g_log;
void Log(const D2RL::PluginContext*, const char* text) noexcept {
	std::lock_guard lock(g_logMutex);
	g_log.emplace_back(text);
}
const D2RL::PluginApi api{.apiSize = D2RL::PluginApiSize, .logInfo = Log, .logWarn = Log, .logError = Log};
const D2RL::PluginContext context{.contextSize = sizeof(D2RL::PluginContext), .api = &api};

long long Logged(std::string_view line) {
	std::lock_guard lock(g_logMutex);
	return std::count(g_log.begin(), g_log.end(), line);
}
// How many lines begin with `head`, and how many of those hold `part`.
size_t Begin(std::string_view head, std::string_view part = {}) {
	std::lock_guard lock(g_logMutex);
	return static_cast<size_t>(std::count_if(g_log.begin(), g_log.end(), [&](const std::string& line) {
		return line.starts_with(head) && line.find(part) != std::string::npos; }));
}

std::string Calls() {
	static const auto calls = reinterpret_cast<void(__cdecl*)(char*, size_t)>(GetProcAddress(GetModuleHandleW(L"prism.dll"), "fake_calls"));
	std::string text(8192, '\0');
	calls(text.data(), text.size());
	text.resize(text.find('\0'));
	return text;
}
size_t Count(const std::string& all, std::string_view part) {
	size_t count = 0;
	for (size_t at = all.find(part); at != std::string::npos; at = all.find(part, at + 1)) ++count;
	return count;
}
bool Within(DWORD ms, const std::function<bool()>& done) {
	for (const auto end = GetTickCount64() + ms; GetTickCount64() < end; Sleep(5)) if (done()) return true;
	return done();
}
bool Quiet() { return Within(8000, [] { return ScreenReader::Speaking() == false; }); }
// A call that must not wait for the screen reader, as those of the game's UI thread must not.
unsigned long long g_slowest = 0;
void Quickly(const std::function<void()>& call) {
	const auto start = GetTickCount64();
	call();
	g_slowest = std::max(g_slowest, GetTickCount64() - start);
}
}

int wmain(int argc, wchar_t** argv) {
	Check(argc == 2 && AsyncLog::Initialize(), "the test is given the folder of its fake PRISM");
	ScreenReader::LogTo(&context);
	Check(ScreenReader::Initialize(argv[1]), "the fake PRISM loads");
	const auto sayFor = reinterpret_cast<void(__cdecl*)(unsigned long)>(GetProcAddress(GetModuleHandleW(L"prism.dll"), "fake_say_for"));

	// Three keys in quick succession while a call is under way.
	Check(ScreenReader::Quiet(), "nothing is said yet");
	Quickly([] { ScreenReader::Speak("menu", true); });
	Check(Within(1000, [] { return Count(Calls(), "+menu\n") == 1; }), "the first phrase goes out at once");
	Check(!ScreenReader::Quiet() && ScreenReader::JustSaid("menu") && !ScreenReader::JustSaid("detail"), "and it is known what was");
	Quickly([] { ScreenReader::Speak("first detail", false); });
	for (const char* key : {"key one", "key two", "key three"}) Quickly([&] { ScreenReader::Speak(key, true); });
	Check(Within(2000, [] { return Calls() == "+menu\n+key three\n"; }), "an interruption is the very next call after the one under way");
	Check(Quiet(), "speech ends");
	Check(ScreenReader::Quiet() && Calls() == "+menu\n+key three\n", "follow-ons and overtaken keys are not said");
	Check(Within(1000, [] { return Logged("[speech] silent, interrupted, readout: first detail") == 1; }), "the dropped follow-on is logged once");

	// A heading holds off what the same moment brings; life, and the player's next key, do not wait for it.
	sayFor(3000);
	Quickly([] { ScreenReader::Urge("Inventory"); });
	Quickly([] { ScreenReader::Speak("Ring", true); });
	Check(Within(1000, [] { return Calls().ends_with("+Inventory\n Ring\n"); }), "the first cell lines up behind the title");
	Quickly([] { ScreenReader::Pressed(); });
	Quickly([] { ScreenReader::Speak("Amulet", true); });
	Check(Within(1000, [] { return Calls().ends_with("+Amulet\n"); }), "the next key cuts in on it");
	Quickly([] { ScreenReader::Urge("Stash"); });
	Quickly([] { ScreenReader::Danger("Life 10 percent"); });
	Check(Within(1000, [] { return Calls().ends_with("+Life 10 percent\n"); }), "low life cuts in whatever holds");
	Quickly([] { ScreenReader::Pressed(); });
	Quickly([] { ScreenReader::Speak("key five", true); });
	Check(Within(1000, [] { return Calls().ends_with("+key five\n"); }), "and a key after it on that");
	sayFor(400);
	Check(Quiet() && Calls().ends_with("+key five\n"), "nothing cut off comes back");

	// What the game's own voice says is logged, not spoken.
	const std::string before = Calls();
	Quickly([] { ScreenReader::Withhold("Stay awhile and listen", "dialogue", "game voice"); });
	Check(Within(1000, [] { return Logged("[speech] silent, game voice, dialogue: Stay awhile and listen") == 1; }), "a phrase held back is logged with its reason");
	Check(Quiet() && Calls() == before, "and never reaches the screen reader");

	// The fake's calls take 300 ms each.
	Check(Begin("[speech] slow speak call: ") == Count(Calls(), "\n"), "every slow call is timed in the log");
	Check(Begin("[speech] slow speak call: ", "Life") == 0 && Begin("[speech] slow speak call: ", "key") == 0, "without what was said");

	Check(g_slowest < 250, "no caller waited for the screen reader");
	ScreenReader::Shutdown();

	// Test mode's: nobody to speak, the same turns taken.
	ScreenReader::LogTo(&context);
	Check(ScreenReader::InitializeSilent() && ScreenReader::IsAvailable() && !GetModuleHandleW(L"prism.dll"), "the silent sink starts without PRISM");
	ScreenReader::Speak("Rogue Encampment", true);
	ScreenReader::Speak("Akara, 12 yards", false);
	Check(!ScreenReader::Quiet(), "what was handed over takes about its time to say");
	Check(!ScreenReader::Speaking().has_value(), "and when it is over is a guess");
	ScreenReader::Speak("Stopped", true);
	Check(Within(1000, [] { return Logged("[speech] interrupts: Rogue Encampment") == 1 && Logged("[speech] queued: Akara, 12 yards") == 1
		&& Logged("[speech] interrupts: Stopped") == 1; }), "every phrase is in the log as a player would have got it");
	Check(Within(8000, [] { return ScreenReader::Quiet(); }), "and it comes to rest");
	ScreenReader::Speak("A line that would take a reader far longer than this test has patience for", true);
	Check(!ScreenReader::Quiet() && Within(1000, [] { ScreenReader::HearOut(); return ScreenReader::Quiet(); }), "or is told that it has finished");
	ScreenReader::Shutdown();
	AsyncLog::Shutdown();
	Passed();
	return 0;
}
