#include "screen_reader.h"
#include "process_lifetime.h"
#include "async_log.h"
#include "call_timing.h"
#include "speech_queue.h"

#include <prism.h>
#include <windows.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <future>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace D2RAccess::ScreenReader {

namespace {

// prism.dll lives in a subfolder of the plugins directory: D2RLoader treats
// every DLL directly inside d2rloader/plugins as a plugin and rejects it.
// Its own folder, not d2r-access\, which launchers up to 1.0.10 hold open (docs/launcher.md).
constexpr const wchar_t* PrismRelativePath = L"d2r-access\\prism\\prism.dll";
// Beside prism.dll: the Unix half of PRISM's Wine bridges, found through WINEDLLPATH (docs/history/proton.md).
constexpr const wchar_t* WineBridgeFolder = L"wine";

// Function-pointer types taken from prism.h so a signature change in a new
// PRISM release is a compile error here instead of a silent ABI mismatch.
struct PrismApi {
	decltype(&prism_config_init)           configInit          = nullptr;
	decltype(&prism_init)                  init                = nullptr;
	decltype(&prism_shutdown)              shutdown            = nullptr;
	decltype(&prism_registry_acquire_best) registryAcquireBest = nullptr;
	decltype(&prism_backend_initialize)    backendInitialize   = nullptr;
	decltype(&prism_backend_name)          backendName         = nullptr;
	decltype(&prism_backend_speak)         backendSpeak        = nullptr;
	decltype(&prism_backend_stop)          backendStop         = nullptr;
	decltype(&prism_backend_free)          backendFree         = nullptr;
	decltype(&prism_error_string)          errorString         = nullptr;
	decltype(&prism_backend_is_speaking)   backendIsSpeaking   = nullptr; // optional: older DLLs may lack it
	decltype(&prism_registry_count)        registryCount       = nullptr; // optional, as above
	decltype(&prism_registry_id_at)        registryIdAt        = nullptr; // optional, as above
	decltype(&prism_registry_name)         registryName        = nullptr; // optional, as above
	decltype(&prism_registry_priority)     registryPriority    = nullptr; // optional, as above
	decltype(&prism_registry_acquire)      registryAcquire     = nullptr; // optional, as above
	decltype(&prism_backend_get_features)  backendGetFeatures  = nullptr; // optional, as above
	decltype(&prism_set_log_handler)       setLogHandler       = nullptr; // optional, as above
	decltype(&prism_set_log_level)         setLogLevel         = nullptr; // optional, as above
};

// Everything PRISM-related is touched only by the speech thread: a speak
// request is a synchronous call, and a reader that hangs must not hang the game.
// SpeakTimed times it: a fraction of a millisecond with NVDA (docs/engine-facts.md).
struct State {
	HMODULE       library = nullptr;
	PrismApi      api {};
	PrismContext* context = nullptr;
	PrismBackend* backend = nullptr;
	std::string   lastError;   // written by the speech thread during Initialize, read after
	std::string   backendName; // copied once so callers never touch PRISM
};

State                   g_state {};
ProcessLifetime<std::thread> g_threadOwner;
std::thread&            g_thread = g_threadOwner.Get();
std::mutex              g_mutex;
std::condition_variable g_wake;
// What is said next and what an interruption drops: all of that is SpeechQueue's, under g_mutex.
SpeechQueue             g_queue;
bool                    g_quit      = false;
std::atomic<unsigned long long> g_lastSpoken{0};
// Whether the backend tells when it has stopped talking (PRISM's is_speaking; NVDA's controller
// answers it from its third interface on): -1 not asked yet, 0 no, 1 yes. While it does, it counts as
// talking until it has been heard silent twice in a row, SpeakingPollMs apart and at least
// SpeechQueue::BegunMs after the text was handed over, as NVDA may not have begun by then.
std::atomic<int>                g_tells{-1};
constexpr unsigned long long    SpeakingPollMs = 100;
// Speech thread only.
unsigned long long              g_handed = 0; // when the backend was last given text
unsigned long long              g_polled = 0; // when it was last asked
int                             g_silentPolls = 0;
bool                    g_available = false; // backend acquired (set by Initialize, cleared by Shutdown)
std::atomic<const D2RL::PluginContext*> g_log{nullptr};

template <typename Fn>
bool Resolve(HMODULE library, const char* name, Fn& out) {
	out = reinterpret_cast<Fn>(GetProcAddress(library, name));
	return out != nullptr;
}

bool ResolveApi(HMODULE library, PrismApi& api) {
	const bool required = Resolve(library, "prism_config_init", api.configInit)
		&& Resolve(library, "prism_init", api.init)
		&& Resolve(library, "prism_shutdown", api.shutdown)
		&& Resolve(library, "prism_registry_acquire_best", api.registryAcquireBest)
		&& Resolve(library, "prism_backend_initialize", api.backendInitialize)
		&& Resolve(library, "prism_backend_name", api.backendName)
		&& Resolve(library, "prism_backend_speak", api.backendSpeak)
		&& Resolve(library, "prism_backend_stop", api.backendStop)
		&& Resolve(library, "prism_backend_free", api.backendFree)
		&& Resolve(library, "prism_error_string", api.errorString);
	// Optional: a stray older prism.dll may lack these; every caller checks for null.
	Resolve(library, "prism_backend_is_speaking", api.backendIsSpeaking);
	Resolve(library, "prism_registry_count", api.registryCount);
	Resolve(library, "prism_registry_id_at", api.registryIdAt);
	Resolve(library, "prism_registry_name", api.registryName);
	Resolve(library, "prism_registry_priority", api.registryPriority);
	Resolve(library, "prism_registry_acquire", api.registryAcquire);
	Resolve(library, "prism_backend_get_features", api.backendGetFeatures);
	Resolve(library, "prism_set_log_handler", api.setLogHandler);
	Resolve(library, "prism_set_log_level", api.setLogLevel);
	return required;
}

std::string Narrow(const std::wstring& text) {
	std::string result;
	result.reserve(text.size());
	for (const wchar_t c : text) {
		result.push_back(c < 0x80 ? static_cast<char>(c) : '?');
	}
	return result;
}

std::wstring BuildPrismPath(const wchar_t* pluginDirectory) {
	std::wstring path(pluginDirectory);
	if (!path.empty() && path.back() != L'\\' && path.back() != L'/') {
		path += L'\\';
	}
	return path + PrismRelativePath;
}

// Same test PRISM's bridged backends make before loading their Wine bridges.
bool UnderWine() {
	const HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
	return ntdll != nullptr && GetProcAddress(ntdll, "wine_get_version") != nullptr;
}

// Empty on Windows. Under Wine, what the host needs for speech, with the bridge folder's Unix path.
std::string WineHint(const std::wstring& prismPath) {
	if (!UnderWine()) return {};
	const std::wstring folder = prismPath.substr(0, prismPath.find_last_of(L'\\') + 1) + WineBridgeFolder;
	std::string where = Narrow(folder);
	using UnixName = char*(__cdecl*)(const wchar_t*);
	const auto toUnix = reinterpret_cast<UnixName>(GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "wine_get_unix_file_name"));
	if (char* unixPath = toUnix != nullptr ? toUnix(folder.c_str()) : nullptr) {
		where = unixPath;
		HeapFree(GetProcessHeap(), 0, unixPath);
	}
	return " under Wine (start the game with WINEDLLPATH=" + where + "; is Speech Dispatcher or Orca running?)";
}

