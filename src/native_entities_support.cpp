#include "native_entities_support.h"
#include "async_log.h"
#include "core_slots.h"
#include "entity_layout.h"
#include "layout_check.h"
#include "native_memory.h"
#include "native_pets.h"
#include "preset_map_layout.h"
#include <windows.h>
#include <tuple>

namespace D2RAccess::NativeEntities {
namespace {
using namespace EntityLayout;
Support g_support;
}

const Support& Verified() { return g_support; }
void Assume(const Support& support) { g_support = support; }

bool VerifySupport(const D2RL::PluginContext* context) {
	if (context && g_support.base && g_support.base == context->exeBase) return true; // already verified for this image
	g_support = {};
	if (!context || !LayoutCheck::Verify(context, context->exeBase, Checks, "scan", "monsters, objects and exits disabled")) return false;
	g_support.base = context->exeBase;
	g_support.log = context;
	if (MonsterPlate::Tables tables; LayoutCheck::Verify(context, context->exeBase, PlateChecks, "plate", "monster ranks and enchantments not spoken")
		&& NativeMemory::Copy(g_support.base + EnchantmentNames, tables.enchantments.data(), sizeof(tables.enchantments))
		&& NativeMemory::Copy(g_support.base + ChampionKinds, tables.champions.data(), sizeof(tables.champions))) g_support.plate = tables;
	g_support.immunities = LayoutCheck::Verify(context, context->exeBase, ImmunityChecks, "immunities", "monster immunities not spoken");
	AsyncLog::Info(context, "[scan] Verified native monster/object/exit reader.");
	g_support.corpses = LayoutCheck::Verify(context, context->exeBase, CorpseChecks, "corpse", "player corpse target disabled");
	if (g_support.corpses) AsyncLog::Info(context, "[scan] Verified player corpse ownership reader.");
	g_support.players = LayoutCheck::Verify(context, context->exeBase, PlayerChecks, "players", "other players not listed");
	if (g_support.players) AsyncLog::Info(context, "[scan] Verified other player name reader.");
	g_support.roster = g_support.players
		&& LayoutCheck::Verify(context, context->exeBase, RosterChecks, "roster", "distant party members not listed");
	if (g_support.roster) AsyncLog::Info(context, "[scan] Verified party roster reader.");
	g_support.rosterCorpses = g_support.roster
		&& LayoutCheck::Verify(context, context->exeBase, RosterCorpseChecks, "roster-corpses", "distant corpses not placed");
	if (g_support.rosterCorpses) AsyncLog::Info(context, "[scan] Verified roster corpse reader.");
	g_support.sockets = LayoutCheck::Verify(context, context->exeBase, SocketChecks, "sockets", "filled sockets not counted");
	if (g_support.sockets) AsyncLog::Info(context, "[scan] Verified socketed item reader.");
	constexpr const char* NoUnbuilt = "town NPCs in rooms not built yet not listed";
	g_support.unbuilt = LayoutCheck::Verify(context, context->exeBase, PresetMapLayout::Checks, "town-npcs", NoUnbuilt)
		&& LayoutCheck::Verify(context, context->exeBase, PresetMapLayout::PendingChecks, "town-npcs", NoUnbuilt);
	if (g_support.unbuilt) AsyncLog::Info(context, "[scan] Verified unbuilt-room preset reader.");
	g_support.npcAlerts = LayoutCheck::Verify(context, context->exeBase, NpcAlertChecks, "npc-alerts", "the NPC exclamation mark not read");
	if (g_support.npcAlerts) AsyncLog::Info(context, "[scan] Verified NPC exclamation mark reader.");
	(void)NativePets::Initialize(context);
	g_support.usableCorpses = LayoutCheck::Verify(context, context->exeBase, UsableCorpseChecks, "corpses", "a Necromancer's corpses not counted");
	if (g_support.usableCorpses) AsyncLog::Info(context, "[scan] Verified usable corpse reader.");
	g_support.portalOwners = LayoutCheck::Verify(context, context->exeBase, PortalOwnerChecks, "portals", "town portals not said with their owner");
	const HMODULE core = GetModuleHandleW(CoreSlots::ModuleName);
	g_support.widePortalLevel = core && GetProcAddress(core, WidePortalLevelExport);
	AsyncLog::InfoF(context, "[scan] Portal owners %s; portal level high byte %s.", g_support.portalOwners ? "verified" : "off",
		g_support.widePortalLevel ? "from the loader" : "absent");
	return true;
}
}
