#include "cast_gate.h"
#include "play_requests.h"
#include "skill_turns.h"
#include "test_support.h"

using namespace D2RAccess;
using Play::Command;

namespace {
struct Keys {
	Play::Requests requests;
	SkillTurns::Turns turns;
	void Press(Command command, uint32_t key) { if (requests.Down(command, key)) requests.Begin(command); }
	// What an update does: the last fresh press, else whose turn it is.
	std::optional<Command> Update() {
		for (int slot = 0; slot < Play::SkillSlots; ++slot) turns.Look(slot, requests.Held(Play::SkillOf(slot)));
		std::optional<Command> last;
		while (const auto begun = requests.TakeBegun(Play::SkillHolds)) { turns.Pressed(Play::SkillSlot(begun->command)); last = begun->command; }
		if (last) return last;
		const auto next = turns.Next(requests.Latest());
		return next ? std::optional(next->command) : std::nullopt;
	}
};

void Holds() {
	Keys keys;
	Check(!keys.Update(), "no key, nobody's turn");
	keys.Press(Command::Skill1, 'Q');
	Check(keys.Update() == Command::Skill1, "a key pressed has its turn");
	keys.Press(Command::Skill2, 'E');
	Check(keys.Update() == Command::Skill2, "the last pressed wins");
	keys.requests.Up(Command::Skill2);
	Check(keys.Update() == Command::Skill1, "and the earlier one goes on when it comes up");
	keys.Press(Command::Skill3, 'R');
	keys.requests.Up(Command::Skill3);
	Check(keys.Update() == Command::Skill3, "a tap between two updates has its turn");
	Check(keys.Update() == Command::Skill1, "and the held key goes on after it");
	keys.Press(Command::Away, 'S');
	Check(!keys.Update(), "a key that walks, pressed later, has the character");
	keys.requests.Up(Command::Away);
	Check(keys.Update() == Command::Skill1, "and gives it back");
	keys.turns.Done(0);
	Check(!keys.Update(), "a key whose work is done does nothing more held on");
	keys.requests.Up(Command::Skill1);
	(void)keys.Update();
	keys.Press(Command::Skill1, 'Q');
	Check(keys.Update() == Command::Skill1, "until it is pressed again");
}

void HeldThroughADeath() {
	Keys keys;
	keys.Press(Command::Skill1, 'Q');
	keys.Press(Command::Skill2, 'E');
	(void)keys.Update();
	keys.turns.Drop();
	Check(!keys.Update(), "a key held through a death, a menu or another level begins no fight after it");
	keys.requests.Up(Command::Skill2);
	Check(!keys.Update(), "nor does the one under it");
	keys.Press(Command::Skill4, 'A');
	Check(keys.Update() == Command::Skill4, "a fresh press does");
	keys.requests.Up(Command::Skill4);
	Check(!keys.Update(), "without waking the old one");
}

void Gates() {
	CastGate::Gate gate;
	gate.Tick(true, 100);
	Check(!gate.Shut(), "a character who acts without a cast of ours holds nobody up");
	gate.Sent(1000, 0);
	gate.Tick(false, 1100);
	Check(gate.Shut(), "a cast on its way is waited for");
	gate.Tick(true, 1200);
	gate.Tick(true, 2000);
	Check(gate.Shut(), "and one under way, however long");
	gate.Tick(false, 2016);
	Check(!gate.Shut(), "the moment it is over the character may move");
	gate.Sent(3000, 0);
	gate.Tick(false, 3000 + CastGate::UnseenMs - 1);
	Check(gate.Shut(), "one of which nothing shows");
	gate.Tick(false, 3000 + CastGate::UnseenMs);
	Check(!gate.Shut(), "holds the player no longer than that");
}
}

int main() {
	Holds();
	HeldThroughADeath();
	Gates();
	Passed();
}
