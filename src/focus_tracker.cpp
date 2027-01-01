#include "focus_tracker.h"

#include "async_log.h"
#include "auto_detail.h"
#include "character_rows.h"
#include "control_hints.h"
#include "control_phrase.h"
#include "control_state.h"
#include "cursor_first.h"
#include "cursor_voice.h"
#include "dropdown_popup.h"
#include "focus_indicator.h"
#include "front_part.h"
#include "front_end_hints.h"
#include "frontend_native_fallback.h"
#include "generated/panel_widgets.h"
#include "gold_part.h"
#include "input_direction.h"
#include "interaction_reader.h"
#include "inventory_place.h"
#include "localization.h"
#include "menu_cursor_service.h"
#include "menu_keys.h"
#include "menu_parts.h"
#include "multiplayer_window.h"
#include "native_focus.h"
#include "native_memory.h"
#include "native_pointer.h"
#include "native_ui.h"
#include "native_value_controls.h"
#include "native_widgets.h"
#include "panel_readers.h"
#include "panel_state.h"
#include "place_here.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "ui_text.h"
#include "widget_values.h"
#include "widget_words.h"
#include "widgets.h"

#include <windows.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

// Follows the focus and says what it is on: the game's focused widget, by the catalogue or else
// by the native tree, and only when that has no answer what the indicator covers. The parts it
// asks own their own state: the indicator's geometry (focus_indicator), an open dropdown
// (dropdown_popup), the character screens' hints
// (front_end_hints). character_rows, widget_words and widget_values hold the words.
namespace D2RAccess::FocusTracker {

namespace {
using FocusIndicator::Catalog;
using FocusIndicator::Describe;
using FocusIndicator::IndicatorRect;
using FocusIndicator::Match;
using FocusIndicator::MinimumCoverage;
using FocusIndicator::RefreshNear;
using FocusIndicator::Resolve;
using FocusIndicator::WidgetId;
using WidgetValues::DropdownWidgetType;
using WidgetValues::LiveWidget;
using WidgetValues::NativeState;
using WidgetValues::SliderPercent;
using WidgetValues::SliderText;
using WidgetValues::SliderWidgetType;
using WidgetValues::ToggleWidgetType;
using WidgetValues::ValueText;
using WidgetWords::Formatted;
using WidgetWords::IsOptionsPanel;
using WidgetWords::Label;
using WidgetWords::Role;
using WidgetWords::TextForKey;

// The indicator is polled at most this often: resolving it costs four loader
// calls. A place the keyboard's cursor has come to is looked at in every update until it is named.
constexpr unsigned long long PollIntervalMs = 33;
constexpr unsigned long long NativeFallbackPollMs = 100;
// After a scroll message the game either moves the highlight (the indicator
// moves: cached rects stay valid) or, at the edge of the window, scrolls the
// rows under a still indicator. The rows have settled after this long; only
// then, and only if the indicator has not moved, are the nearby rects
// re-read (each read is a loader call that has cost up to 50 ms).
constexpr unsigned long long ScrollSettleMs = 120;
// An indicator that matches nothing is usually in transition (moving between
// rows, a panel swapping in); only when it stays unmatched this long are all
// rects re-read, once. Every rect read is a loader tree walk, and re-reading
// a hundred widgets three times over stalled the game's UI thread for a
// second (measured 2026-09-15).
constexpr unsigned long long MissRetryMs = 300;
// Misses reported per run of misses. The tracker keeps retrying after
// this; it just stops saying so, so a page it cannot match costs a few
// lines rather than one per retry until the panel closes.
constexpr unsigned            MaxMissLogs = 4;
// A tick longer than this is logged with its cost, to catch such stalls.
constexpr double SlowTickMs = 30.0;

// A value message is handled one UI update later: sliders so the layout has
// moved the handle, toggles/carousels so InputDirection::Poll has seen the
// press that caused the message (it happens in the same frame, before our tick).
struct PendingValue {
	const Generated::PanelWidgets* panel  = nullptr;
	const Generated::WidgetEntry*  widget = nullptr;
	std::optional<int>             before; // state index when the message arrived
};

constexpr const char* TextInputWidgetType = "InputTextBoxWidget";
constexpr std::string_view NumberBoxType = "NumericInputTextBoxWidget";

std::optional<Widgets::Rect> g_lastIndicator;
unsigned long long           g_missSince   = 0;     // first tick the indicator matched nothing (0: matched)
bool                         g_missRetried = false; // the full re-read for this miss already happened
unsigned                     g_missLogged  = 0;     // misses reported since the last successful match
uintptr_t                    g_nativeMissWidget = 0; // last widget whose identity lookup was reported
std::string                  g_nativeMissPanel;      // last panel reported as having no focus at all
bool                         g_diagnostics = false; // see SetDiagnosticsEnabled
bool                         g_forceResolve = false; // content moved under a still indicator (scroll, panel change)
unsigned long long           g_scrollAt      = 0;     // tick of the last scroll message not yet settled (0: none)
std::optional<Widgets::Rect> g_indicatorAtScroll;      // where the indicator was when that message arrived
unsigned long long           g_lastPollTick = 0;
std::string                  g_lastAnnounced;
std::string                  g_lastNativeFallbackContext;
uintptr_t                    g_lastNativeToggleFocus = 0;
std::optional<bool>          g_lastNativeToggleState;
// A cataloged checkbox Settings.json does not hold (the Videos list's classic videos): its native
// state, said again when it changes while focused.
struct { uintptr_t widget = 0; bool toggled = false; } g_catalogToggle;
uintptr_t                    g_lastNativeValueFocus = 0;
std::string                  g_lastNativeValue;
uintptr_t                    g_lastNativeFallbackFocus = 0;
unsigned long long           g_lastNativeFallbackPoll = 0;
PendingValue                 g_pendingValue; // read on the next UI tick, after the layout updated

double ElapsedMs(LARGE_INTEGER start) {
	static LARGE_INTEGER frequency = [] { LARGE_INTEGER f; QueryPerformanceFrequency(&f); return f; }();
	LARGE_INTEGER        now;
	QueryPerformanceCounter(&now);
	return 1000.0 * static_cast<double>(now.QuadPart - start.QuadPart) / static_cast<double>(frequency.QuadPart);
}

// Identity resolution is the authoritative path, and geometry is only its
// fallback -- one a scrolled list defeats, because a row moves on screen
// without moving in the layout the rects are computed from. So when identity
// misses, the reason matters more than the miss: name it once per focused
// widget, with the ancestry the game actually has, rather than silently
// dropping to a match that cannot work on that page.
void LogNativeMiss(const D2RL::PluginContext* context, NativeUi::Focus focus) {
	if (focus.widget == 0) {
		// No focused widget at all, which is not the same fault as one whose
		// ancestry did not match -- a modal that opens without the game giving
		// anything focus reads as silence either way, so name it. Once per
		// panel, because it stays true for as long as that panel is up.
		std::string active(PanelState::Active());
		if (active == g_nativeMissPanel) return;
		g_nativeMissPanel = active;
		D2RAccess::AsyncLog::InfoF(context, "[focus] no focused widget while \"%s\" is active", active.c_str());
		return;
	}
	g_nativeMissPanel.clear();
	if (focus.widget == g_nativeMissWidget) return;
	g_nativeMissWidget = focus.widget;
	std::string chain;
	uintptr_t   at = focus.widget;
	for (int depth = 0; depth < 8 && at != 0; ++depth) {
		if (!chain.empty()) chain += " < ";
		chain += NativeWidgets::ReadName(at);
		at = NativeUi::Parent(at);
	}
	D2RAccess::AsyncLog::InfoF(context, "[focus] native identity missed: panel=\"%s\" widget=\"%s\" visible=%d/%d ancestry: %s",
		NativeWidgets::ReadName(focus.panel).c_str(), NativeWidgets::ReadName(focus.widget).c_str(),
		NativeUi::Visible(focus.panel) ? 1 : 0, NativeUi::Visible(focus.widget) ? 1 : 0, chain.c_str());
}

void SpeakCatalogToggleChange(const D2RL::PluginContext* context, uintptr_t nativeWidget) {
	if (g_catalogToggle.widget == 0) return;
	const NativeMemory::ReadScope scope;
	if (LiveWidget(nativeWidget) != g_catalogToggle.widget) return;
	const auto toggled = NativeUi::Toggled(g_catalogToggle.widget);
	if (!toggled || *toggled == g_catalogToggle.toggled) return;
	g_catalogToggle.toggled = *toggled;
	const char* state = *toggled ? Strings::Current().checked : Strings::Current().unchecked;
	D2RAccess::AsyncLog::InfoF(context, "[focus] %s -> \"%s\"", g_lastAnnounced.c_str(), state);
	if (PlaceSpeech::Shared().Value(PlaceSpeech::By::Focus, PlaceSpeech::Here(), state)) ScreenReader::Speak(state, false);
}

// The control in focus, or the row `widget`, less what another reader has said of it.
void SayName(std::string phrase, uintptr_t widget = 0) {
	auto place = PlaceSpeech::Here();
	if (widget) place.widget = widget;
	const auto line = PlaceSpeech::Shared().Name(PlaceSpeech::By::Focus, place, std::move(phrase), true);
	if (!line.text.empty()) ScreenReader::Speak(line.text, line.interrupt);
}

// The widget's own state first, then the loader's; Settings.json only when neither can be read.
std::string ValueState(const Generated::PanelWidgets& catalog, const Generated::WidgetEntry& widget, uintptr_t live, const std::string& id,
	const char*& source) {
	source = "widget";
	if (std::string state = NativeState(widget, live); !state.empty()) return state;
	source = "sdk";
	if (std::string state = WidgetValues::SdkState(catalog, widget); !state.empty()) return state;
	source = "settings";
	return ControlState::Describe(widget, id);
}

// The game's own focus has answered: the indicator is not looked at, and counts as new when it next is.
void NativeAnswered() {
	g_forceResolve = false;
	g_lastIndicator.reset();
	g_missSince = 0;
}

void SayValue(const std::string& value) {
	if (PlaceSpeech::Shared().Value(PlaceSpeech::By::Focus, PlaceSpeech::Here(), value)) ScreenReader::Speak(value, true);
}

void Announce(const D2RL::PluginContext* context, const Match& match, const Widgets::Rect& indicator, uintptr_t nativeWidget = 0) {
	const int   characterRow = CharacterRows::CharacterRowIndex(match, indicator);
	std::string id           = std::string(match.panel->panel) + "/" + match.widget->name;
	std::string characterPhrase;
	if (characterRow >= 0) {
		// The pad's focus moves past the chosen row, and the chosen one is what is meant. The keyboard's
		// cursor is on the row it means, which the click that chooses it has not reached yet.
		if (!MenuCursorService::Engaged() || MenuCursorService::At().widget != nativeWidget)
			nativeWidget = NativeFocus::SelectedCharacterRow(nativeWidget);
		characterPhrase = CharacterRows::CharacterRowPhrase(context, characterRow, nativeWidget);
		// Runtime rows are clones with one authored name. Their live text is the
		// stable identity that changes as controller focus moves or a slot recycles.
		if (nativeWidget != 0) id += "@" + std::to_string(nativeWidget);
		id += "#" + (characterPhrase.empty() ? std::to_string(characterRow) : characterPhrase);
	}
	if (id == g_lastAnnounced) {
		SpeakCatalogToggleChange(context, nativeWidget);
		return;
	}
	g_catalogToggle = {};
	g_lastAnnounced = std::move(id);
	FocusIndicator::Found(match.panel);
	ControlHints::Offer({}); // a new focus: the last one's controls no longer apply
	InteractionReader::OfferDetail(g_lastAnnounced, {}); // nor its detail
	if (PanelReaders::FocusQuiet(match.widget->type)) return;
	if (characterRow >= 0) {
		D2RAccess::AsyncLog::InfoF(context, "[focus] %s row %d -> \"%s\"", g_lastAnnounced.c_str(), characterRow, characterPhrase.c_str());
		FrontEndHints::CharacterRead();
		SayName(characterPhrase, nativeWidget); // the row chosen, which can be another than the one in focus
		InteractionReader::OfferDetail(g_lastAnnounced, FrontEndHints::SelectControls(false)); // a row: a character exists
		const std::string legend = CharacterRows::Legend();
		ControlHints::Offer(legend);
		ControlHints::SpeakAfter(context, legend);
		return;
	}
	if (std::strcmp(match.widget->type, DropdownWidgetType) == 0) {
		DropdownPopup::SetOwner(match.panel, match.widget, g_lastAnnounced);
	}

	std::string label  = Label(*match.widget, nativeWidget, match.panel ? match.panel->panel : "");
	// The amount beside the gold button is drawn as the number alone.
	if (InventoryPlace::ShowsCarriedGold(match.widget->name))
		if (auto gold = InventoryPlace::CarriedGold(); !gold.empty()) label = std::move(gold);
	ControlPhrase::Control control;
	control.name = label;
	if (const char* role = Role(*match.widget); role != nullptr) control.role = role;
	if (control.name.empty() && control.role.empty()) {
		return;
	}
	// A text box is named, then its role, then what it holds, in one phrase.
	if (std::strcmp(match.widget->type, TextInputWidgetType) == 0) {
		const NativeMemory::ReadScope scope;
		const uintptr_t field = nativeWidget != 0 ? nativeWidget : NativeUi::CurrentFocus().widget;
		control.value = UiText::Clean(NativeUi::InputText(field));
	}
	if (const auto percent = SliderPercent(*match.panel, *match.widget); percent) {
		control.value = SliderText(*percent, nativeWidget != 0 ? nativeWidget : NativeUi::CurrentFocus().widget);
	}
	const uintptr_t live = LiveWidget(nativeWidget);
	const char* stateSource = "widget";
	const std::string state = ValueState(*match.panel, *match.widget, live, g_lastAnnounced, stateSource);
	// A checkbox the game sends no update message for: its changes are watched here.
	if (std::strcmp(match.widget->type, ToggleWidgetType) == 0 && match.widget->updateCommand == nullptr) {
		const NativeMemory::ReadScope scope;
		if (const auto toggled = NativeUi::Toggled(live)) g_catalogToggle = { live, *toggled };
	}
	control.states.push_back(state);
	// A control the game itself disabled (a video not unlocked yet in the Videos list).
	if (nativeWidget != 0) {
		const NativeMemory::ReadScope scope;
		control.enabled = NativeUi::Enabled(nativeWidget) != false && NativeUi::ButtonDisabled(nativeWidget) != true;
	}
	// A control of the game's own class (a Chronicle reward's entry) draws words its layout leaves
	// empty, such as how complete it is: they follow its name.
	if (nativeWidget != 0 && !std::string_view(match.widget->type).ends_with("Widget")) {
		const NativeMemory::ReadScope scope;
		const std::string drawn = FrontendNativeFallback::DescribeRow(NativeUi::Snapshot(nativeWidget, nativeWidget)).text;
		if (drawn != label) control.value = drawn;
	}
	const std::string phrase = ControlPhrase::Say(control);
	const std::string tooltip(ControlPhrase::WithoutHeading(Formatted(TextForKey(match.widget->tooltipKey), nativeWidget), label));
	// An options row explains itself in a paragraph. Spoken on arrival it is
	// heard on every move down the list, so on an options panel it waits to be
	// asked for -- right stick up, the gesture an item's properties already
	// use. Elsewhere a tooltip is short and is the only thing some icon-only
	// buttons have, so it still follows the name.
	const bool options = IsOptionsPanel(match.panel->panel);
	const bool extra = !tooltip.empty();

	D2RAccess::AsyncLog::InfoF(context, "[focus] %s/%s (%s) -> \"%s\"%s coverage=%.2f%s%s", match.panel->panel, match.widget->name, match.widget->type, phrase.c_str(), extra ? (options ? " +detail" : " +tooltip") : "", match.score,
		state.empty() ? "" : " state=", state.empty() ? "" : stateSource);
	SayName(phrase);
	if (std::strcmp(match.widget->type, TextInputWidgetType) == 0) FrontEndHints::NameFieldHint(context, match.panel->panel);
	if (options) {
		InteractionReader::OfferDetail(WidgetId(*match.panel, *match.widget), extra ? tooltip : std::string {});
		if (extra && AutoDetail::Enabled()) ScreenReader::Speak(tooltip, false);
	} else if (extra) {
		ScreenReader::Speak(tooltip, false);
	}
}

}

void Tick(const D2RL::PluginContext* context) {
	if (context == nullptr || !Widgets::IsAvailable()) {
		CursorVoice::Looked(); // nothing here will name a thing
		return;
	}
	FrontEndHints::Tick(context);
	LARGE_INTEGER tickStart;
	QueryPerformanceCounter(&tickStart);
	struct SlowTickReport {
		const D2RL::PluginContext* context;
		LARGE_INTEGER              start;
		~SlowTickReport() {
			if (const double ms = ElapsedMs(start); ms > SlowTickMs) {
				const Widgets::PollStats& stats = Widgets::Stats();
				D2RAccess::AsyncLog::WarnF(context, "[focus] slow tick: %.1f ms; loader: %u lookups + %u rects = %.1f ms (cached rects %zu, miss since %llu)", ms, stats.lookups, stats.rects, stats.ms, FocusIndicator::CachedRects(), g_missSince);
			}
		}
	} slowTickReport { context, tickStart };
	// A value change is read one update after its message so the layout has
	// moved the handle; it must not wait for the focus indicator to move.
	if (g_pendingValue.widget != nullptr) {
		const PendingValue pending = g_pendingValue;
		g_pendingValue             = {};
		const std::string id       = WidgetId(*pending.panel, *pending.widget);
		if (std::strcmp(pending.widget->type, SliderWidgetType) == 0) {
			if (const auto percent = SliderPercent(*pending.panel, *pending.widget); percent) {
				D2RAccess::AsyncLog::InfoF(context, "[value] %s -> %d%%", id.c_str(), *percent);
				SayValue(SliderText(*percent, NativeUi::CurrentFocus().widget));
			}
		} else {
			// A dropdown takes the row picked in its popup; toggles and
			// carousels step from the player's last horizontal input.
			const bool dropdown = std::strcmp(pending.widget->type, DropdownWidgetType) == 0;
			if (const auto picked = dropdown ? DropdownPopup::Picked(id) : std::nullopt) {
				ControlState::SetIndex(id, *picked);
			} else {
				ControlState::OnUpdateMessage(*pending.widget, id, pending.before);
			}
			// The value the widget now shows; the popup's counted row or the last input only when
			// unreadable.
			const char* source = "widget";
			const std::string state = ValueState(*pending.panel, *pending.widget, NativeUi::CurrentFocus().widget, id, source);
			D2RAccess::AsyncLog::InfoF(context, "[value] %s -> \"%s\" (%s, last input %d)", id.c_str(), state.c_str(), source, static_cast<int>(InputDirection::LastHorizontal(1000)));
			if (!state.empty()) SayValue(state);
		}
	}

	const unsigned long long now = GetTickCount64();
	const bool asked = CursorVoice::Expects();
	if (!g_forceResolve && !asked && now - g_lastPollTick < PollIntervalMs) {
		return;
	}
	g_lastPollTick = now;
	CursorVoice::Looked();
	Widgets::BeginPoll();

	// Native identity is authoritative even when the ribbon moves/resizes or
	// returning from gameplay changes panel-open order. A popup's rows are runtime
	// clones with their own text/value reader.
	if (DropdownPopup::Active()) {
		if (DropdownPopup::TickFocused(context)) {
			NativeAnswered();
			return;
		}
	} else {
		NativeUi::Focus focused = NativeUi::CurrentFocus();
		// Typing goes to the game's active editor even after a form refresh moved
		// focus to its default box (docs/multiplayer.md), so that box is named.
		if (const uintptr_t editor = NativePointer::ActiveTextInput(focused.panel)) focused.widget = editor;
		if (MenuCursorService::Engaged() && CursorFirst::Waits({true, MenuParts::Enabled(), MenuCursorService::At().widget, focused.widget,
				MultiplayerWindow::Open(), FrontPart::MainMenu.owns(NativeWidgets::ReadName(focused.panel))})) return;
		const auto native = NativeFocus::Resolve(focused, Generated::PanelCatalog);
		if (native.widget) {
			g_lastNativeFallbackContext.clear();
			g_lastNativeFallbackFocus = 0;
			g_lastNativeFallbackPoll = 0;
			g_lastNativeToggleFocus = 0;
			g_lastNativeToggleState.reset();
			g_lastNativeValueFocus = 0;
			g_lastNativeValue.clear();
			g_nativeMissWidget = 0;
			DropdownPopup::Left();
			NativeAnswered();
			const Match match{native.panel, native.widget, 1.0};
			// A character row's place in the list still comes from the indicator.
			const auto row = CharacterRows::IsCharacterRow(match) ? IndicatorRect() : std::nullopt;
			Announce(context, match, row.value_or(Widgets::Rect{}), native.nativeWidget);
			return;
		}
		if (focused.panel && focused.widget && NativeWidgets::SupportsTree()
			&& NativeUi::Visible(focused.panel) && NativeUi::Visible(focused.widget)) {
			if (!asked && focused.widget == g_lastNativeFallbackFocus && now - g_lastNativeFallbackPoll < NativeFallbackPollMs) return;
			g_lastNativeFallbackFocus = focused.widget;
			g_lastNativeFallbackPoll = now;
			const NativeMemory::ReadScope scope;
			UiText::Snapshot snapshot = NativeUi::Snapshot(focused.panel, focused.widget);
			if (PanelState::Hud(snapshot.name)) return;
			// A slider draws its number in a box of its own object, outside the tree.
			if (NativeValueControls::Of(focused.widget) == NativeValueControls::Kind::Slider)
				for (auto& node : snapshot.nodes) if (node.id == focused.widget) node.text = NativeValueControls::Shown(focused.widget);
			const auto readout = FrontendNativeFallback::Describe(snapshot);
			// A box for a number is never without one, but the game writes it in after the box is there ("Drop Gold, text
			// field", 2026-12-30). One the player has emptied is named by the cursor.
			if (MenuCursorService::Engaged() && readout.kind == UiText::Kind::TextInput && readout.contents.empty()
				&& NativeUi::Classify(focused.widget).name == NumberBoxType) {
				CursorVoice::Waits();
				return;
			}
			// What is typed into a box, or stepped there, is said by TextField: the box is not named again with it.
			if (readout.kind == UiText::Kind::TextInput && (MenuKeys::Typing() || GoldPart::Owes())
				&& NativeUi::Classify(focused.widget).name == NumberBoxType) {
				g_lastAnnounced = "native/" + readout.identity;
				NativeAnswered();
				return;
			}
			if (!readout.text.empty()) {
				const bool contextChanged = g_lastNativeFallbackContext != readout.context;
				const bool toggleChanged = !contextChanged && readout.toggled
					&& g_lastNativeToggleFocus == focused.widget && g_lastNativeToggleState
					&& *g_lastNativeToggleState != *readout.toggled;
				const bool valueChanged = !contextChanged && !readout.value.empty()
					&& g_lastNativeValueFocus == focused.widget && g_lastNativeValue != readout.value;
				g_lastNativeFallbackContext = readout.context;
				g_lastNativeToggleFocus = readout.toggled ? focused.widget : 0;
				g_lastNativeToggleState = readout.toggled;
				g_lastNativeValueFocus = readout.value.empty() ? 0 : focused.widget;
				g_lastNativeValue = readout.value;
				NativeAnswered();
				const char* state = readout.toggled ? (*readout.toggled ? Strings::Current().checked : Strings::Current().unchecked) : nullptr;
				std::string phrase;
				if (contextChanged && Catalog(snapshot.name) == nullptr && !readout.heading.empty() && !PlaceSpeech::Shared().HeadingIs(readout.heading))
					phrase = readout.heading + ", ";
				const auto localizedLabel = Localization::Text(readout.labelKey);
				phrase += FrontendNativeFallback::Phrase(readout, localizedLabel);
				// The amount beside the gold button is drawn as the number alone, here too: a shop goes by this reader.
				if (InventoryPlace::ShowsCarriedGold(NativeWidgets::ReadName(focused.widget)))
					if (auto gold = InventoryPlace::CarriedGold(); !gold.empty()) phrase = std::move(gold);
				const std::string id = "native/" + readout.identity;
				if (g_lastAnnounced != id) {
					g_lastAnnounced = id;
					D2RAccess::AsyncLog::InfoF(context, "[focus] native fallback %s/%s (%s) -> \"%s\"",
						snapshot.name.c_str(), NativeWidgets::ReadName(focused.widget).c_str(), NativeUi::Classify(focused.widget).name.c_str(), phrase.c_str());
					// A value that changed is said behind what goes on; a control come to cuts in.
					if (!toggleChanged && !valueChanged) SayName(phrase, focused.widget);
					else if (const std::string value = toggleChanged ? std::string(state) : readout.value;
						PlaceSpeech::Shared().Value(PlaceSpeech::By::Focus, PlaceSpeech::Here(), value)) ScreenReader::Speak(value, false);
				}
				return;
			}
		}
		LogNativeMiss(context, focused);
	}
	// When a list scrolls to keep the focused row visible, the indicator can
	// stay put while the rows move under it, so a scroll forces a re-check.
	const auto indicator = IndicatorRect();
	// A scroll message is settled either by the indicator moving (the
	// highlight moved: nothing else changed) or by time (the rows moved).
	bool rowsMoved = false;
	if (g_scrollAt != 0) {
		if (indicator != g_indicatorAtScroll) {
			g_scrollAt = 0;
		} else if (now - g_scrollAt >= ScrollSettleMs) {
			g_scrollAt = 0;
			rowsMoved  = true;
		}
	}
	if (indicator == g_lastIndicator && !g_forceResolve && !rowsMoved) {
		return;
	}
	g_forceResolve  = false;
	g_lastIndicator = indicator;
	if (!indicator) {
		return;
	}
	if (rowsMoved) {
		RefreshNear(*indicator);
	}

	// An open dropdown popup captures focus: read its rows, not the panels below.
	if (DropdownPopup::Tick(context, *indicator)) return;

	Match match = Resolve(context, *indicator, false);
	if (match.widget == nullptr || match.score < MinimumCoverage) {
		if (g_missSince == 0) {
			g_missSince   = now;
			g_missRetried = false;
			return; // most likely a transition: wait for the next tick
		}
		if (g_missRetried || now - g_missSince < MissRetryMs) {
			return;
		}
		// Persistent miss: cached rects may be stale (a row appeared, a
		// panel changed without a message): re-read everything, once.
		g_missRetried = true;
		FocusIndicator::ForgetRects();
		match = Resolve(context, *indicator, false);
		if (match.widget == nullptr || match.score < MinimumCoverage) {
			// Re-arm rather than latch. A list that scrolls under a standing
			// focus moves every rect it owns, so one re-read is not enough:
			// latching here left the tracker silent for the rest of the
			// panel's life instead of recovering on the next settled frame.
			// The log is capped instead, so recovering costs a retry and not
			// a flooded log.
			g_missSince   = now;
			g_missRetried = false;
			if (g_missLogged >= MaxMissLogs) return;
			++g_missLogged;
			D2RAccess::AsyncLog::InfoF(context, "[focus] indicator at %d,%d %dx%d matched nothing (best %.2f, %s resolved %u/%u); screen root %s", indicator->x, indicator->y, indicator->width, indicator->height, match.score,
				match.panel != nullptr ? match.panel->panel : "-", match.resolved, match.total,
				Describe(FocusIndicator::ScreenRoot()).c_str());
			if (g_diagnostics) {
				(void)Resolve(context, *indicator, true); // per-panel diagnostics: expensive, on request only
			}
			return;
		}
	}
	g_missSince  = 0;
	g_missLogged = 0;
	FocusIndicator::Answered(context, match.panel->panel, match.widget->name);
	Announce(context, match, *indicator);
}

bool AnnounceValue(const D2RL::PluginContext* context, std::string_view target, std::string_view command, std::string_view value) {
	const auto& open = PanelState::OpenPanels();
	for (auto it = open.rbegin(); it != open.rend(); ++it) {
		const Generated::PanelWidgets* catalog = Catalog(*it);
		if (catalog == nullptr) {
			continue;
		}
		for (uint32_t i = 0; i < catalog->count; ++i) {
			const Generated::WidgetEntry& widget = catalog->widgets[i];
			if (widget.updateTarget == nullptr || target != widget.updateTarget || command != widget.updateCommand) {
				continue;
			}
			// Only the focused control's changes are spoken: panels also fire
			// every control's update message when they initialize.
			if (WidgetId(*catalog, widget) != g_lastAnnounced) {
				return true;
			}
			if (!value.empty()) {
				const std::string label = Label(widget);
				const std::string text  = ValueText(widget, value);
				char              phrase[512] {};
				std::snprintf(phrase, sizeof(phrase), Strings::Current().valueChanged, label.c_str(), text.c_str());
				D2RAccess::AsyncLog::InfoF(context, "[value] %s <- \"%.*s\" -> \"%s\"", WidgetId(*catalog, widget).c_str(), static_cast<int>(value.size()), value.data(), phrase);
				SayValue(phrase);
			} else {
				g_pendingValue = { catalog, &widget, ControlState::Index(widget, g_lastAnnounced) };
			}
			return true;
		}
	}
	return false;
}

std::string CatalogLabel(NativeUi::Focus focus) {
	const auto match = NativeFocus::Resolve(focus, Generated::PanelCatalog);
	if (match.widget == nullptr) return {};
	std::string text = TextForKey(match.widget->textKey);
	if (text.empty()) text = TextForKey(match.widget->labelKey);
	return UiText::Clean(text);
}

void InvalidateRects() {
	g_scrollAt          = GetTickCount64();
	g_indicatorAtScroll = g_lastIndicator;
	g_forceResolve      = true;
}

void PanelsChanged() {
	FocusIndicator::ForgetRects();
	g_forceResolve = true;
}

void Reannounce() {
	g_lastAnnounced.clear();
	g_forceResolve = true;
}

void NoteScrollInput() {
	DropdownPopup::NoteScrollInput();
	InvalidateRects();
}

bool ScreenHints() { return FrontEndHints::Enabled(); }
void SetScreenHints(bool enabled) { FrontEndHints::SetEnabled(enabled); }

void CancelSelectHint() {
	FrontEndHints::Cancel();
}

void SetDiagnosticsEnabled(bool enabled) {
	g_diagnostics = enabled;
}

void Reset() {
	DropdownPopup::Reset();
	g_missSince    = 0;
	g_scrollAt     = 0;
	g_lastIndicator.reset();
	g_lastAnnounced.clear();
	g_catalogToggle = {};
	g_lastNativeFallbackContext.clear();
	g_lastNativeToggleFocus = 0;
	g_lastNativeToggleState.reset();
	g_lastNativeValueFocus = 0;
	g_lastNativeValue.clear();
	g_lastNativeFallbackFocus = 0;
	g_lastNativeFallbackPoll = 0;
	FocusIndicator::Found(nullptr);
	InvalidateRects();
}

}
