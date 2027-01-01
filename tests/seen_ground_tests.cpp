#include "seen_ground.h"
#include "test_support.h"

using namespace D2RAccess;
using CollisionWorld::Position;

int main() {
	SeenGround::Ledger ledger;
	const Position at{1000, 2000};
	Check(!ledger.Seen(2, at), "nothing is seen before anybody looked");
	ledger.See(1, 2, at);
	Check(ledger.Seen(2, at) && ledger.Seen(2, {at.x + 15, at.y + 15}) && ledger.Seen(2, {at.x - 30, at.y}), "what is on screen is seen");
	Check(!ledger.Seen(2, {at.x + 25, at.y + 25}) && !ledger.Seen(2, {at.x + 40, at.y}) && !ledger.Seen(3, at), "what is off it is not, nor another level");
	ledger.See(1, 2, {at.x + 100, at.y});
	Check(ledger.Seen(2, at) && ledger.Seen(2, {at.x + 100, at.y}), "what was seen stays seen");
	ledger.See(1, 3, at);
	ledger.Forget(2);
	Check(!ledger.Seen(2, at) && ledger.Seen(3, at), "a level forgotten is forgotten alone");
	ledger.See(2, 2, at);
	Check(!ledger.Seen(3, at) && ledger.Seen(2, at), "another game begins with nothing");
	ledger.Clear();
	Check(!ledger.Seen(2, at), "and so does a clearing");
	Passed();
}
