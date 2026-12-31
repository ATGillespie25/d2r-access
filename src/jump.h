#pragma once

#include "current_target.h"
#include "entity_model.h"
#include "list_pass.h"
#include "map_survey.h"
#include "quest_seals.h"
#include "speech_strings.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

// The jump keys: each names the things of one kind, nearest first, and each further press goes on to
// the next one not heard yet. Pure logic; jump_service.h gathers the things, chooses and speaks.
// docs/speech-design.md#101-jumps-scan-and-read-target
namespace D2RAccess::Jump {
using EntityModel::Entity;

enum class Kind : uint8_t { Enemy, Unexplored, Loot, Object, Exit, Player, Townsfolk };
inline constexpr size_t KindCount = 7;
// Whether a jump of this kind offers a thing the level's survey lists.
bool Offers(Kind kind, const Entity& entity);
// Puts the open seals among the things listed, each said to be open ahead of its name, in place of
// what the list still had of it from when it was shut.
void ListOpened(std::vector<Entity>& things, const std::vector<QuestSeals::Opened>& seals, const Strings::Table& strings);

// Puts what the player left where they died ahead of every other object, however far: their own corpse, then the place
// or the way to it. The place is left out where the corpse itself lies on it. `listed` nearest first; the rest keeps its order.
void OwnDeathFirst(std::vector<MapSurvey::Landmark>& listed);

// What was heard since the jump began, in that order. The things move, die and come, so each press
// is answered from a new list: on goes to the nearest not heard, back to the one heard before, and
// what is no longer there is passed over. A pass is over, and on goes to the nearest again, when the player has gone a
// screen since the last press (list_pass.h), asks for another kind, or what was said last is dead, taken or gone.
class Pass {
public:
	// Which of `things` to say, nearest first; nothing when it is empty. Past either end it goes round to the other. `held` is the current target: it
	// counts as heard, whichever key chose it, so the jump goes on from it. `at`: where the player is, if known.
	std::optional<size_t> Step(Kind kind, uint64_t session, int level, std::optional<CollisionWorld::Position> at, const std::vector<const Entity*>& things,
		const CurrentTarget::Tracked* held, int delta);
	void Clear() noexcept { heard_.clear(); }
private:
	struct Heard {
		Entity entity;
		std::vector<uint32_t> beside; // its look-alikes, read along with it: none of them is it come back
	};
	static Heard Hear(const std::vector<const Entity*>& things, size_t index);
	static std::optional<size_t> Find(const Heard& heard, const std::vector<const Entity*>& things);
	std::vector<Heard> heard_;
	size_t at_ = 0; // which of them was said last
	Kind kind_ = Kind::Enemy;
	ListPass::Spot spot_;
};

// Unexplored places in the order to go to them: the rooms walked to by `roomsAway`, room ids with the
// fewest rooms between first (ExploreGoal::Ranked), then `pastPads`, those only teleport pads lead to,
// then those by way of a neighbouring level. Any other room has no way to it and is left out, unless
// `roomsAway` is absent because the player's room is not known. `leaveOut`: rooms explored or given up on.
std::vector<MapSurvey::Landmark> InOrderToExplore(std::vector<MapSurvey::Landmark> listed, const std::optional<std::vector<uint64_t>>& roomsAway,
	const std::vector<uint64_t>& pastPads, const std::vector<uint64_t>& leaveOut);
}
