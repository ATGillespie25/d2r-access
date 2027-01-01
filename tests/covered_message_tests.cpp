#include "covered_message.h"
#include "test_support.h"

using namespace D2RAccess;
using CoveredMessage::Watch;
using News = Watch::News;

namespace {
constexpr uint64_t Settle = CoveredMessage::SettleMs, Answer = CoveredMessage::AnswerMs;
constexpr std::string_view Refusal = "You do not have enough gold for that";

UiText::Snapshot Box(std::string title, std::string answer) {
	return {1, 0, "NpcDialogPanel", UiText::Surface::Menu, {
		{1, -1, UiText::Kind::Other, "Root", "NpcDialogPanel", ""},
		{2, 0, UiText::Kind::Text, "Title", "TextBoxWidget", std::move(title)},
		{3, 0, UiText::Kind::ListItem, "ListItem0", "HoverListItemWidget", ""},
		{4, 2, UiText::Kind::Text, "TextBox", "TextBoxWidget", std::move(answer)},
	}};
}

void Words() {
	Check(CoveredMessage::Words(Box("No gold", "Cancel")) == "No gold", "the message is said without its answers");
	Check(CoveredMessage::Words(Box("", "No gold")) == "No gold", "a box with only rows says those");
	auto idle = Box("Akara", "Trade");
	idle.nodes.resize(2);
	Check(CoveredMessage::Words(idle).empty() && CoveredMessage::Words({}).empty(), "a box with nothing to answer with has no message");
}

void SaidOnce() {
	Watch watch;
	Check(watch.Update(true, "", 0, 900) == News::None, "an empty box is no news");
	Check(watch.Update(true, "You do", 0, 1000) == News::None, "words are given time to fill in");
	Check(watch.Update(true, Refusal, 0, 1000 + Settle) == News::None, "and more of it when they change");
	Check(watch.Update(true, Refusal, 0, 1000 + 2 * Settle) == News::Said && watch.Shown() == Refusal, "then they are said");
	Check(watch.Update(true, Refusal, 0, 9000) == News::None, "once");
	Check(watch.Update(true, "", 0, 9100) == News::Closed && watch.Shown().empty(), "and the box closing is news");
	Check(watch.Update(true, "", 0, 9200) == News::None, "once too");
}

void RefusedAgain(uint64_t each) {
	Watch watch;
	(void)watch.Update(true, Refusal, 900, 1000);
	Check(watch.Update(true, Refusal, 900, 1000 + Settle) == News::Said, "a refusal is said");
	Check(!watch.Waits(900) && watch.Waits(5000), "only a later click is owed words");
	Check(watch.Update(true, Refusal, 900, 5000) == News::None, "the click it answers does not say it twice");
	uint64_t now = 5000;
	int updates = 0;
	for (; watch.Update(true, Refusal, 5000, now += each) == News::None; ++updates) Check(watch.Waits(5000) && now < 7000, "another click has time to be answered");
	Check(now >= 5000 + Answer && updates + 1 >= CoveredMessage::AnswerUpdates, "and updates enough for the game to close the box in");
	Check(!watch.Waits(5000) && watch.Update(true, Refusal, 5000, 9000) == News::None, "the box still standing it was refused again, once for that click");
	Check(watch.Waits(9500) && watch.Update(false, Refusal, 9500, 9510) == News::None && !watch.Waits(9500), "gone from the shop, nothing is owed");
}

void LeftToTheFocus() {
	Watch watch;
	Check(watch.Update(false, "Akara", 0, 1000) == News::None && watch.Update(false, "Akara", 0, 2000) == News::None,
		"with the cursor in the box its own reader says it");
	Check(watch.Update(true, "Akara", 0, 3000) == News::None && watch.Update(true, "Akara", 0, 4000) == News::None,
		"and the shop opening over it does not say it again");
	Check(watch.Update(true, "", 0, 4100) == News::None, "nor does its going count as a message closing");
}
}

int main() {
	Words();
	SaidOnce();
	for (const uint64_t each : {7u, 16u, 143u}) RefusedAgain(each); // 144, 60 and 7 updates a second
	LeftToTheFocus();
	Passed();
}
