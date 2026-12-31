#include "weapon_swap_service.h"
#include "async_log.h"
#include "equipment_census.h"
#include "native_weapon_set.h"
#include "mod_config.h"
#include "news.h"
#include "speech_strings.h"
#include "weapon_swap.h"
#include <windows.h>
#include <atomic>
#include <cstdio>
#include <string>
#include <vector>

namespace D2RAccess::WeaponSwapService {
namespace {
constexpr uint64_t SampleMs = 100; // policy: how often the hands are looked at. The set in use is, in each update: a swap answers a button press
std::atomic<bool> g_enabled = true;
std::atomic<bool> g_setNumber = true;
bool g_supported = false;
uint64_t g_nextSample = 0;
WeaponSwap::Tracker g_tracker;

}

bool Register(const D2RL::PluginContext* context) {
	if (!context) return false;
	g_supported = NativeWeaponSet::Initialize(context);
	g_enabled = ModConfig::ReadEnabled(context, "[weapon_swap]").value_or(true);
	return g_supported;
}

void Tick(const D2RL::PluginContext* context) {
	if (!g_supported || !g_enabled) return;
	const uint64_t now = GetTickCount64();
	const auto second = NativeWeaponSet::SecondSet();
	if (now < g_nextSample && !g_tracker.Changed(second) && !g_tracker.Waits(now)) return;
	g_nextSample = now + SampleMs;
	std::vector<Vitals::Breakage::Item> worn;
	switch (EquipmentCensus::Read(context, worn)) {
	case EquipmentCensus::Result::Unavailable: return;
	// Out of a game the set is stale; the next game starts a new baseline.
	case EquipmentCensus::Result::NoPlayer: g_tracker.Reset(); return;
	case EquipmentCensus::Result::Read: break;
	}
	WeaponSwap::Hands hands, other;
	const Vitals::Breakage::Item* inHand[2] = {};
	for (const auto& item : worn) {
		if (item.bodyLocation == WeaponSwap::RightHand) { hands.right = item.id; inHand[0] = &item; }
		else if (item.bodyLocation == WeaponSwap::LeftHand) { hands.left = item.id; inHand[1] = &item; }
		else if (item.bodyLocation == WeaponSwap::OtherRightHand) other.right = item.id;
		else if (item.bodyLocation == WeaponSwap::OtherLeftHand) other.left = item.id;
	}
	const auto set = g_tracker.Update(now, second, hands, other);
	if (!set) return;
	std::vector<std::string> weapons;
	for (const auto* item : inHand) {
		if (!item) continue;
		auto name = EquipmentCensus::Name(*item);
		// A stack in hand (arrows, throwing weapons) says how many it holds.
		if (item->quantity > 1 && !name.empty()) {
			char counted[200]{};
			std::snprintf(counted, sizeof(counted), Strings::Current().ammoLeft, name.c_str(), item->quantity);
			name = counted;
		}
		weapons.push_back(std::move(name));
	}
	AsyncLog::InfoF(context, "[weapon-swap] set=%d right=%u left=%u", *set, hands.right, hands.left);
	// What came of the button, by now a moment ago: another key may have been answered since.
	News::Note(News::Kind::Outcome, WeaponSwap::Phrase(weapons, g_setNumber ? std::optional(*set) : std::nullopt));
}

// For the keyboard's settings list (settings_list.h): the switch as it stands,
// and its change.
bool Enabled() { return g_enabled; }
void SetEnabled(bool enabled) { g_enabled = enabled; }
bool SetNumber() { return g_setNumber; }
void SetSetNumber(bool enabled) { g_setNumber = enabled; }

void Unregister() {
	g_supported = false;
	g_tracker.Reset();
	g_nextSample = 0;
}
bool Owes() { return g_tracker.Waits(GetTickCount64()); }
}
