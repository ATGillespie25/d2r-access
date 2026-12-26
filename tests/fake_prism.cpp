// A stand-in for prism.dll: a screen reader that takes CallMs to accept a phrase, as NVDA was measured
// to (300 ms at its fastest), then says it for as long as the test chose. It speaks aloud to nobody.
#define PRISM_BUILDING
#include <prism.h>

#include <atomic>
#include <cstring>
#include <mutex>
#include <string>

namespace {
constexpr DWORD CallMs = 300;
int g_context = 0, g_backend = 0;
std::mutex g_mutex;
std::string g_calls;                          // "+text" cuts in, " text" lines up, "stop"; one per line
std::atomic<unsigned long long> g_talksUntil{0};
std::atomic<unsigned long> g_sayMs{400};

void Note(const std::string& call) {
	std::lock_guard lock(g_mutex);
	g_calls += call + "\n";
}
}

extern "C" {
PrismConfig PRISM_CALL prism_config_init(void) { return {}; }
PrismContext* PRISM_CALL prism_init(PrismConfig*) { return reinterpret_cast<PrismContext*>(&g_context); }
void PRISM_CALL prism_shutdown(PrismContext*) {}
PrismBackend* PRISM_CALL prism_registry_acquire_best(PrismContext*) { return reinterpret_cast<PrismBackend*>(&g_backend); }
PrismError PRISM_CALL prism_backend_initialize(PrismBackend*) { return PRISM_ERROR_ALREADY_INITIALIZED; }
const char* PRISM_CALL prism_backend_name(PrismBackend*) { return "fake"; }
void PRISM_CALL prism_backend_free(PrismBackend*) {}
const char* PRISM_CALL prism_error_string(PrismError) { return ""; }
PrismError PRISM_CALL prism_backend_speak(PrismBackend*, const char* text, bool interrupt) {
	Note((interrupt ? "+" : " ") + std::string(text));
	Sleep(CallMs);
	const auto now = GetTickCount64();
	g_talksUntil = (interrupt || g_talksUntil < now ? now : g_talksUntil.load()) + g_sayMs;
	return PRISM_OK;
}
PrismError PRISM_CALL prism_backend_stop(PrismBackend*) {
	Note("stop");
	g_talksUntil = 0;
	return PRISM_OK;
}
PrismError PRISM_CALL prism_backend_is_speaking(PrismBackend*, bool* speaking) {
	*speaking = GetTickCount64() < g_talksUntil;
	return PRISM_OK;
}

__declspec(dllexport) void __cdecl fake_say_for(unsigned long ms) { g_sayMs = ms; }
// Copies the calls so far, each noted as it was made.
__declspec(dllexport) void __cdecl fake_calls(char* out, size_t size) {
	std::lock_guard lock(g_mutex);
	strncpy_s(out, size, g_calls.c_str(), _TRUNCATE);
}
}
