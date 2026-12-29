#include "vitals_service.h"
#include "vitals_parts.h"
#include "async_log.h"
#include "charge_chord.h"
#include "game_session.h"
#include "input_actions.h"
#include "input_direction.h"
#include "low_life_audio.h"
#include "mercenary_stats.h"
#include "native_memory.h"
#include "native_status.h"
#include "native_widgets.h"
#include "radar_ui.h"
#include "screen_reader.h"
#include "service_keys.h"
#include "speech_strings.h"
#include "typing_guard.h"

#include <D2RLPlugin/context.h>
#include <D2RLPlugin/input.h>

#include <windows.h>
#include <atomic>
#include <vector>

namespace D2RAccess::VitalsService {
namespace {
enum class Command { None, On, Off, Status, Report, Life, Mana };

constexpr uint64_t OrbSampleMs = 100;         // life can fall within a single blow
constexpr uint64_t DurabilitySampleMs = 1000; // durability only creeps down

const D2RL::PluginContext* g_context = nullptr;
const D2RL::InputService*  g_input = nullptr;
std::vector<D2RL::Input::ActionHandle> g_actions;
std::atomic<Command> g_command{Command::None};
bool g_enabled = true;
bool g_statusSupported = false;
uint64_t g_nextOrb = 0, g_nextDurability = 0;

auto __cdecl OnAction(const D2RL::PluginContext*, const D2RL::Input::ActionEvent* event, void* userData) noexcept
	-> D2RL::Input::ActionResult {
	if (!D2RL::Input::HasActionEventField(event, D2RL::Input::ActionEventRequiredSize)
		|| event->kind != D2RL::Input::ActionEventKind::Pressed) {
		return D2RL::Input::ActionResult::Ignored;
	}
	// A letter typed into a text is the text's.
	if (TypingGuard::Takes(event->binding.modifier)) return D2RL::Input::ActionResult::Ignored;
	g_command = static_cast<Command>(reinterpret_cast<uintptr_t>(userData));
	return D2RL::Input::ActionResult::Handled;
}

// What was said of life, mana and gear belongs to the game it was said in.
void OnSession(const D2RL::PluginContext*, const GameSession::Event&) { Reset(); }

auto Console(D2R::Game::Client*, const D2RL::ConsoleCommandContext* command, void*) noexcept -> D2RL::ConsoleCommandResult {
	if (!command) return D2RL::ConsoleCommandResult::Failed;
	const std::string_view arg(command->args ? command->args : "", command->args ? command->argsLength : 0);
	if (arg == "on") g_command = Command::On;
	else if (arg == "off") g_command = Command::Off;
	else if (arg == "status") g_command = Command::Status;
	else if (arg == "report") g_command = Command::Report;
	else return D2RL::ConsoleCommandResult::InvalidArguments;
	return D2RL::ConsoleCommandResult::Handled;
}
}

bool StatusSupported() { return g_statusSupported; }

bool Register(const D2RL::PluginContext* context) {
	if (!context) return false;
	g_context = context;
	g_statusSupported = NativeStatus::Initialize(context);
	if (!LowLifeAudio::Start(context)) AsyncLog::Warn(context, "[vitals] low-life heartbeat not started");
	if (!ChargeChord::Start(context)) AsyncLog::Warn(context, "[vitals] charge chord not started");
	// The controller's mercenary panel draws its experience as a bar only.
	MercenaryStats::SetExperienceSource([] {
		const auto mercenary = g_statusSupported ? NativeStatus::MercenaryLife() : std::nullopt;
		return mercenary ? mercenary->experiencePercent : -1;
	});
	(void)context->RegisterConsoleCommand("access-vitals", Console, "Life, mana and broken equipment announcements: on|off|status|report.");
	if (context->QueryService(&g_input) == D2RL::ServiceQueryResult::Success
		&& D2RL::HasInputServiceField(g_input, D2RL::InputServiceRequiredSize)) {
		struct Entry { const KeyDefault& key; Command command; };
		// Z and X are the keyboard's own: each orb by itself, and no key for
		// both (the user, 2026-09-27). R is left to the game.
		for (const Entry& entry : {
			Entry{ServiceKeys::VitalsLife, Command::Life},
			Entry{ServiceKeys::VitalsMana, Command::Mana}}) {
			const auto action = Registration(entry.key, OnAction, reinterpret_cast<void*>(static_cast<uintptr_t>(entry.command)));
			D2RL::Input::ActionHandle handle = D2RL::Input::InvalidHandle;
			// Both keys are the game's own as well (Gordan.key: Z is its action 43); a refusal must show.
			const auto result = InputActions::Register(g_input, context, &action, &handle);
			if (result == D2RL::Input::Result::Success) {
				g_actions.push_back(handle);
			} else {
				AsyncLog::WarnF(context, "[vitals] %s was refused by the loader: result %u", entry.key.id, static_cast<unsigned>(result));
			}
		}
	}
	if (!GameSession::Subscribe("vitals", GameSession::Games, OnSession)) AsyncLog::Warn(context, "[vitals] Gameplay lifecycle baseline reset unavailable.");
	AsyncLog::Info(context, "[vitals] Life, mana and equipment announcements registered.");
	return true;
}

void Unregister() {
	GameSession::Unsubscribe(OnSession);
	if (g_input && g_context)
		for (auto handle : g_actions) (void)InputActions::Unregister(g_input, g_context, handle);
	g_actions.clear();
	g_input = nullptr;
	g_context = nullptr;
	g_statusSupported = false;
	g_command = Command::None;
	LowLifeAudio::Stop();
	ChargeChord::Stop();
	Reset();
}

void Reset() {
	Orbs::Reset();
	Status::Reset();
	Charges::Reset();
	Movement::Reset();
	Equipment::Reset();
	Party::Reset();
	g_nextOrb = 0;
	g_nextDurability = 0;
}

namespace {
// BACK+X on the controller, while no menu is up (the user, 2026-09-21: BACK
// alone became the modifier, "back+X: speak life+mana as it does now"). The
// user reports BACK does nothing in play, so holding it costs the game
// nothing; the X press is kept from the game during play by pad_filter.h.
bool BackRequested() {
	// Always taken, so a press made in a menu cannot be heard later.
	const bool pressed = InputDirection::TakeBackWith(InputDirection::FaceButton::X);
	return pressed && RadarUi::InPlay();
}
}

void Tick(const D2RL::PluginContext* context) {
	if (!g_context) return;
	const auto command = g_command.exchange(Command::None);
	// Always taken, so a press made in a menu is never heard later.
	if (InputDirection::TakeLeftStickClick() && RadarUi::InPlay()) Movement::Toggled();
	if (InputDirection::TakeBackWithTrigger(true) && RadarUi::InPlay()) Party::StepCompanions(context);
	if (command == Command::Life) Report(context, Asked::Life);
	else if (command == Command::Mana) Report(context, Asked::Mana);
	else if (command == Command::Report || BackRequested()) Report(context);
	if (command == Command::On || command == Command::Off) {
		g_enabled = command == Command::On;
		Reset();
	}
	// Report answers with the reading itself, so it must not also say whether
	// the automatic announcements are on.
	if (command == Command::On || command == Command::Off || command == Command::Status)
		ScreenReader::Speak(g_enabled ? Strings::Current().vitalsEnabled : Strings::Current().vitalsDisabled, true);
	if (!g_enabled || !NativeWidgets::IsAvailable()) {
		Status::Pause();
		Movement::Pause();
		Orbs::Pause();
		Charges::Pause();
		return;
	}
	const uint64_t now = GetTickCount64();
	if (now >= g_nextDurability) {
		g_nextDurability = now + DurabilitySampleMs;
		const NativeMemory::ReadScope scope;
		Equipment::Sweep(context);
	}
	if (now >= g_nextOrb) {
		g_nextOrb = now + OrbSampleMs;
		const NativeMemory::ReadScope scope;
		if (!NativeWidgets::FindPanel(HudPanel)) {
			// Outside a game the orbs do not exist: take a fresh baseline on
			// the next character instead of comparing against the last one.
			Orbs::HudGone();
			Status::Reset();
			Charges::HudGone();
			Party::HudGone();
			Movement::Reset();
		} else {
			Orbs::LogSources(context);
			const int life = Orbs::PercentOf(Orbs::Life()), mana = Orbs::PercentOf(Orbs::Mana());
			const auto playerAlert = Orbs::Update(life, mana);
			Orbs::HintUnavailable(context, life, mana);
			// Quiet in a pause, a dialogue or with the game in the background, as every cue is.
			const auto ui = RadarUi::Inspect(true);
			const bool cuesHeard = ui != RadarUi::State::Paused && ui != RadarUi::State::Dialogue;
			Status::CheckBuffs(context, now);
			Orbs::SoundLowLife(context, life, cuesHeard);
			const auto mercenaryAlert = Party::WatchMercenary(context);
			Orbs::Announce(context, playerAlert, mercenaryAlert);
			Party::Watch(context, now);
			Status::Watch(context, now);
			// The Assassin's charges as they build, and as they run out unused (a tester, 2026-11-02).
			Charges::Watch(context, now, cuesHeard);
			Status::SayFortified(context, now);
			Movement::Watch(context);
		}
	}
}

// For the keyboard's settings list (settings_list.h): the switch as it stands,
// and the same change the console command makes.
bool Enabled() { return g_enabled; }
void SetEnabled(bool enabled) { g_command = enabled ? Command::On : Command::Off; }
}
