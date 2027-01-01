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
	if (!state || (state->held && !(command == Command::Describe && describeReleased_))) return false;
	state->held = true;
	state->key = key;
	if (command == Command::Describe) { describeReleased_ = false; describeUp_ = 0; }
	// The key that assigned is the slot's skill key too. Held on past the closing of the list it repeats its press
	// in play, which must not cast: down without having begun, it does nothing until it is pressed again.
	if (Hold* const skill = Of(SkillOf(AssignSlot(command))); skill && !skill->held) {
		skill->held = true;
		skill->key = key;
	}
	return true;
}

void Requests::Up(Command command) {
	std::lock_guard lock(mutex_);
	if (Hold* const state = Of(command)) state->held = false;
	stack_.Release(command);
}

void Requests::Released(Command command, bool (*down)(uint32_t key)) {
	{
		std::lock_guard lock(mutex_);
		const Hold* const state = Of(command);
		if (state && (IsHold(command) || command == Command::Describe) && state->held && state->key && down(state->key)) return;
		if (state && command == Command::Describe && state->key) { describeReleased_ = true; return; }
	}
	Up(command);
}

bool Requests::Describing() const {
	return Held(Command::Describe);
}

bool Requests::Describes(Command skill, uint32_t key, bool describing) {
	if (!describing || SkillSlot(skill) < 0 || Held(skill)) return false;
	Spend(key);
	Post(DescribeOf(SkillSlot(skill)));
	return true;
}

bool Requests::Takes(uint32_t key, bool inPlay) {
	std::lock_guard lock(mutex_);
	if (!key || key >= spent_.size()) return true;
	if (inPlay) return !spent_[key];
	spent_[key] = true;
	return true;
}

void Requests::Spend(uint32_t key) {
	std::lock_guard lock(mutex_);
	if (key < spent_.size()) spent_[key] = true;
}

void Requests::Spend(bool (*down)(uint32_t key)) {
	std::lock_guard lock(mutex_);
	for (uint32_t key = 1; key < spent_.size(); ++key) if (down(key)) spent_[key] = true;
}

void Requests::Unspend(uint32_t key, bool (*down)(uint32_t key)) {
	std::lock_guard lock(mutex_);
	if (key < spent_.size() && spent_[key] && !down(key)) spent_[key] = false;
}

bool Requests::Held(Command command) const {
	std::lock_guard lock(mutex_);
	const Hold* const state = const_cast<Requests*>(this)->Of(command);
	return state && state->held;
}

void Requests::Begin(Command hold, bool inPlace, CollisionWorld::Position arrow) {
	std::lock_guard lock(mutex_);
	Hold* const state = Of(hold);
	if (!state) return;
	const HeldPress press{hold, inPlace, Of(Command::Away)->held, arrow};
	if (beguns_ == Capacity) std::move(begun_.begin() + 1, begun_.end(), begun_.begin());
	else ++beguns_;
	begun_[beguns_ - 1] = press;
	if (state->held) stack_.Press(press);
}

bool Requests::TakeBegun(Command hold) {
	std::lock_guard lock(mutex_);
	const auto end = begun_.begin() + static_cast<std::ptrdiff_t>(beguns_);
	const auto kept = std::remove_if(begun_.begin(), end, [hold](const HeldPress& press) { return press.command == hold; });
	beguns_ = static_cast<size_t>(kept - begun_.begin());
	return kept != end;
}

std::optional<HeldPress> Requests::TakeBegun(std::span<const Command> of) {
	std::lock_guard lock(mutex_);
	const auto end = begun_.begin() + static_cast<std::ptrdiff_t>(beguns_);
	const auto first = std::find_if(begun_.begin(), end, [of](const HeldPress& press) { return std::ranges::find(of, press.command) != of.end(); });
	if (first == end) return std::nullopt;
	const HeldPress press = *first;
	std::move(first + 1, end, first);
	--beguns_;
	return press;
}

std::optional<HeldPress> Requests::Latest() const {
	std::lock_guard lock(mutex_);
	return stack_.Top();
}

void Requests::ReleaseLost(bool (*down)(uint32_t key)) {
	std::lock_guard lock(mutex_);
	for (size_t at = 0; at < holds_.size(); ++at) {
		Hold& hold = holds_[at];
		if (!hold.held || !hold.key) continue;
		const bool describe = &hold == Of(Command::Describe);
		if (down(hold.key)) {
			if (describe) describeUp_ = 0;
			continue;
		}
		if (describe && ++describeUp_ < 2) continue;
		hold.held = false;
		if (at < std::size(Holds)) stack_.Release(Holds[at]);
	}
	for (uint32_t key = 1; key < spent_.size(); ++key) if (spent_[key] && !down(key)) spent_[key] = false;
}

void Requests::ReleaseHolds() {
	std::lock_guard lock(mutex_);
	holds_ = {};
	beguns_ = 0;
	stack_.Clear();
}

void Requests::Clear() {
	std::lock_guard lock(mutex_);
	count_ = 0;
	deferred_ = Command::None;
	holds_ = {};
	spent_.reset();
	beguns_ = 0;
	stack_.Clear();
}
}
