#pragma once

#include "radar.h"

#include <cmath>
#include <numbers>

// The thud of pushing the stick into a wall: once per contact, from the
// game's own refusal of the move. `docs/radar-readings.md`
namespace D2RAccess::WallBump {
// Policy values, each with its origin; the turn and re-arm rules follow the
// Last Epoch mod's WallBumpDetector.
struct Settings {
	double moveDistance = Radar::Settings{}.confirmDistance; // travel that re-arms: the radar's confirming step
	double turnCosine = std::cos(std::numbers::pi / 4); // a push turned past 45 degrees meets another wall
	uint64_t releaseMs = 300; // design: no refused attempt this long ends the push; a held stick retries every frame
	uint64_t repeatMs = Radar::Settings{}.cueIntervalMs; // never more than one thud per radar cue interval
	uint64_t maxGapMs = Radar::Settings{}.maxGapMs; // a longer poll gap starts over, as the radar does
};
// One poll of the push against the terrain.
struct Sample {
	uint64_t attempts = 0; // refused stick attempts so far (WallSlideService::LastBlocked)
	Radar::Position position; // exact, including the 16.16 fraction
	Radar::Position push; // world direction of the refused push; zero when unknown
	bool contact = false; // terrain blocks that way (PassageSqueeze::Contact)
	uint64_t now = 0;
	uint64_t loopMs = 0; // while the push goes on, a thud this often; 0 is once per contact
};
// The repeat intervals the settings list offers, in milliseconds; 0 is once per contact,
// where the mod starts (a tester, 2026-10-15: knock, knock, knock while running into a wall).
// A repeat is spaced by its own interval; a new contact still waits the radar's cue interval.
inline constexpr uint64_t LoopMs[] = {0, 250, 350, 500, 750, 1000, 1500, 2000};
class Detector {
public:
	explicit Detector(Settings settings = {}) : settings_(settings) {}
	// True when this poll is a new contact: the game refused the push, the
	// player stands still and terrain blocks that way.
	bool Tick(const Sample& sample);
	void Reset(); // the next sample is a silent baseline
private:
	Settings settings_;
	bool started_ = false, armed_ = true, bumped_ = false;
	uint64_t attempts_ = 0, lastTick_ = 0, lastAttempt_ = 0, lastBump_ = 0;
	Radar::Position previous_{}, anchor_{}, direction_{};
};
// The push's screen-horizontal share, -1 (left) to 1 (right).
double Pan(Radar::Position push);
}
