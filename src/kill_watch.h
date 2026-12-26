#pragma once

#include "entity_radar.h"

#include <array>
#include <cstdint>
#include <optional>

// Whether an enemy struck at has died since, when no fight is running to notice it: a spell still in
// the air, poison, the game's own quick cast. And whose end was told a moment ago, by whatever part, so that no
// other tells it again. Pure; kill_notice.h looks and speaks.
namespace D2RAccess::KillWatch {
inline constexpr uint64_t LookMs = 200;    // Policy: how often it is looked at
inline constexpr uint64_t LongestMs = 10000; // Policy: after the last strike; poison and fire kill late

class Watch {
public:
	void Struck(const EntityRadar::Entity& enemy, uint64_t session, int level, uint64_t now);
	// What became of it has been said, here or by another part.
	void Done(uint32_t id, uint64_t now);
	// Whether that was within LongestMs. One struck again since is alive: a shaman raises its dead.
	bool Told(uint32_t id, uint64_t now) const;
	// Whether to look now. False while a fight is running: that one says its own.
	bool Due(uint64_t session, int level, bool fighting, uint64_t now);
	// What the look showed. The enemy when it is dead, once.
	std::optional<EntityRadar::Entity> Seen(bool dead);
	bool Armed() const { return enemy_.has_value(); }
	void Clear() noexcept { enemy_.reset(); told_ = {}; }
	const std::optional<EntityRadar::Entity>& Enemy() const { return enemy_; }
private:
	std::optional<EntityRadar::Entity> enemy_;
	uint64_t session_ = 0, struck_ = 0, look_ = 0;
	int level_ = 0;
	struct Ended { uint32_t id = 0; uint64_t at = 0; };
	std::array<Ended, 8> told_{}; // more than end within a moment, one player striking; the oldest makes room
};
}
