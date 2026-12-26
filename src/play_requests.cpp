#include "play_requests.h"

#include <algorithm>
#include <utility>

namespace D2RAccess::Play {
Requests::Hold* Requests::Of(Command command) {
	const auto* hold = std::find(std::begin(Holds), std::end(Holds), command);
	if (hold != std::end(Holds)) return &holds_[static_cast<size_t>(hold - std::begin(Holds))];
	const auto* once = std::find(std::begin(Onces), std::end(Onces), command);
	return once == std::end(Onces) ? nullptr : &holds_[std::size(Holds) + static_cast<size_t>(once - std::begin(Onces))];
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

bool Requests::Down(Command command, uint32_t key) {
	std::lock_guard lock(mutex_);
	Hold* const state = Of(command);
	if (!state || state->held) return false;
	state->held = true;
	state->key = key;
	return true;
}

void Requests::Up(Command command) {
	std::lock_guard lock(mutex_);
	if (Hold* const state = Of(command)) state->held = false;
}

void Requests::Released(Command command, bool (*down)(uint32_t key)) {
	{
		std::lock_guard lock(mutex_);
		const Hold* const state = Of(command);
		if (state && IsHold(command) && state->held && state->key && down(state->key)) return;
	}
	Up(command);
}

bool Requests::Held(Command command) const {
	std::lock_guard lock(mutex_);
	const Hold* const state = const_cast<Requests*>(this)->Of(command);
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
