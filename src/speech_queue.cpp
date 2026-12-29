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

// A phrase that holds has the word: from being next in the lane until its time, or the reader's silence.
bool SpeechQueue::Held(uint64_t now) const {
	if (handing_ && handing_->holdMs) return true;
	if (std::any_of(lane_.begin(), lane_.end(), [](const Phrase& phrase) { return phrase.holdMs != 0; })) return true;
	return now < holdUntil_ && !(tells_ && !busy_);
}

// Danger not yet begun goes ahead of everything; begun, only other news lets it finish: an answer to
// a key may cut it, as the player asked for it.
bool SpeechQueue::BehindDanger(const Phrase& phrase, uint64_t now) const {
	if (phrase.danger) return false;
	if (handing_ && handing_->danger) return true;
	if (std::any_of(lane_.begin(), lane_.end(), [](const Phrase& next) { return next.danger; })) return true;
	return said_ && said_->danger && now < (phrase.news ? saidEnd_ : saidAt_ + BegunMs);
}

bool SpeechQueue::Idle(uint64_t now) const {
	return !busy_ || now >= guessedEnd_ + (tells_ ? OverrunMs : 0);
}

bool SpeechQueue::Push(Phrase phrase, uint64_t now) {
	phrase.since = now;
	if (phrase.news)
		for (auto* line : {&waiting_, &lane_})
			std::erase_if(*line, [&](const Phrase& older) {
				if (!Supersedes(phrase, older)) return false;
				Note(Reason::Replaced, older);
				return true;
			});
	if (phrase.interrupt && !phrase.danger && (BehindDanger(phrase, now) || (!phrase.first && Held(now)))) phrase.interrupt = false;
	if (phrase.interrupt && !phrase.after.empty() && Follows(phrase, now)) return false;
	const bool cutsIn = phrase.interrupt;
	if (cutsIn) ClearLane(Reason::Interrupted, &phrase);
	auto& line = cutsIn || !phrase.news || phrase.lead ? lane_ : waiting_;
	line.push_back(std::move(phrase));
	return cutsIn;
}

// An answer that would come before older news it goes with, the death before the next enemy's name. What is being said is
// finished first, and the answer comes right behind it: then true. What still waits is given the answer's place, and cuts
// in with the answer behind it.
bool SpeechQueue::Follows(Phrase& phrase, uint64_t now) {
	const auto is = [&](const Phrase& news) { return news.news && news.kind == phrase.after; };
	ClearLane(Reason::Interrupted, &phrase);
	if ((handing_ && is(*handing_)) || (said_ && is(*said_) && now < saidEnd_)) {
		phrase.interrupt = false;
		lane_.push_back(std::move(phrase));
		return true;
	}
	const auto waits = std::ranges::find_if(waiting_, is);
	if (waits == waiting_.end()) return false;
	Phrase first = std::move(*waits);
	waiting_.erase(waits);
	first.interrupt = true;
	lane_.push_back(std::move(first));
	phrase.interrupt = false;
	lane_.push_back(std::move(phrase));
	return true;
}

bool SpeechQueue::Stop(uint64_t now) {
	Phrase stop{.kind = "stop", .interrupt = true, .stop = true, .since = now};
	if (Held(now) || BehindDanger(stop, now)) return false;
	ClearLane(Reason::Stopped, nullptr);
	lane_.push_back(std::move(stop));
	return true;
}

void SpeechQueue::ForgetNews() {
	for (const auto& phrase : waiting_) Note(Reason::GameLeft, phrase);
	waiting_.clear();
}

void SpeechQueue::ClearLane(Reason reason, const Phrase* by) {
	for (auto& phrase : std::exchange(lane_, {})) {
		if (phrase.stop) continue;
		if (phrase.news) PutBack(std::move(phrase), by, false);
		else Note(reason, phrase);
	}
}

// News that lost its place goes back to wait its turn, unless newer news has said the same.
void SpeechQueue::PutBack(Phrase phrase, const Phrase* by, bool front) {
	if ((by && Supersedes(*by, phrase))
		|| std::any_of(waiting_.begin(), waiting_.end(), [&](const Phrase& newer) { return Supersedes(newer, phrase); })) {
		Note(Reason::Replaced, phrase);
		return;
	}
	Note(Reason::CutOff, phrase);
	phrase.interrupt = phrase.lead = phrase.danger = phrase.first = false;
	if (front) waiting_.push_front(std::move(phrase));
	else waiting_.push_back(std::move(phrase));
}

// An interruption reaches the reader. The news it was saying is said again if it had not begun, or if
// it was to be heard whole and was not; news cut off half said is not repeated.
void SpeechQueue::Cut(uint64_t now, const Phrase* by) {
	auto cut = std::exchange(said_, std::nullopt);
	if (!cut) return;
	const bool begun = now >= saidAt_ + BegunMs;
	const bool whole = !cut->holdMs || now >= std::min(holdUntil_, saidEnd_);
	if (begun && whole) return;
	cut->since = now;
	PutBack(std::move(*cut), by, true);
}

std::optional<SpeechQueue::Phrase> SpeechQueue::Take(uint64_t now) {
	std::erase_if(waiting_, [&](const Phrase& phrase) {
		if (now - phrase.since < NewsExpiryMs) return false;
		Note(Reason::Stale, phrase);
		return true;
	});
	auto* line = &lane_;
	if (lane_.empty()) {
		if (waiting_.empty() || !Idle(now)) return std::nullopt;
		line = &waiting_;
	}
	handing_ = std::move(line->front());
	line->pop_front();
	if (handing_->interrupt) {
		Cut(now, handing_->stop ? nullptr : &*handing_);
		guessedEnd_ = holdUntil_ = 0;
	}
	handingAfter_ = guessedEnd_;
	busy_ = true;
	Begin(now);
	return handing_;
}

void SpeechQueue::Delivered(uint64_t now) {
	if (!handing_) return;
	Begin(now);
	handing_.reset();
}

void SpeechQueue::Begin(uint64_t now) {
	guessedEnd_ = std::max(handingAfter_, now) + SpeechPriority::SpokenMs(handing_->text);
	if (handing_->holdMs) holdUntil_ = std::max(holdUntil_, now + handing_->holdMs);
	if (!handing_->news) return;
	said_ = handing_;
	saidAt_ = now;
	saidEnd_ = guessedEnd_;
}

bool SpeechQueue::Silent() {
	if (handing_ || !lane_.empty()) return false;
	busy_ = false;
	holdUntil_ = 0;
	said_.reset();
	return true;
}

std::vector<SpeechQueue::Event> SpeechQueue::TakeEvents() { return std::exchange(events_, {}); }

std::string_view Text(SpeechQueue::Reason reason) {
	switch (reason) {
	case SpeechQueue::Reason::Interrupted: return "interrupted";
	case SpeechQueue::Reason::Stopped: return "stopped";
	case SpeechQueue::Reason::Replaced: return "replaced";
	case SpeechQueue::Reason::Stale: return "stale";
	case SpeechQueue::Reason::GameLeft: return "game left";
	case SpeechQueue::Reason::CutOff: return "cut off";
	}
	return "?";
}

}
