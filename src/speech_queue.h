#pragma once

#include <cstdint>
#include <deque>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// The lines on their way to the screen reader: an answer and what follows on from it. They are handed over at once and
// in order, and the next interruption drops what is left. What nobody asked for waits elsewhere, as facts
// (news_board.h), until Quiet. Pure: the caller passes the time and hands the lines over. docs/speech-priority.md
//
// What has been handed over is done with: whatever cuts it off, it is not said again.
//
// Not thread safe: ScreenReader calls it under its own lock.
namespace D2RAccess {

class SpeechQueue {
public:
	struct Phrase {
		std::string text;
		std::string_view kind = "readout"; // a literal, for the log
		bool interrupt = false;  // cuts in on what is being said
		bool danger = false;     // cuts in even on a phrase that holds
		bool stop = false;       // no text: silence the reader
		bool holds = false;      // our own later interruptions line up behind it, until the reader is silent or the player's next key
	};

	enum class Reason { Interrupted, Stopped };
	struct Event { Reason reason; std::string_view kind; std::string text; };

	// A reader that tells when it stops, yet still talks this long after even a slow voice would have
	// finished, is saying something of its own; nothing waits for that.
	static constexpr uint64_t OverrunMs = 5000;

	// Takes a phrase. True when it cuts in, false when it lines up.
	bool Push(Phrase phrase, uint64_t now);
	// The player pressed something: nothing holds against what comes of it.
	void Pressed() { holds_ = false; }
	// Silences the reader and drops what is left. False while a phrase holds.
	bool Stop(uint64_t now);

	// The next phrase for the screen reader. It counts as handed over.
	std::optional<Phrase> Take(uint64_t now);
	// The reader reports it has gone silent.
	void Silent();
	// Whether the reader tells when it stops talking; until it is known to, a phrase's end is guessed.
	void Tells(bool yes) { tells_ = yes; }

	bool Busy() const { return busy_; } // handed a phrase, not yet known to be silent
	bool Speaking() const { return busy_ || !lane_.empty(); }
	// Whether it has finished, as far as can be known.
	bool Quiet(uint64_t now) const { return lane_.empty() && (!busy_ || now >= guessedEnd_ + (tells_ ? OverrunMs : 0)); }

	// What was dropped since the last call, each once.
	std::vector<Event> TakeEvents();

private:
	void Clear(Reason reason);
	bool Holds(uint64_t now) const { return holds_ && !Quiet(now); }

	std::deque<Phrase> lane_;
	uint64_t guessedEnd_ = 0; // of everything handed over
	bool busy_ = false, tells_ = false, holds_ = false;
	std::vector<Event> events_;
};

std::string_view Text(SpeechQueue::Reason reason);

}
