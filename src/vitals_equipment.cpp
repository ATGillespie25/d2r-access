#include "vitals_parts.h"
#include "vitals_service.h"
#include "async_log.h"
#include "equipment_census.h"
#include "news.h"
#include "speech_strings.h"
#include "vitals_text.h"
#include "weapon_swap.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

namespace D2RAccess::VitalsService {
namespace Equipment {
namespace {
using VitalsText::Append;
bool g_ammoAlerts = true, g_durabilityAlerts = true;
Vitals::Breakage g_breakage;
Vitals::AmmoMeter g_ammo;
// The last census of what the character is wearing. See LogWorn.
std::string g_worn;

// The stacks among the weapons in hand, with the items they came from.
std::vector<std::pair<Vitals::AmmoMeter::Stack, const Vitals::Breakage::Item*>> InHand(
	const std::vector<Vitals::Breakage::Item>& worn) {
	std::vector<std::pair<Vitals::AmmoMeter::Stack, const Vitals::Breakage::Item*>> hands;
	for (const auto& item : worn)
		if (item.bodyLocation == WeaponSwap::RightHand || item.bodyLocation == WeaponSwap::LeftHand)
			hands.push_back({{item.id, item.quantity}, &item});
	return hands;
}

std::string AmmoPhrase(const Vitals::Breakage::Item& item, int quantity) {
	char phrase[200]{};
	std::snprintf(phrase, sizeof(phrase), Strings::Current().ammoLeft, EquipmentCensus::Name(item).c_str(), quantity);
	return phrase;
}

std::string WearPhrase(const Vitals::Breakage::Warning& warning) {
	const auto& strings = Strings::Current();
	const auto& labels = strings.equipmentSlots;
	const int location = warning.bodyLocation;
	const char* slot = location > 0 && static_cast<size_t>(location) < labels.size() ? labels[location] : strings.equipment;
	// By its name, as ammunition is; by where it is worn only when that can't be read.
	const std::string name = EquipmentCensus::Name({.classId = warning.classId, .quality = warning.quality});
	char phrase[200]{};
	std::snprintf(phrase, sizeof(phrase), warning.wear == Vitals::Wear::Broken ? strings.equipmentBroken : strings.equipmentLow,
		name.empty() ? slot : name.c_str());
	return phrase;
}

// What the character is wearing, logged only when it changes.
//
// The mod cannot write a save: character_saves.cpp opens a .d2s GENERIC_READ
// and reads its 315-byte header, native_memory.h has no write primitive at
// all, and every inventory call here is a read -- createItem, editItem,
// destroyItem and executeLocalPlayerMove appear nowhere in this plugin. None
// of that is a record, though. When the user's equipment went missing between
// two loads there was nothing in the log to say when, because nothing had
// ever logged what was worn. One line per change fixes that: the next time
// anything changes, the log has the second it happened and everything the mod
// was doing around it.
void LogWorn(const D2RL::PluginContext* context, const std::vector<Vitals::Breakage::Item>& worn) {
	std::vector<std::pair<int, uint32_t>> slots;
	slots.reserve(worn.size());
	for (const auto& item : worn) slots.emplace_back(item.bodyLocation, item.id);
	std::sort(slots.begin(), slots.end());
	std::string census;
	for (const auto& [location, id] : slots) {
		char entry[32]{};
		std::snprintf(entry, sizeof(entry), "%d:%u ", location, id);
		census += entry;
	}
	if (census == g_worn) return;
	g_worn = census;
	AsyncLog::InfoF(context, "[equip] worn %zu -- %s", slots.size(),
		census.empty() ? "NOTHING EQUIPPED" : census.c_str());
}

// A stack found low, by what is left of it now: nothing once it is filled up or put away.
std::string LowStack(const D2RL::PluginContext* context, uint32_t id) {
	std::vector<Vitals::Breakage::Item> worn;
	if (EquipmentCensus::Read(context, worn) != EquipmentCensus::Result::Read) return {};
	for (const auto& [stack, item] : InHand(worn))
		if (stack.id == id && stack.quantity <= Vitals::AmmoSteps[0]) return AmmoPhrase(*item, stack.quantity);
	return {};
}

// An item found worn, if the doll warns of it the same way now.
std::string StillWorn(const D2RL::PluginContext* context, const Vitals::Breakage::Warning& found) {
	std::vector<Vitals::Breakage::Item> worn;
	if (EquipmentCensus::Read(context, worn) != EquipmentCensus::Result::Read) return {};
	for (const auto& warning : Vitals::Breakage::Warnings(worn))
		if (warning.bodyLocation == found.bodyLocation && warning.wear == found.wear) return WearPhrase(warning);
	return {};
}
}

// The stacks in hand right now, "Arrows: 120 left", for the on-demand report.
std::string AmmoReport(const D2RL::PluginContext* context) {
	std::vector<Vitals::Breakage::Item> worn;
	if (EquipmentCensus::Read(context, worn) != EquipmentCensus::Result::Read) return {};
	const auto hands = InHand(worn);
	std::vector<Vitals::AmmoMeter::Stack> stacks;
	for (const auto& [stack, item] : hands) stacks.push_back(stack);
	std::string text;
	for (const auto& stack : g_ammo.Known(stacks))
		for (const auto& [held, item] : hands)
			if (held.id == stack.id) Append(text, AmmoPhrase(*item, stack.quantity));
	return text;
}

// The worn items the game's doll warns of right now, for the on-demand report.
std::string DurabilityReport(const D2RL::PluginContext* context) {
	std::vector<Vitals::Breakage::Item> worn;
	if (EquipmentCensus::Read(context, worn) != EquipmentCensus::Result::Read) return {};
	std::string text;
	for (const auto& warning : Vitals::Breakage::Warnings(worn)) Append(text, WearPhrase(warning));
	return text;
}

void Sweep(const D2RL::PluginContext* context) {
	std::vector<Vitals::Breakage::Item> worn;
	switch (EquipmentCensus::Read(context, worn)) {
	case EquipmentCensus::Result::Unavailable: return;
	case EquipmentCensus::Result::NoPlayer: g_breakage.Reset(); g_worn.clear(); return;
	case EquipmentCensus::Result::Read: break;
	}
	LogWorn(context, worn);
	const auto hands = InHand(worn);
	std::vector<Vitals::AmmoMeter::Stack> stacks;
	for (const auto& [stack, item] : hands) stacks.push_back(stack);
	if (const auto low = g_ammo.Update(stacks); low && g_ammoAlerts)
		for (const auto& [held, item] : hands)
			if (held.id == low->id) {
				AsyncLog::InfoF(context, "[vitals] stack in hand low: id=%u quantity=%d", low->id, low->quantity);
				News::Note({.kind = News::Kind::Ammunition, .words = [context, id = low->id] { return LowStack(context, id); }, .about = low->id});
			}
	for (const auto& warning : g_breakage.Sweep(worn)) {
		AsyncLog::InfoF(context, "[vitals] worn item %s at body location %d",
			warning.wear == Vitals::Wear::Broken ? "broken" : "low", warning.bodyLocation);
		if (g_durabilityAlerts) News::Note({.kind = warning.wear == Vitals::Wear::Broken ? News::Kind::Broken : News::Kind::Worn,
			.words = [context, warning] { return StillWorn(context, warning); }, .about = static_cast<uint32_t>(warning.bodyLocation)});
	}
}

void Reset() {
	g_breakage.Reset();
	g_ammo.Reset();
	g_worn.clear();
}
}

bool AmmoAlerts() { return Equipment::g_ammoAlerts; }
void SetAmmoAlerts(bool enabled) { Equipment::g_ammoAlerts = enabled; }
bool DurabilityAlerts() { return Equipment::g_durabilityAlerts; }
void SetDurabilityAlerts(bool enabled) { Equipment::g_durabilityAlerts = enabled; }
}
