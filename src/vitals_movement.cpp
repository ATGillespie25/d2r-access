#include "vitals_parts.h"
#include "vitals_service.h"
#include "async_log.h"
#include "native_status.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "vitals_text.h"
#include "wall_slide_service.h"

#include <string>
#include <utility>
#include <vector>

namespace D2RAccess::VitalsService {
namespace Movement {
namespace {
using VitalsText::Append;
bool g_movementAlerts = true;
Vitals::GaitTracker g_gait;
Vitals::FallMeter g_stamina{Vitals::StaminaSteps, Vitals::StaminaRearm};
bool g_runToggled = false; // L3 pressed in play since the last orb sample
uint64_t g_refusedSeen = 0; // the wall-slide hook's refused pushes, at the last orb sample

// Walking or running when the game's L3 toggle is pressed; stamina as it falls
// while running. The character's steps only keep the toggle in sync (vitals.h).
void AnnounceMovement(const D2RL::PluginContext* context, bool toggled) {
	const auto movement = NativeStatus::PlayerMovement();
	std::optional<Vitals::Gait> gait = toggled ? g_gait.Toggle() : std::nullopt;
	int stamina = -1;
	// A refused push since the last sample: the game may be forcing a walk against the wall.
	const uint64_t refused = WallSlideService::LastBlocked().attempts;
	const bool pushing = refused != g_refusedSeen;
	g_refusedSeen = refused;
	if (movement) {
		const auto observed = movement->running ? std::optional(Vitals::Gait::Run)
			: movement->walking ? std::optional(Vitals::Gait::Walk) : std::nullopt;
		const int percent = StaminaPercent(*movement);
		// Low stamina makes the game walk as well; at full or unknown it is the toggle.
		const bool rested = percent < 0 || percent > Vitals::StaminaRearm;
		// The game applies the toggle a frame or more later: this sample still shows the old gait.
		if (!toggled)
			if (const auto synced = g_gait.Observe(observed, !pushing && rested))
				AsyncLog::InfoF(context, "[vitals] movement re-synced to %s", *synced == Vitals::Gait::Run ? "run" : "walk");
		stamina = g_stamina.Update(percent);
	}
	if (!gait && stamina < 0) return;
	const auto& strings = Strings::Current();
	std::string text;
	if (stamina == 0) Append(text, strings.staminaOut);
	else if (stamina > 0) Append(text, VitalsText::Percent(strings.staminaPercent, stamina));
	if (gait) Append(text, *gait == Vitals::Gait::Run ? strings.gaitRunning : strings.gaitWalking);
	AsyncLog::InfoF(context, "[vitals] movement gait=%d stamina_alert=%d toggled=%d raw=%d/%d", gait ? static_cast<int>(*gait) : -1,
		stamina, toggled, movement ? movement->stamina : -1, movement ? movement->maxStamina : -1);
	// The toggle answers the button just pressed; the rest waits its turn.
	if (toggled) { ScreenReader::Speak(text, true); return; }
	enum : uint32_t { Stamina, Gait };
	std::vector<uint32_t> about;
	if (stamina >= 0) about.push_back(Stamina);
	if (gait) about.push_back(Gait);
	ScreenReader::Tell(text, {"movement", std::move(about)});
}
}

int StaminaPercent(const NativeStatus::Movement& movement) {
	return Vitals::Percent(movement.stamina, movement.maxStamina);
}

void Toggled() { g_runToggled = true; }

void Watch(const D2RL::PluginContext* context) {
	if (!StatusSupported()) return;
	if (g_movementAlerts) AnnounceMovement(context, g_runToggled);
	g_runToggled = false;
}

void Pause() { g_runToggled = false; }

void Reset() {
	g_gait.Reset();
	g_stamina.Reset();
}
}

bool MovementAlerts() { return Movement::g_movementAlerts; }
void SetMovementAlerts(bool enabled) {
	Movement::g_movementAlerts = enabled;
	Movement::Reset();
}
}
