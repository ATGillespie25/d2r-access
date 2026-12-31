#pragma once

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

// Announcement logic for the player's life and mana and for equipment that
// breaks. Pure: no game, widget or speech dependency, so the steps, the orb
// parsing and the break detection are all covered by tests.
namespace D2RAccess::Vitals {

// The steps of "every change" of mana, spoken both ways: 25 points from full down to 50, 10 points from
// 40, single points from 5. Crossing one speaks the real percentage, never the step itself.
inline constexpr int Steps[] = {75, 50, 40, 30, 20, 10, 5, 4, 3, 2, 1};

// The falls that are news, highest first (docs/speech-design.md, 10.3, 10.4 and 10.6). A step is armed
// again only once the value is back so many points above it.
inline constexpr int LifeSteps[] = {50, 25, 10}, ManaLowSteps[] = {20}, MercenarySteps[] = {25, 0};
inline constexpr int BossSteps[] = {75, 50, 25, 10, 0}, PartySteps[] = {25};
inline constexpr int RearmPoints = 10, PartyRearmPoints = 25;

// The player's own life falling through a step at or under this is danger: it cuts in on everything.
inline constexpr int DangerPercent = 25;

// The step a percentage sits in, 0 when the resource is empty.
int Step(int percent);

// Whole percent of current out of maximum, floored so a reading never rounds
// up into a safer number; -1 when the maximum is unusable.
int Percent(int current, int maximum);

// How far into its level an experience total is, floored to 0-99, as the
// game's experience bar fills between the two thresholds; -1 when they make no sense.
int ExperiencePercent(uint64_t experience, uint64_t levelStart, uint64_t nextLevel);
// Where a mercenary's level began, from its next-level threshold: the hireling
// panel (0x14F3400) uses ExpPerLvl * L * L * (L + 1), so the next one is
// ExpPerLvl * (L + 1)^2 * (L + 2). 0 when the threshold does not fit that rule.
uint64_t MercenaryLevelStart(int level, uint64_t nextLevel);

// The two numbers an orb's value display shows ("45/120"), digit grouping and
// surrounding text ignored. Nothing when the text carries no such pair.
struct Orb {
	int current = 0, maximum = 0;
};
std::optional<Orb> ParseOrb(std::string_view text);

// Remembers the last step so only real crossings speak.
class Meter {
public:
	// The percentage to announce, or -1 when there is nothing to say. The
	// first reading only takes a baseline: entering a game is not a change.
	int Update(int percent);
	int Previous() const { return previous_; }
	void Reset();

private:
	int step_ = -1; // no baseline taken yet
	int previous_ = -1;
};

// Says a value once as it falls through each of its steps, never as it rises. A value that wavers at a
// step is not news each time: the step waits until the value has been `rearm` points above it.
class FallMeter {
public:
	FallMeter(std::span<const int> steps, int rearm) : steps_(steps), rearm_(rearm) {}
	// The percentage to announce, or -1 when there is nothing to say; the first reading is a baseline.
	int Update(int percent);
	void Reset() { depth_ = -1; }
private:
	std::span<const int> steps_; // highest first
	int rearm_ = 0;
	int depth_ = -1; // how many steps have been fallen through, -1 before the baseline
};

// Whether a reading that `fell` through one of `steps` is still under that step `now`. Without steps, whether it can be read.
bool StillUnder(std::span<const int> steps, int fell, int now);

struct Alert {
	int life = -1, mana = -1;
	bool danger = false; // the player's own life has fallen through DangerPercent or lower
	bool Any() const { return life >= 0 || mana >= 0; }
};

// How much mana is spoken unasked: every step both ways, only a fall through ManaLowSteps, or nothing
// (a tester: casting drowned out life; casting empties it by design).
enum class ManaAlerts { All, Low, Off };
inline constexpr int ManaAlertLevels = 3;

// Produces at most one announcement per HUD sample.
class Alerts {
public:
	Alert Update(int life, int mana, ManaAlerts manaAlerts = ManaAlerts::Low);
	// The answer to a key has said these: only a fall further is news. -1 for what it left out.
	void Told(int life, int mana) { (void)Update(life, mana); }
	void Reset();
private:
	FallMeter life_{LifeSteps, RearmPoints}, manaLow_{ManaLowSteps, RearmPoints};
	Meter mana_;
};

// The party's members, each falling through PartySteps. One no longer in the party is forgotten, and one
// seen for the first time is a silent baseline.
class PartyMeter {
public:
	struct Member { uint32_t id = 0; std::string name; int life = -1; };
	std::vector<Member> Update(const std::vector<Member>& party);
	void Reset() { known_.clear(); }
private:
	std::vector<std::pair<uint32_t, FallMeter>> known_;
};

inline constexpr int MissingConfirmationSamples = 10;
class OrbAvailability {
public:
	// Bit 0 is life; bit 1 is mana. A missing reading must persist across
	// consecutive samples before it is treated as an option needing attention.
	unsigned Update(bool lifeReadable, bool manaReadable);
	void Reset();
private:
	int missing_[2]{};
};

// The character's gait as the game moves it. The run toggle itself is not
// read: a press of the game's toggle says the flip, and only that is spoken.
// The game also walks on its own, out of stamina or pushing into a wall
// (controllerskillsettings forceWalk*), so an observed step only re-syncs the
// toggle silently, and only from free running or walking (a tester heard
// "Walking" and "Running" against walls with no press).
enum class Gait { Walk, Run };
// Samples in a row a new gait must hold before the toggle is taken to be it.
inline constexpr int GaitConfirmSamples = 3;
class GaitTracker {
public:
	// One sample: the gait while walking or running, nothing otherwise; `free`
	// is false while the game may be forcing the walk. Returns the gait the
	// toggle was re-synced to, for the log; the first is a baseline.
	std::optional<Gait> Observe(std::optional<Gait> moving, bool free = true);
	// The game's run toggle was pressed: the flipped gait, nothing before a baseline.
	std::optional<Gait> Toggle();
	void Reset();
private:
	std::optional<Gait> known_, pending_;
	int held_ = 0;
};

// Only running out is news, for the character then walks (docs/speech-design.md, 10.4). It regenerates and is spent again
// in short bursts of running, which stay under the points that arm the step.
inline constexpr int StaminaSteps[] = {0};
inline constexpr int StaminaRearm = RearmPoints;
// Still so by the time it is said, though a little may be back.
constexpr bool SpentStamina(int percent) { return percent >= 0 && percent < StaminaRearm; }

// A stack held in hand (arrows, bolts, throwing weapons) falling through each
// step. An item counts as a stack once it has been seen holding more than one.
inline constexpr int AmmoSteps[] = {20, 5};
class AmmoMeter {
public:
	struct Stack {
		uint32_t id = 0;
		int quantity = 0;
	};
	// The stack to announce, if one fell through a step; a stack first seen is a baseline.
	std::optional<Stack> Update(const std::vector<Stack>& inHand);
	// The stacks among the items in hand.
	std::vector<Stack> Known(const std::vector<Stack>& inHand) const;
	void Reset();
private:
	struct Tracked {
		uint32_t id = 0;
		int depth = 0;
	};
	std::vector<Tracked> tracked_;
};

class MercenaryMeter {
public:
	struct Alert {
		int life = -1, level = -1; // life 0 is its death
	};
	Alert Update(std::optional<uint32_t> id, int percent, int level);
	void Reset();
private:
	std::optional<uint32_t> id_;
	FallMeter life_{MercenarySteps, RearmPoints};
	int level_ = -1;
};

// How worn an item is, by the rule of the game's own warning doll (docs/vitals.md).
enum class Wear { Fine, Low, Broken };

// Equipment durability. An item getting worse while worn is news; indestructible
// items (no maximum) and stacks never wear. Items that stop being worn are
// forgotten, so re-equipping a worn item stays silent.
class Breakage {
public:
	struct Item {
		uint32_t id = 0;
		int durability = 0, maximumDurability = 0, bodyLocation = 0;
		uint32_t classId = 0, quality = 0; // for naming it
		int quantity = 1; // one for an item that does not stack
	};
	struct Warning {
		int bodyLocation = 0;
		Wear wear = Wear::Fine;
		uint32_t classId = 0, quality = 0; // the item's, for naming it
	};
	static Wear WearOf(const Item& item);
	// What the doll shows now: the worn items that are low or broken, the swap set left out.
	static std::vector<Warning> Warnings(const std::vector<Item>& worn);
	// The items that got worse since the previous sweep, in the order they were reported.
	std::vector<Warning> Sweep(const std::vector<Item>& worn);
	void Reset();

private:
	struct Known {
		uint32_t id = 0;
		Wear wear = Wear::Fine;
	};
	std::vector<Known> known_;
};

// Items that start being worn, whichever way they got there. The first sweep
// after a reset is the baseline, so entering a game says nothing, and a weapon
// swap only moves items already worn.
class Equipping {
public:
	std::vector<Breakage::Item> Sweep(const std::vector<Breakage::Item>& worn);
	void Reset();

private:
	std::vector<uint32_t> worn_;
	bool known_ = false;
};

// The heartbeat under a share of life (a tester, 2026-10-15): on once life falls to
// the threshold, off only once it climbs ReleasePoints over it, so a regeneration
// tick at the line does not start it again. Unknown or no life (dead) is off.
class LowLife {
public:
	static constexpr int ReleasePoints = 5;
	// True while the heartbeat should sound; `started` is set on the update that turns it on.
	bool Update(int lifePercent, int threshold, bool* started = nullptr);
	void Reset() { on_ = false; }
private:
	bool on_ = false;
};
// The thresholds the settings list offers, percent of life; it starts at a quarter.
inline constexpr int LowLifeThresholds[] = {5, 10, 15, 20, 25, 30, 35, 40, 45, 50, 60, 70};
inline constexpr int DefaultLowLifeLevel = 4;
static_assert(LowLifeThresholds[DefaultLowLifeLevel] == 25);

}
