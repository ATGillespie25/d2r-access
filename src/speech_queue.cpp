#include "speech_queue.h"

#include "speech_pace.h"

#include <algorithm>
#include <utility>

namespace D2RAccess {

bool SpeechQueue::Push(Phrase phrase, uint64_t now) {
	const bool cutsIn = phrase.interrupt = phrase.interrupt && (phrase.danger || now >= holdUntil_);
	if (cutsIn) {
		Clear(Reason::Interrupted);
		holdUntil_ = 0;
	}
	if (phrase.holdMs) holdUntil_ = std::max(holdUntil_, now) + phrase.holdMs;
	// Danger the reader has not been given yet comes after the key that would have dropped it.
	if (cutsIn) lane_.push_front(std::move(phrase));
	else lane_.push_back(std::move(phrase));
	return cutsIn;
}

bool SpeechQueue::Stop(uint64_t now) {
	if (now < holdUntil_) return false;
	Clear(Reason::Stopped);
	lane_.push_front({.kind = "stop", .interrupt = true, .stop = true});
	return true;
}

void SpeechQueue::Clear(Reason reason) {
	std::erase_if(lane_, [&](Phrase& phrase) {
		if (phrase.danger) { phrase.interrupt = false; return false; }
		if (!phrase.stop) events_.push_back({reason, phrase.kind, phrase.text});
		return true;
	});
}

std::optional<SpeechQueue::Phrase> SpeechQueue::Take(uint64_t now) {
	if (lane_.empty()) return std::nullopt;
	auto phrase = std::move(lane_.front());
	lane_.pop_front();
	guessedEnd_ = std::max(phrase.interrupt ? 0 : guessedEnd_, now) + SpeechPace::SpokenMs(phrase.text);
	busy_ = true;
	return phrase;
}

void SpeechQueue::Silent() {
	if (!lane_.empty()) return; // something was given to it since
	busy_ = false;
	holdUntil_ = 0;
}

std::vector<SpeechQueue::Event> SpeechQueue::TakeEvents() { return std::exchange(events_, {}); }

std::string_view Text(SpeechQueue::Reason reason) { return reason == SpeechQueue::Reason::Stopped ? "stopped" : "interrupted"; }

}
