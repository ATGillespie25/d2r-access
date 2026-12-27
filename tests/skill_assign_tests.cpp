#include "skill_assign.h"
#include "test_support.h"

using namespace D2RAccess::SkillAssign;

int main() {
	constexpr int FireBolt = 36, IceBolt = 39, Teleport = 54;
	const Table empty{-1, -1, -1, -1, -1, -1, -1, -1};
	Table slots = empty;
	{
		Watch watch;
		slots[0] = IceBolt;
		Check(watch.Look(slots, false).empty(), "the first look only learns the slots");
		Check(watch.Look(slots, false).empty(), "nothing changed, nothing told");
		slots[0] = FireBolt;
		auto changes = watch.Look(slots, false);
		Check(changes.size() == 1 && changes[0].slot == 0 && changes[0].skill == FireBolt && changes[0].before == IceBolt, "a change tells what came and what it replaced");
		Check(watch.Look(slots, false).empty(), "once");
		Check(watch.Look(std::nullopt, false).empty() && watch.Look(slots, false).empty(), "slots that cannot be read are not empty ones");
		slots[0] = -1;
		slots[5] = FireBolt;
		changes = watch.Look(slots, false);
		Check(changes.size() == 2 && changes[0].slot == 5 && changes[1].slot == 0 && changes[1].skill == NoSkill, "two at once: the skill moved, then the slot it left");
		Table other = empty;
		other[2] = Teleport;
		Check(watch.Look(other, true).empty(), "the other weapon set's slots are no change");
		other[3] = FireBolt;
		Check(watch.Look(other, true).size() == 1, "and are watched from there");
		watch.Clear();
		Check(watch.Look(empty, true).empty(), "the list opened again starts afresh");
		Table portal = empty;
		portal[1] = 219;
		(void)watch.Look(portal, true);
		portal[1] = 220;
		Check(watch.Look(portal, true).empty(), "a Town Portal by tome or by scroll is one skill");
	}
	{
		using Answer = Request::Answer;
		Request request;
		slots = empty;
		Check(request.Tick(slots, false, 0) == Answer::None, "nothing asked, nothing answered");
		request.Ask(2, FireBolt, 1000);
		Check(request.Tick(slots, false, 1100) == Answer::None && request.Active(), "it is waited for");
		slots[2] = FireBolt;
		Check(request.Tick(slots, false, 1200) == Answer::Made && !request.Active(), "the slot holds it: made");
		request.Ask(2, FireBolt, 2000);
		Check(request.Tick(slots, true, 2000) == Answer::Already, "asked for again, it is there already, and that is an answer too");
		request.Ask(2, IceBolt, 3000);
		Check(request.Tick(slots, false, 3000 + AnswerMs - 1) == Answer::None, "a slow answer is waited for");
		Check(request.Tick(slots, false, 3000 + AnswerMs) == Answer::Refused && !request.Active(), "and then it is refused");
		request.Ask(2, IceBolt, 4000);
		Check(request.Tick(std::nullopt, false, 4000 + AnswerMs) == Answer::Refused, "slots that cannot be read prove nothing");
	}
	Check(!Told(0, 100), "with no change said, the skill's own words are news");
	Check(Told(1000, 1034) && Told(1000, 1050), "right behind the change they only repeat it");
	Check(!Told(1000, 1000 + FollowMs + 1), "later they are news again");
	Passed();
}
