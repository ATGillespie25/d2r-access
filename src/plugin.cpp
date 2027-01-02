#include "async_log.h"
#include "auto_detail.h"
#include "automap_service.h"
// D2RLoader entry points. Wiring only: every behaviour lives in a service.
#include <D2RLPlugin/api.h>

#include "code_dump.h"
#include "core_slots.h"
#include "feature_report.h"
#include "first_order.h"
#include "focus_probe.h"
#include "focus_tracker.h"
#include "game_session.h"
#include "news.h"
#include "tutorial_offer.h"
#include "tutorial_service.h"
#include "wall_slide_service.h"
#include "game_text_reader.h"
#include "belt_fill.h"
#include "gold_moved.h"
#include "hire_news_service.h"
#include "skill_pad_ask.h"
#include "gold_part.h"
#include "close_cause.h"
#include "failure_reader.h"
#include "ground_item_service.h"
#include "answer_log.h"
#include "area_description.h"
#include "command_log.h"
#include "host_view.h"
#include "navigation_mode_service.h"
#include "npc_service.h"
#include "entity_cue_service.h"
#include "input_direction.h"
#include "interaction_reader.h"
#include "item_hand_reader.h"
#include "keyboard_menu.h"
#include "keyboard_service.h"
#include "known_ground_service.h"
#include "legacy_graphics.h"
#include "localization.h"
#include "modal_reader.h"
#include "title_screen.h"
#include "question_reader.h"
#include "window_announcer.h"
#include "credits_reader.h"
#include "multiplayer_part.h"
#include "multiplayer_reader.h"
#include "menu_cursor_service.h"
#include "menu_navigation.h"
#include "native_widgets.h"
#include "native_belt.h"
#include "native_cairn.h"
#include "native_memory.h"
#include "native_pad_approach.h"
#include "audio_description.h"
#include "descriptions.h"
#include "native_hit_chance.h"
#include "native_hover.h"
#include "native_ui.h"
#include "native_buttons.h"
#include "native_waypoints.h"
#include "native_eclipse.h"
#include "native_quest_flags.h"
#include "native_tooltips.h"
#include "map_survey_service.h"
#include "native_pointer.h"
#include "native_text_box.h"
#include "pad_filter.h"
#include "own_drops_service.h"
#include "panel_audit_service.h"
#include "panel_list.h"
#include "skill_navigation.h"
#include "skill_bar_service.h"
#include "skill_hotkey_service.h"
#include "skill_text_probe.h"
#include "progress_service.h"
#include "quest_service.h"
#include "mod_config.h"
#include "play_screen.h"
#include "room_service.h"
#include "route_description.h"
#include "terrain_service.h"
#include "test_driver.h"
#include "test_mode.h"
#include "death_place_service.h"
#include "place_service.h"
#include "place_speech.h"
#include "boss_life_service.h"
#include "inventory_arrival_service.h"
#include "screen_reader.h"
#include "service_table.h"
#include "speech_strings.h"
#include "ui_message_monitor.h"
#include "ui_thread_pump.h"
#include "update_pace_log.h"
#include "tab_highlight.h"
#include "vitals_service.h"
#include "weapon_swap_service.h"
#include "trade_service.h"
#include "text_field.h"
#include "grid_edge_service.h"
#include "widget_probe.h"
#include "widgets.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

