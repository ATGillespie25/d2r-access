#include "kept_press.h"
#include "test_support.h"
#include "warp_guard.h"

#include <initializer_list>

using namespace D2RAccess;
using namespace KeptPress;

namespace {
constexpr uint64_t Session = 7;
constexpr int Catacombs = 35;
constexpr Look Settling{.session = Session, .level = Catacombs, .inPlay = true, .busy = true};

Look With(Look look, auto change) { change(look); return look; }

void CarriedOut() {
	// As the guard itself counts, from half a second after the change of area.
	constexpr uint64_t Changed = 10'000, Pressed = Changed + 500;
	Kept kept;
	Check(kept.Tick(Settling) == Step::Wait && !kept.Active(), "nothing pressed, nothing kept");
	kept.Start(Session, Catacombs);
	uint64_t went = 0;
	for (uint64_t now = Pressed; now < Changed + 10'000 && !went; now += 16)
		if (kept.Tick(With(Settling, [&](Look& look) { look.busy = WarpGuard::Busy(now, 0, Changed); })) == Step::Go) went = now;
	Check(went >= Changed + WarpGuard::SettleMs && went < Changed + WarpGuard::SettleMs + 16, "it goes as soon as the guard is over, and not before");
	Check(!kept.Active() && kept.Tick(With(Settling, [](Look& look) { look.busy = false; })) == Step::Wait, "once");
}

void EndedSooner() {
	const auto after = [](std::initializer_list<Look> looks) {
		Kept kept;
		kept.Start(Session, Catacombs);
		Step last = Step::Wait;
		for (const auto& look : looks) {
			Check(last == Step::Wait, "nothing comes after its end");
			last = kept.Tick(look);
		}
		Check(kept.Active() == (last == Step::Wait), "an end is an end");
		return last;
	};
	const auto lost = With(Settling, [](Look& look) { look.lost = true; });
	const auto menu = With(Settling, [](Look& look) { look.inPlay = false; });
	const auto loading = With(menu, [](Look& look) { look.level = 0; });
	const auto elsewhere = With(Settling, [](Look& look) { look.level = Catacombs + 1; });
	Check(after({Settling, lost}) == Step::Gone, "a portal that closed");
	Check(after({Settling, elsewhere}) == Step::Left, "another area");
	Check(after({menu, loading, elsewhere}) == Step::Left, "also when the loading of it came first");
	Check(after({menu, menu}) == Step::Wait && after({menu, Settling}) == Step::TookOver, "a menu ends it, which shows only once it is shut");
	Check(after({With(Settling, [](Look& look) { look.session = Session + 1; })}) == Step::NoGame, "another game");
	Kept kept;
	kept.Start(Session, Catacombs);
	kept.Drop();
	Check(kept.Tick(With(Settling, [](Look& look) { look.busy = false; })) == Step::Wait, "replaced by a later order it never goes");
}
}

int main() {
	CarriedOut();
	EndedSooner();
	Passed();
}
