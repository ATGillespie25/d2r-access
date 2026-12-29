#include "tutorial_start.h"
#include "tutorial_words.h"

#include "async_log.h"
#include "native_entities.h"
#include "native_status.h"
#include "play_screen.h"
#include "screen_reader.h"
#include "speech_priority.h"
#include "tutorial_records.h"

#include <windows.h>

#include <algorithm>
#include <vector>

namespace D2RAccess::TutorialService {
namespace {
using Play::Lifecycle;
using SpeechPriority::MsPerCharacter;
using Tutorial::Step;
using TutorialOffer::Reply;
// The question silences the reader, so it waits for the arrival to be said to its end ("Entering The Rogue
// Encampment", cut off 1.5 s in, 2026-12-27). Of a reader that can't tell, this long after it was given.
constexpr uint64_t UntoldMs = 3000;

Character g_character;
bool g_decided = false;
// The question before a fresh character's tutorial: waiting for its moment, open, or answered "not
// now" or "never" and closing; meanwhile the world's sounds and news wait, as the tutorial's do.
enum class Stage { None, Waiting, Open, Closing };
Stage g_ask = Stage::None;
uint64_t g_askDue = 0;
std::string g_closing; // the words that close it, said AnsweredMs after the answer
SpeechPriority::Pause g_pause; // the question waits for a pause in speech
}

const Character& Who() { return g_character; }
void ForgetCharacter() { g_character = {}; }

std::optional<Step> Decide(const D2RL::PluginContext* context, const Lifecycle& state) {
	if (g_decided) return std::nullopt;
	std::vector<CorpseMemory::Owner> roster;
	if (!NativeEntities::ReadRosterCorpses(state.player, roster)) return std::nullopt;
	const auto self = std::find_if(roster.begin(), roster.end(), [&](const auto& owner) { return owner.id == state.player; });
	if (self == roster.end() || self->name.empty()) return std::nullopt;
	if (std::any_of(roster.begin(), roster.end(), [&](const auto& owner) { return owner.id != state.player; })) {
		g_decided = true;
		AsyncLog::Info(context, "[tutorial] other players in the game: not offered.");
		return std::nullopt;
	}
	g_character.name = self->name;
	g_character.key = TutorialRecords::Key(g_character.name);
	if (const auto dropped = TutorialRecords::DropEarlier(g_character.name, g_character.key))
		AsyncLog::InfoF(context, "[tutorial] %zu record(s) of an earlier %s dropped", dropped, g_character.name.c_str());
	if (const auto step = TutorialRecords::Step(g_character.key)) {
		g_decided = true;
		return *step < static_cast<int>(Step::Finished) ? std::optional(static_cast<Step>(*step)) : std::nullopt;
	}
	const auto experience = NativeStatus::PlayerExperience();
	if (!experience) return std::nullopt;
	g_decided = true;
	if (experience->level != 1) return std::nullopt;
	g_ask = Stage::Waiting;
	g_askDue = GetTickCount64() + ArrivalMs;
	return std::nullopt;
}

void DecideAgain() { g_decided = false; }

Reply Question(const D2RL::PluginContext* context, uint64_t now) {
	switch (g_ask) {
	case Stage::None: return Reply::None;
	case Stage::Waiting:
		if (now < g_askDue || !PlayScreen::InPlay() || !g_pause.Due(now, ScreenReader::LastSpoken(), nullptr,
			ScreenReader::Speaking().value_or(now - ScreenReader::LastSpoken() < UntoldMs))) return Reply::None;
		g_pause.heldSince = 0;
		TutorialOffer::Open(Render(Texts().offer));
		g_ask = Stage::Open;
		AsyncLog::InfoF(context, "[tutorial] the question asked for %s", g_character.name.c_str());
		return Reply::None;
	case Stage::Open: {
		const auto reply = TutorialOffer::TakeAnswer();
		if (reply == Reply::None) return reply;
		if (reply == Reply::Yes) {
			g_ask = Stage::None;
			return reply;
		}
		g_closing = Render(reply == Reply::Never ? Texts().offerNever : Texts().offerLater);
		g_ask = Stage::Closing;
		g_askDue = now + AnsweredMs;
		return reply;
	}
	case Stage::Closing:
		if (g_closing.empty()) {
			if (Said(now, g_askDue)) g_ask = Stage::None;
			return Reply::None;
		}
		if (now < g_askDue) return Reply::None;
		SpeechPriority::SayWhole(SpeechPriority::Kind::Tutorial, g_closing, true);
		g_askDue = now + g_closing.size() * MsPerCharacter;
		g_closing.clear();
		return Reply::None;
	}
	return Reply::None;
}

bool Asking() { return g_ask != Stage::None; }
void DropQuestion() {
	g_ask = Stage::None;
	g_closing.clear();
	g_pause.heldSince = 0;
	TutorialOffer::Close();
}
}
