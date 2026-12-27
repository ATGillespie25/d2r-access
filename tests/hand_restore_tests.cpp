#include "hand_restore.h"
#include "test_support.h"

#include <string>

using namespace D2RAccess::HandRestore;
namespace SkillCastPlan = D2RAccess::SkillCastPlan;

namespace {
constexpr int Attack = 0, FireBolt = 36, IceBolt = 39, Prayer = 99, Zeal = 106, Vigor = 115;

// A game: slots, two weapon sets of hands, and a clock.
struct Game {
	Restore restore;
	Look look;
	Hands hands[2]{{Attack, Prayer}, {Attack, Vigor}};
	int asked = 0;
	Game() {
		look.now = 1000;
		look.may = true;
		Put(0, FireBolt, Hand::Right);
		Put(1, IceBolt, Hand::Right);
		Put(2, Prayer, Hand::Right);
		Put(3, Zeal, Hand::Left);
		Put(4, Vigor, Hand::Right);
	}
	void Put(size_t slot, int skill, Hand hand) { look.slots[slot] = {skill, hand}; }
	Hands& Now() { return hands[look.secondSet]; }
	Answer Tick(uint64_t ms = 16) {
		look.now += ms;
		look.hands = Now();
		const Answer answer = restore.Tick(look);
		asked += answer.step == Step::Select;
		return answer;
	}
	// The next answer that says something, within `ms`.
	Answer Next(uint64_t ms) {
		for (uint64_t spent = 0; spent < ms; spent += 16) if (const auto answer = Tick(); answer.step != Step::None) return answer;
		return {};
	}
	// A key's skill asked for, put into `hand` and cast, with its blow over after `blow` ms.
	void Key(int skill, Hand hand, uint64_t blow = 200) {
		restore.Asked(look.now, look.secondSet, Now(), skill);
		look.may = false;
		Now().Of(hand) = skill;
		(void)Tick();
		restore.Cast(look.now);
		look.acting = true;
		(void)Tick(blow);
		look.acting = false;
		look.may = true;
	}
	bool Returns(const std::string& what, Hand hand, int skill, int slot) {
		const Answer select = Next(3000);
		Check(select.step == Step::Select && select.slot == slot && select.hand == hand, what + ": the slot of what it held is selected");
		Now().Of(hand) = skill;
		const Answer back = Next(100);
		return back.step == Step::Back && back.hand == hand && back.skill == skill && restore.Idle();
	}
};
}

