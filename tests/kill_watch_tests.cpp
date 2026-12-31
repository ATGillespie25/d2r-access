#include "kill_watch.h"
#include "test_support.h"

using namespace D2RAccess;
using namespace D2RAccess::KillWatch;

namespace {
EntityModel::Entity Enemy(uint32_t id) {
	EntityModel::Entity enemy;
	enemy.kind = EntityModel::Kind::Enemy;
	enemy.id = id;
	return enemy;
}
}

int main() {
	using Look = Watch::Look;
	constexpr int Misses = 3;
	Watch watch(Misses);
	Check(!watch.Due(1, 2, false, 1000) && !watch.Seen(Look::Dead), "nothing struck, nothing watched");
	watch.Struck(Enemy(7), 1, 2, 1000);
	Check(!watch.Due(1, 2, false, 1100) && watch.Due(1, 2, false, 1000 + LookMs), "it is looked at after a moment");
	Check(!watch.Due(1, 2, false, 1000 + LookMs + 16), "and not every update");
	Check(!watch.Seen(Look::Alive) && watch.Armed(), "alive, it is watched on");
	Check(watch.Due(1, 2, false, 5000), "a late death is still looked for");
	const auto dead = watch.Seen(Look::Dead);
	Check(dead && dead->id == 7, "a kill is told");
	Check(!watch.Armed() && !watch.Seen(Look::Dead), "once");

	watch.Struck(Enemy(7), 1, 2, 1000);
	Check(!watch.Due(1, 2, true, 3000) && watch.Armed(), "a fight that is running says it itself");
	watch.Done(8);
	Check(watch.Armed(), "another enemy's death is not this one's");
	watch.Done(7);
	Check(!watch.Due(1, 2, false, 3000), "a death the fight has said is not said again");

	watch.Struck(Enemy(7), 1, 2, 1000);
	watch.Struck(Enemy(9), 1, 2, 1500);
	Check(watch.Due(1, 2, false, 2000) && watch.Seen(Look::Dead)->id == 9, "the last enemy struck is the one watched");

	// Slow poison: however long it lives, its death is told.
	watch.Struck(Enemy(7), 1, 2, 1000);
	uint64_t now = 1000;
	for (int look = 0; look < 1000; ++look) Check(watch.Due(1, 2, false, now += LookMs) && !watch.Seen(Look::Alive), "it lives on");
	Check(watch.Seen(Look::Dead).has_value(), "poison that takes minutes is still heard of");
	// One that leaves alive never dies here.
	watch.Struck(Enemy(7), 1, 2, 1000);
	for (int look = 1; look < Misses; ++look) (void)watch.Seen(Look::Absent);
	Check(watch.Armed(), "a look or two without it is no proof");
	(void)watch.Seen(Look::Alive);
	for (int look = 1; look < Misses; ++look) (void)watch.Seen(Look::Absent);
	Check(watch.Armed(), "seen again, the count begins anew");
	Check(!watch.Seen(Look::Absent) && !watch.Armed(), "gone, it is watched no longer, and nothing is told");

	watch.Struck(Enemy(7), 1, 2, 1000);
	Check(!watch.Due(1, 3, false, 2000) && !watch.Armed(), "another level ends it");
	watch.Struck(Enemy(7), 1, 2, 1000);
	Check(!watch.Due(2, 2, false, 2000) && !watch.Armed(), "and so does another game");

	// Whose end was told: a walk to the enemy, the fight, a boss's life and the late kill all see the same death.
	watch.Clear();
	Check(!watch.Told(7) && !watch.Told(0), "nobody's end was told yet");
	watch.Struck(Enemy(7), 1, 2, 1000);
	watch.Done(7);
	Check(!watch.Due(1, 2, false, 2000) && watch.Told(7) && !watch.Told(9), "the walk told it: the late kill is quiet, and so is who asks after");
	watch.Struck(Enemy(7), 1, 2, 3000);
	Check(!watch.Told(7) && watch.Due(1, 2, false, 3000 + LookMs) && watch.Seen(Look::Dead), "raised and struck again, its next death is told");
	watch.Done(7);
	watch.Alive(7);
	Check(!watch.Told(7), "raised and only seen, too");
	for (uint32_t id = 20; id < 28; ++id) watch.Done(id);
	Check(watch.Told(27) && watch.Told(20), "several at once are all remembered");
	watch.Done(20);
	Check(watch.Told(21) && watch.Told(20), "one told twice takes no second place");
	watch.Done(28);
	Check(watch.Told(28) && !watch.Told(20), "of too many the oldest is forgotten");
	watch.Clear();
	Check(!watch.Told(28), "another level or game forgets them");

	// The same death reported twice: whoever comes first says it.
	watch.Struck(Enemy(7), 1, 2, 1000);
	Check(watch.Claim(7, false) && watch.Told(7) && !watch.Armed(), "the first to notice says it");
	Check(!watch.Claim(7, false), "nobody says it again unasked");
	Check(watch.Claim(7, true), "a key that asks is always answered");
	Passed();
}
