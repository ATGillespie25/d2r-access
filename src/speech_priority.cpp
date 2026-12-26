#include "speech_priority.h"

#include "screen_reader.h"

#include <algorithm>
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
	const auto delivery = For(Get(kind), urgent);
	if (about.empty() && NewestOnly(kind)) about = {0};
	ScreenReader::Tell(text, {.kind = Names[static_cast<size_t>(kind)], .about = std::move(about),
		.interrupt = delivery.interrupt, .holdMs = delivery.holdMs});
}

void Danger(std::string_view text, std::vector<uint32_t> about) {
	const auto delivery = For(Get(Kind::LifeAlerts), true);
	ScreenReader::Tell(text, {.kind = Names[static_cast<size_t>(Kind::LifeAlerts)], .about = std::move(about),
		.interrupt = delivery.interrupt, .danger = delivery.interrupt, .holdMs = delivery.holdMs});
}

void SayWhole(Kind kind, std::string_view text, bool first) {
	const bool interrupt = Get(kind) != Level::Queued;
	ScreenReader::Tell(text, {.kind = Names[static_cast<size_t>(kind)], .interrupt = interrupt, .first = first && interrupt,
		.holdMs = std::max(HoldMs, SpokenMs(text))});
}

}