int main() {
	{
		Game game;
		Check(game.Next(1000).step == Step::None && game.restore.Idle(), "nothing cast, nothing to put back");
		game.Key(FireBolt, Hand::Right);
		Check(game.restore.Owes(false, Hand::Right) && !game.restore.Owes(false, Hand::Left), "the hand the key used is owed its skill, the other is not");
		Check(game.Returns("after a cast", Hand::Right, Prayer, 2), "the aura is back");
		Check(game.asked == 1 && game.Next(3000).step == Step::None && game.Now() == Hands{Attack, Prayer}, "and that is all");
	}
	{
		Game game;
		game.look.may = false; // the key's cast is under way
		game.restore.Asked(game.look.now, false, game.Now(), FireBolt);
		game.Now().right = FireBolt;
		(void)game.Tick();
		game.restore.Cast(game.look.now);
		game.look.may = true;
		Check(game.Next(400).step == Step::None, "nothing is put back before the blow has begun");
		game.look.acting = true;
		Check(game.Next(900).step == Step::None, "nor while it lasts");
		game.look.acting = false;
		Check(game.Tick().step == Step::Select, "it is as soon as it is over");
	}
	{
		Game game;
		game.look.may = false; // the key's cast is under way
		game.restore.Asked(game.look.now, false, game.Now(), FireBolt);
		game.Now().right = FireBolt;
		(void)game.Tick();
		game.restore.Cast(game.look.now);
		game.look.may = true;
		(void)game.Tick(BeginMs);
		Check(game.Now().right == FireBolt && game.asked == 1, "a cast the game did not take is waited for no longer than that");
	}
	{
		Game game;
		game.Key(FireBolt, Hand::Right);
		game.Key(IceBolt, Hand::Right);
		Check(game.Returns("another key before the hand was given back", Hand::Right, Prayer, 2), "the hand gets what the player had there, not the first key's skill");
	}
	{
		// The step back was asked for, and another key pressed before the game answered it.
		Game game;
		game.Key(FireBolt, Hand::Right);
		Check(game.Next(1000).step == Step::Select, "asked for");
		game.restore.Asked(game.look.now, false, game.Now(), IceBolt);
		game.look.may = false;
		game.Now().right = Prayer;
		Check(game.Tick().step == Step::None, "passing through the old skill settles nothing");
		game.Now().right = IceBolt;
		(void)game.Tick();
		game.restore.Cast(game.look.now);
		game.look.may = true;
		Check(game.Returns("a key over a step back", Hand::Right, Prayer, 2), "and it is still owed");
	}
	{
		Game game;
		game.Key(Zeal, Hand::Left);
		Check(!game.restore.Owes(false, Hand::Right) && game.Now().right == Prayer, "a skill of the left hand leaves the aura in the right alone");
		const Answer lost = game.Next(1000);
		Check(lost.step == Step::Lost && lost.hand == Hand::Left && lost.skill == Attack && game.asked == 0, "what stands in no slot of the hand is lost where the game cannot be asked for it by itself");
		Check(game.restore.Idle() && game.Next(2000).step == Step::None, "said once");
	}
	{
		Game game;
		game.Key(FireBolt, Hand::Right);
		game.look.may = false; // dead, a menu open, or a level loading
		Check(game.Next(5000).step == Step::None && game.asked == 0, "nothing is asked of the game while the player is dead or in a menu");
		game.look.may = true;
		Check(game.Returns("after death, a menu or a level", Hand::Right, Prayer, 2), "it is made good once back in play");
	}
	{
		Game game;
		game.Key(FireBolt, Hand::Right);
		game.look.secondSet = true;
		Check(game.Next(2000).step == Step::None && game.Now().right == Vigor, "the other weapon set has hands of its own: they are left alone");
		game.Key(IceBolt, Hand::Right);
		Check(game.Returns("on the second set", Hand::Right, Vigor, 4) == false, "the first set's hand is still owed");
		Check(game.Now().right == Vigor && !game.restore.Owes(true, Hand::Right) && game.restore.Owes(false, Hand::Right), "each by itself");
		game.look.secondSet = false;
		Check(game.Returns("back on the first set", Hand::Right, Prayer, 2), "and it is put back when that set is in use again");
	}
	{
		// The hands of the new set come an update before the set itself.
		Game game;
		game.Key(FireBolt, Hand::Right);
		game.hands[0].right = Vigor;
		Check(game.Tick().step == Step::None && game.asked == 0, "a hand that changed under us is not overwritten");
		game.hands[0].right = FireBolt;
		Check(game.Returns("after a blink", Hand::Right, Prayer, 2), "nor forgotten for one look");
	}
	{
		Game game;
		game.Key(FireBolt, Hand::Right);
		game.Now().right = Vigor;
		const Answer kept = game.Next(1000);
		Check(kept.step == Step::Kept && kept.skill == Vigor && game.asked == 0 && game.Next(3000).step == Step::None, "a skill the player chose meanwhile stays");
	}
	{
		Game game;
		game.Key(FireBolt, Hand::Right);
		game.restore.Chosen(false, FireBolt);
		Check(game.restore.Idle() && game.Next(3000).step == Step::None && game.Now().right == FireBolt, "so does the key's own skill, chosen with the game's key");
	}
	{
		Game game;
		game.look.may = false;
		game.restore.Asked(game.look.now, false, game.Now(), Vigor);
		game.Now().right = Vigor;
		(void)game.Tick();
		game.restore.Keep(false, Hand::Right);
		game.look.may = true;
		Check(game.restore.Idle() && game.Next(3000).step == Step::None && game.asked == 0, "an aura's key switches to it, and it stays");
		game.Key(FireBolt, Hand::Right);
		game.look.may = false;
		game.restore.Asked(game.look.now, false, game.Now(), Prayer);
		game.Now().right = Prayer;
		(void)game.Tick();
		game.restore.Keep(false, Hand::Right);
		game.look.may = true;
		Check(game.restore.Idle() && game.Now().right == Prayer, "pressed while another is owed it stays too");
	}
	{
		// "Refused" was said, and then the server answered after all.
		Game game;
		game.restore.Asked(game.look.now, false, game.Now(), FireBolt);
		Check(game.Next(900).step == Step::None, "nothing changed yet");
		game.Now().right = FireBolt;
		Check(game.Returns("a hand that changed late", Hand::Right, Prayer, 2), "it is put back all the same");
		game.restore.Asked(game.look.now, false, game.Now(), FireBolt);
		(void)game.Next(LateMs + 100);
		game.Now().right = FireBolt;
		Check(game.Next(2000).step == Step::None, "long after, a change is the player's");
	}
	{
		// The step back itself is answered late, by a server that took as long before.
		Game game;
		game.restore.Asked(game.look.now, false, game.Now(), FireBolt);
		(void)game.Tick(700);
		game.Now().right = FireBolt;
		(void)game.Tick();
		game.Key(FireBolt, Hand::Right);
		Check(game.asked == 1 || game.Next(1000).step == Step::Select, "asked for");
		Check(game.Next(1200).step == Step::None, "a slow server is waited for");
		game.Now().right = Prayer;
		Check(game.Next(100).step == Step::Back && game.asked == 1, "and not asked twice");
	}
	{
		Game game;
		game.Key(FireBolt, Hand::Right);
		Check(game.Next(1000).step == Step::Select, "asked for");
		const uint64_t first = game.look.now;
		Check(game.Next(1000).slot == 2 && game.look.now - first >= RetryMs && game.Next(1000).slot == 2, "a step back the game does not make is asked for twice more, spaced");
		const Answer lost = game.Next(AttemptMs + 200);
		Check(lost.step == Step::Lost && lost.skill == Prayer && game.asked == Attempts, "and then given up, and said");
		Check(game.restore.Idle() && game.Next(3000).step == Step::None, "once");
	}
	for (const int refused : {1, 2, 3}) {
		// The game does not take the call itself, so often.
		Game game;
		game.Key(FireBolt, Hand::Right);
		for (int time = 0; time < refused; ++time) {
			const uint64_t before = game.look.now;
			Check(game.Next(1000).slot == 2 && (time == 0 || game.look.now - before >= RetryMs - 16), "the same slot is asked for, after a moment");
			game.restore.Unsent();
			Check(!game.restore.Unanswered(), "no answer is waited for");
		}
		if (refused < Attempts) Check(game.Returns("refused at first", Hand::Right, Prayer, 2), "it is back");
		else Check(game.Next(1000).step == Step::Lost && game.restore.Idle(), "refused each time, it is said");
	}
	{
		Game game;
		game.restore.Asked(game.look.now, false, game.Now(), FireBolt);
		game.restore.Unsent();
		Check(game.restore.Idle() && !game.restore.Owes(false, Hand::Right), "a key's request the game did not take owes nothing");
	}
	{
		// 2026-12-27: the right hand held Attack, and the only slot with Attack was assigned for the left. Selected, it
		// goes there, and the right hand kept the last spell.
		for (const bool bySkill : {false, true}) {
			Game game;
			game.Now().right = Attack;
			game.Put(5, Attack, Hand::Left);
			game.look.bySkill = bySkill;
			game.Key(FireBolt, Hand::Right);
			const Answer answer = game.Next(3000);
			Check(game.asked == 0 && answer.hand == Hand::Right && answer.skill == Attack, "a slot of the other hand is left alone");
			Check(answer.step == (bySkill ? Step::Skill : Step::Lost), "the skill is asked for by itself, where that can be done");
			if (bySkill) {
				game.Now().right = Attack;
				Check(game.Next(100).step == Step::Back, "and is back");
			}
			Check(game.restore.Idle() && game.Next(3000).step == Step::None, "and that is all");
			game.Put(6, Attack, Hand::Right);
			game.Now().right = Attack;
			(void)game.Tick();
			game.Key(FireBolt, Hand::Right);
			Check(game.Returns("in slots of either hand", Hand::Right, Attack, 6), "of two slots the hand's own is taken");
		}
	}
	{
		Game game;
		game.look.slots[2].hand.reset();
		game.Key(FireBolt, Hand::Right);
		Check(game.Next(3000).step == Step::Lost && game.asked == 0, "a slot whose hand is not known is not tried");
	}
	{
		Game game;
		game.look.bySkill = true;
		game.Key(FireBolt, Hand::Right);
		Check(game.Next(1000).step == Step::Select && game.Next(1000).step == Step::Skill && game.Next(1000).step == Step::Select,
			"when one way does not work the other has its turn");
		Check(game.Next(AttemptMs + 200).step == Step::Lost && game.restore.Idle() && game.Next(3000).step == Step::None, "and then it is given up, once");
	}
	{
		Game game;
		game.look.bySkill = true;
		game.look.slots[2] = {};
		game.Key(FireBolt, Hand::Right);
		for (int time = 0; time < Attempts; ++time) {
			Check(game.Next(1000).step == Step::Skill, "a skill the game does not take by itself is asked for again");
			Check(!game.restore.Owes(false, Hand::Left), "which is nothing to the other hand");
			game.restore.Unsent();
		}
		Check(game.Next(1000).step == Step::Lost, "but not for ever");
	}
	for (const uint64_t delay : {100, 400, 700}) for (const bool comes : {true, false}) {
		// The aura is asked for again, and the first key pressed anew 50 ms later: the hand still shows its skill, and
		// the game is about to change it.
		using SkillCastPlan::Plan;
		Game game;
		game.look.may = false;
		game.restore.Asked(game.look.now, false, game.Now(), FireBolt);
		(void)game.Tick(delay);
		game.Now().right = FireBolt;
		Check(game.restore.Unanswered(), "until a look shows it nothing is known of it");
		(void)game.Tick();
		Check(!game.restore.Unanswered(), "and then nothing more is to come");
		game.look.may = true;
		(void)game.Tick(1);
		Check(game.asked == 1 && game.restore.Unanswered(), "the aura is asked for");
		game.look.may = false;
		const uint64_t aura = game.look.now;
		(void)game.Tick(50);
		Plan plan;
		plan.Begin(game.look.now);
		auto step = plan.Tick(game.look.now, FireBolt, game.look.hands, game.restore.Unanswered());
		Check(step.step == SkillCastPlan::Step::Select, "the hand is not believed");
		const uint64_t pressed = game.look.now;
		game.restore.Asked(game.look.now, false, game.look.hands, FireBolt);
		while (step.step == SkillCastPlan::Step::Select || step.step == SkillCastPlan::Step::Wait) {
			if (comes && game.look.now + 10 >= aura + delay) game.Now().right = Prayer;
			if (comes && game.look.now + 10 >= pressed + delay) game.Now().right = FireBolt;
			(void)game.Tick(10);
			step = plan.Tick(game.look.now, FireBolt, game.look.hands, game.restore.Unanswered());
		}
		if (comes ? delay < SkillCastPlan::HandMs : delay == 100) {
			Check(step.step == SkillCastPlan::Step::Ready && game.Now().right == FireBolt, "it is cast in the end");
			if (comes) Check(step.waited == delay, "after the time its own answer takes, and no more");
		} else Check(step.step == SkillCastPlan::Step::Refused, "a connection too slow to tell in time casts nothing, rather than with the aura's hand");
		game.look.may = true;
		if (comes) (void)game.Tick(700);
		game.Now().right = FireBolt;
		Check(game.restore.Owes(false, Hand::Right), "and the aura is still owed");
	}
	{
		// A second key pressed in the very update that shows the first one's skill.
		Game game;
		game.look.may = false;
		game.restore.Asked(game.look.now, false, game.Now(), FireBolt);
		game.Now().right = FireBolt;
		game.look.now += 16;
		game.restore.Asked(game.look.now, false, game.Now(), IceBolt);
		game.Now().right = IceBolt;
		(void)game.Tick();
		game.look.may = true;
		Check(game.Returns("a key in the update of the one before", Hand::Right, Prayer, 2), "the hand gets what the player had there");
	}
	for (const uint64_t delay : {100, 400, 700}) for (const int answered : {0, 1, 2, 3}) {
		// Two keys pressed 50 ms apart, on a connection of that delay, of which the game takes neither, one or both.
		Game game;
		game.look.may = false;
		game.restore.Asked(game.look.now, false, game.Now(), FireBolt);
		(void)game.Tick(50);
		game.restore.Asked(game.look.now, false, game.Now(), IceBolt);
		Check(game.restore.Owes(false, Hand::Left) && game.restore.Owes(false, Hand::Right), "either hand may be about to lose what it holds");
		(void)game.Tick(delay - 50);
		if (answered & 1) game.Now().right = FireBolt;
		(void)game.Tick(50);
		if (answered & 2) game.Now().right = IceBolt;
		(void)game.Tick();
		game.look.may = true;
		if (answered) Check(game.Returns("two keys, answered late", Hand::Right, Prayer, 2), "whichever the game took, the aura is back");
		else Check(game.Next(4000).step == Step::None && game.asked == 0 && game.restore.Idle() && game.Now().right == Prayer, "refused both, nothing is owed");
	}
	{
		// Keys of either hand, answered in one update: each hand is owed what it held.
		Game game;
		game.Put(5, Attack, Hand::Left);
		game.look.may = false;
		game.restore.Asked(game.look.now, false, game.Now(), FireBolt);
		game.restore.Asked(game.look.now, false, game.Now(), Zeal);
		game.Now() = {Zeal, FireBolt};
		(void)game.Tick(400);
		game.look.may = true;
		Check(!game.Returns("both hands at once", Hand::Right, Prayer, 2) && game.Returns("both hands at once", Hand::Left, Attack, 5), "both are given back");
	}
	{
		// The aura's own key, or the list of skills, while a key's skill is still on its way.
		Game game;
		game.look.may = false;
		game.restore.Asked(game.look.now, false, game.Now(), FireBolt);
		game.restore.Keep(false, Hand::Right);
		(void)game.Tick(400);
		game.Now().right = FireBolt;
		(void)game.Tick();
		game.look.may = true;
		Check(game.Returns("kept before the skill came", Hand::Right, Prayer, 2), "a skill on its way is still owed for");
	}
	{
		// A step back that comes when an aura's key has the hand already.
		Game game;
		game.Key(FireBolt, Hand::Right);
		Check(game.Next(1000).step == Step::Select, "asked for");
		game.look.may = false;
		game.restore.Asked(game.look.now, false, game.Now(), Vigor);
		(void)game.Tick(400);
		game.Now().right = Vigor;
		(void)game.Tick();
		game.restore.Keep(false, Hand::Right);
		Check(game.restore.Idle() && game.Next(3000).step == Step::None, "what was asked for before it is not to come any more");
	}
	{
		Game game;
		game.Key(FireBolt, Hand::Right);
		game.hands[0] = {};
		Check(game.Next(3000).step == Step::None && game.asked == 0, "hands that cannot be read change nothing");
		game.restore.Clear();
		Check(game.restore.Idle(), "another game owes nothing");
	}
	Passed();
}
