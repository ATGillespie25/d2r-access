#include "settings_groups.h"

#include "settings_rows.h"
#include "speech_strings.h"
#include "ground_item_service.h"
#include "ground_item_text.h"
#include "ground_items.h"
#include "mod_sounds.h"

// What the mod sounds: the sounds, their volumes and pace, and the loot filter.
namespace D2RAccess::SettingsMenu {
SettingsList::Group SoundsGroup() {
	using T = Strings::Table;
	const auto phrase = [](const char* T::* on, const char* T::* off) {
		return [on, off](bool state) { return std::string(Strings::Current().*(state ? on : off)); };
	};
	using Item = GroundItemService::Switch;
	const auto item = [](Item which) { return [which] { return GroundItemService::Enabled(which); }; };
	const auto setItem = [](Item which) { return [which](bool on) { GroundItemService::SetEnabled(which, on); }; };
	auto strengths = Strengths(); // enemy pan, enemy pitch, item pan
	return {GroupName(SettingsGroup::Sounds), {
		{ModSounds::Enabled, ModSounds::SetEnabled, phrase(&T::modSoundsOn, &T::modSoundsOff), false, "mod-sounds"},
		{item(Item::Sounds), setItem(Item::Sounds), [](bool on) { return std::string(GroundItemText::SoundEnabled(on)); }, true, "item-sounds"},
		ItemSoundSet(),
		std::move(strengths[2]),
		{GroundItems::PotionsLast, GroundItems::SetPotionsLast, phrase(&T::potionsLastOn, &T::potionsLastOff), false, "potions-last"},
		{GroundItemService::ShrineSounds, GroundItemService::SetShrineSounds, phrase(&T::shrineSoundsOn, &T::shrineSoundsOff), false, "shrine-sounds"},
		{item(Item::Quests), setItem(Item::Quests), [](bool on) { return std::string(GroundItemText::QuestSoundEnabled(on)); }, true, "quest-sounds"},
		{item(Item::Exits), setItem(Item::Exits), [](bool on) { return std::string(GroundItemText::ExitSoundEnabled(on)); }, true, "exit-sounds"},
		{item(Item::Stash), setItem(Item::Stash), [](bool on) { return std::string(GroundItemText::StashSoundEnabled(on)); }, true, "stash-sound"},
		{item(Item::Chests), setItem(Item::Chests), [](bool on) { return std::string(GroundItemText::ChestSoundEnabled(on)); }, true, "chest-sounds"},
		{item(Item::Doors), setItem(Item::Doors), [](bool on) { return std::string(GroundItemText::DoorSoundEnabled(on)); }, true, "door-sounds"},
		{GroundItemService::OpenDoorSounds, GroundItemService::SetOpenDoorSounds, phrase(&T::openDoorSoundsOn, &T::openDoorSoundsOff), false, "open-door-sounds"},
		{GroundItemService::DoorwaySounds, GroundItemService::SetDoorwaySounds, phrase(&T::doorwaySoundsOn, &T::doorwaySoundsOff), false, "doorway-sounds"},
		{GroundItemService::PadSounds, GroundItemService::SetPadSounds, phrase(&T::padSoundsOn, &T::padSoundsOff), false, "pad-sounds"},
		{GroundItemService::SecretDrafts, GroundItemService::SetSecretDrafts, phrase(&T::secretDraftsOn, &T::secretDraftsOff), false, "secret-drafts"},
		{GroundItemService::StepClicks, GroundItemService::SetStepClicks, phrase(&T::stepClicksOn, &T::stepClicksOff), false, "step-clicks"},
		StepClickInterval(),
		{GroundItemService::StepBeep, GroundItemService::SetStepBeep, phrase(&T::stepBeepOn, &T::stepBeepOff), false, "step-beep"},
	}};
}

SettingsList::Group VolumesGroup() {
	using T = Strings::Table;
	using F = SoundVolume::Family;
	return {GroupName(SettingsGroup::Volumes), {
		Volume("enemy-volume", &T::enemyVolume, F::Enemies),
		Volume("ordinary-enemy-volume", &T::ordinaryEnemyVolume, F::OrdinaryEnemies),
		Volume("elite-enemy-volume", &T::eliteEnemyVolume, F::EliteEnemies),
		Volume("ranged-enemy-volume", &T::rangedEnemyVolume, F::RangedEnemies),
		Volume("shaman-enemy-volume", &T::shamanEnemyVolume, F::ShamanEnemies),
		Volume("boss-enemy-volume", &T::bossEnemyVolume, F::BossEnemies),
		Volume("item-volume", &T::itemVolume, F::Items),
		Volume("door-volume", &T::doorVolume, F::Doors),
		Volume("doorway-volume", &T::doorwayVolume, F::Doorways),
		Volume("low-life-volume", &T::lowLifeVolume, F::LowLife),
		Volume("charge-chord-volume", &T::chargeChordVolume, F::Charges),
		Volume("step-volume", &T::stepVolume, F::Steps),
	}};
}

// Every pulsing loop's pace in one place, next to the volumes (the user, 2026-10-16).
SettingsList::Group LoopSpeedsGroup() {
	using P = LoopPace::Group;
	return {GroupName(SettingsGroup::LoopSpeeds), {
		LoopSpeed("door-loop-speed", P::Doors),
		LoopSpeed("small-item-loop-speed", P::SmallItems),
		LoopSpeed("container-loop-speed", P::Containers),
		LoopSpeed("shrine-loop-speed", P::Shrines),
		LoopSpeed("quest-loop-speed", P::Quest),
		LoopSpeed("epoch-loop-speed", P::Epoch),
		DropSoundSpeed(),
		CorpseRepeat(),
	}};
}

// Which drop loops the audible loot filter keeps while it is on (LB in play; a tester, 2026-10-14).
SettingsList::Group LootFilterGroup() {
	using T = Strings::Table;
	const auto phrase = [](const char* T::* on, const char* T::* off) {
		return [on, off](bool state) { return std::string(Strings::Current().*(state ? on : off)); };
	};
	namespace Loot = GroundItems::LootFilter;
	return {GroupName(SettingsGroup::LootFilter), {
		{Loot::Active, Loot::SetActive, phrase(&T::lootFilterOn, &T::lootFilterOff), false, "loot-filter"},
		{Loot::Potions, Loot::SetPotions, phrase(&T::lootPotionsOn, &T::lootPotionsOff), false, "loot-potions"},
		{Loot::Gems, Loot::SetGems, phrase(&T::lootGemsOn, &T::lootGemsOff), false, "loot-gems"},
		LootEquipment(),
	}};
}
}