// PRISM's own log, into the plugin log. PRISM may call from its own threads; AsyncLog only queues.
// Why a bridge did not load is in here and nowhere else (upstream logs it at debug, source "Orca"
// and friends at v0.18.3), which is why AcquirePrism asks for debug under Wine.
void PRISM_CALL PrismLog(void*, PrismLogLevel, const char* source, const char* message) {
	if (const auto* log = g_log.load())
		AsyncLog::InfoF(log, "[prism] %s: %s", source != nullptr ? source : "?", message != nullptr ? message : "");
}

// Speech thread only.
void ReleasePrism() {
	if (g_state.backend != nullptr) {
		g_state.api.backendFree(g_state.backend);
		g_state.backend = nullptr;
	}
	if (g_state.context != nullptr) {
		g_state.api.shutdown(g_state.context);
		g_state.context = nullptr;
	}
	if (g_state.library != nullptr) {
		FreeLibrary(g_state.library);
		g_state.library = nullptr;
	}
	g_state.api = {};
}

// Speech thread only. Loads prism.dll and acquires the best backend.
bool AcquirePrism(const std::wstring& path) {
	g_state.library = LoadLibraryW(path.c_str());
	if (g_state.library == nullptr) {
		char detail[64] {};
		std::snprintf(detail, sizeof(detail), " (LoadLibrary error %lu)", GetLastError());
		g_state.lastError = "cannot load " + Narrow(path) + detail;
		return false;
	}
	if (!ResolveApi(g_state.library, g_state.api)) {
		g_state.lastError = "prism.dll is missing an expected export";
		ReleasePrism();
		return false;
	}
	// PRISM's own log lines (why a Wine bridge did not load, say) belong in the plugin log.
	// Under Wine ask for debug: upstream logs a failed bridge load there; at info it is silent.
	if (g_state.api.setLogHandler != nullptr && g_state.api.setLogLevel != nullptr) {
		g_state.api.setLogHandler(PrismLogHandler{&PrismLog, nullptr});
		g_state.api.setLogLevel(UnderWine() ? PRISM_LOG_LEVEL_DEBUG : PRISM_LOG_LEVEL_INFO);
	}
	PrismConfig config = g_state.api.configInit();
	g_state.context    = g_state.api.init(&config);
	if (g_state.context == nullptr) {
		g_state.lastError = "prism_init returned null";
		ReleasePrism();
		return false;
	}
	const bool wine = UnderWine();
	// Every backend PRISM registered, in the log: which ones exist is the first thing a
	// "silent under Proton" report needs, and only PRISM knows.
	struct BackendInfo {
		PrismBackendId id;
		int            priority;
		std::string    name;
	};
	std::vector<BackendInfo> backends;
	const bool canEnumerate = g_state.api.registryCount != nullptr && g_state.api.registryIdAt != nullptr
		&& g_state.api.registryName != nullptr && g_state.api.registryPriority != nullptr;
	if (canEnumerate) {
		const size_t count = g_state.api.registryCount(g_state.context);
		backends.reserve(count);
		for (size_t i = 0; i < count; ++i) {
			const PrismBackendId id   = g_state.api.registryIdAt(g_state.context, i);
			const char*          name = g_state.api.registryName(g_state.context, id);
			backends.push_back(BackendInfo{id, g_state.api.registryPriority(g_state.context, id), name != nullptr ? name : "?"});
		}
		if (const auto* log = g_log.load()) {
			AsyncLog::InfoF(log, "[speech] wine=%d backends=%zu", wine ? 1 : 0, backends.size());
			for (const BackendInfo& backend : backends)
				AsyncLog::InfoF(log, "[speech] backend %s priority=%d", backend.name.c_str(), backend.priority);
		}
	}
	// Since PRISM v0.18 acquire hands out a shared backend that is already
	// initialized, so ALREADY_INITIALIZED is the normal outcome below, not a failure.
	if (wine && canEnumerate && g_state.api.registryAcquire != nullptr) {
		// Under Wine only the bridged backends can speak. Wine's SAPI reports a voice
		// (Proton's protontts over eSpeak-NG) but the Steam runtime ships no eSpeak-NG
		// data, so it stays mute while looking like success and hides the WINEDLLPATH
		// fix in the error below (seen 2026-11-08: "backend: SAPI", phontab missing).
		// Never accept it, or any other Windows backend, under Wine.
		std::sort(backends.begin(), backends.end(),
			[](const BackendInfo& a, const BackendInfo& b) { return a.priority > b.priority; });
		for (const BackendInfo& candidate : backends) {
			if (candidate.id != PRISM_BACKEND_SPEECH_DISPATCHER && candidate.id != PRISM_BACKEND_ORCA
				&& candidate.id != PRISM_BACKEND_SPIEL) continue;
			// registryAcquire is the probe: it runs the backend's factory, which
			// loads the Wine bridge, and hands out the shared backend (already
			// initialized since PRISM v0.18). registryGet only returns a backend
			// something already acquired, so probing with it first always fails
			// ("Orca unavailable" on every run under Wine).
			PrismBackend* backend = g_state.api.registryAcquire(g_state.context, candidate.id);
			if (backend == nullptr) {
				if (const auto* log = g_log.load()) AsyncLog::InfoF(log, "[speech] %s unavailable", candidate.name.c_str());
				continue;
			}
			if (g_state.api.backendGetFeatures != nullptr
				&& (g_state.api.backendGetFeatures(backend) & PRISM_BACKEND_IS_SUPPORTED_AT_RUNTIME) == 0) {
				if (const auto* log = g_log.load()) AsyncLog::InfoF(log, "[speech] %s not supported at runtime", candidate.name.c_str());
				g_state.api.backendFree(backend);
				continue;
			}
			const PrismError error = g_state.api.backendInitialize(backend);
			if (error != PRISM_OK && error != PRISM_ERROR_ALREADY_INITIALIZED) {
				if (const auto* log = g_log.load()) AsyncLog::InfoF(log, "[speech] %s failed to initialize: %s", candidate.name.c_str(), g_state.api.errorString(error));
				g_state.api.backendFree(backend);
				continue;
			}
			g_state.backend = backend;
			break;
		}
		if (g_state.backend == nullptr) {
			g_state.lastError = "no screen reader backend available" + WineHint(path);
			ReleasePrism();
			return false;
		}
	} else {
		g_state.backend = g_state.api.registryAcquireBest(g_state.context);
		if (g_state.backend == nullptr) {
			const std::string wineHint = WineHint(path);
			g_state.lastError = "no screen reader backend available" + (wineHint.empty() ? std::string(" (is NVDA/JAWS running?)") : wineHint);
			ReleasePrism();
			return false;
		}
		const PrismError error = g_state.api.backendInitialize(g_state.backend);
		if (error != PRISM_OK && error != PRISM_ERROR_ALREADY_INITIALIZED) {
			const char* name  = g_state.api.backendName(g_state.backend);
			g_state.lastError = std::string("backend ") + (name != nullptr ? name : "?") + " failed to initialize: " + g_state.api.errorString(error);
			ReleasePrism();
			return false;
		}
	}
	const char* name    = g_state.api.backendName(g_state.backend);
	g_state.backendName = name != nullptr ? name : "";
	g_state.lastError.clear();
	return true;
}

