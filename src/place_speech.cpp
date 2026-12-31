#include "place_speech.h"

#include <algorithm>
#include <utility>

namespace D2RAccess::PlaceSpeech {
namespace {
constexpr std::string_view Ends = ",.\r\n", Joins = ",.\r\n ";

size_t SkipJoins(std::string_view text, size_t at) { return std::min(text.find_first_not_of(Joins, at), text.size()); }

// Where `words` go on after beginning with `name`, npos when they do not.
size_t After(std::string_view words, std::string_view name) {
	size_t at = SkipJoins(words, 0), i = SkipJoins(name, 0);
	if (i == name.size()) return std::string_view::npos;
	while (i < name.size()) {
		if (Joins.find(name[i]) == std::string_view::npos) {
			if (at == words.size() || words[at++] != name[i++]) return std::string_view::npos;
			continue;
		}
		i = SkipJoins(name, i);
		if (i == name.size()) break;
		if (at == words.size() || Joins.find(words[at]) == std::string_view::npos) return std::string_view::npos;
		at = SkipJoins(words, at);
	}
	if (at < words.size() && Ends.find(words[at]) == std::string_view::npos) return std::string_view::npos;
	return SkipJoins(words, at);
}
}

bool Holds(std::string_view words, std::string_view name) {
	for (size_t part = 0; part < words.size();) {
		if (After(words.substr(part), name) != std::string_view::npos) return true;
		part = words.find_first_of(Ends, part);
		if (part == std::string_view::npos) return false;
		part = SkipJoins(words, part);
	}
	return false;
}

void Book::Window(std::string title) {
	++headings_;
	heading_ = title;
	window_ = std::move(title);
}

void Book::Tab(std::string title) {
	Under(title);
	window_ = std::move(title);
}

Line Book::TabNews(std::string_view tab) {
	if (!window_.empty() && tab.starts_with(window_)) {
		const std::string_view rest = tab.substr(window_.size());
		if (rest.empty() || rest.starts_with(". ")) {
			window_.clear();
			return {std::string(rest.empty() ? rest : rest.substr(2)), false};
		}
	}
	return {std::string(tab), true};
}

void Book::Under(std::string title) {
	++headings_;
	heading_ = title;
	title_ = std::move(title);
	under_ = waits_ = true;
	underPlace_ = {};
}

bool Book::Follows(std::string& text, const Place& place) {
	if (!under_ || (underPlace_ && underPlace_ != place)) {
		HeadingHeard();
		return false;
	}
	underPlace_ = place;
	if (!title_.empty() && text.starts_with(title_ + ". ")) text.erase(0, title_.size() + 2);
	return waits_;
}

void Book::Owe(std::string heading) {
	++headings_;
	heading_ = heading;
	owed_ = !heading.empty();
	led_ = std::move(heading);
}

std::string Book::TakeOwed() { return std::exchange(owed_, false) ? led_ : std::string{}; }

bool Book::HeadingIs(std::string_view title) const { return !title.empty() && title == heading_; }

void Book::Landed(const Place& place, bool named) {
	if (!named || place != place_) {
		place_ = place;
		by_ = By::Nobody;
		name_.clear();
		spokenFor_ = false;
	}
	own_ = byItself_ = false;
	cursor_ = true;
}

Line Book::Name(By by, const Place& place, std::string text, bool interrupt, std::string_view name) {
	if (!place || text.empty()) return {std::move(text), interrupt};
	// Some readers begin with the heading of their own accord.
	if (HeadingIs(led_) && text.starts_with(led_ + ". ")) text.erase(0, led_.size() + 2);
	const std::string heading = TakeOwed();
	auto line = Rest(by, place, std::move(text), interrupt, name);
	if (heading.empty()) return line;
	if (line.text.empty()) return {heading, false};
	return {heading + ". " + line.text, line.interrupt};
}

Line Book::Rest(By by, const Place& place, std::string text, bool interrupt, std::string_view name) {
	if (place == stepPlace_) stepped_ = false;
	const std::string own(name.empty() ? std::string_view(text) : name);
	const bool same = place == place_;
	if (same && own_ && by != By::Cursor) return {{}, interrupt};
	if (same && cursor_ && by_ != By::Nobody && by != by_) {
		if (After(name_, text) != std::string_view::npos) {
			by_ = by;
			return {{}, interrupt};
		}
		if (const size_t rest = After(text, name_); rest != std::string_view::npos) {
			by_ = by;
			name_ = own;
			return {text.substr(rest), false};
		}
	}
	if (!same) cursor_ = spokenFor_ = own_ = byItself_ = false;
	if (byItself_) interrupt = false;
	place_ = place;
	by_ = by;
	name_ = own;
	return {std::move(text), interrupt};
}

bool Book::Named(const Place& place, std::string_view name) const { return Named(place) && Holds(name_, name); }

void Book::SpokenFor(const Place& place) {
	if (!place) return;
	if (place != place_) { place_ = place; name_.clear(); by_ = By::Nobody; cursor_ = own_ = false; }
	if (by_ == By::Nobody) by_ = By::Message;
	spokenFor_ = true;
}

void Book::Step(const Place& place) {
	stepPlace_ = place;
	stepped_ = true;
	value_.clear();
	valueBy_ = By::Nobody;
}

bool Book::Value(By by, const Place& place, std::string_view value) {
	const bool said = place == stepPlace_ && valueBy_ != By::Nobody && by != valueBy_ && value == value_;
	stepPlace_ = place;
	stepped_ = false;
	valueBy_ = by;
	value_ = value;
	return !said;
}

void Book::Forget() {
	place_ = stepPlace_ = {};
	by_ = valueBy_ = By::Nobody;
	cursor_ = spokenFor_ = stepped_ = own_ = false;
	name_.clear();
	value_.clear();
	owed_ = false;
}

Book& Shared() {
	static Book book;
	return book;
}
}
