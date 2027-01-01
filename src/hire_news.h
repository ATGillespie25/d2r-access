#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <utility>

// What came of hiring. The game's order goes out as a row of the hire list is chosen, or on Yes where one in service is
// to be replaced, and it says nothing when it hires: the gold goes and another mercenary is in service, and only both
// together are taken for it. A refusal has the game's own words and changes neither. Pure; hire_news_service.cpp reads
// the game and speaks.
namespace D2RAccess::HireNews {
// As long as for gold moved (GoldMoved::Wait::AnswerMs): what follows the hiring, the townsperson's "talk", is held for
// the server's answer, which nothing announces when it is none.
inline constexpr uint64_t AnswerMs = 1500;

struct Facts {
	int gold = -1; // carried and in the stash, which both pay; below 0 when unread
	std::optional<uint32_t> mercenary; // the one in service and alive
};
struct Hired {
	std::string name;         // empty when unknown
	std::optional<int> price; // as the list had it; nothing when unread
};

class Wait {
public:
	// A row was chosen. Nothing is waited for where the gold cannot pay for it, as the game will say.
	void Chose(Hired row, const Facts& before) {
		Drop();
		if (before.gold < 0 || (row.price && before.gold < *row.price)) return;
		row_ = std::move(row), before_ = before;
	}
	// Every update. `listed`: the hire list is open, so nothing has been ordered. `talking`: the conversation goes on.
	std::optional<Hired> Update(const Facts& now, bool listed, bool talking, uint64_t at) {
		if (!before_ || listed) return {};
		if (!since_) since_ = at;
		const int paid = now.gold < 0 ? 0 : before_->gold - now.gold;
		if (now.mercenary && now.mercenary != before_->mercenary && paid > 0 && (!row_.price || paid == *row_.price)) {
			before_.reset();
			return std::move(row_);
		}
		if (!talking) Drop();
		return {};
	}
	// Whether what comes after the hiring is to wait for it.
	bool Holds(bool listed, uint64_t at) const { return before_ && !listed && (!since_ || at - *since_ < AnswerMs); }
	bool Pending() const { return before_.has_value(); }
	void Drop() { *this = {}; }
private:
	Hired row_;
	std::optional<Facts> before_;
	std::optional<uint64_t> since_;
};
}
