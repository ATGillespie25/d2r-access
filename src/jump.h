#pragma once

#include "current_target.h"
#include "entity_radar.h"
#include "map_survey.h"
#include "quest_seals.h"
#include "speech_strings.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

// The jump keys: each names the things of one kind, nearest first, and a press soon after goes on to
// the next one not heard yet. Pure logic; jump_service.h gathers the things, chooses and speaks.
// docs/speech-design.md#101-jumps-scan-and-read-target
namespace D2RAccess::Jump {
using EntityRadar::Entity;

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

// Policy, from the design: a pass left alone this long is over, and the next press starts at the nearest.
inline constexpr uint64_t PassMs = 10'000;

// Start: every one was heard, and it begins again at the nearest. End: back past the first, to the farthest.
enum class Edge { None, Start, End };
struct Pick { size_t index = 0; Edge edge = Edge::None; };

// What was heard since the jump began, in that order. The things move, die and come, so each press
// is answered from a new list: on goes to the nearest not heard, back to the one heard before, and
// what is no longer there is passed over.
class Pass {
public:
	// `things` nearest first; nothing when it is empty. `held` is the current target: one another key
	// just chose counts as heard, so the jump goes on from it.
	std::optional<Pick> Step(Kind kind, uint64_t session, int level, const std::vector<const Entity*>& things,
		const CurrentTarget::Tracked* held, int delta, uint64_t now);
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
	uint64_t session_ = 0, pressedMs_ = 0;
	int level_ = 0;
};

// Unexplored places in the order to go to them: the rooms walked to by `roomsAway`, room ids with the
// fewest rooms between first (ExploreGoal::Ranked), then `pastPads`, those only teleport pads lead to,
// then those by way of a neighbouring level. Any other room has no way to it and is left out, unless
// `roomsAway` is absent because the player's room is not known. `leaveOut`: rooms explored or given up on.
std::vector<MapSurvey::Landmark> InOrderToExplore(std::vector<MapSurvey::Landmark> listed, const std::optional<std::vector<uint64_t>>& roomsAway,
	const std::vector<uint64_t>& pastPads, const std::vector<uint64_t>& leaveOut);
}
