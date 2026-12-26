#include "boss_life.h"
#include "test_support.h"

#include <algorithm>

using namespace D2RAccess::BossLife;
namespace {
std::vector<Reading> Andariel(int percent) { return {{7, "Andariel", percent}}; }

void Steps() {
	Tracker tracker;
	Check(tracker.Update(Andariel(100)).empty(), "the first sight of a boss is only a baseline");
	Check(tracker.Update(Andariel(80)).empty(), "chip damage above the first step stays silent");
	auto alerts = tracker.Update(Andariel(74));
	Check(alerts.size() == 1 && alerts[0].name == "Andariel" && alerts[0].percent == 74, "crossing a step speaks the real percentage");
	Check(tracker.Update(Andariel(60)).empty(), "within a step nothing more is said");
	Check(tracker.Update(Andariel(49)).size() == 1 && tracker.Update(Andariel(39)).empty() && tracker.Update(Andariel(24)).size() == 1,
		"below half the steps are a quarter and a tenth");
	Check(tracker.Update(Andariel(48)).empty(), "a boss that heals is silent");
	alerts = tracker.Update(Andariel(0));
	Check(alerts.size() == 1 && alerts[0].percent == 0, "death is said, whatever steps it fell through at once");
	Check(tracker.Update(Andariel(0)).empty(), "and only once");
	Check(Tracker::Say({"Andariel", 48, 7}, "%s, %d percent", "Dead, %s") == "Andariel, 48 percent", "a boss, then its life");
	Check(Tracker::Say({"Andariel", 0, 7}, "%s, %d percent", "Dead, %s") == "Dead, Andariel", "a death is no percentage");
}

void Several() {
	Tracker tracker;
	(void)tracker.Update({{1, "Rakanishu", 100}, {2, "Bishibosh", 100}});
	const auto alerts = tracker.Update({{1, "Rakanishu", 70}, {2, "Bishibosh", 45}});
	Check(alerts.size() == 2 && alerts[0].name == "Rakanishu" && alerts[1].name == "Bishibosh",
		"two bosses are followed apart");
	(void)tracker.Update({{2, "Bishibosh", 45}});
	Check(tracker.Followed().size() == 1 && tracker.Followed()[0].id == 2, "a boss missing from the readings is forgotten");
	Check(tracker.Update({{1, "Rakanishu", 40}}).empty(), "a forgotten boss seen again starts a fresh baseline");
	Check(tracker.Followed()[0].percent == 40, "the last percentage is kept with the name");
	Check(tracker.Update({{1, "Rakanishu", -1}}).empty() && tracker.Followed().size() == 1,
		"an unreadable life keeps the baseline without speaking");
	tracker.Reset();
	Check(tracker.Followed().empty(), "a reset forgets every boss");
}

void WhoSaysADeath() {
	std::vector<uint32_t> told;
	const auto isTold = [&](uint32_t id) { return std::find(told.begin(), told.end(), id) != told.end(); };
	const std::vector<Alert> dead{{"Andariel", 0, 7}}, none;
	{
		// The fight tells it at its next look.
		Deaths deaths;
		Check(deaths.Take(dead, isTold, 1000).empty(), "a death is left to the fight for a moment");
		told = {7};
		for (uint64_t now = 1200; now < 5000; now += 200) Check(deaths.Take(none, isTold, now).empty(), "which said it: it is not said again");
		Check(Deaths{}.Take(dead, isTold, 6000).empty(), "nor when the fight was the first to see it");
	}
	{
		// A friend's kill: nobody else tells it.
		told.clear();
		Deaths deaths;
		Check(deaths.Take(dead, isTold, 1000).empty() && deaths.Take(none, isTold, 1200).empty(), "nobody has yet");
		const auto said = deaths.Take(none, isTold, 1000 + Deaths::HoldMs);
		Check(said.size() == 1 && said[0].id == 7 && said[0].percent == 0, "nobody did: it is said here");
		Check(deaths.Take(none, isTold, 9000).empty(), "once");
	}
	{
		Deaths deaths;
		const auto said = deaths.Take({{"Rakanishu", 0, 1}, {"Bishibosh", 45, 2}}, isTold, 1000);
		Check(said.size() == 1 && said[0].id == 2, "a step of another is not held with it");
		deaths.Reset();
		Check(deaths.Take(none, isTold, 9000).empty(), "another level or game forgets it");
	}
}
}

int main() {
	Steps(); Several(); WhoSaysADeath();
	Passed();
}
