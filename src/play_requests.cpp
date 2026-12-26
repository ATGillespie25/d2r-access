#include "play_requests.h"

#include <algorithm>
#include <utility>

namespace D2RAccess::Play {
Requests::Hold* Requests::Of(Command hold) {
	const auto* at = std::find(std::begin(Holds), std::end(Holds), hold);
	return at == std::end(Holds) ? nullptr : &holds_[static_cast<size_t>(at - std::begin(Holds))];
}

void Requests::Post(Command command) {
	if (command == Command::None) return;
	std::lock_guard lock(mutex_);
	if (count_ && waiting_[count_ - 1] == command) return;
	if (count_ == Capacity) {
		std::move(waiting_.begin() + 1, waiting_.end(), waiting_.begin());
		--count_;
	}
	waiting_[count_++] = command;
}

void Requests::PostInPlay(Command command) {
	std::lock_guard lock(mutex_);
	deferred_ = command;
}

Command Requests::Take(bool inPlay) {
	std::lock_guard lock(mutex_);
	Command taken = Command::None;
	if (count_) {
		taken = waiting_[0];
		std::move(waiting_.begin() + 1, waiting_.begin() + static_cast<std::ptrdiff_t>(count_), waiting_.begin());
		--count_;
	} else if (inPlay) std::swap(taken, deferred_);
	return taken;
}

bool Requests::Down(Command hold, uint32_t key) {
	std::lock_guard lock(mutex_);
	Hold* const state = Of(hold);
	if (!state || state->held) return false;
	state->held = true;
	state->key = key;
	return true;
}

void Requests::Up(Command hold) {
	std::lock_guard lock(mutex_);
	if (Hold* const state = Of(hold)) state->held = false;
}

bool Requests::Held(Command hold) const {
	std::lock_guard lock(mutex_);
	const Hold* const state = const_cast<Requests*>(this)->Of(hold);
	return state && state->held;
}

void Requests::Begin(Command hold) {
	std::lock_guard lock(mutex_);
	if (Hold* const state = Of(hold)) state->begun = true;
}

bool Requests::TakeBegun(Command hold) {
	std::lock_guard lock(mutex_);
	Hold* const state = Of(hold);
	return state && std::exchange(state->begun, false);
}

void Requests::ReleaseLost(bool (*down)(uint32_t key)) {
	std::lock_guard lock(mutex_);
	for (Hold& hold : holds_) if (hold.held && hold.key && !down(hold.key)) hold.held = false;
}

void Requests::ReleaseHolds() {
	std::lock_guard lock(mutex_);
	holds_ = {};
}

void Requests::Clear() {
	std::lock_guard lock(mutex_);
	count_ = 0;
	deferred_ = Command::None;
	holds_ = {};
}
}
