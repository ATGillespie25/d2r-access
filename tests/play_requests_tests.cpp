#include "play_requests.h"
#include "test_support.h"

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
		Check(requests.Down(Command::Attack, 'A') && !requests.Down(Command::Attack, 'A'), "a held key goes down once");
		Check(requests.Held(Command::Attack) && !requests.Held(Command::Cast), "each hold is its own");
		Check(!requests.TakeBegun(Command::Attack), "going down begins nothing by itself");
		requests.Begin(Command::Attack);
		requests.Up(Command::Attack);
		Check(!requests.Held(Command::Attack) && requests.TakeBegun(Command::Attack) && !requests.TakeBegun(Command::Attack),
			"a tap between two updates is still begun, once");
		Check(requests.Down(Command::Attack, 'A'), "a new press goes down again");
		Check(!requests.Down(Command::Stop, 'S') && !requests.Held(Command::Stop), "what is not a hold cannot be held");
	}
	{
		Requests requests;
		(void)requests.Down(Command::Attack, 'A');
		(void)requests.Down(Command::Cast, 0);
		requests.ReleaseLost([](uint32_t) { return true; });
		Check(requests.Held(Command::Attack), "a key still down is held");
		requests.ReleaseLost([](uint32_t) { return false; });
		Check(!requests.Held(Command::Attack) && requests.Held(Command::Cast), "a key come up unreported is let go; a device with no key is not asked about one");
		requests.Begin(Command::Cast);
		requests.ReleaseHolds();
		Check(!requests.Held(Command::Cast) && !requests.TakeBegun(Command::Cast), "letting go of all leaves nothing to begin");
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
		Check(requests.Down(Command::QuestLog, 'Q') && requests.Down(Command::Attack, 'A'), "beside the others");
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
		(void)requests.Down(Command::Attack, 'A');
		requests.Begin(Command::Attack);
		requests.Clear();
		Check(requests.Take(true) == Command::None && requests.Take(true) == Command::None && !requests.Held(Command::Attack)
			&& !requests.TakeBegun(Command::Attack), "after a fault nothing is left");
	}
	Passed();
}
