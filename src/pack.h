#pragma once

#include "combat_target.h"
#include "current_target.h"
#include "entity_model.h"
#include "collision_world.h"
#include "list_pass.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

// A pack: enemies that stand together. Who belongs, which of them is the boss, which is aimed at, where a skill that
// lands on ground goes, and the order B goes through them. Pure; pack_service.h holds the one pack and speaks.
// docs/current-target.md#packs
namespace D2RAccess::Pack {
using CombatTarget::Candidate;
using CollisionWorld::Position;
using EntityModel::Entity;

// Subtiles. A GUESS each, never measured.
inline constexpr double LinkDistance = 8;  // two this near with a clear line stand together: a group is spawned closer than this
inline constexpr double BlastDistance = 6; // what one spell or one stand of the character reaches round an enemy
inline constexpr double CameOver = 3;      // one left out at the press has left its place when this far from it: a pack that stands still stays another
inline constexpr double NearerBy = 3;      // Ctrl+B turns to another only when it is this much nearer, or the aim runs to and fro

// Boss: the aim is the boss, else the middle of the crowd. Nearest: the nearest member, and it stays the nearest.
enum class Frame : uint8_t { Boss, Nearest };

// Whom B goes for, the higher the sooner; 0 for an ordinary monster. A rule about another kind of enemy goes here
// (docs/devlog/2026-12-31-packs.md).
int BossRank(const Entity& enemy);
// Whether a monster is grouped at all: what Tab lists, less what can be neither reached nor seen and an immobile one that
// doesn't shoot. A boss always.
bool Counts(const Candidate& monster);

// The packs among `ranked`, which is nearest first, each as places in it, nearest first: those of two or more by their
// nearest member, then the lone ones.
std::vector<std::vector<size_t>> Groups(const CollisionWorld::World& world, std::span<const Candidate> ranked);

struct Members {
	std::vector<CurrentTarget::Tracked> list;
	struct Other { uint32_t id = 0; Position at{}; };
	std::vector<Other> apart; // in sight when the pack was chosen and not of it, and where: these join only once they have come over
	const CurrentTarget::Tracked* Find(uint32_t id) const;
	bool Lives(uint32_t id) const; // a member not dead or lost
	size_t Living() const;
};
Members Start(std::span<const Candidate> ranked, const std::vector<size_t>& group, uint64_t now);
// Those come into sight since, or come over from where they stood apart, standing with a living member on screen. The ids that joined.
std::vector<uint32_t> Join(Members& pack, const CollisionWorld::World& world, std::span<const Candidate> ranked, uint64_t now);
// The living members among `ranked`, which is nearest first.
std::vector<Candidate> OnScreenLiving(const Members& pack, std::span<const Candidate> ranked);

// The one with the most others within BlastDistance, then the least total distance, then the lowest id. `among` is not empty.
size_t Middle(std::span<const Candidate> among);
// The pack's boss: the living member of the highest rank, ties to the nearest the middle of the living, then the lowest id.
std::optional<uint32_t> Boss(const Members& pack);

// The aim among `among`, the living members on screen, nearest first; nothing when none is there.
// `current`: the aim so far, 0 for none. `promoted`: a boss of a higher rank has joined. `mayChange`: no order is under
// way and the character is free, which only Nearest asks about.
std::optional<uint32_t> Aim(Frame frame, std::span<const Candidate> among, uint32_t current, const CombatTarget::Reach& reach,
	bool promoted, bool mayChange);

// Where a skill that lands on ground is cast to cover the most of them, the aimed one with it. `among` as for Aim;
// `aim` is a place in it. With no such spot, the aimed monster's own place.
Position Spot(const CollisionWorld::World& world, std::span<const Candidate> among, size_t aim, double range);

// Which pack each press says, as the jump keys go through their things (jump.h): on to the next not heard, back to the
// one heard before. A pack is the same when it shares a member. `packs`: their living ids, nearest first.
class Pass {
public:
	std::optional<size_t> Step(uint64_t session, int level, std::optional<Position> at, const std::vector<std::vector<uint32_t>>& packs, int delta);
	// This one has been said by another key: the pass goes on from it.
	void Begin(uint64_t session, int level, std::optional<Position> at, const std::vector<uint32_t>& pack);
	void Clear() noexcept { heard_.clear(); }
private:
	std::vector<std::vector<uint32_t>> heard_;
	size_t at_ = 0;
	ListPass::Spot spot_;
};
}
