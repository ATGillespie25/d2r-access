#include "key_bindings.h"
#include "play_requests.h"
#include "test_support.h"

#include <bitset>
#include <optional>
#include <string_view>
#include <vector>

using D2RAccess::Play::Command;
using D2RAccess::Play::Requests;

namespace {
namespace Keys = D2RAccess::KeyBindings;

constexpr uint32_t Comma = 0xBC;
std::bitset<256> g_down;
bool IsDown(uint32_t key) { return g_down[key]; }

// The keyboard in play, carried out as keyboard_service does it.
struct Keyboard {
	Requests requests;
	std::vector<Command> said; // the commands posted, in order
	int casts = 0;             // the casts begun

	Keyboard() { g_down.reset(); }

	const Keys::Row& Row(std::string_view id) {
		for (const auto& row : Keys::Rows()) if (id == row.key.id) return row;
		Check(false, "a row of that name");
		return Keys::Rows().front();
	}
	void Event(std::string_view id, bool pressed) {
		const auto& row = Row(id);
		const auto key = static_cast<uint32_t>(row.key.key);
		const auto verdict = Keys::Resolve(row, pressed, row.key.modifier, {.playing = true});
		if (verdict.hold == Keys::HoldChange::End) requests.Released(verdict.command, IsDown);
		if (!pressed) requests.Unspend(key, IsDown);
		if (pressed && !requests.Takes(key, true)) return;
		if (!verdict.kept) return;
		if (verdict.hold == Keys::HoldChange::Begin && requests.Describes(verdict.command, key, requests.Describing() || g_down[Comma])) return;
		if (verdict.hold != Keys::HoldChange::None && !requests.Down(verdict.command, key)) return;
		if (verdict.hold == Keys::HoldChange::Once) requests.Spend(key);
		if (verdict.hold == Keys::HoldChange::Begin) requests.Begin(verdict.command, row.inPlace);
		else requests.Post(verdict.command);
	}
	void Down(std::string_view id) { g_down[static_cast<uint32_t>(Row(id).key.key)] = true; Event(id, true); }
	void Repeat(std::string_view id) { Event(id, true); }
	void Up(std::string_view id) { g_down[static_cast<uint32_t>(Row(id).key.key)] = false; Event(id, false); }
	void Update() {
		while (requests.TakeBegun(D2RAccess::Play::SkillHolds)) ++casts;
		for (Command next; (next = requests.Take(true)) != Command::None;) said.push_back(next);
		requests.ReleaseLost(IsDown);
	}
	void Updates() { Update(); Update(); Update(); }
	bool Said(std::initializer_list<Command> expected) const { return said == std::vector<Command>(expected); }
};

// Every order of pressing and letting go of comma and a skill key.
void CommaAndSkillKeys() {
	{
		Keyboard keys;
		keys.Down("describe"); keys.Update();
		keys.Down("skill-one"); keys.Update();
		keys.Up("skill-one"); keys.Update();
		keys.Up("describe"); keys.Updates();
		Check(keys.Said({Command::Describe, Command::DescribeSkill1}) && keys.casts == 0, "comma, Q, Q up, comma up: described, no cast");
	}
	{
		Keyboard keys;
		keys.Down("describe"); keys.Update();
		keys.Down("skill-one"); keys.Update();
		keys.Up("describe"); keys.Updates();
		keys.Repeat("skill-one"); keys.Updates();
		keys.Repeat("skill-one-in-place"); keys.Updates();
		keys.Up("skill-one"); keys.Updates();
		Check(keys.casts == 0 && !keys.requests.Latest(), "comma up first: the skill key held on casts nothing");
		keys.Down("skill-one"); keys.Update();
		Check(keys.casts == 1 && keys.said.size() == 2, "and its next press casts");
	}
	{
		Keyboard keys;
		keys.Down("skill-one"); keys.Update();
		keys.Down("describe"); keys.Update();
		keys.Repeat("skill-one"); keys.Update();
		keys.Repeat("skill-one-in-place"); keys.Update();
		Check(keys.casts == 1 && keys.requests.Latest() && keys.requests.Latest()->command == Command::Skill1 && keys.Said({Command::Describe}),
			"a cast under way goes on, and comma describes the target once");
		keys.Up("skill-one"); keys.Update();
		Check(!keys.requests.Latest(), "and ends as ever");
		keys.Down("skill-one"); keys.Update();
		Check(keys.casts == 1 && keys.said.back() == Command::DescribeSkill1, "the next press under comma is a description");
	}
	{
		Keyboard keys;
		keys.Down("describe"); keys.Update();
		keys.Down("skill-one"); keys.Down("skill-two"); keys.Update(); keys.Update();
		Check(keys.Said({Command::Describe, Command::DescribeSkill1, Command::DescribeSkill2}) && keys.casts == 0, "two skill keys, two descriptions in order");
		keys.Up("skill-one"); keys.Update();
		keys.Down("skill-one"); keys.Update();
		Check(keys.said.back() == Command::DescribeSkill1 && keys.casts == 0, "the same key again describes again");
	}
	for (const bool shiftFirst : {true, false}) {
		Keyboard keys;
		keys.Down(shiftFirst ? "describe-shift" : "describe"); keys.Update();
		keys.Down("skill-one-in-place"); keys.Update();
		Check(keys.Said({Command::Describe, Command::DescribeSkill1}) && keys.casts == 0, "with Shift, whichever of it and comma came first");
		keys.Up("skill-one"); keys.Up("describe"); keys.Updates();
		keys.Down("skill-one"); keys.Update();
		Check(keys.casts == 1, "and casts again after");
	}
	{
		// Comma's release is delivered before the press of a skill key that was pressed while it was down.
		Keyboard keys;
		keys.Down("describe"); keys.Update();
		keys.Up("describe");
		keys.Down("skill-one"); keys.Update();
		Check(keys.said.back() == Command::DescribeSkill1 && keys.casts == 0, "a press that comes late in the same update is described");
		keys.Up("skill-one"); keys.Updates();
		keys.Down("skill-one"); keys.Update();
		Check(keys.casts == 1, "and two updates after comma came up a press casts");
	}
	{
		// A release reported while comma is still down, as Shift going down can bring.
		Keyboard keys;
		keys.Down("describe"); keys.Update();
		keys.Event("describe", false); keys.Updates();
		Check(keys.requests.Describing(), "is not believed");
		keys.Down("skill-one"); keys.Update();
		Check(keys.casts == 0, "and the skill is still described");
	}
	{
		// A chat, a menu or another level takes the keyboard with comma held, and its release is never reported.
		Keyboard keys;
		keys.Down("describe"); keys.Update();
		g_down[Comma] = false;
		keys.Updates();
		Check(!keys.requests.Describing(), "nothing goes on describing");
		keys.Down("skill-one"); keys.Update();
		Check(keys.casts == 1, "and a skill key casts");
		keys.requests.ReleaseHolds();
		keys.Down("describe");
		keys.requests.ReleaseHolds();
		Check(!keys.requests.Describing(), "letting go of the holds ends it too");
	}
	{
		// Comma tapped twice inside two updates.
		Keyboard keys;
		keys.Down("describe"); keys.Up("describe"); keys.Update();
		keys.Down("describe"); keys.Update();
		Check(keys.Said({Command::Describe, Command::Describe}), "each tap describes");
	}
	{
		Keyboard keys;
		keys.Down("steer-toward"); keys.Update();
		keys.Down("describe"); keys.Update();
		keys.Down("skill-one"); keys.Update();
		keys.Up("skill-one"); keys.Update();
		Check(keys.requests.Held(Command::Toward) && keys.requests.Latest() && keys.requests.Latest()->command == Command::Toward && keys.casts == 0,
			"a walk by W goes on through a description, and its release lets go of nothing");
	}
}
}

