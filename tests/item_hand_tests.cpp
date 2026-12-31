#include "item_hand.h"
#include "test_support.h"

using namespace D2RAccess::ItemHand;

int main() {
	constexpr uint32_t Gem = 40, Sword = 7, Tome = 9;
	const Under sword{Sword, 2, 0};
	Check(Resolve(Gem, 0, sword, {Sword, 2, 1}, true, false) == Outcome::Socketed,
		"a gem that leaves the hand onto a socketed sword that stays put was socketed");
	Check(Resolve(Gem, 0, sword, sword, true, false) == Outcome::Placed,
		"an unchanged filled count cannot confirm a socketing");
	Check(Resolve(Gem, 0, {Sword, 2, UnknownFilled}, {Sword, 2, 1}, true, false) == Outcome::Placed,
		"an unknown original filled count cannot confirm a socketing");
	Check(Resolve(Gem, 0, sword, {Sword, 2, UnknownFilled}, true, false) == Outcome::Placed,
		"an unknown resulting filled count cannot confirm a socketing");
	Check(Resolve(Gem, 0, sword, {Sword, 2, 3}, true, false) == Outcome::Placed,
		"an invalid filled count cannot confirm a socketing");
	Check(Resolve(Gem, 0, {Sword, 2, 2}, {Sword, 2, 2}, true, false) == Outcome::Placed,
		"a full item cannot claim to accept another gem");
	Check(Resolve(Gem, 0, sword, {Sword, 3, 1}, true, false) == Outcome::Placed,
		"a changed socket total does not confirm the same target state");
	Check(Resolve(Gem, 0, {Sword}, {Sword}, true, false) == Outcome::Placed,
		"an item with no sockets never claims to have taken a gem");
	Check(Resolve(Gem, 0, {Tome, 0, 0, 5}, {Tome, 0, 0, 6}, false, false) == Outcome::Merged,
		"a scroll that leaves the hand onto a tome that grows went into it");
	// Monastery, 2026-09-28: a gem thrown with X over a sword with no sockets was announced as added to it.
	Check(Resolve(Gem, 0, sword, sword, true, true) == Outcome::Thrown,
		"a gem that leaves the hand by the drop button was thrown away, whatever lies under it");
	Check(Resolve(Gem, 0, {Sword}, {Sword}, false, false) == Outcome::Placed,
		"an unchanged item under the hand never claims to have taken the carried one");
	Check(Resolve(Gem, Sword, sword, {Gem}, true, false) == Outcome::Swapped,
		"the game handing back the sword instead is a swap, not a socketing");
	Check(Resolve(Gem, 0, {}, {Gem}, true, false) == Outcome::Placed, "a gem put into an empty cell was placed");
	Check(Resolve(Gem, 0, sword, {}, true, false) == Outcome::Placed, "a focus that no longer rests on the sword cannot claim a socketing");
	Check(Resolve(Gem, 0, {Gem, 1}, {Gem, 1}, true, false) == Outcome::Placed,
		"a cell still reporting the item just picked up is not a target it can go into");
	Check(Resolve(Gem, Gem, sword, sword, true, true) == Outcome::None, "the same item still in hand is no change");
	Check(Resolve(0, Gem, {}, sword, true, false) == Outcome::None, "a pickup is the caller's own notice");

	using Answer = Settling::Answer;
	constexpr uint64_t Limit = Settling::WaitMs;
	Settling settling;
	{
		Settling waits;
		Check(!waits.Waits(1000), "nothing let go of, nothing owed");
		waits.Start(7, 1000);
		Check(waits.Waits(1000 + Settling::LostMs - 1) && !waits.Waits(1000 + Settling::LostMs), "an answer is owed until it is lost");
		(void)waits.Tick({.grounded = true}, 1001);
		Check(!waits.Waits(1002), "and no longer once it came");
	}
	Check(settling.Tick({.grounded = true}, 0) == Answer::None, "with nothing let go of there is nothing to say");
	settling.Start(Gem, 1000);
	Check(settling.Tick({.focused = true, .carried = true}, 1000) == Answer::Placed, "an item under the focus and the player's was placed there, at once");
	Check(settling.Tick({.focused = true, .carried = true}, 1010) == Answer::None, "and is said once");
	settling.Start(Gem, 1000);
	Check(settling.Tick({.focused = true}, 1000) == Answer::None, "a cell that may still show the item it held is not believed yet");
	Check(settling.Tick({.focused = true, .grounded = true}, 1030) == Answer::Dropped, "an item on the ground was dropped, whatever the focus is on");
	settling.Start(Gem, 1000);
	Check(settling.Tick({.focused = true}, 1000 + Limit) == Answer::Placed, "a mercenary's slot holds an item no longer the player's");
	settling.Start(Gem, 1000);
	Check(settling.Tick({.carried = true}, 1000 + Limit - 1) == Answer::None, "an item put elsewhere is waited for");
	Check(settling.Tick({.carried = true}, 1000 + Limit) == Answer::Released, "and no place is claimed for it");
	settling.Start(Gem, 1000);
	Check(settling.Tick({}, 1000 + Limit) == Answer::None && settling.Tick({}, 1000 + Settling::LostMs) == Answer::Released,
		"one that is nowhere may still turn up, and then no place is claimed for it either");
	settling.Start(Gem, 1000);
	Check(settling.Tick({}, 1000 + Limit) == Answer::None && settling.Tick({.grounded = true}, 1100 + Limit) == Answer::Dropped,
		"one that takes its time to reach the ground was dropped");
	settling.Start(Gem, 1000);
	Check(settling.Tick({.paid = true}, 1050) == Answer::Sold, "gone while a shop paid for it, it was sold");
	settling.Start(Gem, 1000);
	Check(settling.Tick({.carried = true, .paid = true}, 1050) == Answer::None, "but not while it is still the player's");
	settling.Start(Gem, 1000);
	settling.Cancel();
	Check(settling.Tick({.grounded = true}, 1001) == Answer::None, "a hand that fills again ends the wait");

	Names names;
	names.Remember(Sword, "Mandoble", 6, "Filo de la tormenta. raro");
	Check(names.Recall(Sword, "Mandoble", 6) == "Filo de la tormenta. raro", "a tooltip name is recalled for the same item");
	Check(names.Recall(Sword, "Hacha", 6).empty(), "a recycled id on a different base is not misnamed");
	Check(names.Recall(Sword, "Mandoble", 4).empty(), "a recycled id of another quality is not misnamed");
	names.Offer(Sword, "Mandoble", 6, "Mandoble tosco");
	Check(names.Recall(Sword, "Mandoble", 6) == "Filo de la tormenta. raro", "what is offered does not take the tooltip's place");
	names.Offer(Sword + 1, "Garrote", 1, "Garrote tosco");
	Check(names.Recall(Sword + 1, "Garrote", 1) == "Garrote tosco", "and names an item no tooltip was read of");
	names.Remember(0, "Mandoble", 6, "x");
	Check(names.Recall(0, "Mandoble", 6).empty(), "an unknown id is never remembered");
	names.Clear();
	Check(names.Recall(Sword, "Mandoble", 6).empty(), "clearing forgets every name");
	Passed();
}
