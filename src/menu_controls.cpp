#include "menu_controls.h"

#include "async_log.h"
#include "class_choice.h"
#include "menu_answer.h"
#include "menu_mouse.h"
#include "native_class_choice.h"
#include "native_pointer.h"
#include "native_value_controls.h"
#include "place_speech.h"
#include "play_scene.h"
#include "screen_reader.h"
#include "speech_strings.h"

#include <optional>
#include <string>

#include <windows.h>

namespace D2RAccess::MenuControls {
namespace {
using MenuModel::Entry;
using MenuModel::EntryOf;
using MenuModel::Name;
using MenuModel::OnScreen;
using MenuModel::PointerRect;

// By then the game has stepped a value on the arrow key itself, if it does. Nothing tells that it won't, and a click too
// soon would be a second step.
constexpr int OwnStepUpdates = 2;
constexpr uint64_t OwnStepMs = 120;

// A step of a value that is under way. The game itself steps a slider the pointer
// is over as the arrow key goes down, before the key comes here (MEASURED), so
// `before` is the value last seen, and the arrow of the control is clicked only
// when the key has not changed it. docs/keyboard-play.md
struct Adjusting {
	uintptr_t widget = 0;
	int before = 0;
	bool up = false, clicked = false;
	Patience own{OwnStepUpdates, OwnStepMs};
	Patience patience{MenuAnswer::Lookout::Updates, MenuAnswer::Lookout::LookMs}; // for a click that changes nothing
};
Adjusting g_adjusting;
struct SeenValue { uintptr_t widget = 0; int value = 0; };
SeenValue g_seenValue; // the control the cursor is on, as the last tick left it
// A class that was clicked, until it is seen to be chosen or the wait is over.
struct Choosing { uintptr_t widget = 0; uint64_t since = 0; };
Choosing g_choosing;
}

bool Adjust(const D2RL::PluginContext* context, uint64_t now, const Entry& entry, bool up) {
	if (NativeValueControls::Of(entry.widget) == NativeValueControls::Kind::None) {
		if (NativeValueControls::Available() || entry.kind != UiText::Kind::ValueControl) return false;
		ScreenReader::Speak(Strings::Current().unavailable, true);
		return true;
	}
	if (g_adjusting.widget) return true; // one step at a time
	const auto value = NativeValueControls::Value(entry.widget);
	if (!value) {
		AsyncLog::WarnF(context, "[cursor] value of %s (%s) could not be read", entry.name.c_str(), entry.type.c_str());
		ScreenReader::Speak(Strings::Current().unavailable, true);
		return true;
	}
	const int before = g_seenValue.widget == entry.widget ? g_seenValue.value : *value;
	g_adjusting = {entry.widget, before, up};
	g_adjusting.own.Begin(now);
	PlaceSpeech::Shared().Step({0, entry.widget});
	return true;
}

void Adjusted(const D2RL::PluginContext* context, uint64_t now, const MenuCursor::Place& at) {
	auto& step = g_adjusting;
	if (!step.widget) {
		const auto seen = NativeValueControls::Value(at.widget);
		g_seenValue = seen ? SeenValue{at.widget, *seen} : SeenValue{};
		return;
	}
	if (MenuMouse::Busy() || (!step.clicked && !step.own.Over(now))) return;
	const auto* entry = EntryOf(step.widget);
	const auto value = entry ? NativeValueControls::Value(step.widget) : std::nullopt;
	if (!value) { step = {}; return; }
	if (step.clicked && *value == step.before && !step.patience.Over(now)) return;
	if (*value == step.before && !step.clicked) {
		const uintptr_t arrow = NativeValueControls::Arrow(step.widget, step.up);
		const auto rect = arrow ? NativePointer::RectAt(arrow, NativeUi::FocusSelection(arrow)) : std::nullopt;
		if (rect && OnScreen(*rect)) {
			AsyncLog::InfoF(context, "[cursor] value of %s: the key left it at %d; click on its arrow %s", entry->name.c_str(), *value,
				step.up ? "up" : "down");
			const auto back = PointerRect(*entry, at, false);
			MenuMouse::ClickAt(*rect, MenuMouse::Button::Left, back.value_or(NativeUi::Rect{}));
			step.clicked = true;
			step.patience.Begin(now);
			return;
		}
		AsyncLog::WarnF(context, "[cursor] value of %s: its arrow %s", entry->name.c_str(), arrow ? "has no rectangle" : "is not there");
	}
	const auto shown = NativeValueControls::Shown(step.widget);
	AsyncLog::InfoF(context, "[cursor] value of %s: %d -> %d %s, shown \"%s\"", entry->name.c_str(), step.before, *value,
		*value == step.before ? "unchanged" : step.clicked ? "by a click on its arrow" : "by the game on the key", shown.c_str());
	// A reader that heard the game say the value changed has said it already.
	const PlaceSpeech::Place control{0, step.widget};
	if (auto& book = PlaceSpeech::Shared(); !shown.empty() && book.Owed(control) && book.Value(PlaceSpeech::By::Cursor, control, shown))
		ScreenReader::Speak(shown, true);
	g_seenValue = {step.widget, *value};
	step = {};
}

// A class that was clicked is said once the game has taken the click. Its description was said as the cursor came to it.
void Chosen(const D2RL::PluginContext* context, uint64_t now, const MenuCursor::Place& at) {
	auto& choice = g_choosing;
	if (!choice.widget) return;
	const auto* entry = EntryOf(choice.widget);
	if (!entry) { choice = {}; return; } // the screen was left
	const auto state = NativeClassChoice::Of(choice.widget);
	const auto outcome = ClassChoice::Of(NativeClassChoice::Taken(state), at.widget == choice.widget, now - choice.since);
	if (outcome.word == ClassChoice::Word::Wait) return;
	const std::string words = Name(*entry, {});
	if (outcome.word == ClassChoice::Word::Chosen) {
		AsyncLog::InfoF(context, "[cursor] class %s chosen after %llu ms; said \"%s\"", entry->name.c_str(),
			static_cast<unsigned long long>(now - choice.since), words.c_str());
		ScreenReader::Speak(words, outcome.interrupt);
	} else {
		AsyncLog::WarnF(context, "[cursor] class %s was clicked and is not chosen: its state is %d", entry->name.c_str(), static_cast<int>(state));
		ScreenReader::Speak(Play::Format(Strings::Current().outcomeRefused, words.c_str()), outcome.interrupt);
	}
	choice = {};
}

void Choose(uintptr_t widget, uint64_t now) { g_choosing = {widget, now}; }

void Forget() {
	g_adjusting = {};
	g_choosing = {};
}
bool Owes() { return g_choosing.widget && GetTickCount64() < g_choosing.since + ClassChoice::LostMs; }
}
