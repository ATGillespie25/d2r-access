#pragma once

#include "vitals.h"

#include <cstdint>
#include <string>
#include <vector>

// A boss's life said as it falls through each step (Vitals::BossSteps), the real percentage, then its
// death. Pure; docs/boss-life.md.
namespace D2RAccess::BossLife {
struct Reading {
	uint32_t id = 0;
	std::string name;
	int percent = -1; // the game's own health plate fill; 0 once dead
};
struct Alert {
	std::string name;
	int percent = -1; // 0 is its death
	uint32_t id = 0;
};

// A boss's death is seen by the fight, the walk to it and the watch for a late kill too, within a look of theirs
// (a fifth of a second). They say it with what comes next, so it is left to them for a moment, and said here when
// none did: a friend's kill.
class Deaths {
public:
	static constexpr uint64_t HoldMs = 500; // Policy: two looks and a slow update
	// What of `alerts` is to be said now, and the deaths held until now. `told`: whether another part has said it.
	template <class Told> std::vector<Alert> Take(const std::vector<Alert>& alerts, Told told, uint64_t now) {
		std::vector<Alert> say;
		for (const auto& alert : alerts) if (alert.percent == 0) held_.push_back({alert, now}); else say.push_back(alert);
		std::erase_if(held_, [&](const Held& death) {
			if (told(death.alert.id)) return true;
			if (now - death.since < HoldMs) return false;
			say.push_back(death.alert);
			return true;
		});
		return say;
	}
	void Reset() { held_.clear(); }
private:
	struct Held { Alert alert; uint64_t since = 0; };
	std::vector<Held> held_;
};

class Tracker {
public:
	// `readings` covers every boss to follow now; one missing from it is forgotten,
	// and one seen for the first time only takes a silent baseline.
	std::vector<Alert> Update(const std::vector<Reading>& readings);
	// The bosses being followed, last percentage included, so a caller can look
	// for one that has just died and dropped out of the living units.
	std::vector<Reading> Followed() const;
	void Reset() { followed_.clear(); }
	// "Andariel, 48 percent"; `deadFormat` takes the name of one that has died.
	static std::string Say(const Alert& alert, const char* lifeFormat, const char* deadFormat);
private:
	struct Boss { uint32_t id = 0; std::string name; int percent = -1; Vitals::FallMeter meter{Vitals::BossSteps, Vitals::RearmPoints}; };
	std::vector<Boss> followed_;
};
}
