#pragma once

#include <cstddef>
#include <cstdint>
#include <deque>
#include <string>

// Keeps a log from filling with the same lines over and over, as when the game sends the same 23 messages in every frame.
// Once a run of lines has come twice in a row, each part close behind the last, the rest of its turns are only counted.
// Pure.
namespace D2RAccess::RepeatedLines {
inline constexpr size_t LongestRun = 32;     // policy
inline constexpr uint64_t TogetherMs = 100;  // policy: what a player does twice is further apart

class Filter {
public:
	struct Answer {
		bool log = true;       // the line itself is to be logged
		std::string before;    // and first this, on what was left out; empty for nothing
	};
	Answer Feed(const std::string& line, uint64_t now) {
		Answer answer;
		if (run_ && Repeats(line, now, run_)) {
			++left_;
			answer.log = false;
		} else if (run_) {
			if (left_) answer.before = "the last " + std::to_string(run_) + (run_ == 1 ? " line" : " lines") + " came again, " + std::to_string(left_) + " more in all";
			run_ = left_ = 0;
		}
		past_.push_back({line, now});
		if (past_.size() > 2 * LongestRun) past_.pop_front();
		if (!run_) run_ = Run();
		return answer;
	}

private:
	struct Line { std::string text; uint64_t at = 0; };
	bool Repeats(const std::string& line, uint64_t now, size_t run) const {
		return past_.size() >= run && past_[past_.size() - run].text == line && now - past_.back().at <= TogetherMs;
	}
	// The shortest run of lines that the last ones are two turns of; 0 for none.
	size_t Run() const {
		for (size_t run = 1; run <= LongestRun && 2 * run <= past_.size(); ++run) {
			bool same = true;
			for (size_t i = past_.size() - run; same && i < past_.size(); ++i)
				same = past_[i].text == past_[i - run].text && past_[i].at - past_[i - 1].at <= TogetherMs;
			if (same) return run;
		}
		return 0;
	}
	std::deque<Line> past_;
	size_t run_ = 0, left_ = 0;
};
}
