#include "menu_cursor_words.h"

#include "async_log.h"
#include "cursor_voice.h"
#include "focus_tracker.h"
#include "game_session.h"
#include "game_text_reader.h"
#include "gold_moved.h"
#include "hire_news_service.h"
#include "inventory_arrival_service.h"
#include "menu_cursor_service.h"
#include "menu_model.h"
#include "menu_mouse.h"
#include "menu_parts.h"
#include "place_here.h"
#include "place_words.h"
#include "quest_pane.h"
#include "question_reader.h"
#include "screen_reader.h"

#include <windows.h>

#include <string>
#include <string_view>

namespace D2RAccess::MenuCursorWords {
using MenuCursorService::At;
using MenuCursorService::Engaged;
using MenuModel::EntryOf;

namespace {
std::string Words() { const auto* entry = EntryOf(At().widget); return entry ? PlaceWords::Again(*entry, At()) : std::string{}; }
}

PlaceSpeech::Place Here() { return PlaceSpeech::PlaceOf({0, At().widget}); }

void Repeat(const D2RL::PluginContext* context) {
	if (MenuParts::Holds() && Engaged() && At().widget) {
		// The quest is being opened: the answer is on its way, and before it the pane is another's.
		if (QuestPane::Shared().Owes() && CursorVoice::Expects()) return;
		const std::string words = Words();
		CursorVoice::Settled();
		PlaceSpeech::Shared().Again(Here());
		CursorVoice::Say(Here(), words);
		return;
	}
	const std::string& said = CursorVoice::Said();
	AsyncLog::InfoF(context, "[cursor] say again: %s", said.empty() ? "asked of the readers" : "the cursor's own words");
	if (Engaged() && At().widget) PlaceSpeech::Shared().Again(Here());
	if (!said.empty()) { ScreenReader::Speak(said, true); return; }
	GameTextReader::RequestRepeat();
	// Before a game that reader does not run: the focus reader says the control again.
	if (!GameSession::Now().ready) FocusTracker::Reannounce();
	// A reader with nothing to say again leaves the place to be named here.
	if (Engaged() && EntryOf(At().widget)) CursorVoice::Expect();
}
}

namespace D2RAccess::MenuCursorService {
using MenuCursorWords::Here;
using MenuCursorWords::Repeat;
using MenuCursorWords::Words;
using MenuModel::EntryOf;

void SayAgain(const D2RL::PluginContext* context) {
	// Where you are, with the place in the list.
	if (const std::string at = Engaged() ? MenuParts::Where(At()) : std::string{}; !at.empty()) {
		std::string words = Words() + ", " + at;
		// Over a question the buttons alone do not say what they answer, so it comes first.
		if (std::string asked = QuestionReader::Text(MenuModel::Dialog()); !asked.empty()) {
			const bool ended = std::string_view(".?!").find(asked.back()) != std::string_view::npos;
			words = asked + (ended ? " " : ". ") + words;
		}
		AsyncLog::InfoF(context, "[cursor] where: \"%s\"", words.c_str());
		CursorVoice::Settled();
		ScreenReader::Speak(words, true);
		return;
	}
	Repeat(context);
}

void NameAgain() {
	if (!Engaged() || !EntryOf(At().widget)) return;
	CursorVoice::SetSaid({});
	PlaceSpeech::Shared().Again(Here());
	CursorVoice::Expect();
}

void NameIfSilent(const D2RL::PluginContext* context) {
	const uint64_t now = GetTickCount64();
	// The answer to a key on an item comes before the name of what the cursor is on.
	if (InventoryArrivalService::Owes() || GoldMoved::Owes() || HireNews::Holds()) CursorVoice::Hold();
	QuestPane::Shared().Update(MenuMouse::Busy());
	CursorVoice::Tick(context, now, Here(), [] {
		const auto* entry = EntryOf(At().widget);
		if (!entry) return std::string{};
		const std::string line = MenuParts::Line(At()); // a part's own words, which waited for an outcome
		return line.empty() ? PlaceWords::Called(*entry, At()) : line;
	});
	if (const std::string rest = Engaged() ? MenuParts::Follow(At(), now) : std::string{}; !rest.empty()) {
		AsyncLog::InfoF(context, "[cursor] the rest of the question: \"%s\"", rest.c_str());
		ScreenReader::Speak(rest, false);
	}
}
}
