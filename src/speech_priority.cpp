#include "speech_priority.h"

#include "screen_reader.h"

#include <atomic>
#include <utility>

namespace D2RAccess::SpeechPriority {
namespace {
struct Levels {
	std::array<std::atomic<Level>, KindCount> at;
	Levels() { for (size_t i = 0; i < KindCount; ++i) at[i] = Defaults[i]; }
};
Levels g_levels;
}

Level Get(Kind kind) { return g_levels.at[static_cast<size_t>(kind)].load(); }

void Set(Kind kind, Level level) {
	if (level >= Level::Queued && level < Level::Count) g_levels.at[static_cast<size_t>(kind)] = level;
}

void Say(Kind kind, std::string_view text, bool urgent, std::vector<uint32_t> about) {
	if (about.empty() && NewestOnly(kind)) about = {0};
	ScreenReader::Tell(text, {.kind = Names[static_cast<size_t>(kind)], .about = std::move(about), .interrupt = CutsIn(Get(kind), urgent)});
}

void Danger(std::string_view text, std::vector<uint32_t> about) {
	ScreenReader::Tell(text, {.kind = Names[static_cast<size_t>(Kind::LifeAlerts)], .about = std::move(about), .danger = CutsIn(Get(Kind::LifeAlerts), true)});
}

}
