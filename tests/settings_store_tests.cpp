#include "settings_store.h"
#include "test_support.h"

using namespace D2RAccess;

int main() {
	const std::map<std::string, int> values{{"crafting", 0}, {"auto-detail", 1}, {"mana-alerts", 2}};
	Check(SettingsStore::Decode(SettingsStore::Encode(values)) == values, "what is saved reads back the same");
	const auto read = SettingsStore::Decode("crafting=0\r\nbroken\n=1\nwords=x\nvitals=1\npan=4\nminus=-1\nlong=1234\nempty=");
	Check(read.size() == 3 && read.at("crafting") == 0 && read.at("vitals") == 1 && read.at("pan") == 4,
		"Windows line ends read; settings keep their level; lines that are not a value are passed over");
	// A file saved before features went: what it says of them costs the other settings nothing.
	const auto old = SettingsStore::Decode("radar=1\nwall-bump-repeat=3\nguidance-volume=8\nbeacon-sounds=1\n"
		"footsteps=1\nfootstep-volume=3\nexploration-sounds=1\nroom-loop-speed=4\nauto-detail=0\n");
	Check(old.at("auto-detail") == 0 && !old.contains("npc"), "settings that are gone are passed over");
	Check(SettingsStore::Decode("").empty(), "an empty file holds nothing");
	Passed();
	return 0;
}
