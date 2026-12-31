#include "repeated_lines.h"
#include "test_support.h"

#include <vector>

using namespace D2RAccess::RepeatedLines;

int main() {
	const auto feed = [](Filter& filter, const std::vector<std::string>& lines, uint64_t now) {
		std::vector<std::string> logged;
		for (const auto& line : lines) {
			const auto answer = filter.Feed(line, now);
			if (!answer.before.empty()) logged.push_back("(" + answer.before + ")");
			if (answer.log) logged.push_back(line);
		}
		return logged;
	};
	{
		// A failed join: the same 23 messages in each of 149 frames.
		std::vector<std::string> frame{"HideGameInfo", "ClosePanel HUDPanel"};
		for (int i = 0; i < 19; ++i) frame.push_back("UnloadPanel " + std::to_string(i));
		frame.insert(frame.end(), {"UnloadAll", "OpenPanel FatalErrorPanel"});
		Filter filter;
		size_t logged = 0;
		uint64_t now = 1000;
		for (int i = 0; i < 149; ++i) logged += feed(filter, frame, now += 16).size();
		Check(logged == 2 * frame.size(), "logged twice and then only counted, " + std::to_string(logged));
		const auto after = feed(filter, {"ClosePanel FatalErrorPanel", "ToFrontEnd"}, now += 16);
		Check(after.size() == 3 && after[0] == "(the last 23 lines came again, " + std::to_string(147 * 23) + " more in all)" && after[2] == "ToFrontEnd",
			"what was left out is told before the next: " + after[0]);
	}
	{
		Filter filter;
		const auto logged = feed(filter, std::vector<std::string>(12, "ChannelChanged"), 1000);
		Check(logged.size() == 2, "one line over and over");
		Check(feed(filter, {"other"}, 1000)[0] == "(the last 1 line came again, 10 more in all)", "is counted too");
		Check(feed(filter, {"a", "a", "b", "a", "a", "b"}, 1000).size() == 6, "a pair within a longer run hides nothing");
		Check(feed(filter, {"a", "a", "b", "a"}, 1000).empty(), "which is then the run");
	}
	{
		Filter filter;
		for (uint64_t now = 1000; now < 3000; now += 300) Check(feed(filter, {"pressed"}, now).size() == 1, "what a player does again is logged each time");
	}
	Passed();
}
