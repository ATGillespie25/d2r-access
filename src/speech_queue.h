#pragma once

#include <cstdint>
#include <deque>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// Which phrase the screen reader is given next. Pure: the caller passes the time and hands the phrases over.
// docs/speech-priority.md
//
// What has been handed over is done with: whatever cuts it off, it is not said again. So all the deciding is about
// what has not been. Two lines of it. The lane holds an answer and what follows on from it; it is handed over at once,
// in order, and the next interruption drops what is left. News waits in the other until the reader has finished, one
// phrase at a time.
//
// Not thread safe: ScreenReader calls it under its own lock.
namespace D2RAccess {

class SpeechQueue {
public:
	// News still unsaid after this is dropped, unless it has a life of its own. Long enough that outside a fight,
	// where keys come fast, the reader falls silent well before it: only a readout of a minute unbroken could use it up.
	static constexpr uint64_t NewsExpiryMs = 60000;

	struct Phrase {
		std::string text;
		std::string_view kind = "readout"; // a literal: names the phrase in the log, and decides with `about` what replaces what
		bool interrupt = false;  // cuts in on what is being said
		bool news = false;       // unasked: waits for a silence, unless it cuts in or holds
		bool danger = false;     // cuts in even on a phrase that holds
		bool stop = false;       // no text: silence the reader
		uint64_t lifeMs = NewsExpiryMs; // news: how long it is still worth saying
		uint64_t holdMs = 0;     // for how long our own later interruptions line up behind it; the player's key ends that
		// What the news is about, as its kind numbers it. Waiting news gives way to newer news of its
		// kind that is about all the same things; empty is never replaced.
		std::vector<uint32_t> about;
		uint64_t since = 0;      // when it began to wait
	};

	enum class Reason {
		Interrupted, // a follow-on or an answer, by a newer interruption
		Stopped,     // the same, by Stop
		Replaced,    // news, by newer news about the same
		Stale,       // news that waited its life out
		GameLeft,    // news of a game that is over
	};
	struct Event { Reason reason; std::string_view kind; std::string text; };

	// A reader that tells when it stops, yet still talks this long after even a slow voice would have
	// finished, is saying something of its own; news stops waiting for it.
	static constexpr uint64_t OverrunMs = 5000;

	// Takes a phrase. True when it cuts in, false when it lines up.
	bool Push(Phrase phrase, uint64_t now);
	// The player pressed something: nothing holds against what comes of it.
	void Pressed() { holdUntil_ = 0; }
	// Silences the reader and drops the lane; news waits on. False while a phrase holds.
	bool Stop(uint64_t now);
	// Drops all waiting news: the game it was about is over.
	void ForgetNews();

	// The next phrase for the screen reader, if one is due. It counts as handed over.
	std::optional<Phrase> Take(uint64_t now);
	// The reader reports it has gone silent.
	void Silent();
	// Whether the reader tells when it stops talking; until it is known to, a phrase's end is guessed.
	void Tells(bool yes) { tells_ = yes; }

	bool Busy() const { return busy_; }               // handed a phrase, not yet known to be silent
	bool NewsWaiting() const { return !waiting_.empty(); }
	bool Speaking() const { return busy_ || !lane_.empty() || !waiting_.empty(); }

	// What was dropped or replaced since the last call, each once.
	std::vector<Event> TakeEvents();

private:
	void ClearLane(Reason reason);
	void Note(Reason reason, const Phrase& phrase) { events_.push_back({reason, phrase.kind, phrase.text}); }

	std::deque<Phrase> lane_, waiting_;
	uint64_t guessedEnd_ = 0; // of everything handed over
	uint64_t holdUntil_ = 0;
	bool busy_ = false, tells_ = false;
	std::vector<Event> events_;
};

std::string_view Text(SpeechQueue::Reason reason);

}