// Each phrase dropped, replaced or put back, once: "[speech] silent, stale, quest: ...". One said
// again is not silent: "[speech] cut off, to be said again, life: ...".
void LogEvents(const std::vector<SpeechQueue::Event>& events) {
	const auto* log = g_log.load();
	if (!log) return;
	for (const auto& event : events) {
		const auto reason = Text(event.reason);
		const bool again = event.reason == SpeechQueue::Reason::CutOff;
		AsyncLog::InfoF(log, "[speech] %s%.*s%s, %.*s: %s", again ? "" : "silent, ", static_cast<int>(reason.size()), reason.data(),
			again ? ", to be said again" : "", static_cast<int>(event.kind.size()), event.kind.data(), event.text.c_str());
	}
}

// Speech thread only: whether the backend tells when it stops talking, found out once and logged.
void Tells(bool yes) {
	{
		std::lock_guard<std::mutex> lock(g_mutex);
		g_queue.Tells(yes);
	}
	if (g_tells.exchange(yes ? 1 : 0) == (yes ? 1 : 0)) return;
	if (const auto* log = g_log.load())
		AsyncLog::InfoF(log, "[speech] the screen reader %s when it stops talking", yes ? "tells" : "does not tell");
}

// Speech thread only: whether it is time to ask the backend if it still talks.
bool PollDue(unsigned long long now) {
	return g_tells != 0 && now - g_handed >= SpeechQueue::BegunMs && now - g_polled >= SpeakingPollMs;
}

