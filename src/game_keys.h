#pragma once

#include <array>
#include <cstdint>
#include <optional>

namespace D2RL { struct PluginContext; }

// Answers for the keys whose work is not keyboard play's, where the game gives none: a potion key on an empty belt slot, and on
// the death screen what only the living can do. Only looked at, never kept from the game. The game's keys are its default
// ones, as in the belt's own reader (docs/belt.md).
namespace D2RAccess::GameKeys {
inline constexpr int Columns = 4; // of the belt; the keys drink from the bottom row

struct Look {
	bool plays = false; // the keys act on the world
	bool dead = false;
	std::array<bool, Columns> down{};
	std::optional<std::array<bool, Columns>> filled; // the bottom row; nothing when unreadable
};
enum class Answer : uint8_t { None, Empty, Dead, Unread };
class Belt {
public:
	Answer Next(const Look& look);
private:
	Look last_;
};

struct Now {
	bool plays = false, dead = false;
	bool elsewhere = false; // a text or the settings list has the keys
};
// Once an update, on the UI thread.
void Tick(const D2RL::PluginContext* context, const Now& now);
void Reset() noexcept;
}
