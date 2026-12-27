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

	// The contract's table (docs/speech-design.md, 2.5): only three kinds ever cut in as they come.
	for (const auto kind : {Kind::StatusBegins, Kind::StatusEnds, Kind::BossLife, Kind::EnemyNames, Kind::GameNotices, Kind::QuestAlerts,
			Kind::NearbyItems, Kind::Tutorial, Kind::Durability})
		Check(Defaults[static_cast<size_t>(kind)] == Level::Queued, "news waits its turn");
	Check(Defaults[static_cast<size_t>(Kind::LifeAlerts)] == Level::WhenUrgent, "life running out cuts in");
	Check(Defaults[static_cast<size_t>(Kind::Places)] == Level::WhenUrgent, "a place asked for cuts in");
	Check(Defaults[static_cast<size_t>(Kind::Arrivals)] == Level::CutsIn, "an arrival answers a key");

	// What reaches the screen reader: all of it news, of its kind.
	Say(Kind::GameNotices, "Friend was slain");
	Check(text == "Friend was slain" && told.kind == "game message" && !told.interrupt && told.about.empty(), "a game message waits, and nothing replaces it");
	Say(Kind::EnemyNames, "Fallen");
	Check(told.about == std::vector<uint32_t>{0}, "a newer enemy name replaces one that waits");
	Set(Kind::StatusBegins, Level::Holds);
	Say(Kind::StatusBegins, "Poisoned", true);
	Check(told.interrupt && !told.danger && told.holdMs == HoldMs, "a held kind cuts in and holds, and is no danger");
	Say(Kind::LifeAlerts, "Mana 18", false, {OwnMana});
	Check(!told.interrupt && !told.danger, "low mana waits its turn");
	Danger("Life 10", {OwnLife});
	Check(told.kind == "life" && told.interrupt && told.danger && told.about == std::vector<uint32_t>{OwnLife}, "the player's own life breaks any");
	Set(Kind::LifeAlerts, Level::Queued);
	Danger("Life 10", {OwnLife});
	Check(!told.interrupt && !told.danger, "unless the player has life alerts wait their turn");
	{
		Pause pause{1500, 10000};
		Check(!pause.Due(1000, 500) && pause.Due(2000, 500), "a message waits for a pause in speech");
		Check(!pause.Due(2500, 500, nullptr, true) && !pause.Due(4000, 500, nullptr, true), "what cuts speech off waits for its end, however long ago it was given");
		Check(pause.Due(4100, 500, nullptr, false), "and goes once the reader is silent");
		uint64_t waited = 0;
		Check(!pause.Due(5000, 500, &waited, true) && pause.Due(15000, 500, &waited, true) && waited == 10000, "a reader that never stops holds it no longer than patience");
	}

	Set(Kind::Tutorial, Level::Holds);
	SayWhole(Kind::Tutorial, "Welcome", true);
	Check(told.interrupt && told.first && told.holdMs == HoldMs, "the tutorial comes first and is said whole");
	Set(Kind::Tutorial, Level::Queued);
	SayWhole(Kind::Tutorial, std::string(100, 'a'), true);
	Check(!told.interrupt && !told.first && told.holdMs == SpokenMs(std::string(100, 'a')), "waiting its turn, it is still said whole");
	Passed();
	return 0;
}
