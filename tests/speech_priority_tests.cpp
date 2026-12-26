#include "speech_priority.h"
#include "screen_reader.h"
#include "test_support.h"

#include <string>
#include <vector>

using namespace D2RAccess::SpeechPriority;

namespace {
std::string text;
D2RAccess::ScreenReader::News told;
}
namespace D2RAccess::ScreenReader {
void Tell(std::string_view words, const News& news) { text = words; told = news; }
}

int main() {
	// Each level, for news the mod would and would not cut in with.
	for (const bool urgent : {false, true}) {
		const auto queued = For(Level::Queued, urgent);
		Check(!queued.interrupt && queued.holdMs == 0, "waiting its turn never cuts in");
		const auto mod = For(Level::WhenUrgent, urgent);
		Check(mod.interrupt == urgent && mod.holdMs == 0, "the mod's own choice cuts in only when it is urgent");
		const auto cuts = For(Level::CutsIn, urgent);
		Check(cuts.interrupt && cuts.holdMs == 0, "cutting in always cuts in, and can itself be cut off");
		const auto holds = For(Level::Holds, urgent);
		Check(holds.interrupt && holds.holdMs == HoldMs, "holding cuts in and keeps what follows waiting");
	}

	// The defaults keep what each kind did before the list, but for status endings.
	Check(Defaults[static_cast<size_t>(Kind::StatusBegins)] == Level::Holds, "a status effect's beginning still holds");
	Check(Defaults[static_cast<size_t>(Kind::StatusEnds)] == Level::CutsIn, "its end now cuts in (a tester, 2026-10-19)");
	for (const auto kind : {Kind::LifeAlerts, Kind::BossLife, Kind::EnemyNames, Kind::GameNotices, Kind::QuestAlerts,
			Kind::Places, Kind::NearbyItems})
		Check(Defaults[static_cast<size_t>(kind)] == Level::WhenUrgent, "every other kind keeps the mod's own choice");
	Check(Defaults[static_cast<size_t>(Kind::Tutorial)] == Level::Holds, "the tutorial cuts in and is not cut off (the user, 2026-11-02)");

	// What reaches the screen reader: all of it news, of its kind.
	Say(Kind::GameNotices, "Friend was slain");
	Check(text == "Friend was slain" && told.kind == "game message" && !told.interrupt && told.about.empty(), "a game message waits, and nothing replaces it");
	Say(Kind::EnemyNames, "Fallen");
	Check(told.about == std::vector<uint32_t>{0}, "a newer enemy name replaces one that waits");
	Say(Kind::StatusBegins, "Poisoned", true);
	Check(told.interrupt && !told.danger && told.holdMs == HoldMs, "a held kind cuts in and holds, and is no danger");
	Say(Kind::LifeAlerts, "Mana 5 percent", true, {OwnMana});
	Check(told.interrupt && !told.danger, "urgent mana cuts in but breaks no hold");
	Danger("Life 10 percent", {OwnLife});
	Check(told.kind == "life" && told.interrupt && told.danger && told.about == std::vector<uint32_t>{OwnLife}, "the player's own life breaks any");
	Set(Kind::LifeAlerts, Level::Queued);
	Danger("Life 10 percent", {OwnLife});
	Check(!told.interrupt && !told.danger, "unless the player has life alerts wait their turn");
	SayWhole(Kind::Tutorial, "Welcome", true);
	Check(told.interrupt && told.first && told.holdMs == HoldMs, "the tutorial comes first and is said whole");
	Set(Kind::Tutorial, Level::Queued);
	SayWhole(Kind::Tutorial, std::string(100, 'a'), true);
	Check(!told.interrupt && !told.first && told.holdMs == SpokenMs(std::string(100, 'a')), "waiting its turn, it is still said whole");
	Passed();
	return 0;
}