// Speech thread only: asks it, once everything due is handed over.
void PollSpeaking() {
	if (g_state.api.backendIsSpeaking == nullptr) { Tells(false); return; }
	g_polled = GetTickCount64();
	bool speaking = true;
	if (g_state.api.backendIsSpeaking(g_state.backend, &speaking) != PRISM_OK) {
		Tells(false); // NVDA before its third controller interface, or a backend without the call
		return;
	}
	if (g_tells != 1) Tells(true);
	g_silentPolls = speaking ? 0 : g_silentPolls + 1;
	if (g_silentPolls < 2) return;
	std::lock_guard<std::mutex> lock(g_mutex);
	(void)g_queue.Silent();
}

void LogTimes(const std::optional<CallTiming::Summary>& times) {
	if (const auto* log = g_log.load(); log && times)
		AsyncLog::InfoF(log, "[speech] speak calls: %zu, median %.1f ms, maximum %.1f ms", times->count,
			static_cast<double>(times->medianUs) / 1000, static_cast<double>(times->maximumUs) / 1000);
}

// Speech thread only: gives the backend a phrase, and logs how long the call kept this thread. Never the text.
void SpeakTimed(const SpeechQueue::Phrase& phrase, CallTiming::Times& times) {
	const auto start = std::chrono::steady_clock::now();
	(void)g_state.api.backendSpeak(g_state.backend, phrase.text.c_str(), phrase.interrupt);
	const auto taken = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count();
	const auto us = static_cast<uint64_t>(taken);
	if (const auto* log = g_log.load(); log && CallTiming::Slow(us))
		AsyncLog::InfoF(log, "[speech] slow speak call: %.1f ms, %zu bytes, interrupt=%d", static_cast<double>(us) / 1000,
			phrase.text.size(), phrase.interrupt ? 1 : 0);
	LogTimes(times.Add(us));
}

