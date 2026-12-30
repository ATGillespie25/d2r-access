#include "speech_queue.h"

#include "speech_priority.h"

#include <algorithm>
#include <utility>

namespace D2RAccess {
namespace {
// `newer` says all that `older` would have, more recently.
bool Supersedes(const SpeechQueue::Phrase& newer, const SpeechQueue::Phrase& older) {
	return newer.news && older.news && newer.kind == older.kind && !older.about.empty()
		&& std::all_of(older.about.begin(), older.about.end(), [&](uint32_t subject) {
			return std::find(newer.about.begin(), newer.about.end(), subject) != newer.about.end(); });
}
}

bool SpeechQueue::Push(Phrase phrase, uint64_t now) {
	phrase.since = now;
	for (auto* line : {&waiting_, &lane_})
		std::erase_if(*line, [&](const Phrase& older) {
			if (!Supersedes(phrase, older)) return false;
			Note(Reason::Replaced, older);
			return true;
		});
	const bool cutsIn = phrase.interrupt = phrase.interrupt && (phrase.danger || now >= holdUntil_);
	if (cutsIn) {
		ClearLane(Reason::Interrupted);
		holdUntil_ = 0;
	}
	if (phrase.holdMs) holdUntil_ = std::max(holdUntil_, now) + phrase.holdMs;
	auto& line = cutsIn || !phrase.news || phrase.holdMs ? lane_ : waiting_;
	line.push_back(std::move(phrase));
	return cutsIn;
}

bool SpeechQueue::Stop(uint64_t now) {
	if (now < holdUntil_) return false;
	ClearLane(Reason::Stopped);
	lane_.push_back({.kind = "stop", .interrupt = true, .stop = true, .since = now});
	return true;
}

void SpeechQueue::ForgetNews() {
	for (const auto& phrase : waiting_) Note(Reason::GameLeft, phrase);
	waiting_.clear();
}

// News in it has not been handed over: it waits like any other, and comes first.
void SpeechQueue::ClearLane(Reason reason) {
	for (; !lane_.empty(); lane_.pop_back()) {
		auto& phrase = lane_.back();
		if (phrase.news) {
			phrase.interrupt = false;
			waiting_.push_front(std::move(phrase));
		} else if (!phrase.stop) Note(reason, phrase);
	}
}

std::optional<SpeechQueue::Phrase> SpeechQueue::Take(uint64_t now) {
	std::erase_if(waiting_, [&](const Phrase& phrase) {
		if (now - phrase.since < phrase.lifeMs) return false;
		Note(Reason::Stale, phrase);
		return true;
	});
	const bool idle = !busy_ || now >= guessedEnd_ + (tells_ ? OverrunMs : 0);
	auto& line = lane_.empty() && idle ? waiting_ : lane_;
	if (line.empty()) return std::nullopt;
	auto phrase = std::move(line.front());
	line.pop_front();
	guessedEnd_ = std::max(phrase.interrupt ? 0 : guessedEnd_, now) + SpeechPriority::SpokenMs(phrase.text);
	busy_ = true;
	return phrase;
}

void SpeechQueue::Silent() {
	if (!lane_.empty()) return; // something was given to it since
	busy_ = false;
	holdUntil_ = 0;
}

std::vector<SpeechQueue::Event> SpeechQueue::TakeEvents() { return std::exchange(events_, {}); }

std::string_view Text(SpeechQueue::Reason reason) {
	switch (reason) {
	case SpeechQueue::Reason::Interrupted: return "interrupted";
	case SpeechQueue::Reason::Stopped: return "stopped";
	case SpeechQueue::Reason::Replaced: return "replaced";
	case SpeechQueue::Reason::Stale: return "stale";
	case SpeechQueue::Reason::GameLeft: return "game left";
	}
	return "?";
}

}
