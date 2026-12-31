#pragma once

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>

// What the looks of a walk and a fight cost the game's UI thread, by part: they come as often as something changed, so
// what one takes has to stay small. AnswerLog writes it down in test mode. UI thread only. docs/answer-times.md
namespace D2RAccess::LookCost {
enum class Part : size_t { Watch, World, Things, Ground, Route, Whole, Outcome, Count };
inline constexpr std::array<const char*, static_cast<size_t>(Part::Count)> Names{"watch", "world", "things", "ground", "route", "whole", "outcome"};
struct Sum { unsigned count = 0; double spent = 0, longest = 0; };
inline std::array<Sum, static_cast<size_t>(Part::Count)> g_sums{};

// Times the scope it stands in.
class Timer {
public:
	explicit Timer(Part part) : part_(part) {}
	~Timer() {
		const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - begun_).count();
		auto& sum = g_sums[static_cast<size_t>(part_)];
		++sum.count;
		sum.spent += ms;
		sum.longest = (std::max)(sum.longest, ms);
	}
	Timer(const Timer&) = delete;
	Timer& operator=(const Timer&) = delete;
private:
	Part part_;
	std::chrono::steady_clock::time_point begun_ = std::chrono::steady_clock::now();
};
}
