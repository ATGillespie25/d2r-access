#pragma once

#include <cstdint>
#include <deque>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// Which phrase the screen reader is given next, and what becomes of the ones an interruption
// overtakes. Pure: the caller passes the time and hands the phrases over. docs/speech-priority.md
//
// Two lines. The lane holds answers and what follows on from them; it is handed over at once, in
// order, and the next interruption drops what is left of it. News waits in the other until the reader
// has finished, one phrase at a time: whatever has been handed to a screen reader dies with its next
// interruption, so only news still in here can survive one.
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
		bool news = false;       // survives an interruption that comes before it has begun
		bool lead = false;       // news handed over at once behind what is being said, not after a silence
		bool danger = false;     // cuts in even on a held phrase, and other news lets it finish
		bool first = false;      // cuts in even on a held phrase, but not on danger
		bool stop = false;       // no text: silence the reader
		// An answer that takes over news of this kind: what of it has not been heard is dropped, and the newest
		// with a `tail` follows the answer in the same phrase.
		std::string_view over;
		std::string tail;        // news: what such an answer says after itself in its place
		uint64_t lifeMs = NewsExpiryMs; // news: how long after it first began to wait it is still worth saying
		std::shared_ptr<const Phrase> folded; // an answer: the news it took over, which waits again if the answer is not heard
		uint64_t holdMs = 0;     // for how long from its handing over other interruptions line up behind it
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
		CutOff,      // not lost: news cut off too early goes back to wait and is said again
		Merged,      // not lost: an answer says it after itself
	};
	struct Event { Reason reason; std::string_view kind; std::string text; };

	// Cut off sooner than this after it was handed over, a phrase had not begun. A guess at how long
	// a screen reader needs to start.
	static constexpr uint64_t BegunMs = 250;
	// A reader that tells when it stops, yet still talks this long after even a slow voice would have
	// finished, is saying something of its own; news stops waiting for it.
	static constexpr uint64_t OverrunMs = 5000;

	// Takes a phrase. True when it cuts in, false when it lines up (a held phrase, or danger, has the word).
	bool Push(Phrase phrase, uint64_t now);
	// Silences the reader and drops the lane; news waits on. False while a held phrase or danger has the word.
	bool Stop(uint64_t now);
	// Drops all waiting news: the game it was about is over.
	void ForgetNews();

	// The next phrase to hand to the screen reader, if one is due. Call Delivered once it has been.
	std::optional<Phrase> Take(uint64_t now);
	// Handing the last phrase over is done; its saying is reckoned from here.
	void Delivered(uint64_t now);
	// The reader reports it has gone silent. False when something was given to it since, or is about to be.
	bool Silent();
	// Whether the reader tells when it stops talking; until it is known to, a phrase's end is guessed.
	void Tells(bool yes) { tells_ = yes; }

	bool Busy() const { return busy_; }               // handed a phrase, not yet known to be silent
	bool NewsWaiting() const { return !waiting_.empty(); }
	bool Speaking() const { return busy_ || !lane_.empty() || !waiting_.empty(); }

	// What was dropped, replaced or put back since the last call, each once.
	std::vector<Event> TakeEvents();

private:
	bool Held(uint64_t now) const;
	void TakeOver(Phrase& answer, bool cutsIn, uint64_t now);
	bool BehindDanger(const Phrase& phrase, uint64_t now) const;
	bool Idle(uint64_t now) const;
	void ClearLane(Reason reason, const Phrase* by);
	void PutBack(Phrase phrase, const Phrase* by, bool front);
	void Cut(uint64_t now, const Phrase* by);
	void Begin(uint64_t now);
	void Note(Reason reason, const Phrase& phrase) { events_.push_back({reason, phrase.kind, phrase.text}); }

	std::deque<Phrase> lane_, waiting_;
	std::optional<Phrase> handing_; // between Take and Delivered
	std::optional<Phrase> said_;    // the last news handed over, until the reader is silent
	uint64_t saidAt_ = 0, saidEnd_ = 0;
	std::shared_ptr<const Phrase> carried_; // the news in the last answer handed over, until the reader is silent
	uint64_t carriedAt_ = 0;
	uint64_t handingAfter_ = 0;     // the guessed end of what the phrase being handed over follows
	uint64_t guessedEnd_ = 0;       // of everything handed over
	uint64_t holdUntil_ = 0;
	bool busy_ = false, tells_ = false;
	std::vector<Event> events_;
};

std::string_view Text(SpeechQueue::Reason reason);

}
