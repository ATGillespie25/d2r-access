#pragma once

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <optional>

// Log only, for whether our own idea of when the character is free (CastGate and BodyState) can give way to the
// game's (native_free.h): each time the two differ has one line. Changes nothing. UI thread only.
namespace D2RAccess::FreeProbe {
// Policy. The game moves its characters on 25 times a second: differing for less than a step of that is no difference.
inline constexpr uint64_t StepMs = 40;
inline constexpr uint64_t LongMs = 1000; // one that lasts is told while it does

// When a difference is worth its line. Pure.
class Watch {
public:
	struct Line { uint64_t ms = 0; bool over = false; bool ours = false; }; // how long they differed so far, and what ours said
	// Every update. `game`: the game's answer, nothing when it has none.
	std::optional<Line> Look(std::optional<bool> game, bool ours, uint64_t now) {
		const bool differ = game && *game != ours;
		std::optional<Line> line;
		// The other way round is another difference.
		if (since_ && (!differ || ours != ours_)) {
			if (!told_ && now - *since_ >= StepMs) line = Line{now - *since_, true, ours_};
			since_.reset();
		}
		if (!differ) return line;
		if (!since_) {
			since_ = now;
			ours_ = ours;
			told_ = false;
		} else if (!told_ && now - *since_ >= LongMs) {
			told_ = true;
			return Line{now - *since_, false, ours_};
		}
		return line;
	}
	bool Began(uint64_t now) const { return since_ == now; }
private:
	std::optional<uint64_t> since_;
	bool ours_ = false, told_ = false;
};

void Register(const D2RL::PluginContext* context);
// Every update in play, before anything that waits for the character. `gate`: a cast of ours is taken to be under way.
void Tick(bool gate, uint64_t now);
}
