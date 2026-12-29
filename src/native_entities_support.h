#pragma once
#include "monster_plate.h"
#include <D2RLPlugin/api.h>
#include <cstdint>
#include <optional>

// Which parts of the entity reader may read: what the fingerprints of the game's code vouched for at the start.
// Written by Initialize alone; the parts only ask. The checks themselves: entity_layout.h.
namespace D2RAccess::NativeEntities {
struct Support {
	uintptr_t base = 0; // the game's image; zero until the reader as a whole is verified
	const D2RL::PluginContext* log = nullptr;
	// The game's enchantment names and champion kinds, once PlateChecks has passed.
	std::optional<MonsterPlate::Tables> plate;
	bool immunities = false; // ImmunityChecks passed: the reader may call UNIT_GetStat
	bool corpses = false;
	bool rosterCorpses = false;
	bool players = false;
	bool roster = false;
	bool sockets = false;
	bool unbuilt = false; // PresetMapLayout checks passed: presets of rooms not built yet are read
	bool npcAlerts = false; // NpcAlertChecks passed: the "!" over town NPCs is read
	bool usableCorpses = false; // UsableCorpseChecks passed: a Necromancer's corpses are counted
	bool portalOwners = false; // PortalOwnerChecks passed: a town portal says whose it is
	bool widePortalLevel = false; // the loader keeps a portal level's high byte at ObjPortalLevelHigh
};
const Support& Verified();
// Without a context everything is off. True when the reader may read at all.
bool VerifySupport(const D2RL::PluginContext* context);
// For the reader's own test, whose synthetic image no fingerprint fits.
void Assume(const Support& support);
}