// Hands over one phrase at a time. A call to the backend cannot be broken off, so an interruption
// waits for the one under way; it is always the next one made.
void SpeechThread(std::wstring path, std::promise<bool> ready) {
	ready.set_value(AcquirePrism(path));
	CallTiming::Times times;
	for (;;) {
		std::optional<SpeechQueue::Phrase> phrase;
		std::vector<SpeechQueue::Event> events;
		bool poll = false;
		{
			std::unique_lock<std::mutex> lock(g_mutex);
			if (g_quit) break;
			const auto now = GetTickCount64();
			phrase = g_queue.Take(now);
			events = g_queue.TakeEvents();
			poll = !phrase && g_queue.Busy() && PollDue(now);
			if (!phrase && events.empty() && !poll) {
				if (g_queue.NewsWaiting() || (g_queue.Busy() && g_tells != 0)) g_wake.wait_for(lock, std::chrono::milliseconds(SpeakingPollMs));
				else g_wake.wait(lock);
				continue; // whatever woke it, what is due comes first
			}
			if (phrase && phrase->news && !phrase->lead && !phrase->interrupt && now - phrase->since >= SpeakingPollMs)
				if (const auto* log = g_log.load())
					AsyncLog::InfoF(log, "[speech] after %llu ms, %.*s: %s", static_cast<unsigned long long>(now - phrase->since),
						static_cast<int>(phrase->kind.size()), phrase->kind.data(), phrase->text.c_str());
		}
		LogEvents(events);
		if (g_state.backend == nullptr) continue;
		if (phrase) {
			if (phrase->stop) (void)g_state.api.backendStop(g_state.backend);
			else SpeakTimed(*phrase, times);
			g_handed = GetTickCount64();
			g_silentPolls = 0;
			std::lock_guard<std::mutex> lock(g_mutex);
			g_queue.Delivered(g_handed);
		} else if (poll) PollSpeaking();
	}
	ReleasePrism();
}

}

bool Initialize(const wchar_t* pluginDirectory) {
	if (g_available) {
		return true;
	}
	if (pluginDirectory == nullptr) {
		g_state.lastError = "plugin directory unknown";
		return false;
	}
	// LogTo may already have run so AcquirePrism's [speech]/[prism] lines are kept;
	// Shutdown clears the context, so put it back. A failed attempt shuts down again
	// below and the caller re-runs LogTo after Initialize.
	const D2RL::PluginContext* logContext = g_log.load();
	Shutdown(); // a previous failed attempt may have left the thread running
	g_log = logContext;

	// Absolute path: the game's DLL search path must not decide which prism.dll loads.
	std::promise<bool> ready;
	std::future<bool>  result = ready.get_future();
	g_quit                    = false;
	g_thread                  = std::thread(SpeechThread, BuildPrismPath(pluginDirectory), std::move(ready));
	g_available               = result.get();
	if (!g_available) {
		Shutdown();
	}
	return g_available;
}

void Shutdown() {
	g_log = nullptr;
	{
		std::lock_guard<std::mutex> lock(g_mutex);
		g_quit = true;
		g_queue = {};
	}
	g_wake.notify_all();
	if (g_thread.joinable()) {
		g_thread.join();
	}
	g_available = false;
}

bool IsAvailable() {
	return g_available;
}

const char* LastError() {
	return g_state.lastError.c_str();
}

const char* BackendName() {
	return g_available ? g_state.backendName.c_str() : "";
}

std::mutex g_swallowMutex; // of the two below
std::vector<std::pair<std::string, unsigned long long>> g_swallow;
SaidOnce::Answer g_lastAnswer, g_lastReadout;

unsigned long long LastSpoken() { return g_lastSpoken.load(); }

SaidOnce::Answer LastAnswer() {
	std::lock_guard<std::mutex> lock(g_swallowMutex);
	return g_lastAnswer;
}

