#pragma once

#include "entity_model.h"

#include <array>
#include <cstdint>
#include <optional>

// Whether an enemy struck at has died since, when no fight is running to notice it: a spell still in
// the air, poison, the game's own quick cast. And whose end was told a moment ago, by whatever part, so that no
// other tells it again. Pure; kill_notice.h looks and speaks.
namespace D2RAccess::KillWatch {
inline constexpr uint64_t LookMs = 200;    // GUESS: how often it is looked at
inline constexpr uint64_t LongestMs = 10000; // GUESS: after the last strike; poison and fire kill late
inline constexpr uint64_t DeathLifeMs = 3000; // docs/speech-design.md, 2.4: a death is worth nothing later
inline constexpr uint64_t AskedAgainMs = 1000; // a key this soon after a death was told is not a new question about it

class Watch {
public:
	void Struck(const EntityModel::Entity& enemy, uint64_t session, int level, uint64_t now);
	// What became of it has been said, here or by another part.
	void Done(uint32_t id, uint64_t now);
	// Whether that was within LongestMs. One struck again since is alive: a shaman raises its dead.
	bool Told(uint32_t id, uint64_t now) const { return ToldWithin(id, now, LongestMs); }
	// A death about to be said: whether to say it. It counts as told from here on. `asked`: a key asks about it.
	bool Claim(uint32_t id, bool asked, uint64_t now);
	// Whether to look now. False while a fight is running: that one says its own.
	bool Due(uint64_t session, int level, bool fighting, uint64_t now);
	// What the look showed. The enemy when it is dead, once.
	std::optional<EntityModel::Entity> Seen(bool dead);
	bool Armed() const { return enemy_.has_value(); }
	void Clear() noexcept { enemy_.reset(); told_ = {}; }
	const std::optional<EntityModel::Entity>& Enemy() const { return enemy_; }
private:
	bool ToldWithin(uint32_t id, uint64_t now, uint64_t ms) const;
	std::optional<EntityModel::Entity> enemy_;
	uint64_t session_ = 0, struck_ = 0, look_ = 0;
	int level_ = 0;
	struct Ended { uint32_t id = 0; uint64_t at = 0; };
	std::array<Ended, 8> told_{}; // more than end within a moment, one player striking; the oldest makes room
};
}
