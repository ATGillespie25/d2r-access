#include "game_keys.h"

namespace D2RAccess::GameKeys {
Answer Belt::Next(const Look& look) {
	auto answer = Answer::None;
	for (size_t column = 0; column < Columns; ++column) {
		if (!look.down[column] || last_.down[column]) continue;
		if (look.dead) answer = Answer::Dead;
		else if (!look.plays) continue;
		else if (!look.filled) answer = Answer::Unread;
		// The game may have carried the press out before this look: a potion that was there was drunk.
		else if (!(*look.filled)[column] && !(last_.filled && (*last_.filled)[column])) answer = Answer::Empty;
	}
	last_ = look;
	return answer;
}
}
