#pragma once

#include "entity_radar.h"

#include <cstdint>
#include <optional>

// Whether an enemy struck at has died since, when no fight is running to notice it: a spell still in
// the air, poison, the game's own quick cast. Pure; kill_notice.h looks and speaks.
namespace D2RAccess::KillWatch {
inline constexpr uint64_t LookMs = 200;    // Policy: how often it is looked at
inline constexpr uint64_t LongestMs = 10000; // Policy: after the last strike; poison and fire kill late

class Watch {
public:
	void Struck(const EntityRadar::Entity& enemy, uint64_t session, int level, uint64_t now);
	// Another part has said its death, or it is not to be said.
	void Done(uint32_t id) { if (enemy_ && enemy_->id == id) enemy_.reset(); }
	// Whether to look now. False while a fight is running: that one says its own.
	bool Due(uint64_t session, int level, bool fighting, uint64_t now);
	// What the look showed. The enemy when it is dead, once.
	std::optional<EntityRadar::Entity> Seen(bool dead);
	bool Armed() const { return enemy_.has_value(); }
	void Clear() noexcept { enemy_.reset(); }
	const std::optional<EntityRadar::Entity>& Enemy() const { return enemy_; }
private:
	std::optional<EntityRadar::Entity> enemy_;
	uint64_t session_ = 0, struck_ = 0, look_ = 0;
	int level_ = 0;
};
}
