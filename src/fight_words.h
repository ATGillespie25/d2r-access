#pragma once

#include "current_target.h"

#include <string>

// What a fight says of the enemy it goes at: the answer to a fighting key, and the news of a held one.
// It keeps no state of the fight's: CombatService passes in what it needs. UI thread only.
namespace D2RAccess::FightWords {
// "Out of reach, Fallen", "Dead, Fallen": what the press of a fighting key has to tell, in one phrase so that no part cuts
// another off: the enemy lost, then the one taken in its place, or with `none` that there is none.
std::string AnswerOf(const CurrentTarget::Aim& aim, bool none, CollisionWorld::Position player);
// `begins`: the press itself is answered. `follows`: the skill has just been named (CombatService::Manner).
void TellOfHold(const CurrentTarget::Aim& aim, bool none, bool begins, bool follows, CollisionWorld::Position player);
}
