#include "hold_stack.h"
#include "test_support.h"

#include <iterator>

using namespace D2RAccess::Play;

int main() {
	HoldStack stack;
	Check(!stack.Top(), "nothing held");
	stack.Press({Command::Skill1, false});
	stack.Press({Command::Skill2, true});
	Check(stack.Top() == HeldPress{Command::Skill2, true}, "the last pressed has the character");
	stack.Release(Command::Skill2);
	Check(stack.Top() == HeldPress{Command::Skill1, false}, "the earlier one has it again when that comes up");
	stack.Press({Command::Skill2, false});
	stack.Press({Command::Skill3, false});
	stack.Release(Command::Skill2);
	Check(stack.Top()->command == Command::Skill3, "one that is not on top comes up without a change");
	stack.Release(Command::Skill3);
	Check(stack.Top()->command == Command::Skill1, "and is not given it later");
	stack.Press({Command::Skill1, true});
	Check(stack.Top() == HeldPress{Command::Skill1, true}, "pressed again it is as it was pressed last");
	stack.Release(Command::Skill1);
	Check(!stack.Top(), "and held once, not twice");
	stack.Press({Command::Act, false});
	Check(!stack.Top(), "what is no hold is not held");
	for (int round = 0; round < 3; ++round) for (const Command hold : Holds) stack.Press({hold, false});
	Check(stack.Top()->command == *std::rbegin(Holds), "every hold at once fits");
	stack.Clear();
	Check(!stack.Top(), "cleared");
	for (int slot = 0; slot < SkillSlots; ++slot)
		Check(SkillSlot(SkillOf(slot)) == slot && AssignSlot(AssignOf(slot)) == slot && IsHold(SkillOf(slot)) && !IsHold(AssignOf(slot)), "each slot has its key and its assignment");
	Check(SkillSlot(Command::Act) == -1 && AssignSlot(Command::Skill1) == -1 && SkillOf(SkillSlots) == Command::None && AssignOf(-1) == Command::None, "nothing else has one");
	Passed();
}
