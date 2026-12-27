// The speech sink end to end, its thread included, on tests/fake_prism.cpp.
#include "async_log.h"
#include "screen_reader.h"
#include "speech_priority.h"
#include "test_support.h"

#include <windows.h>

#include <algorithm>
#include <functional>
#include <mutex>
#include <string>
#include <vector>

using namespace D2RAccess;
using SpeechPriority::Kind;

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

	// Three keys in quick succession while a call is under way and a death waits.
	Quickly([] { ScreenReader::Speak("menu", true); });
	Check(Within(1000, [] { return Count(Calls(), "+menu\n") == 1; }), "the first phrase goes out at once");
	Quickly([] { SpeechPriority::Say(Kind::GameNotices, "Friend was slain"); });
	Quickly([] { ScreenReader::Speak("first detail", false); });
	for (const char* key : {"key one", "key two", "key three"}) Quickly([&] { ScreenReader::Speak(key, true); });
	Check(Within(2000, [] { return Calls() == "+menu\n+key three\n"; }), "an interruption is the very next call after the one under way");
	Check(Quiet(), "speech ends");
	Check(Calls() == "+menu\n+key three\n Friend was slain\n", "the death is said once, after the keys; follow-ons and overtaken keys are not");
	Check(Within(1000, [] { return Logged("[speech] silent, interrupted, readout: first detail") == 1; }), "the dropped follow-on is logged once");

	// Cut in the first moments of its saying, news has not been heard either.
	Quickly([] { SpeechPriority::Say(Kind::GameNotices, "Other was slain"); });
	Check(Within(1000, [] { return Count(Calls(), " Other was slain\n") == 1; }), "news goes at once when nothing is said");
	Quickly([] { ScreenReader::Speak("key four", true); });
	Check(Quiet(), "speech ends");
	Check(Calls().ends_with(" Other was slain\n+key four\n Other was slain\n"), "news cut off as it was handed over is said again");

	// Life breaks into the tutorial's words, which hold every key back, and they are said again.
	sayFor(3000);
	const std::string lesson = "The radar sounds where the way is open, and each direction has its own sound";
	Quickly([&] { SpeechPriority::SayWhole(Kind::Tutorial, lesson, true); });
	Sleep(700);
	Quickly([] { ScreenReader::Speak("key five", true); });
	Check(Within(1000, [] { return Count(Calls(), " key five\n") == 1; }), "a key lines up behind the tutorial");
	Sleep(400);
	sayFor(400);
	Quickly([] { SpeechPriority::Danger("Life 10 percent", {SpeechPriority::OwnLife}); });
	Check(Within(2000, [] { return Calls().ends_with(" key five\n+Life 10 percent\n"); }), "urgent life cuts through the tutorial at once");
	Check(Quiet(), "speech ends");
	Check(Calls().ends_with("+Life 10 percent\n " + lesson + "\n"), "the tutorial's words are said again after it");

	Quickly([] { ScreenReader::Speak("Druid", true); });
	Quickly([] { ScreenReader::Speak("Commanding fierce creatures", false); });
	Quickly([] { SpeechPriority::Say(Kind::GameNotices, "Third was slain"); });
	Check(ScreenReader::LastAnswer().text == "Druid" && ScreenReader::LastAnswer().at, "the last answer is what cut in, not what followed on nor news");
	Check(Quiet(), "speech ends");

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
	AsyncLog::Shutdown();
	Passed();
	return 0;
}
