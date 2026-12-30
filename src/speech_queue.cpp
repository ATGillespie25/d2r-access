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
	const bool cutsIn = phrase.interrupt;
	if (cutsIn) ClearLane(Reason::Interrupted, &phrase);
	if (!phrase.over.empty()) TakeOver(phrase, cutsIn, now);
	auto& line = cutsIn || !phrase.news || phrase.lead ? lane_ : waiting_;
	line.push_back(std::move(phrase));
	return cutsIn;
}

// An answer about what some waiting news is about, an enemy's name after a kill. It is spoken at once, and the news is
// not said behind it, where it would seem to be about what the answer named: the newest of it follows in the same phrase.
// What the reader has had long enough to begin counts as heard.
void SpeechQueue::TakeOver(Phrase& answer, bool cutsIn, uint64_t now) {
	const auto matches = [&](const Phrase& news) { return news.news && news.kind == answer.over; };
	const auto unheard = [&](uint64_t at) { return now < at + BegunMs; };
	if (cutsIn) {
		const bool handingNews = handing_ && matches(*handing_);
		if (said_ && matches(*said_) && (handingNews || unheard(saidAt_))) {
			waiting_.push_back(*std::exchange(said_, std::nullopt));
			if (handingNews) handing_->news = false; // Delivered is not to take it up again
		}
		const bool handingCarrier = handing_ && handing_->folded;
		if (carried_ && (handingCarrier || unheard(carriedAt_))) {
			waiting_.push_back(*std::exchange(carried_, nullptr));
			if (handingCarrier) handing_->folded = nullptr;
		}
	}
	std::shared_ptr<const Phrase> newest;
	std::erase_if(waiting_, [&](const Phrase& news) {
		if (!matches(news)) return false;
		if (news.tail.empty() || now - news.since >= news.lifeMs) Note(Reason::Replaced, news);
		else if (newest && newest->since > news.since) Note(Reason::Replaced, news);
		else {
			if (newest) Note(Reason::Replaced, *newest);
			newest = std::make_shared<const Phrase>(news);
		}
		return true;
	});
	if (!newest) return;
	Note(Reason::Merged, *newest);
	answer.text += ". " + newest->tail;
	answer.folded = std::move(newest);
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
	carried_ = nullptr;
	for (auto& phrase : lane_) phrase.folded = nullptr;
}

void SpeechQueue::ClearLane(Reason reason, const Phrase* by) {
	for (auto& phrase : std::exchange(lane_, {})) {
		if (phrase.stop) continue;
		if (phrase.news) { PutBack(std::move(phrase), by, false); continue; }
		Note(reason, phrase);
		if (phrase.folded) PutBack(*phrase.folded, by, false);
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
	if (const auto news = std::exchange(carried_, nullptr); news && now < carriedAt_ + BegunMs) PutBack(*news, by, true);
	auto cut = std::exchange(said_, std::nullopt);
	if (!cut) return;
	const bool begun = now >= saidAt_ + BegunMs;
	const bool whole = !cut->holdMs || now >= std::min(holdUntil_, saidEnd_);
	if (begun && whole) return;
	PutBack(std::move(*cut), by, true);
}

std::optional<SpeechQueue::Phrase> SpeechQueue::Take(uint64_t now) {
	std::erase_if(waiting_, [&](const Phrase& phrase) {
		if (now - phrase.since < phrase.lifeMs) return false;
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
	if (handing_->folded) { carried_ = handing_->folded; carriedAt_ = now; }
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
	carried_ = nullptr;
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
	case SpeechQueue::Reason::Merged: return "merged";
	}
	return "?";
}

}