int main() {
	CommaAndSkillKeys();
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
		requests.Begin(Command::Skill1);
		requests.Up(Command::Skill1);
		Check(!requests.Held(Command::Skill1) && requests.TakeBegun(Command::Skill1) && !requests.TakeBegun(Command::Skill1),
			"a tap between two updates is still begun, once");
		Check(requests.Down(Command::Skill1, 'A'), "a new press goes down again");
		Check(!requests.Down(Command::RoomLayout, 'Y') && !requests.Held(Command::RoomLayout), "what is not a hold cannot be held");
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
		// End, Ctrl+R, Y and Shift+Home.
		for (const Command once : {Command::Stop, Command::Retreat, Command::Swap, Command::WalkToTarget}) {
			steps = 0;
			for (int repeat = 0; repeat < 30; ++repeat) { press(once); update(); }
			Check(steps == 1, "a held key stops, retreats, swaps or sets out once");
			requests.Up(once);
			press(once);
			update();
			Check(steps == 2, "and again when it is pressed again");
		}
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
		// A key first pressed in a menu, a dialogue or a chat, held on while it closes, then let go and pressed again.
		// As the keys are taken: what does not count goes nowhere.
		Requests requests;
		static bool down = false;
		const auto isDown = [](uint32_t key) { return down && key == 'R'; };
		int acts = 0;
		const auto press = [&](Command command, bool inPlay) {
			down = true;
			if (requests.Takes('R', inPlay) && inPlay && (!D2RAccess::Play::IsOnce(command) || requests.Down(command, 'R'))) ++acts;
		};
		press(Command::Retreat, false); // Ctrl+R repairs all there, and tracks nothing
		for (int repeat = 0; repeat < 30; ++repeat) { requests.ReleaseLost(isDown); press(Command::Retreat, true); }
		Check(acts == 0, "a key pressed in a menu does nothing in play by being held on");
		press(Command::Skill3, true);
		Check(acts == 0, "nor when Ctrl is let go of and it is another command");
		requests.Unspend('R', isDown); // Shift pressed meanwhile brings a release that is none
		press(Command::Repeat, true);
		Check(acts == 0, "nor after a release reported while it is down");
		Check(requests.Takes('Q', true) && requests.Takes(0, true), "the other keys count, and a device with none");
		down = false;
		requests.Unspend('R', isDown);
		press(Command::Retreat, true);
		Check(acts == 1, "let go and pressed again it acts, with no update between");
		requests.Up(Command::Retreat);
		// Chat: the loader reports no key at all while it is up, and the holds are let go of at every update.
		requests.Spend(isDown);
		requests.ReleaseHolds();
		press(Command::Retreat, true);
		Check(acts == 1, "one pressed in the chat, that nobody reported, does nothing either");
		down = false;
		requests.ReleaseLost(isDown);
		press(Command::Retreat, true);
		Check(acts == 2, "until it came up, reported or not");
		requests.Up(Command::Retreat);
		(void)requests.Takes('R', false);
		Check(requests.Takes('R', false), "in a menu a held key goes on repeating");
		requests.Takes(0, false);
		Check(requests.Takes(0, true) && requests.Takes(5000, false) && requests.Takes(5000, true), "and what is no key code is never spent");
		requests.Clear();
		Check(requests.Takes('R', true), "after a fault nothing is spent");
		// In play: Ctrl+R retreats, then Ctrl comes up first and R repeats as its skill's key.
		down = true;
		requests.Spend('R');
		Check(!requests.Takes('R', true), "a press answered once for all begins nothing else by being held on");
		requests.Unspend('R', isDown);
		Check(!requests.Takes('R', true), "nor after the release Ctrl brings");
		down = false;
		requests.Unspend('R', isDown);
		Check(requests.Takes('R', true), "and pressed anew it counts");
		requests.Spend(5000u);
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
