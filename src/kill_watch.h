#pragma once

#include "entity_model.h"

#include <array>
#include <cstdint>
#include <optional>

// Whether an enemy struck at has died since, when no fight is running to notice it: a spell still in
// the air, poison, the game's own quick cast. And whose end was told, by whatever part, so that no
// other tells it again. Pure; kill_notice.h looks and speaks.
namespace D2RAccess::KillWatch {
inline constexpr uint64_t LookMs = 200; // GUESS: how often it is looked at

class Watch {
public:
	// `missesBeforeGone`: looks in a row that show it neither alive nor dead, as for the current target.
	explicit Watch(int missesBeforeGone) : missesBeforeGone_(missesBeforeGone) {}
	void Struck(const EntityModel::Entity& enemy, uint64_t session, int level, uint64_t now);
	// What became of it has been said, here or by another part.
	void Done(uint32_t id);
	// Seen alive: a shaman raises its dead, and the next death is another.
	void Alive(uint32_t id);
	bool Told(uint32_t id) const;
	// A death about to be said: whether to say it. It counts as told from here on. `asked`: a key asks about it,
	// and is answered, told before or not.
	bool Claim(uint32_t id, bool asked);
	// Whether to look now. False while a fight is running: that one says its own.
	bool Due(uint64_t session, int level, bool fighting, uint64_t now);
	enum class Look { Alive, Dead, Absent };
	// What a look showed; one that could not be made is not reported. The enemy when it is dead, once. It is watched for as
	// long as it lives and is not gone, however late poison or fire kill it.
	std::optional<EntityModel::Entity> Seen(Look look);
	bool Armed() const { return enemy_.has_value(); }
	void Clear() noexcept { enemy_.reset(); told_ = {}; next_ = 0; }
	const std::optional<EntityModel::Entity>& Enemy() const { return enemy_; }
private:
	std::optional<EntityModel::Entity> enemy_;
	uint64_t session_ = 0, look_ = 0;
	int level_ = 0, misses_ = 0, missesBeforeGone_;
	std::array<uint32_t, 8> told_{}; // more than end within a moment, one player striking; the oldest makes room
	size_t next_ = 0;
};
}