namespace {

// The test release this was built as ("test-2026-10-13"), empty for a local build.
#ifndef D2R_ACCESS_RELEASE
#define D2R_ACCESS_RELEASE ""
#endif
constexpr const char* D2RAccessRelease = D2R_ACCESS_RELEASE;

constexpr D2RL::PluginInfo PluginInfo {
	.infoSize    = D2RL::PluginInfoSize,
	.abiVersion  = D2RL_PLUGIN_ABI_VERSION,
	.id          = "d2r-access",
	.name        = "Diablo II: Resurrected Accessibility",
	.version     = "0.1.0",
	.author      = "d2r-access",
	.description = "Screen reader support for blind players (PRISM).",
	.flags       = D2RL::PluginFlags::Client | D2RL::PluginFlags::NativeHooks,
};

// One line per right-stick push, once every reader has had its turn, naming
// the one that took it. Four readers claim from the same latch in the order
// below and only one can win, so a push taken by a reader with nothing to say
// is spent in silence -- and that is what the player hears as a push that did
// not fire. Nothing recorded which reader won until this line.
void LogRightStickPush(const D2RL::PluginContext* context) {
	using D2RAccess::InputDirection::StickPush;
	const auto record = D2RAccess::InputDirection::TakePushRecord();
	if (record.push == StickPush::None) return;
	D2RAccess::AsyncLog::InfoF(context, "[stick] %s -> %s",
		D2RAccess::InputDirection::PushName(record.push),
		record.claimant ? record.claimant : "nobody, a later push replaced it");
}

// Which part of a UI update took the time, for an update of 30 ms or more,
// and the worst update of every five seconds from 8 ms:
// the mod's work runs on the game's own thread, so the game waits for it.
// One line a second at most (the user, 2026-09-30: "slight lag when
// navigating any inventory screen"; HANDOFF).
template<size_t MostParts>
class Laps {
public:
	explicit Laps(const D2RL::PluginContext* context)
		: context_(context), checks_(D2RAccess::NativeMemory::Checks()), start_(Clock::now()), last_(start_) {}
	Laps(const Laps&) = delete;
	Laps& operator=(const Laps&) = delete;
	void operator()(const char* name) {
		const auto now = Clock::now();
		if (count_ < MostParts) parts_[count_++] = {name, Ms(last_, now)};
		last_ = now;
	}
	~Laps() {
		const auto now = Clock::now();
		const double total = Ms(start_, now);
		NoteWorst(now, total);
		if (total < SlowMs) return;
		++slow_;
		if (now - reported_ < std::chrono::seconds(1)) return;
		reported_ = now;
		std::sort(parts_.begin(), parts_.begin() + count_, [](const Part& a, const Part& b) { return a.ms > b.ms; });
		char list[2048]{};
		size_t used = 0;
		for (size_t i = 0; i < count_ && parts_[i].ms >= 1; ++i) {
			const int written = std::snprintf(list + used, sizeof(list) - used, "%s%s %.1f", used ? ", " : "", parts_[i].name, parts_[i].ms);
			if (written < 0 || static_cast<size_t>(written) >= sizeof(list) - used) break;
			used += static_cast<size_t>(written);
		}
		const auto checks = D2RAccess::NativeMemory::Checks();
		D2RAccess::AsyncLog::WarnF(context_, "[pump] update of %.1f ms (%u of 30 ms or more since the last line), %llu page checks taking %.1f ms: %s",
			total, slow_, static_cast<unsigned long long>(checks.count - checks_.count), checks.ms - checks_.ms,
			used ? list : "no part over 1 ms");
		slow_ = 0;
	}
private:
	using Clock = std::chrono::steady_clock;
	static double Ms(Clock::time_point from, Clock::time_point to) { return std::chrono::duration<double, std::milli>(to - from).count(); }
	static constexpr double SlowMs = 30;
	// Half a frame at 60 fps: a shorter stall that recurs is still felt as lag.
	static constexpr double NoticeMs = 8;
	static constexpr auto WorstWindow = std::chrono::seconds(5);
	struct Part { const char* name = ""; double ms = 0; };
	// The worst update of each window, with its longest part.
	void NoteWorst(Clock::time_point now, double total) {
		if (total > worst_.ms) {
			worst_ = {"", total};
			worstPart_ = *std::max_element(parts_.begin(), parts_.begin() + count_, [](const Part& a, const Part& b) { return a.ms < b.ms; });
		}
		if (now - windowStart_ < WorstWindow) return;
		if (worst_.ms >= NoticeMs)
			D2RAccess::AsyncLog::InfoF(context_, "[pump] worst update in the last %lld s: %.1f ms, longest part %s %.1f ms",
				static_cast<long long>(std::chrono::duration_cast<std::chrono::seconds>(now - windowStart_).count()),
				worst_.ms, worstPart_.name, worstPart_.ms);
		windowStart_ = now;
		worst_ = worstPart_ = {};
	}
	const D2RL::PluginContext* context_;
	D2RAccess::NativeMemory::PageChecks checks_;
	Clock::time_point start_, last_;
	std::array<Part, MostParts> parts_{};
	size_t count_ = 0;
	static inline Clock::time_point reported_{};
	static inline unsigned slow_ = 0;
	static inline Clock::time_point windowStart_{};
	static inline Part worst_{}, worstPart_{};
};

D2RAccess::CallbackFault g_notice = D2RAccess::CallbackFault::None;
void OnUiFault(const D2RL::PluginContext*, D2RAccess::CallbackFault fault) noexcept {
	D2RAccess::KeyboardService::CancelAfterFault();
	g_notice = fault;
}

using namespace D2RAccess;
using ServiceTable::HoldsNothing;
using ServiceTable::Start;
using ServiceTable::Tick;
using ServiceTable::Update;

// Input is sampled first, so a value message arriving this update can be attributed to the press that caused it.
void SampleInput(Update& update) {
	InputDirection::Poll();
	if (InputDirection::Pressed()) {
		ScreenReader::Pressed();
		PlaceSpeech::Shared().Pressed();
	}
	CloseCause::Tick(update.now);
	// The mod's BACK combinations are play's alone; in a menu the game has them. Every update, whatever else is
	// off: without it no BACK chord is kept from the game.
	PadFilter::Claim(update.context, GameSession::Now().ready && PlayScreen::InPlay());
}
void Navigate(Update& update) { if (!MenuNavigation::Tick(update.context)) SkillNavigation::Tick(update.context); }
void EndNavigation() { SkillNavigation::Reset(); MenuNavigation::Reset(); }
void ReadGameText(Update& update) { update.uiOwnsSpeech = GameTextReader::Tick(update.context); }
void TrackFocus(Update& update) { if (!update.uiOwnsSpeech) FocusTracker::Tick(update.context); }
void NotePush(Update& update) { LogRightStickPush(update.context); }

std::string_view SpeechLocale() { return Strings::LocaleCode(Strings::Selected()); }
bool StartLocalization(const D2RL::PluginContext* context, bool) {
	const bool there = Localization::Initialize(context);
	Localization::DetectSpeechLanguage(context);
	return there;
}
bool LoadDescriptions(const D2RL::PluginContext* context, bool) {
	Descriptions::Load(context, Descriptions::OpenBundled(context), SpeechLocale);
	return true;
}
bool LoadAudioDescription(const D2RL::PluginContext* context, bool) {
	AudioDescription::Load(context, AudioDescription::OpenBundled(context), SpeechLocale);
	return true;
}
bool g_speaking = false;
bool StartSpeech(const D2RL::PluginContext* context, bool) {
	// Before Initialize so its [speech]/[prism] lines are logged (Initialize preserves the
	// context across its own Shutdown), and again after: a failed attempt's Shutdown clears it.
	ScreenReader::LogTo(context);
	g_speaking = TestMode::On() ? ScreenReader::InitializeSilent() : ScreenReader::Initialize(context->pluginDirectory);
	ScreenReader::LogTo(context);
	if (g_speaking && TestMode::On()) AsyncLog::Info(context, "[test] PRISM is left out: nothing is spoken, only logged.");
	else if (g_speaking) AsyncLog::InfoF(context, "PRISM ready, backend: %s", ScreenReader::BackendName());
	else AsyncLog::ErrorF(context, "%s: %s", Strings::Current().screenReaderMissing, ScreenReader::LastError());
	return g_speaking;
}
bool StartWaypoints(const D2RL::PluginContext* context, bool) {
	if (!NativeWaypoints::Initialize(context)) return false;
	NativeUi::SetFocusState(&NativeWaypoints::FocusWords);
	return true;
}

// Every service: its tick, its start and end, and what the log says when it does not start. The rows stand in the
// order of an update, and StartOrder below is the order of starting; ending goes up that.
constexpr ServiceTable::Row Services[] = {
	{"InputDirection", SampleInput, nullptr, InputDirection::Shutdown},
	// Before every reader, so that all of them see the same panels: the game's, held against the messages.
	{"PanelList", Tick<PanelList::Tick>},
	{"PanelAudit", Tick<PanelAuditService::Tick>},
	// Before every reader: a window is named before what stands in it. UiMessageMonitor records for it and ends it.
	{"WindowAnnouncer", Tick<WindowAnnouncer::Tick>},
	// While the tutorial's question is open, this update's input is its own, before any reader's.
	{"TutorialOffer", Tick<TutorialOffer::Tick>},
	{"FirstOrder", Tick<FirstOrder::Tick>}, // before whatever a test orders; nothing without test mode
	// Before the keys: it presses them in the name of a test. Without test mode it does nothing, not even start.
	{"TestDriver", Tick<TestDriver::Tick>, Start<TestDriver::Register>, TestDriver::Unregister, nullptr, ServiceTable::Vital},
	// Before every reader: a key posts the gesture a reader takes this same update.
	{"KeyboardService", Tick<KeyboardService::Tick>, Start<KeyboardService::Register>, KeyboardService::Unregister,
		"[keyboard] Keyboard play unavailable.", ServiceTable::Panels},
	{"NativePadApproach", Tick<NativePadApproach::Tick>},
	{"KeyboardMenu", Tick<KeyboardMenu::Tick>, nullptr, KeyboardMenu::Reset, nullptr, ServiceTable::Panels},
	// Before the readers: the amount that moved is told, and then what is left of it read.
	{"SkillPadAsk", Tick<SkillPadAsk::Tick>},
	{"GoldMoved", Tick<GoldMoved::Tick>},
	{"HireNews", Tick<HireNews::Tick>},
	{"BeltFill", Tick<BeltFill::Tick>, nullptr, BeltFill::Reset},
	{"MenuNavigation/SkillNavigation", Navigate, Start<MenuNavigation::Initialize>, EndNavigation, nullptr, ServiceTable::Panels},
	{"GameTextReader", ReadGameText, Start<GameTextReader::Register>, GameTextReader::Unregister,
		"[text] Gameplay lifecycle unavailable; in-game text reading disabled."},
	{"FocusTracker", TrackFocus},
	{"ItemHandReader", Tick<ItemHandReader::Tick>},
	{"ProgressService", Tick<ProgressService::Tick>, nullptr, [] { ProgressService::Reset(); }},
	{"MultiplayerReader", Tick<MultiplayerReader::Tick>, Start<MultiplayerReader::Initialize>, MultiplayerReader::Reset},
	// After the focus tracker, so landing on a strip is its announcement and
	// only a later move along the strip is this one's.
	{"TabHighlight", Tick<TabHighlight::Tick>},
	{"MultiplayerPart", Tick<MultiplayerPart::Tick>},
	{"TextField", Tick<TextField::Tick>},
	{"GoldPart", Tick<GoldPart::Tick>},
	{"GridEdgeService", Tick<GridEdgeService::Tick>},
	{"AutoDetail", Tick<AutoDetail::Tick>},
	{"FailureReader", Tick<FailureReader::Tick>},
	{"ModalReader", Tick<ModalReader::Tick>},
	{"QuestionReader", [](ServiceTable::Update& update) { QuestionReader::Tick(update.context, ModalReader::KeyMenu()); }},
	// After every reader of menus: the cursor names what they found no words for.
	{"MenuCursorService", Tick<MenuCursorService::NameIfSilent>},
	{"CreditsReader", Tick<CreditsReader::Tick>},
	{"WidgetProbe", Tick<WidgetProbe::Tick>},
	{"UiMessageMonitor", nullptr, Start<UiMessageMonitor::Register>, UiMessageMonitor::Unregister,
		"UI message listener could not be registered.", ServiceTable::Vital},
	{"LegacyGraphics", Tick<LegacyGraphics::Tick>},
	{"AudioDescription", Tick<AudioDescription::Tick>, LoadAudioDescription, HoldsNothing},
	{"NativeWidgets", Tick<NativeWidgets::Tick>, Start<NativeWidgets::Initialize>, HoldsNothing},
	{"QuestService", Tick<QuestService::Tick>, Start<QuestService::Register>, QuestService::Unregister, "[quest] Quest lifecycle unavailable."},
	{"TutorialService", Tick<TutorialService::Tick>, Start<TutorialService::Register>, TutorialService::Unregister, "[tutorial] Tutorial unavailable."},
	{"RoomService", Tick<RoomService::Tick>, Start<RoomService::Register>, RoomService::Unregister, "[room] Room exit announcements unavailable."},
	{"PlaceService", Tick<PlaceService::Tick>, Start<PlaceService::Register>, PlaceService::Unregister, "[places] Named places unavailable."},
	{"TerrainService", Tick<TerrainService::Tick>, Start<TerrainService::Register>, TerrainService::Unregister, "[terrain] Terrain overview unavailable."},
	{"KnownGroundService", Tick<KnownGroundService::Tick>}, // KeyboardService starts and ends it
	{"WallSlideService", Tick<WallSlideService::Tick>, Start<WallSlideService::Register>, WallSlideService::Unregister},
	{"GroundItemService", Tick<GroundItemService::Tick>, Start<GroundItemService::Register>, GroundItemService::Unregister,
		"[items] Ground item lifecycle unavailable."},
	{"MapSurveyService", Tick<MapSurveyService::Tick>, Start<MapSurveyService::Register>, MapSurveyService::Unregister, "[survey] Map catalogue unavailable."},
	{"AutomapService", Tick<AutomapService::Tick>, Start<AutomapService::Register>, AutomapService::Unregister, "[automap] Automap reader unavailable."},
	{"NpcService", Tick<NpcService::Tick>, Start<NpcService::Register>, NpcService::Unregister,
		"[scan] Entity scan lifecycle unavailable."},
	{"EntityCueService", Tick<EntityCueService::Tick>, Start<EntityCueService::Register>, EntityCueService::Unregister,
		"[entity-cues] Entity cue lifecycle unavailable."},
	{"OwnDropsService", Tick<OwnDropsService::Tick>, nullptr, OwnDropsService::Reset},
	{"AreaDescription", Tick<AreaDescription::Tick>, nullptr, AreaDescription::Reset},
	{"NavigationModeService", Tick<NavigationModeService::Tick>, Start<NavigationModeService::Register>, NavigationModeService::Unregister},
	{"RouteDescription", Tick<RouteDescription::Tick>, Start<RouteDescription::Register>, RouteDescription::Unregister},
	{"SkillBarService", Tick<SkillBarService::Tick>, Start<SkillBarService::Register>, SkillBarService::Unregister, "[skill-bar] LT bar reading unavailable."},
	{"SkillHotkeyService", Tick<SkillHotkeyService::Tick>, Start<SkillHotkeyService::Register>, SkillHotkeyService::Unregister,
		"[skill-hotkey] Keyboard skill announcements unavailable.", ServiceTable::Hooks},
	{"VitalsService", Tick<VitalsService::Tick>, Start<VitalsService::Register>, VitalsService::Unregister,
		"[vitals] Life, mana and equipment announcements unavailable."},
	{"BossLifeService", Tick<BossLifeService::Tick>, Start<BossLifeService::Register>, BossLifeService::Unregister, "[boss-life] Boss life unavailable."},
	{"InventoryArrivalService", Tick<InventoryArrivalService::Tick>, Start<InventoryArrivalService::Register>, InventoryArrivalService::Unregister},
	{"WeaponSwapService", Tick<WeaponSwapService::Tick>, Start<WeaponSwapService::Register>, WeaponSwapService::Unregister,
		"[weapon-swap] Weapon swap announcements unavailable."},
	{"TradeService", Tick<TradeService::Tick>, Start<TradeService::Register>, TradeService::Unregister, "[trade] Trade announcements unavailable."},
	{"FocusProbe", Tick<FocusProbe::Tick>},
	{"UpdatePaceLog", Tick<UpdatePaceLog::Tick>},
	{"SkillTextProbe", Tick<SkillTextProbe::Tick>, Start<SkillTextProbe::Register>, HoldsNothing},
	// Once every reader has had its turn at the stick.
	{"LogRightStickPush", NotePush},
	{"News", Tick<News::Tick>, Start<News::Register>, News::Unregister, "[news] Its session listener failed."},
	// What an update showed and said is measured once all of it is done; nothing without test mode.
	{"CommandLog", Tick<CommandLog::Tick>, Start<CommandLog::Register>, CommandLog::Unregister},
	{"HostView", Tick<HostView::Tick>, Start<HostView::Register>, HoldsNothing},
	{"AnswerLog", Tick<AnswerLog::Tick>},
	// The last of all: what a test's command has done in this update is in the log before its answer.
	{"TestAnswer", Tick<TestDriver::AfterUpdate>},

	// Without work of their own in an update.
	{"Localization", nullptr, StartLocalization, Localization::Shutdown, "Localization service unavailable; panel titles will use internal names."},
	{"Descriptions", nullptr, LoadDescriptions, HoldsNothing},
	{"ScreenReader", nullptr, StartSpeech, ScreenReader::Shutdown},
	{"NativeButtons", nullptr, Start<NativeButtons::Initialize>, HoldsNothing},
	{"NativeBelt", nullptr, Start<NativeBelt::Initialize>, HoldsNothing},
	{"NativeHover", nullptr, Start<NativeHover::Initialize>, HoldsNothing},
	{"NativeHitChance", nullptr, Start<NativeHitChance::Initialize>, HoldsNothing},
	{"NativeWaypoints", nullptr, StartWaypoints, HoldsNothing},
	{"NativeQuestFlags", nullptr, Start<NativeQuestFlags::Initialize>, HoldsNothing},
	{"NativeEclipse", nullptr, Start<NativeEclipse::Initialize>, HoldsNothing},
	{"GameSession", nullptr, Start<GameSession::Register>, GameSession::Unregister,
		"[session] The game's events are unavailable: nothing that depends on being in a game will work."},
	{"NativeCairn", nullptr, Start<NativeCairn::Register>, NativeCairn::Unregister, "[cairn] Scroll order capture unavailable.", ServiceTable::Hooks},
	// The loader takes their code hooks back itself.
	{"NativeTooltips", nullptr, Start<NativeTooltips::Initialize>, HoldsNothing, nullptr, ServiceTable::Hooks},
	{"NativePointer", nullptr, Start<NativePointer::Initialize>, HoldsNothing, nullptr, ServiceTable::Hooks},
	{"NativeTextBox", nullptr, Start<NativeTextBox::Initialize>, HoldsNothing},
	// Not an inline hook, but it changes what the game reads, so it goes
	// with them: the face buttons pressed with BACK kept from the game in play.
	{"PadFilter", nullptr, Start<PadFilter::Install>, PadFilter::Remove, nullptr, ServiceTable::Hooks},
	{"DeathPlaceService", nullptr, Start<DeathPlaceService::Register>, DeathPlaceService::Unregister},
	{"Widgets", nullptr, Start<Widgets::Initialize>, Widgets::Shutdown, "Widget service unavailable; focus tracking disabled."},
};

// Not the order of an update: what others stand on is started first and ended last, and those that listen to the
// game's events are told of them in this order.
constexpr const char* StartOrder[] = {
	"Localization", "Descriptions", "AudioDescription", "ScreenReader", "TestDriver", "CommandLog", "HostView", "UiMessageMonitor", "InputDirection", "ProgressService",
	"NativeWidgets", "NativeButtons", "NativeBelt", "MultiplayerReader", "MenuNavigation/SkillNavigation", "NativeHover",
	"NativeHitChance", "NativeWaypoints", "NativeQuestFlags", "NativeEclipse",
	"GameSession", "News", "NativeCairn", "NativeTooltips", "NativePointer", "NativeTextBox", "PadFilter",
	"TradeService", "WallSlideService", "GroundItemService", "AutomapService", "NpcService", "EntityCueService",
	"NavigationModeService", "RouteDescription", "RoomService", "DeathPlaceService", "PlaceService", "BossLifeService",
	"TutorialService", "InventoryArrivalService", "TerrainService", "GameTextReader", "QuestService", "MapSurveyService",
	"VitalsService", "SkillBarService", "WeaponSwapService", "SkillHotkeyService", "SkillTextProbe", "AreaDescription", "OwnDropsService", "KeyboardService", "KeyboardMenu", "BeltFill",
	"Widgets",
};

static_assert(ServiceTable::EveryStartEnds(Services), "a service is started and never ended");
static_assert(ServiceTable::Complete(Services, StartOrder), "StartOrder must name every row with a start or an end, once");
static_assert(ServiceTable::Find(Services, "InputDirection") == 0, "every reader of an update stands on the input it samples");
static_assert(ServiceTable::Before(Services, "KeyboardService", "KeyboardMenu", "MenuNavigation/SkillNavigation", "GameTextReader",
	"MapSurveyService", "RouteDescription", "SkillHotkeyService"), "a key posts what these take in the same update");
static_assert(ServiceTable::Before(Services, "FirstOrder", "TestDriver"), "nothing a test orders comes before it");
static_assert(ServiceTable::Before(Services, "TestDriver", "KeyboardService"), "a test's key is answered in the update it is pressed in");
static_assert(ServiceTable::Before(Services, "News", "CommandLog", "AnswerLog"), "an update is measured with all that it said");
static_assert(ServiceTable::Before(Services, "AnswerLog", "TestAnswer"), "a test's next command belongs to the next update");
static_assert(ServiceTable::Before(Services, "News", "TestAnswer"), "a test is answered after all that is said in an update");
static_assert(ServiceTable::Before(Services, "GameTextReader", "FocusTracker", "TabHighlight", "QuestService", "TutorialService",
	"GroundItemService", "MapSurveyService", "NpcService", "SkillHotkeyService"), "these ask whether it has the speech");
static_assert(ServiceTable::Before(Services, "PanelList", "PanelAudit", "WindowAnnouncer"), "every reader asks which panels are open");
static_assert(ServiceTable::Before(Services, "WindowAnnouncer", "KeyboardMenu", "GameTextReader", "FocusTracker", "ModalReader", "QuestionReader"),
	"a window's title comes before what stands in it");
static_assert(ServiceTable::Before(Services, "HireNews", "GameTextReader", "MenuCursorService"), "the townsperson's line waits for it");
static_assert(ServiceTable::Before(Services, "KeyboardMenu", "SkillPadAsk"), "the keyboard takes the menu back from a pad first, which drops its question");
static_assert(ServiceTable::Before(Services, "KeyboardMenu", "GoldMoved", "GameTextReader", "FocusTracker", "QuestionReader", "MenuCursorService"),
	"the cursor names what no reader has");
static_assert(ServiceTable::Before(Services, "FocusTracker", "TabHighlight"), "landing on a strip is the focus tracker's to say");
static_assert(ServiceTable::Before(StartOrder, "ScreenReader", "UiMessageMonitor", "GameSession", "TutorialService", "KeyboardService"),
	"whatever can speak ends before speech does");
static_assert(ServiceTable::Before(Services, "LogRightStickPush", "News"), "it chooses among all that an update found");
static_assert(ServiceTable::Before(StartOrder, "GameSession", "News", "NativeCairn", "GroundItemService", "NpcService", "EntityCueService",
	"RoomService", "PlaceService", "BossLifeService", "TutorialService", "TerrainService", "GameTextReader", "QuestService",
	"MapSurveyService", "VitalsService", "KeyboardService"), "these listen to the game's events");
static_assert(ServiceTable::Before(StartOrder, "GroundItemService", "AutomapService"), "it finds the player through their verified roots");
static_assert(ServiceTable::Before(StartOrder, "SkillBarService", "SkillHotkeyService"), "it needs the skill bar's reader");

// One UI update.
void OnUiTick(const D2RL::PluginContext* context) {
	Laps<ServiceTable::Ticking(Services)> lap(context);
	// One pass for the whole update: a page's permission is asked of Windows
	// once, not once a read. Half the readers opened no scope of their own
	// (the play test five services make every update, the ground items, the
	// world snapshot), and each of their reads was a VirtualQuery of its own,
	// 0.3-0.5 microseconds apiece (measured offline 2026-10-01). Every copy is
	// still guarded, and a fault drops what the pass had remembered.
	const NativeMemory::ReadScope pages;
	const PlayScreen::Update inPlay;
	// Speak on a later attempt, after the failed snapshot has unwound. Failure
	// to allocate this message leaves it pending and is contained by the pump.
	if (g_notice != CallbackFault::None) {
		const auto& strings = Strings::Current();
		News::Note(News::Kind::Mod, g_notice == CallbackFault::Allocation ? strings.faultMemory : strings.faultAction);
		g_notice = CallbackFault::None;
	}
	Update update{.context = context, .now = GetTickCount64()};
	ServiceTable::RunUpdate(Services, update, [&](const ServiceTable::Row& row) {
		if (row.traits & ServiceTable::Panels) PlayScreen::AskAgain();
		lap(row.name);
	});
}

auto TextCommand(D2R::Game::Client*, const D2RL::ConsoleCommandContext* command, void*) noexcept -> D2RL::ConsoleCommandResult {
	if (!command || !command->plugin) return D2RL::ConsoleCommandResult::Failed;
	const std::string_view args(command->args ? command->args : "", command->args ? command->argsLength : 0);
	if (args == "on") D2RAccess::GameTextReader::SetEnabled(true);
	else if (args == "off") D2RAccess::GameTextReader::SetEnabled(false);
	else if (args == "repeat") D2RAccess::GameTextReader::RequestRepeat();
	else if (args == "dump") D2RAccess::GameTextReader::RequestDump();
	else return D2RL::ConsoleCommandResult::InvalidArguments;
	return D2RL::ConsoleCommandResult::Handled;
}

// Raw bytes of the FOCUSED widget, unlike access-probe above, which logs the
// strings of a widget named by path. Used to derive an offset the SDK does not
// expose (a checkbox's checked flag, a dropdown's selected row) by comparing
// the same control in two states.
auto BytesCommand(D2R::Game::Client*, const D2RL::ConsoleCommandContext* command, void*) noexcept -> D2RL::ConsoleCommandResult {
	if (command == nullptr || command->plugin == nullptr) {
		return D2RL::ConsoleCommandResult::Failed;
	}
	const std::string_view args(command->args ? command->args : "", command->args ? command->argsLength : 0);
	if (args == "on") D2RAccess::WidgetProbe::SetEnabled(true);
	else if (args == "off") D2RAccess::WidgetProbe::SetEnabled(false);
	else if (args == "once") D2RAccess::WidgetProbe::RequestOnce();
	else if (args == "again") D2RAccess::WidgetProbe::Rearm();
	else return D2RL::ConsoleCommandResult::InvalidArguments;
	return D2RL::ConsoleCommandResult::Handled;
}

auto SkillGridCommand(D2R::Game::Client*, const D2RL::ConsoleCommandContext* command, void*) noexcept -> D2RL::ConsoleCommandResult {
	if (!command || !command->plugin) return D2RL::ConsoleCommandResult::Failed;
	const std::string_view args(command->args ? command->args : "", command->args ? command->argsLength : 0);
	if (args == "on") D2RAccess::SkillNavigation::SetEnabled(true);
	else if (args == "off") D2RAccess::SkillNavigation::SetEnabled(false);
	else return D2RL::ConsoleCommandResult::InvalidArguments;
	return D2RL::ConsoleCommandResult::Handled;
}

// Console: "access-probe Panel/Child/Child" logs the engine strings inside
// that widget's native object.
auto ProbeCommand(D2R::Game::Client*, const D2RL::ConsoleCommandContext* command, void*) noexcept -> D2RL::ConsoleCommandResult {
	if (command == nullptr || command->plugin == nullptr) {
		return D2RL::ConsoleCommandResult::Failed;
	}
	if (command->args == nullptr || command->argsLength == 0) {
		return D2RL::ConsoleCommandResult::InvalidArguments;
	}
	std::vector<std::string> steps;
	std::string_view         rest(command->args, command->argsLength);
	while (!rest.empty()) {
		const size_t slash = rest.find('/');
		steps.emplace_back(rest.substr(0, slash));
		rest = slash == std::string_view::npos ? std::string_view {} : rest.substr(slash + 1);
	}
	const std::string panel = steps.front();
	steps.erase(steps.begin());
	D2RAccess::NativeWidgets::RequestProbe(panel, steps, 0);
	return D2RL::ConsoleCommandResult::Handled;
}

// Console: "access-say <text>" speaks the text through the screen reader.
auto SayCommand(D2R::Game::Client*, const D2RL::ConsoleCommandContext* command, void*) noexcept -> D2RL::ConsoleCommandResult {
	if (command == nullptr || command->plugin == nullptr) {
		return D2RL::ConsoleCommandResult::Failed;
	}
	if (command->args == nullptr || command->argsLength == 0) {
		return D2RL::ConsoleCommandResult::InvalidArguments;
	}
	D2RAccess::ScreenReader::Speak(command->args, true);
	return D2RL::ConsoleCommandResult::Handled;
}

// Console: "access-dump-code" writes the in-memory .text section for offline analysis.
auto DumpCodeCommand(D2R::Game::Client*, const D2RL::ConsoleCommandContext* command, void*) noexcept -> D2RL::ConsoleCommandResult {
	if (command == nullptr || command->plugin == nullptr) {
		return D2RL::ConsoleCommandResult::Failed;
	}
	// "image" writes the whole mapping; bare or "text" keeps the .text-only
	// dump the fingerprint tooling reads, so neither call site changes size
	// under the other one's feet.
	const std::string_view args(command->args ? command->args : "", command->args ? command->argsLength : 0);
	const bool ok = args == "image" ? D2RAccess::CodeDump::EnsureImageDumped(command->plugin)
		: D2RAccess::CodeDump::EnsureDumped(command->plugin);
	return ok ? D2RL::ConsoleCommandResult::Handled : D2RL::ConsoleCommandResult::Failed;
}

// Console: "access-itemlog on|off" writes each item tooltip to the log, once
// per item. Off by default: it is diagnosis, and logged per poll it once filled
// a session's log to 12 MB.
auto ItemLogCommand(D2R::Game::Client*, const D2RL::ConsoleCommandContext* command, void*) noexcept -> D2RL::ConsoleCommandResult {
	if (command == nullptr || command->plugin == nullptr) {
		return D2RL::ConsoleCommandResult::Failed;
	}
	const char* args = command->args != nullptr ? command->args : "";
	if (std::strcmp(args, "on") == 0) {
		D2RAccess::InteractionReader::SetItemLogging(true);
	} else if (std::strcmp(args, "off") == 0) {
		D2RAccess::InteractionReader::SetItemLogging(false);
	} else {
		return D2RL::ConsoleCommandResult::InvalidArguments;
	}
	command->plugin->WriteConsoleMessage(D2RAccess::InteractionReader::ItemLogging() ? "Item tooltip log on" : "Item tooltip log off");
	return D2RL::ConsoleCommandResult::Handled;
}

// Console: "access-trace on|off" toggles logging of every UI message.
auto TraceCommand(D2R::Game::Client*, const D2RL::ConsoleCommandContext* command, void*) noexcept -> D2RL::ConsoleCommandResult {
	if (command == nullptr || command->plugin == nullptr) {
		return D2RL::ConsoleCommandResult::Failed;
	}
	const char* args = command->args != nullptr ? command->args : "";
	if (std::strcmp(args, "on") == 0) {
		D2RAccess::UiMessageMonitor::SetTraceEnabled(true);
		D2RAccess::FocusTracker::SetDiagnosticsEnabled(true);
	} else if (std::strcmp(args, "off") == 0) {
		D2RAccess::UiMessageMonitor::SetTraceEnabled(false);
		D2RAccess::FocusTracker::SetDiagnosticsEnabled(false);
	} else {
		return D2RL::ConsoleCommandResult::InvalidArguments;
	}
	command->plugin->WriteConsoleMessage(D2RAccess::UiMessageMonitor::IsTraceEnabled() ? "UI message trace on" : "UI message trace off");
	return D2RL::ConsoleCommandResult::Handled;
}

// Said behind the title's announcement, which the game's own window read would cut off here: the release, so a
// tester knows which build they run (CMake: D2R_ACCESS_RELEASE), and what a failed check switched off.
void AnnounceAtTitle(const D2RL::PluginContext* context) {
	const auto& strings = D2RAccess::Strings::Current();
	const auto failed = D2RAccess::FeatureReport::Noted();
	std::string tags;
	for (const auto& tag : failed) {
		if (!tags.empty()) tags += ", ";
		tags += tag;
		if (!D2RAccess::FeatureReport::Find(tag)) D2RAccess::AsyncLog::WarnF(context, "[features] %s has no feature of its own to be said as", tag.c_str());
	}
	const auto off = D2RAccess::FeatureReport::Phrase(strings, failed);
	if (failed.empty()) D2RAccess::AsyncLog::Info(context, "[features] Every check passed; nothing is off.");
	else D2RAccess::AsyncLog::WarnF(context, "[features] Failed: %s -> \"%s\"", tags.c_str(), off.c_str());
	char loaded[200]{};
	std::snprintf(loaded, sizeof(loaded), "%s. %s", strings.pluginLoaded, *D2RAccessRelease ? D2RAccessRelease : strings.developmentBuild);
	D2RAccess::TitleScreen::SetAnnouncement(loaded, off);
}

}

