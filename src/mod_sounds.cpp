#include "mod_sounds.h"
#include "entity_cue_audio.h"
#include "item_audio.h"

#include <atomic>

namespace D2RAccess::ModSounds {
namespace { std::atomic<bool> enabled{true}; }

// Each audio engine asks before it queues a sound.
bool Enabled() { return enabled.load(std::memory_order_relaxed); }
void SetEnabled(bool on) {
	if (enabled.exchange(on, std::memory_order_relaxed) == on || on) return;
	EntityCueAudio::Silence();
	ItemAudio::Silence();
	ItemAudio::SilenceExploration();
}
}
