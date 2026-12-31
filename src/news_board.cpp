#include "news_board.h"

#include <algorithm>
#include <cstdio>
#include <utility>

namespace D2RAccess::News {
namespace {
std::string Number(const char* format, size_t count) {
	char text[120]{};
	std::snprintf(text, sizeof text, format, static_cast<int>(count));
	return text;
}
}

template <class Which> size_t Board::Drop(Reason reason, Which which) {
	return std::erase_if(facts_, [&](const Fact& fact) {
		if (!which(fact)) return false;
		events_.push_back({reason, fact.kind, fact.about});
		return true;
	});
}

// A newer fact keeps the older one's place, so that what changes often is not put off forever.
void Board::Note(Fact fact, uint64_t now) {
	fact.since = now;
	const auto several = RowOf(fact.kind).several;
	const auto older = std::ranges::find_if(facts_, [&](const Fact& other) {
		return other.kind == fact.kind && several != Several::All && (several == Several::Newest || other.about == fact.about); });
	if (older == facts_.end()) {
		facts_.push_back(std::move(fact));
		return;
	}
	events_.push_back({Reason::Replaced, older->kind, older->about});
	*older = std::move(fact);
}

bool Board::Told(Kind kind, std::optional<uint32_t> about) {
	return Drop(Reason::Told, [&](const Fact& fact) { return fact.kind == kind && (!about || fact.about == *about); }) != 0;
}

void Board::EnterArea(uint64_t now) {
	Drop(Reason::AreaLeft, [](const Fact& fact) { return RowOf(fact.kind).local; });
	if (!named_ || now - named_ >= NamingMs) namingUntil_ = now + NamingMs;
}

void Board::LeaveGame() {
	Drop(Reason::GameLeft, [](const Fact&) { return true; });
	namingUntil_ = 0;
}

bool Board::Waits(Kind kind) const {
	return std::ranges::any_of(facts_, [&](const Fact& fact) { return fact.kind == kind; });
}

std::optional<Board::Line> Board::Next(uint64_t now, bool calm, const Strings::Table& strings) {
	Drop(Reason::Stale, [&](const Fact& fact) { const auto life = RowOf(fact.kind).lifeMs; return life && now - fact.since > life; });
	const bool naming = now < namingUntil_;
	for (size_t question = 0; question < static_cast<size_t>(Question::Count); ++question) {
		if (question == static_cast<size_t>(Question::New) && !calm) break;
		for (;;) {
			const auto fact = std::ranges::find_if(facts_, [&](const Fact& each) {
				return static_cast<size_t>(RowOf(each.kind).question) == question && (!naming || each.kind == Kind::Area || each.kind == Kind::Life); });
			if (fact == facts_.end()) break;
			const Kind kind = fact->kind;
			auto line = Say(kind, now, strings);
			if (!line) continue; // nothing of it was true any more, and it is gone
			if (kind == Kind::Area) { namingUntil_ = 0; named_ = now; }
			return line;
		}
	}
	return std::nullopt;
}

// Takes the first fact of the kind, or all of them where they are said together.
std::optional<Board::Line> Board::Say(Kind kind, uint64_t now, const Strings::Table& strings) {
	const Row& row = RowOf(kind);
	const bool together = row.several == Several::Joined || row.several == Several::Best || row.several == Several::Counted;
	std::vector<Fact> taken;
	for (auto fact = facts_.begin(); fact != facts_.end() && (together || taken.empty());) {
		if (fact->kind != kind) { ++fact; continue; }
		taken.push_back(std::move(*fact));
		fact = facts_.erase(fact);
	}
	std::ranges::stable_sort(taken, std::ranges::greater{}, &Fact::rank);
	Line line{.kind = kind};
	size_t said = 0;
	for (const Fact& fact : taken) {
		const std::string words = fact.words();
		if (words.empty()) { events_.push_back({Reason::Untrue, kind, fact.about}); continue; }
		if (!said++) line.text = words;
		else if (row.several == Several::Joined) line.text += ". " + words;
		line.waited = std::max(line.waited, now - fact.since);
	}
	if (!said) return std::nullopt;
	if (said > 1 && row.several == Several::Best) line.text += ". " + Number(strings.dropsMore, said - 1);
	if (said > 1 && row.several == Several::Counted) line.text = Number(strings.*row.count, said);
	return line;
}

std::vector<Board::Event> Board::TakeEvents() { return std::exchange(events_, {}); }

std::string_view Text(Reason reason) {
	switch (reason) {
	case Reason::Replaced: return "replaced";
	case Reason::Untrue: return "no longer true";
	case Reason::Told: return "told by a key";
	case Reason::Stale: return "stale";
	case Reason::AreaLeft: return "area left";
	case Reason::GameLeft: return "game left";
	}
	return "?";
}
}
