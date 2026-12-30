// The Ctrl+S list as it stands at the first start: its groups, the saved key of every row in order,
// how many values it has and its default. A change here changes what a player finds and what
// settings.txt means, so it is made on purpose or not at all. Links the plugin's own objects.
#include "menu_parts.h"
#include "settings_groups.h"
#include "settings_persist.h"
#include "settings_store.h"

#include <filesystem>

#include <cstdio>
#include <string>

namespace {
// group name, then "key values default" per row; a switch has 2 values.
constexpr const char* Expected = R"(
[Sounds]
mod-sounds 2 1
item-sounds 2 1
item-sound-set 3 2
item-pan-half-25 17 4
potions-last 2 1
shrine-sounds 2 1
quest-sounds 2 1
exit-sounds 2 1
stash-sound 2 1
chest-sounds 2 1
door-sounds 2 1
open-door-sounds 2 0
doorway-sounds 2 1
pad-sounds 2 1
secret-drafts 2 1
step-clicks 2 0
step-click-interval 3 1
step-beep 2 0
[Volumes]
enemy-volume 9 4
ordinary-enemy-volume 9 4
elite-enemy-volume 9 4
ranged-enemy-volume 9 4
shaman-enemy-volume 9 4
boss-enemy-volume 9 4
item-volume 9 4
door-volume 9 4
doorway-volume 9 4
low-life-volume 9 4
charge-chord-volume 9 4
step-volume 9 4
[Loop speeds]
door-loop-speed 11 2
small-item-loop-speed 11 2
container-loop-speed 11 2
shrine-loop-speed 11 2
quest-loop-speed 11 2
epoch-loop-speed 11 2
drop-sound-speed 11 2
corpse-interval 8 3
[Enemies and NPCs]
entity-cues 2 1
entity-cues-enemies 2 1
enemy-growls 2 1
after-kill-nearest 2 1
keep-distance 2 0
enemy-class-sounds 2 1
enemy-pan-25 17 4
enemy-pitch-25 17 4
entity-cues-ranged 2 1
attack-reach 2 1
crosshair 2 1
boss-life 2 1
entity-cues-npcs 2 0
npc-announcer 2 0
npc-alerts 2 1
corpse-cue 2 1
own-corpse-cue 2 1
[Navigation]
direction-style 3 2
distance-steps 2 0
distance-yards 2 1
run 2 1
walk-unseen 2 0
retreat-direction 2 1
wall-slide 2 0
narrow-slide 2 1
full-assistance 2 1
rooms 2 0
passage-map-sides 2 1
places 2 0
descriptions 2 1
description-hint 2 0
discoveries 2 1
reach-filter 2 0
pad-leads 2 1
pad-steps 2 1
town-npcs-everywhere 2 1
quest-bosses 2 1
quest-bosses-everywhere 2 0
unexplored-spread 2 1
unexplored-everywhere 2 1
doorways-listed 2 1
remember-items 2 1
counted-monsters 2 1
[Items and menus]
drop-speech 4 1
gold-speech 2 1
item-speech 2 0
silver-items 2 1
auto-detail 2 0
control-tooltips 2 1
hand-speech 2 1
compare-aloud 2 0
item-cells 2 1
compare-hint 2 1
inventory-edge 2 1
stash-notice 2 1
stat-points-focus 2 1
zero-points 2 1
skill-grid 2 1
skill-bar 2 1
screen-hints 2 1
game-text 2 1
voiced-dialogue 2 0
menu-arrow-repeat 2 1
menu-arrow-guard 2 0
menu-arrow-return 2 0
menu-tab-list 2 1
menu-order 2 1
menu-wrap 2 1
skill-spend-ask 2 1
[Alerts]
vitals 2 1
mana-alerts 3 1
experience-report 2 1
level-news 2 1
life-experience 2 0
status-alerts 2 1
status-end-alerts 2 0
buff-end-alert 4 1
low-life-sound 2 1
low-life-below 12 4
minion-report 2 0
mercenary-report 2 0
party-first 2 1
party-life-alerts 2 1
skill-report 2 1
charge-alerts 2 1
charge-chord 3 1
movement-alerts 2 1
ammo-alerts 2 1
durability-alerts 2 1
quest-alerts 2 1
mercenary-bark 2 1
trade-alerts 2 1
weapon-swap-alerts 2 1
skill-hotkeys 2 1
quick-cast-names 2 0
audio-description 2 1
tutorial 2 1
tutorial-sound-wait 2 0
weapon-set-number 2 1
main-menu-news 2 0
[Speech priority]
priority-status-begins 4 0
priority-status-ends 4 0
priority-life-alerts 4 1
priority-boss-life 4 0
priority-enemy-names 4 0
priority-game-messages 4 0
priority-quest-updates 4 0
priority-places 4 1
priority-ground-items 4 0
priority-tutorial 4 0
priority-arrivals 4 2
priority-durability 4 0
[Controller]
pad-back-to-mod 2 1
pad-typing 2 1
pad-typing-qwerty 2 1
pad-approach 2 0
[Settings list]
settings-list-restart 2 0
[Loot filter]
loot-filter 2 0
loot-potions 2 1
loot-gems 2 1
loot-equipment 5 0
)";

// A file saved when the settings list had an end setting of its own keeps what it said.
bool CarriedOver() {
	const auto file = std::filesystem::temp_directory_path() / "d2r-access-settings-menu-tests.txt";
	if (!D2RAccess::SettingsStore::Save(file, D2RAccess::SettingsStore::Encode({{"settings-list-stops", 1}}))) return false;
	D2RAccess::SettingsPersist::SetFile(file);
	// The first tick reads the file, and the next ones put it back and then look for changes.
	for (uint64_t now = 0; now <= 20000; now += 1000) D2RAccess::SettingsPersist::Tick(nullptr, now);
	std::filesystem::remove(file);
	if (!D2RAccess::MenuParts::Wrap()) return true;
	std::printf("settings-list-stops was not carried over to menu-wrap\n");
	return false;
}
}

int main() {
	std::string actual = "\n";
	for (const auto& group : D2RAccess::SettingsMenu::SettingGroups()) {
		actual += "[" + group.name + "]\n";
		for (const auto& entry : group.entries)
			actual += std::string(entry.key ? entry.key : "-") + " " + std::to_string(entry.levels ? entry.levels : 2) + " "
				+ std::to_string(entry.Value()) + "\n";
		if (!group.groups.empty()) actual += "(has sub groups)\n";
	}
	if (actual != Expected) {
		std::printf("the settings list changed; it now reads:%s", actual.c_str());
		return 1;
	}
	return CarriedOver() ? 0 : 1;
}