SaidOnce::Answer LastReadout() {
	std::lock_guard<std::mutex> lock(g_swallowMutex);
	return g_lastReadout;
}

std::optional<bool> Speaking() {
	if (!g_available || g_tells.load() != 1) return std::nullopt;
	std::lock_guard<std::mutex> lock(g_mutex);
	return g_queue.Speaking();
}

int TellsSpeaking() { return g_tells.load(); }

void LogTo(const D2RL::PluginContext* context) { g_log = context; }

void Swallow(std::string_view text, unsigned long long untilMs) {
	if (text.empty()) return;
	std::lock_guard<std::mutex> lock(g_swallowMutex);
	g_swallow.emplace_back(std::string(text), untilMs);
}

namespace {
void Deliver(SpeechQueue::Phrase phrase) {
	const std::string& text = phrase.text;
	if (text.empty()) return;
	const unsigned long long now = GetTickCount64();
	{
		std::lock_guard<std::mutex> lock(g_swallowMutex);
		std::erase_if(g_swallow, [&](const auto& entry) { return now > entry.second; });
		const auto found = std::find_if(g_swallow.begin(), g_swallow.end(), [&](const auto& entry) { return entry.first == text; });
		if (found != g_swallow.end()) {
			g_swallow.erase(found);
			if (const auto* log = g_log.load()) AsyncLog::InfoF(log, "[speech] held back: %s", text.c_str());
			return;
		}
		if (!phrase.news) (phrase.interrupt ? g_lastAnswer : g_lastReadout) = {text, now};
	}
	g_lastSpoken = now;
	const auto log = [context = g_log.load(), news = phrase.news, kind = phrase.kind, text](bool interrupt) {
		if (context) AsyncLog::InfoF(context, "[speech] %s%s%.*s: %s", interrupt ? "interrupts" : "queued", news ? ", " : "",
			news ? static_cast<int>(kind.size()) : 0, kind.data(), text.c_str());
	};
	if (!g_available) {
		log(phrase.interrupt);
		return;
	}
	std::vector<SpeechQueue::Event> events;
	{
		// Logged under the lock, so the speech thread's own lines about this phrase come after it.
		std::lock_guard<std::mutex> lock(g_mutex);
		log(g_queue.Push(std::move(phrase), now));
		events = g_queue.TakeEvents();
	}
	g_wake.notify_one();
	LogEvents(events);
}

uint64_t HoldFor(unsigned long long untilMs) {
	const auto now = GetTickCount64();
	return untilMs > now ? untilMs - now : 0;
}
}

void Speak(std::string_view text, bool interrupt) {
	Deliver({.text = std::string(text), .kind = interrupt ? "answer" : "readout", .interrupt = interrupt});
}

void SpeakAfter(std::string_view text, std::string_view kind) {
	Deliver({.text = std::string(text), .kind = "answer", .interrupt = true, .after = kind});
}

void Tell(std::string_view text, const News& news) {
	Deliver({.text = std::string(text), .kind = news.kind, .interrupt = news.interrupt, .news = true, .danger = news.danger,
		.first = news.first, .holdMs = news.holdMs, .about = news.about});
}

void Lead(std::string_view text, unsigned long long untilMs) {
	Deliver({.text = std::string(text), .kind = "notice", .news = true, .lead = true, .holdMs = HoldFor(untilMs)});
}

void Urge(std::string_view text, unsigned long long untilMs) {
	Deliver({.text = std::string(text), .kind = "answer", .interrupt = true, .holdMs = HoldFor(untilMs)});
}

void Withhold(std::string_view text, std::string_view kind, std::string_view reason) {
	if (const auto* log = g_log.load())
		AsyncLog::InfoF(log, "[speech] silent, %.*s, %.*s: %.*s", static_cast<int>(reason.size()), reason.data(),
			static_cast<int>(kind.size()), kind.data(), static_cast<int>(text.size()), text.data());
}

void Stop() {
	if (!g_available) return;
	std::vector<SpeechQueue::Event> events;
	{
		std::lock_guard<std::mutex> lock(g_mutex);
		if (!g_queue.Stop(GetTickCount64())) return;
		events = g_queue.TakeEvents();
	}
	g_wake.notify_one();
	LogEvents(events);
}

void ForgetNews() {
	std::vector<SpeechQueue::Event> events;
	{
		std::lock_guard<std::mutex> lock(g_mutex);
		g_queue.ForgetNews();
		events = g_queue.TakeEvents();
	}
	LogEvents(events);
}

}
