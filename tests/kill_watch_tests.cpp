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
	Watch watch;
	Check(!watch.Due(1, 2, false, 1000) && !watch.Seen(true), "nothing struck, nothing watched");
	watch.Struck(Enemy(7), 1, 2, 1000);
	Check(!watch.Due(1, 2, false, 1100) && watch.Due(1, 2, false, 1000 + LookMs), "it is looked at after a moment");
	Check(!watch.Due(1, 2, false, 1000 + LookMs + 16), "and not every update");
	Check(!watch.Seen(false) && watch.Armed(), "alive, it is watched on");
	Check(watch.Due(1, 2, false, 5000), "a late death is still looked for");
	const auto dead = watch.Seen(true);
	Check(dead && dead->id == 7, "a kill is told");
	Check(!watch.Armed() && !watch.Seen(true), "once");

	watch.Struck(Enemy(7), 1, 2, 1000);
	Check(!watch.Due(1, 2, true, 3000) && watch.Armed(), "a fight that is running says it itself");
	watch.Done(8, 2900);
	Check(watch.Armed(), "another enemy's death is not this one's");
	watch.Done(7, 2900);
	Check(!watch.Due(1, 2, false, 3000), "a death the fight has said is not said again");

	watch.Struck(Enemy(7), 1, 2, 1000);
	watch.Struck(Enemy(9), 1, 2, 1500);
	Check(watch.Due(1, 2, false, 2000) && watch.Seen(true)->id == 9, "the last enemy struck is the one watched");

	watch.Struck(Enemy(7), 1, 2, 1000);
	for (uint64_t now = 1250; now < 9000; now += 250) { watch.Struck(Enemy(7), 1, 2, now); (void)watch.Due(1, 2, false, now); }
	Check(watch.Due(1, 2, false, 8750 + LongestMs - 1), "the time runs from the last strike");
	Check(!watch.Due(1, 2, false, 8750 + LongestMs) && !watch.Armed(), "and then runs out");

	watch.Struck(Enemy(7), 1, 2, 1000);
	Check(!watch.Due(1, 3, false, 2000) && !watch.Armed(), "another level ends it");
	watch.Struck(Enemy(7), 1, 2, 1000);
	Check(!watch.Due(2, 2, false, 2000) && !watch.Armed(), "and so does another game");

	// Whose end was told: a walk to the enemy, the fight, a boss's life and the late kill all see the same death.
	watch.Clear();
	Check(!watch.Told(7, 1000) && !watch.Told(0, 1000), "nobody's end was told yet");
	watch.Struck(Enemy(7), 1, 2, 1000);
	watch.Done(7, 1500);
	Check(!watch.Due(1, 2, false, 2000) && watch.Told(7, 1700) && !watch.Told(9, 1700), "the walk told it: the late kill is quiet, and so is who asks after");
	watch.Struck(Enemy(7), 1, 2, 3000);
	Check(!watch.Told(7, 3100) && watch.Due(1, 2, false, 3000 + LookMs) && watch.Seen(true), "raised and struck again, its next death is told");
	watch.Done(7, 4000);
	Check(watch.Told(7, 4000 + LongestMs - 1) && !watch.Told(7, 4000 + LongestMs), "it is remembered for a while");
	for (uint32_t id = 20; id < 28; ++id) watch.Done(id, 5000 + id);
	Check(watch.Told(27, 5100) && watch.Told(20, 5100) && !watch.Told(7, 5100), "of many the oldest is forgotten");
	watch.Done(20, 5200);
	Check(watch.Told(21, 5300) && watch.Told(20, 5300), "one told twice takes no second place");
	watch.Clear();
	Check(!watch.Told(20, 5300), "another level or game forgets them");

	// The same death reported twice: whoever comes first says it.
	watch.Struck(Enemy(7), 1, 2, 1000);
	Check(watch.Claim(7, false, 2000) && watch.Told(7, 2000) && !watch.Armed(), "the first to notice says it");
	Check(!watch.Claim(7, false, 2002) && !watch.Claim(7, false, 9000), "nobody says it again unasked");
	Check(!watch.Claim(7, true, 2000 + JustMs - 1), "a key at that moment is not a new question");
	Check(watch.Claim(7, true, 2000 + JustMs), "a later one is");
	Check(watch.JustTold(2000 + 2 * JustMs - 1) && !watch.JustTold(2000 + 2 * JustMs), "and for that long a death is just told");
	Passed();
}
