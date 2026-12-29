#pragma once

#include "entity_cues.h"
#include "entity_model.h"
#include "melee_rule.h"

#include <cstdint>
#include <optional>
#include <vector>

// How far the player's attacks reach, from the bound skills and the weapon in
// hand, and the moment a visible enemy comes within it. Pure; the rules and the
// game columns they read are in docs/attack-reach.md.
namespace D2RAccess::AttackReach {
enum class Style { Melee, Ranged };
enum class Mode { Auto, Melee, Ranged };
// skills.txt Range, as the compiled skill row stores it.
enum class SkillRange : uint8_t { None = 0, HandToHand = 1, Ranged = 2, Both = 3, Blank = 0xFF };
struct Skill {
	SkillRange range = SkillRange::Blank;
	bool damage = false; // the row carries its own damage: EType, EMin or MinDam
};
struct Loadout {
	std::vector<Skill> skills; // every bound skill, both bars
	bool missileWeapon = false; // a bow or crossbow in the active hands
	int rangeAdder = 0; // weapons.txt rangeadder of the melee weapon in hand
	bool handsRead = false; // the two above were read, and are not just the defaults
};
struct Settings {
	Mode mode = Mode::Auto;
	// Sound-design defaults, not game constants, for how far a monster the HUD
	// plate names may stand; the contact ping uses the game's own rule below.
	double meleeReach = 3;
	double rangedReach = EntityModel::Settings{}.range;
};

Style Classify(const Loadout& loadout);
Style Resolve(Mode mode, const Loadout& loadout);
double Reach(Style style, const Loadout& loadout, const Settings& settings);

inline constexpr uint32_t WarlockClass = 7;
inline constexpr int WarlockMeleeBonus = 2;
// The player's melee range as 0x34A620 counts it: the weapon's rangeadder, two more for a Warlock. For InMeleeRange (melee_rule.h).
int MeleeRange(const Loadout& loadout, std::optional<uint32_t> playerClass);

struct Contact {
	int meleeRange = 0;
	int release = 2; // sound design: an enemy must back off this much further before it counts as gone
};

struct Target {
	uint32_t id = 0;
	EntityCues::Bearing bearing;
	int distance = 0; // UnitDistance
};
// The nearest living enemy in sight the player could strike in melee now, `extra` widening the range.
std::optional<Target> Nearest(const CollisionWorld::World& world, const std::vector<EntityModel::Entity>& entities,
	const Contact& contact, int extra = 0);

// The first enemy to come within melee range while none was; nothing again until every enemy is out of it.
class Tracker {
public:
	std::optional<Target> Update(const CollisionWorld::World& world, const std::vector<EntityModel::Entity>& entities,
		const Contact& contact);
	void Reset() { inReach_ = false; }
private:
	bool inReach_ = false;
};
}
