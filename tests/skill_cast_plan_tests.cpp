#include "skill_cast_plan.h"
#include "skill_facts.h"
#include "test_support.h"

using namespace D2RAccess;
using namespace D2RAccess::SkillCastPlan;

namespace {
constexpr int Attack = 0, FireBolt = 36, IceBolt = 39, Prayer = 99, Zeal = 106;
}

int main() {
	Plan plan;
	Check(!plan.Active() && plan.Tick(0, FireBolt, {}).step == Step::Idle, "nothing pressed, nothing done");

	plan.Begin(1000);
	Check(plan.Tick(1000, NoSkill, {Attack, FireBolt}).step == Step::Empty && !plan.Active(), "an empty slot is the end of it");

	plan.Begin(1000);
	Answer answer = plan.Tick(1000, FireBolt, {Attack, FireBolt});
	Check(answer.step == Step::Ready && answer.hand == Hand::Right && !answer.selected && answer.skill == FireBolt, "a hand that holds it is used, and nothing selected");
	plan.Begin(1000);
	answer = plan.Tick(1000, FireBolt, {FireBolt, IceBolt});
	Check(answer.step == Step::Ready && answer.hand == Hand::Left && !answer.selected, "the left one too, with the right left alone");

	plan.Begin(1000);
	answer = plan.Tick(1000, FireBolt, {Attack, Prayer});
	Check(answer.step == Step::Select && answer.skill == FireBolt && plan.Before() == Hands{Attack, Prayer}, "else the game is asked, once");
	Check(plan.Tick(1016, FireBolt, {Attack, Prayer}).step == Step::Wait, "nothing is cast while no hand holds it");
	Check(plan.Tick(1300, FireBolt, {Attack, IceBolt}).step == Step::Wait, "nor when a hand changed to something else");
	answer = plan.Tick(1400, FireBolt, {Attack, FireBolt});
	Check(answer.step == Step::Ready && answer.hand == Hand::Right && answer.selected && answer.waited == 400, "a late change is taken, with the hand that changed");
	Check(!plan.Active(), "and then it is over");

	plan.Begin(1000);
	(void)plan.Tick(1000, Zeal, {Attack, Prayer});
	answer = plan.Tick(1016, Zeal, {Zeal, Prayer});
	Check(answer.step == Step::Ready && answer.hand == Hand::Left, "a skill of the left hand is cast with the left");

	plan.Begin(1000);
	(void)plan.Tick(1000, FireBolt, {Attack, Prayer});
	Check(plan.Tick(1000 + HandMs - 1, FireBolt, {Attack, Prayer}).step == Step::Wait, "it waits as long as it may");
	answer = plan.Tick(1000 + HandMs, FireBolt, {Attack, Prayer});
	Check(answer.step == Step::Refused && answer.skill == FireBolt && !plan.Active(), "a hand that does not change in time is a refusal, by the skill's name");

	// The weapon set changes the slot after the game was asked.
	plan.Begin(1000);
	(void)plan.Tick(1000, FireBolt, {Attack, Prayer});
	Check(plan.Tick(1016, IceBolt, {Attack, IceBolt}).step == Step::Wait, "what the slot holds later is not what was asked for");
	Check(plan.Tick(1032, NoSkill, {Attack, FireBolt}).step == Step::Ready, "and what was asked for still is");

	plan.Begin(1000);
	Check(plan.Tick(1000, SkillFacts::PortalScroll, {Attack, SkillFacts::PortalTome}).step == Step::Ready, "Town Portal is one skill, by scroll or tome");

	plan.Begin(1000);
	(void)plan.Tick(1000, FireBolt, {Attack, Prayer});
	plan.Cancel();
	Check(plan.Tick(1016, FireBolt, {Attack, FireBolt}).step == Step::Idle, "a cancelled press casts nothing");

	plan.Begin(1000);
	answer = plan.Tick(1000, FireBolt, {Attack, FireBolt}, true);
	Check(answer.step == Step::Select && answer.skill == FireBolt, "with an answer outstanding a hand is not believed: the game is asked");
	Check(plan.Tick(1050, FireBolt, {Attack, FireBolt}, true).step == Step::Wait && plan.Tick(1100, FireBolt, {Attack, Prayer}, true).step == Step::Wait,
		"nothing is cast while the other may still come, nor when it has");
	answer = plan.Tick(1150, FireBolt, {Attack, FireBolt});
	Check(answer.step == Step::Ready && answer.hand == Hand::Right && answer.waited == 150, "but as soon as both have");

	for (const int aura : {98, 102, 113, 119, 122, 123, 99, 109, 115, 120, 125}) Check(SkillFacts::IsAura(aura), "the Paladin's auras are auras");
	for (const int other : {Attack, FireBolt, Zeal, 112, 117, 121, 58, 389, -1}) Check(!SkillFacts::IsAura(other), "his blows, spells and what others keep up are not");
	Check(SkillFacts::OnGround(59) && !SkillFacts::OnGround(FireBolt) && !SkillFacts::OnGround(-1), "Blizzard goes to the ground, Fire Bolt to an enemy");
	Check(SkillFacts::Fights(59) && SkillFacts::Fights(66) && SkillFacts::Fights(Attack) && SkillFacts::Fights(SkillFacts::Whirlwind), "a curse is meant for enemies as a blow is");
	Check(!SkillFacts::Fights(TeleportAim::Skill) && !SkillFacts::Fights(SkillFacts::Leap) && !SkillFacts::Fights(74) && !SkillFacts::Fights(40), "a hop, a corpse's skill and an armour are not");
	for (size_t at = 1; at < std::size(SkillFacts::GroundSkills); ++at)
		Check(SkillFacts::GroundSkills[at - 1] < SkillFacts::GroundSkills[at], "the list is sorted, as it is searched");
	Passed();
}
