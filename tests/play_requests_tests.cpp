#include "play_requests.h"
#include "test_support.h"

#include <optional>

using D2RAccess::Play::Command;
using D2RAccess::Play::Requests;

int main() {
	{
		Requests requests;
		Check(requests.Take(true) == Command::None, "nothing asked, nothing taken");
		requests.Post(Command::Stop);
		requests.Post(Command::Swap);
		Check(requests.Take(true) == Command::Stop && requests.Take(true) == Command::Swap, "two pressed in one update are both taken, in order");
		Check(requests.Take(true) == Command::None, "and once");
		requests.Post(Command::None);
		Check(requests.Take(true) == Command::None, "no command is no request");
	}
	{
		Requests requests;
		for (int repeat = 0; repeat < 5; ++repeat) requests.Post(Command::TargetNext);
		requests.Post(Command::TargetPrevious);
		requests.Post(Command::TargetNext);
		Check(requests.Take(true) == Command::TargetNext && requests.Take(true) == Command::TargetPrevious
			&& requests.Take(true) == Command::TargetNext && requests.Take(true) == Command::None, "a held key's repeats wait as one");
	}
	{
		Requests requests;
		for (size_t at = 0; at < Requests::Capacity; ++at) requests.Post(at % 2 ? Command::LootNext : Command::LootPrevious);
		requests.Post(Command::Stop);
		Command last = Command::None;
		size_t taken = 0;
		for (Command next; (next = requests.Take(true)) != Command::None; ++taken) last = next;
		Check(taken == Requests::Capacity && last == Command::Stop, "past what fits the oldest is dropped, not the stop key");
	}
	{
		Requests requests;
		requests.PostInPlay(Command::Explore);
		Check(requests.Take(false) == Command::None, "a console command waits for play");
		requests.Post(Command::Repeat);
		Check(requests.Take(true) == Command::Repeat && requests.Take(true) == Command::Explore && requests.Take(true) == Command::None,
			"and comes after what is waiting, once");
	}
	{
		Requests requests;
		Check(requests.Down(Command::Skill1, 'A') && !requests.Down(Command::Skill1, 'A'), "a held key goes down once");
		Check(requests.Held(Command::Skill1) && !requests.Held(Command::Skill2), "each hold is its own");
		Check(!requests.TakeBegun(Command::Skill1), "going down begins nothing by itself");
		requests.Begin(Command::Skill2);
		requests.Begin(Command::Skill3);
		Check(!requests.FirstBegun({}) && requests.FirstBegun(D2RAccess::Play::SkillHolds)->command == Command::Skill2
			&& requests.TakeBegun(D2RAccess::Play::SkillHolds)->command == Command::Skill2
			&& requests.FirstBegun(D2RAccess::Play::SkillHolds)->command == Command::Skill3, "the first begun can be looked at without being taken");
		(void)requests.TakeBegun(Command::Skill3);
		requests.Begin(Command::Skill1);
		requests.Up(Command::Skill1);
		Check(!requests.Held(Command::Skill1) && requests.TakeBegun(Command::Skill1) && !requests.TakeBegun(Command::Skill1),
			"a tap between two updates is still begun, once");
		Check(requests.Down(Command::Skill1, 'A'), "a new press goes down again");
		Check(!requests.Down(Command::Stop, 'S') && !requests.Held(Command::Stop), "what is not a hold cannot be held");
	}
	{
		Requests requests;
		(void)requests.Down(Command::Skill1, 'A');
		(void)requests.Down(Command::Skill2, 0);
		requests.ReleaseLost([](uint32_t) { return true; });
		Check(requests.Held(Command::Skill1), "a key still down is held");
		requests.ReleaseLost([](uint32_t) { return false; });
		Check(!requests.Held(Command::Skill1) && requests.Held(Command::Skill2), "a key come up unreported is let go; a device with no key is not asked about one");
		requests.Begin(Command::Skill2);
		requests.ReleaseHolds();
		Check(!requests.Held(Command::Skill2) && !requests.TakeBegun(Command::Skill2), "letting go of all leaves nothing to begin");
	}
	{
		Requests requests;
		const auto down = [](uint32_t) { return true; };
		const auto up = [](uint32_t) { return false; };
		(void)requests.Down(Command::Away, 'S');
		requests.Released(Command::Away, down);
		Check(requests.Held(Command::Away) && !requests.Down(Command::Away, 'S'), "a release reported while the key is down is not believed, nor its next repeat a new press");
		requests.ReleaseLost(up);
		Check(!requests.Held(Command::Away), "and the hold ends with the key, reported again or not");
		(void)requests.Down(Command::Away, 'S');
		requests.Released(Command::Away, up);
		Check(!requests.Held(Command::Away), "a release of a key that is up ends the hold at once");
		(void)requests.Down(Command::Away, 0);
		requests.Released(Command::Away, down);
		Check(!requests.Held(Command::Away), "and so does that of a device with no key");
		(void)requests.Down(Command::Act, 'F');
		requests.Released(Command::Act, down);
		Check(!requests.Held(Command::Act), "a key that does its work once a press is believed, so that two quick presses are two");
	}
	{
		Requests requests;
		Check(requests.Down(Command::Act, 'F') && !requests.Down(Command::Act, 'F'), "a key that does its work once a press is down once");
		Check(requests.Down(Command::QuestLog, 'Q') && requests.Down(Command::Skill1, 'A'), "beside the others");
		requests.Up(Command::Act);
		Check(requests.Down(Command::Act, 'F') && requests.Held(Command::QuestLog), "come up, the next press counts again");
		requests.ReleaseLost([](uint32_t key) { return key == 'Q'; });
		Check(!requests.Held(Command::Act) && requests.Held(Command::QuestLog), "its release is noticed too when nobody tells of it");
		for (const Command once : D2RAccess::Play::Onces) Check(!D2RAccess::Play::IsHold(once), "nothing done once a press is a hold");
	}
	{
		// As the keys are taken: a press goes on only when Down says it is one.
		Requests requests;
		int steps = 0;
		const auto press = [&](Command jump) { if (requests.Down(jump, 'J')) requests.Post(jump); };
		const auto update = [&] { while (requests.Take(true) != Command::None) ++steps; };
		for (int repeat = 0; repeat < 30; ++repeat) { press(Command::LootNext); update(); }
		Check(steps == 1, "a jump key held down steps once, whatever its repeats");
		for (int tap = 0; tap < 5; ++tap) { requests.Up(Command::LootNext); press(Command::LootNext); update(); }
		Check(steps == 6, "and each new press steps at once");
		for (auto jump = Command::TargetNext; jump <= Command::TownNearest; jump = static_cast<Command>(static_cast<uint32_t>(jump) + 1))
			Check(D2RAccess::Play::IsOnce(jump), "every jump is one step a press");
	}
	{
		Requests requests;
		requests.Post(Command::Swap);
		requests.PostInPlay(Command::Explore);
		(void)requests.Down(Command::Skill1, 'A');
		requests.Begin(Command::Skill1);
		requests.Clear();
		Check(requests.Take(true) == Command::None && requests.Take(true) == Command::None && !requests.Held(Command::Skill1)
			&& !requests.TakeBegun(Command::Skill1), "after a fault nothing is left");
	}
	{
		// Shift+Q in the list of skills, held on while the list closes.
		using D2RAccess::Play::SkillHolds;
		Requests requests;
		const auto press = [&](Command command) { const bool first = requests.Down(command, 'Q'); if (first && command == Command::Skill1) requests.Begin(command); return first; };
		Check(press(Command::Assign1) && !press(Command::Assign1), "an assignment is made once a press");
		Check(!press(Command::Skill1) && !requests.TakeBegun(SkillHolds) && !requests.Latest(), "its key, held on when the list closes, casts nothing");
		requests.ReleaseLost([](uint32_t) { return true; });
		Check(!press(Command::Skill1), "however long it is held");
		requests.Released(Command::Skill1, [](uint32_t) { return false; }); // the row of the key is the skill's
		requests.ReleaseLost([](uint32_t) { return false; });
		Check(press(Command::Skill1) && requests.TakeBegun(SkillHolds), "and the next press does");
		requests.Up(Command::Skill1);
		Check(press(Command::Assign1), "the next assignment too");
	}
	{
		using D2RAccess::Play::HeldPress;
		using D2RAccess::Play::SkillHolds;
		Requests requests;
		const auto press = [&](Command command, uint32_t key, bool inPlace) {
			if (requests.Down(command, key)) requests.Begin(command, inPlace);
		};
		Check(!requests.Latest() && !requests.TakeBegun(SkillHolds), "nothing pressed, nothing has the character");
		press(Command::Skill1, 'Q', false);
		press(Command::Skill4, 'A', true);
		requests.Up(Command::Skill4);
		Check(requests.TakeBegun(SkillHolds) == HeldPress{Command::Skill1, false}, "of two pressed in one update the first is taken first");
		Check(requests.TakeBegun(SkillHolds) == HeldPress{Command::Skill4, true}, "then the other, let go already or not, with its Shift");
		Check(!requests.TakeBegun(SkillHolds), "each once");
		Check(requests.Latest() == HeldPress{Command::Skill1, false}, "the one still down has the character again");
		press(Command::Skill2, 'E', false);
		Check(requests.Latest() == HeldPress{Command::Skill2, false}, "a later one takes it over");
		requests.ReleaseLost([](uint32_t key) { return key == 'Q'; });
		Check(requests.Latest() == HeldPress{Command::Skill1, false}, "and gives it back when its release goes unreported");
		press(Command::Skill1, 'Q', true);
		Check(requests.Latest() == HeldPress{Command::Skill1, false}, "a held key's repeats change nothing");
		requests.ReleaseHolds();
		Check(!requests.Latest() && !requests.TakeBegun(SkillHolds), "letting go of all leaves none");
		for (int tap = 0; tap < 20; ++tap) requests.Begin(tap < 19 ? Command::Skill1 : Command::Skill2);
		size_t taken = 0;
		std::optional<HeldPress> last;
		while (const auto next = requests.TakeBegun(SkillHolds)) { last = next; ++taken; }
		Check(taken == Requests::Capacity && last == HeldPress{Command::Skill2, false}, "of more than fit the oldest are dropped");
		(void)requests.Down(Command::Skill3, 'R');
		Check(!requests.Latest(), "a key that went down for a menu does not have the character");
		requests.Up(Command::Skill3);
		requests.Begin(Command::Skill3);
		Check(!requests.Latest() && requests.TakeBegun(SkillHolds) == HeldPress{Command::Skill3, false}, "one that is not down is begun and not held");
		(void)requests.Down(Command::Away, 'S');
		press(Command::Skill1, 'Q', false);
		requests.Up(Command::Away);
		requests.Up(Command::Skill1);
		const HeldPress away{.command = Command::Skill1, .away = true};
		Check(requests.TakeBegun(SkillHolds) == away, "a tap with S held keeps that, both let go before the update or not");
		requests.Begin(Command::Skill1, false, {0, -1});
		const auto turned = requests.TakeBegun(SkillHolds);
		Check(turned && turned->Pointed() && !turned->away && turned->arrow.y == -1, "and one with an arrow the way it pointed");
	}
	Passed();
}