D2RL_PLUGIN_EXPORT auto D2RLoaderGetPluginInfo() noexcept -> const D2RL::PluginInfo* {
	return &PluginInfo;
}

D2RL_PLUGIN_EXPORT auto D2RLoaderLoadPlugin(const D2RL::PluginContext* context) noexcept -> bool {
	if (context == nullptr) {
		return false;
	}

	// Before anything that asks about the player's keys, window, saves or screen reader.
	TestMode::Read();
	if (TestMode::On() && !TestMode::Asked()) {
		TestDriver::Refuse(context, "the value of D2R_ACCESS_TEST is not one the runner writes");
		return false;
	}
	if (!D2RAccess::AsyncLog::Initialize()) return false;

	// The native readers depend on what this loader build resolves, so every log
	// starts by naming it: a report that opens with the loader is one nobody has
	// to reconstruct afterwards.
	const char* build = D2RL::GetBuildVersion(context);
	const char* name  = D2RL::GetBuildName(context);
	D2RAccess::AsyncLog::InfoF(context, "d2r-access %s (%s) on game %s%s%s, loader %s (plugin ABI %u)", PluginInfo.version,
		*D2RAccessRelease ? D2RAccessRelease : "local build",
		build != nullptr ? build : "of unknown build", name != nullptr ? " " : "", name != nullptr ? name : "",
		D2RAccess::CoreSlots::LoaderVersion(), static_cast<unsigned>(PluginInfo.abiVersion));

	// The native switch disables code hooks and input filtering together;
	// readers that only inspect memory remain available.
	const bool nativeHooks = ModConfig::ReadEnabled(context, "[native]").value_or(true);
	if (!nativeHooks) AsyncLog::Warn(context, "[native] code hooks disabled by config: no tooltip, cursor or movement hook this session.");
	if (!ServiceTable::Begin(Services, StartOrder, context, nativeHooks, [&](const ServiceTable::Row& row, bool threw) {
		if (threw) AsyncLog::ErrorF(context, "[services] %s threw as it was started.", row.name);
		if (!row.missing) return;
		((row.traits & ServiceTable::Vital) ? AsyncLog::Error : AsyncLog::Warn)(context, row.missing);
	})) {
		AsyncLog::Shutdown();
		return false;
	}
	// Every check has run by now.
	if (g_speaking) AnnounceAtTitle(context);
	AsyncLog::InfoF(context, "[services] %zu started or ready to end, %zu in each update.", std::size(StartOrder), ServiceTable::Ticking(Services));
	if (Widgets::IsAvailable() && !UiThreadPump::Start(context, OnUiTick, OnUiFault))
		AsyncLog::Warn(context, "Thread service unavailable; focus tracking disabled.");

	(void)context->RegisterConsoleCommand("access-say", SayCommand, "Speak text through the screen reader.");
	(void)context->RegisterConsoleCommand("access-trace", TraceCommand, "Toggle logging of every UI message (on|off).");
	(void)context->RegisterConsoleCommand("access-itemlog", ItemLogCommand, "Log each item tooltip once per item (on|off, off by default).");
	(void)context->RegisterConsoleCommand("access-dump-code", DumpCodeCommand, "Write the in-memory code next to the plugin: (text)|image.");
	(void)context->RegisterConsoleCommand("access-probe", ProbeCommand, "Log the strings inside a native widget (Panel/Child/...).");
	(void)context->RegisterConsoleCommand("access-text", TextCommand, "In-game text: on|off|repeat|dump (visible native tree).");
	(void)context->RegisterConsoleCommand("access-bytes", BytesCommand, "Focused-widget byte dump: on|off|once|again.");
	(void)context->RegisterConsoleCommand("access-skill-grid", SkillGridCommand, "D-pad skill grid: on|off.");
	// Armed from the config file because the developer console cannot be opened
	// outside a loaded game, and the screens worth dumping are the ones where it
	// cannot: character select and character create.
	if (D2RAccess::ModConfig::ReadEnabled(context, "[dump]").value_or(false)) {
		if (D2RAccess::CodeDump::EnsureImageDumped(context)) {
			D2RAccess::AsyncLog::Info(context, "[dump] whole-image dump present next to the plugin.");
		} else {
			D2RAccess::AsyncLog::Warn(context, "[dump] whole-image dump failed; see the error above.");
		}
	}
	if (D2RAccess::ModConfig::ReadEnabled(context, "[probe]").value_or(false)) {
		D2RAccess::WidgetProbe::SetEnabled(true);
		D2RAccess::AsyncLog::Info(context, "[probe] armed from config.");
	}
	D2RAccess::AsyncLog::Info(context, "d2r-access loaded.");
	return true;
}

D2RL_PLUGIN_EXPORT void D2RLoaderUnloadPlugin() noexcept {
	D2RAccess::UiThreadPump::Stop(); // first: no update may find a service ended
	ServiceTable::End(Services, StartOrder);
	D2RAccess::AsyncLog::Shutdown();
}
