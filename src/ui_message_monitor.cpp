#include "async_log.h"
#include "ui_message_monitor.h"
#include "audio_description.h"

#include "quest_pane.h"
#include "quest_service.h"
#include "menu_navigation.h"

#include "localization.h"
#include "panel_state.h"
#include "question_reader.h"
#include "progress_service.h"
#include "death_place_service.h"
#include "repeated_lines.h"
#include "screen_change.h"
#include "failure_reader.h"
#include "code_dump.h"
#include "control_state.h"
#include "focus_tracker.h"
#include "gold_moved.h"
#include "pad_filter.h"
#include "hire_news_service.h"
#include "legacy_graphics.h"
#include "native_class_choice.h"
#include "ui_thread_pump.h"
#include "window_announcer.h"

#include <windows.h>

#include <cstdio>
#include <cstring>
#include <string>
#include <string_view>

namespace D2RAccess::UiMessageMonitor {

namespace {

// Message vocabulary used by the game's own panel plumbing, as documented by
// the SDK (widget-localization sample: "PanelManager:ClosePanel:<name>") and
// observed in the plugin's own trace.
constexpr const char* PanelManagerTarget        = "PanelManager";
constexpr const char* OpenPanelCommand          = "OpenPanel";
constexpr const char* OpenExclusivePanelCommand = "OpenExclusivePanel";
constexpr const char* ClosePanelCommand         = "ClosePanel";
constexpr const char* UnloadPanelCommand        = "UnloadPanel";
constexpr const char* TogglePanelCommand        = "TogglePanel";

// Front-end screen transitions ("FrontEndNavigation:ToExit", "To<Screen>").
// Panels opened before the front end is entered (the title screen, and the
// in-game HUD panels the game preloads then, such as EmoteWheelPanel) are not
// shown in the front end even though no close message follows, so entering
// it starts the panel record afresh. The game's list would close only the menus
// among them, and later (PanelState::Sync).
constexpr const char* FrontEndNavigationTarget = "FrontEndNavigation";

// An act cinematic's start and end, as the game announces them (live, 2026-09-28).
constexpr const char* MoviePlayerTarget = "MoviePlayerMessage";
constexpr const char* MoviePlayCommand  = "Play";
constexpr const char* CinematicsTarget  = "Cinematics";
constexpr const char* MovieDoneCommand  = "MovieComplete";
constexpr const char* VideosPlayCommand = "Play"; // the Videos list, its index as text

// Screens that carry a selection in the message text itself
// ("CharacterCreate:Hover:Barbarian"); the text doubles as a string-table key.
constexpr const char* HoverCommand  = "Hover";
constexpr const char* SelectCommand = "Select";

// Character select's order to delete, a control's wait for its new key and the gold window's confirmation: each is
// what the window's closing is then said as.
constexpr const char* CharacterSelectTarget  = "CharacterSelect";
constexpr const char* DeleteCharacterCommand = "DeleteCharacter";
constexpr const char* KeyBindingTarget       = "KeyBindingPanelMessage";
constexpr const char* StartBindingCommand    = "StartBinding";
constexpr const char* GoldPanelTarget        = "GoldPanelMessage";
constexpr const char* GoldConfirmCommand     = "DropGold";

// Option values are re-read from Settings.json after these, since the game
// wrote (or reverted) them.
constexpr const char* OptionsPanelTarget    = "OptionsPanelMessage";
constexpr const char* SettingsPanelName     = "SettingsPanel";
constexpr const char* OptionsCommitCommands[] = { "AcceptChanges", "CancelChanges", "ResetToDefaults" };
// Changing the text language reloads the game's string tables (and the front
// end), so the speech language is probed again afterwards.
constexpr const char* SetTextLanguageCommand = "SetTextLanguage";

// Scrolling moves every row of a list, so cached widget rects go stale.
constexpr const char* ScrollControllerTarget = "ScrollController";

// The quest log announces its own traffic here: SelectQuest, SelectTab,
// SetQuestAlert, QuestUpdate. None carries text, so the quest watch reads the
// panel itself once the game has filled it.
constexpr const char* QuestLogTarget = "QuestLogPanelMessage";
constexpr const char* SelectQuestCommand = "SelectQuest";
constexpr const char* SkillTreeTarget = "SkillsTreePanelMessage", *SpendPointCommand = "UseSkillPoint";
// A row of the hire list was chosen, with the list still open (seen in test games, 2026-12-31).
constexpr const char* DialogMessageTarget = "DialogMessage", *HireSelectionCommand = "HireMenuSelection";
// Sent on every switch between legacy and modern graphics, by the key and by the creation
// screen's button alike (MEASURED 2026-11-11, docs/legacy-graphics.md).
constexpr const char* SystemTarget = "SystemMessage";
constexpr const char* RendererChangedCommand = "RenderingToHDChanged";

// Messages that flood the trace without carrying UI state (observed per
// frame). Entries are "target" or "target:command".
constexpr const char* TraceIgnored[] = { "MonsterHealth", "InputMessage", "CharacterSelect:SelectAct", "MainMenuHD" };

const D2RL::SharedEventService*  g_events  = nullptr;
const D2RL::PluginContext*         g_context = nullptr;
D2RL::SharedEvents::ListenerHandle g_handle  = D2RL::SharedEvents::InvalidHandle;
bool                               g_trace   = true;
ScreenChange::Watch                g_screenChange;
RepeatedLines::Filter              g_repeats;

const char* Safe(const char* text) {
	return text != nullptr ? text : "";
}

bool IsTraceNoise(const char* target, const char* command) {
	char pair[128] {};
	std::snprintf(pair, sizeof(pair), "%s:%s", target, command);
	for (const char* ignored : TraceIgnored) {
		if (std::strcmp(target, ignored) == 0 || std::strcmp(pair, ignored) == 0) {
			return true;
		}
	}
	return false;
}

void Trace(const D2RL::PluginContext* context, const D2RL::SharedEvents::UiMessageEvent& event) {
	char line[512] {};
	std::snprintf(line, sizeof(line), "[ui] target=\"%s\" command=\"%s\" text=\"%s\"", Safe(event.target), Safe(event.command), Safe(event.text));
	const auto answer = g_repeats.Feed(line, GetTickCount64());
	if (!answer.before.empty()) AsyncLog::InfoF(context, "[ui] %s", answer.before.c_str());
	if (answer.log) AsyncLog::Info(context, line);
}

void NotePanel(const D2RL::PluginContext* context, const D2RL::SharedEvents::UiMessageEvent& event) {
	const std::string_view command = event.command, panel = Safe(event.text);
	if (command == OpenPanelCommand || command == OpenExclusivePanelCommand) {
		WindowAnnouncer::Opened(context, panel, command == OpenExclusivePanelCommand);
		if (panel == "HireMenuPanel") HireNews::Listed();
	}
	else if (command == ClosePanelCommand || command == UnloadPanelCommand) {
		WindowAnnouncer::Closed(context, panel);
		if (panel == SettingsPanelName) ControlState::Invalidate();
	} else if (command == TogglePanelCommand) WindowAnnouncer::Toggled(panel);
}

constexpr const char* FrontEndReadyCommand = "ToFrontEnd";

auto __cdecl OnUiMessage(const D2RL::PluginContext* context, const D2RL::SharedEvents::UiMessageEvent* event, void*) noexcept -> D2RL::SharedEvents::UiMessageAction {
	using D2RL::SharedEvents::UiMessageAction;
	if (context == nullptr || event == nullptr || event->structSize < D2RL::SharedEvents::UiMessageEventRequiredSize) {
		return UiMessageAction::Continue;
	}
	if (event->command && std::strcmp(event->command, OpenPanelCommand) == 0
		&& std::strcmp(Safe(event->text), "YouDiedModal") == 0) DeathPlaceService::NoteDeath();
	if (event->target == nullptr || event->command == nullptr) {
		return UiMessageAction::Continue;
	}

	// UI messages arrive on the UI thread: a safe place to (re)arm the focus pump.
	MenuNavigation::NoteAction(event->target, event->command);
	FailureReader::Note(context, event->target, event->command, Safe(event->text));
	NativeClassChoice::Note(event->target, event->command, Safe(event->text));
	const bool update = UiThreadPump::Kick(context);

	if (g_trace && !IsTraceNoise(event->target, event->command)) {
		Trace(context, *event);
	}
	if (std::strcmp(event->target, PanelManagerTarget) == 0) {
		FocusTracker::PanelsChanged();
		Localization::DetectSpeechLanguage(context); // no-op once detected
		NotePanel(context, *event);
	} else if (std::strcmp(event->target, MoviePlayerTarget) == 0 && std::strcmp(event->command, MoviePlayCommand) == 0) {
		PanelState::MovieStarted();
		AsyncLog::Info(context, "[ui] cinematic started: cues paused");
		AudioDescription::MovieStarted(context);
	} else if (std::strcmp(event->target, CinematicsTarget) == 0 && std::strcmp(event->command, MovieDoneCommand) == 0) {
		PanelState::MovieEnded();
		AsyncLog::Info(context, "[ui] cinematic ended");
		AudioDescription::MovieEnded(context);
	} else if (std::strcmp(event->target, CinematicsTarget) == 0) {
		AsyncLog::InfoF(context, "[ui] cinematics: %s text=\"%s\"", event->command, event->text ? event->text : "");
		if (std::strcmp(event->command, VideosPlayCommand) == 0) AudioDescription::MenuChoice(context, event->text ? event->text : "");
	} else if (std::strcmp(event->target, CharacterSelectTarget) == 0 && std::strcmp(event->command, DeleteCharacterCommand) == 0) {
		WindowAnnouncer::CharacterDeleted();
	} else if (std::strcmp(event->target, KeyBindingTarget) == 0 && std::strcmp(event->command, StartBindingCommand) == 0) {
		WindowAnnouncer::Binding();
	} else if (std::strcmp(event->target, GoldPanelTarget) == 0 && std::strcmp(event->command, GoldConfirmCommand) == 0) {
		WindowAnnouncer::GoldMoved();
		GoldMoved::Confirmed();
	} else if (std::strcmp(event->target, DialogMessageTarget) == 0 && std::strcmp(event->command, HireSelectionCommand) == 0) {
		HireNews::Chosen(context);
	} else if (std::strcmp(event->target, ScrollControllerTarget) == 0) {
		FocusTracker::NoteScrollInput();
	} else if (std::strcmp(event->target, QuestLogTarget) == 0) {
		if (std::strcmp(event->command, SelectQuestCommand) == 0) QuestPane::Shared().Selected();
		QuestService::Note(event->command);
	} else if (std::strcmp(event->target, SkillTreeTarget) == 0 && std::strcmp(event->command, SpendPointCommand) == 0) {
		ProgressService::Sent(GetTickCount64());
		PadFilter::AskSpent();
	} else if (std::strcmp(event->target, SystemTarget) == 0 && std::strcmp(event->command, RendererChangedCommand) == 0) {
		LegacyGraphics::Changed(GetTickCount64());
	} else if (std::strcmp(event->target, FrontEndNavigationTarget) == 0) {
		if (g_screenChange.Note(event->command, GetTickCount64()) == ScreenChange::Word::Loading) WindowAnnouncer::Loading(context);
		if (std::strcmp(event->command, FrontEndReadyCommand) == 0) {
			PanelState::Reset();
			FocusTracker::Reset();
			Localization::DetectSpeechLanguage(context);
			CodeDump::DumpInLocalBuild(context);
		}
	} else if (std::strcmp(event->command, HoverCommand) == 0 || std::strcmp(event->command, SelectCommand) == 0) {
		WindowAnnouncer::Selected(Safe(event->text));
	} else {
		if (std::strcmp(event->target, OptionsPanelTarget) == 0) {
			for (const char* commit : OptionsCommitCommands) {
				if (std::strcmp(event->command, commit) == 0) {
					ControlState::Invalidate();
				}
			}
			if (std::strcmp(event->command, SetTextLanguageCommand) == 0) {
				Localization::ForgetSpeechLanguage();
			}
		}
		// Value controls report changes through their layout update message.
		(void)FocusTracker::AnnounceValue(context, event->target, event->command, Safe(event->text));
	}
	// No update is coming to say it: the titles are what still speaks when the rest is off.
	if (!update) WindowAnnouncer::Tick(context);
	return UiMessageAction::Continue;
}

}

bool Register(const D2RL::PluginContext* context) {
	if (context == nullptr) {
		return false;
	}
	if (context->QueryService(&g_events) != D2RL::ServiceQueryResult::Success) {
		return false;
	}
	if (!D2RL::HasSharedEventServiceField(g_events, D2RL::SharedEventServiceRequiredSize)) {
		return false;
	}

	const D2RL::SharedEvents::UiMessageListener listener {
		.structSize = D2RL::SharedEvents::UiMessageListenerSize,
		.callback   = OnUiMessage,
	};
	if (g_events->registerUiMessageListener(context, &listener, &g_handle) != D2RL::SharedEvents::Result::Success) {
		return false;
	}
	g_context = context;
	return true;
}

void Unregister() {
	if (g_events != nullptr && g_context != nullptr && g_handle != D2RL::SharedEvents::InvalidHandle) {
		(void)g_events->unregisterUiMessageListener(g_context, g_handle);
	}
	g_handle  = D2RL::SharedEvents::InvalidHandle;
	g_context = nullptr;
	g_events  = nullptr;
	WindowAnnouncer::Reset();
	QuestionReader::Reset();
	PanelState::Reset();
}

void SetTraceEnabled(bool enabled) {
	g_trace = enabled;
}

bool IsTraceEnabled() {
	return g_trace;
}

}
