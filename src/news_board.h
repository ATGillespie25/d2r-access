#pragma once

#include "speech_strings.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// What nobody asked for and is still to be told: facts, not lines. When the reader falls silent one of them is worded
// from what is true at that moment, the most urgent first. A fact waits until it is said, a newer one takes its place, it
// is no longer true, or the area or game it is of is left; never for a time. So its words must ask whatever it can stop
// being true by. Pure: the caller passes the time, for the log, and says the line; the words of a fact come from whoever
// noted it. docs/speech-design.md, 2.9
namespace D2RAccess::News {

// The player's questions, in the order they are answered.
enum class Question : uint8_t {
	Where,   // the area just entered
	Safe,    // am I all right?
	Outcome, // did it work?
	Friends, // how are my friends, and the fight?
	Here,    // is there something for me here?
	New,     // what's new? Waits for calm.
	Count
};

// What becomes of the facts of one kind that wait together.
enum class Several : uint8_t {
	Newest,  // there is only ever the newest
	Turns,   // a line each; a newer one about the same thing takes the older one's place
	All,     // a line each, whatever it is about
	Joined,  // one line: "Poisoned. Frozen"
	Best,    // the first by rank, and how many more
	Counted, // their number, once there are two
};

// What the player can switch off in the settings, in the order of Strings::Table::newsTopics.
enum class Topic : uint8_t { StatusBegins, StatusEnds, LifeAlerts, BossLife, EnemyNames, GameNotices, QuestAlerts, Places, GroundItems, Tutorial, Durability, Count };
inline constexpr size_t TopicCount = static_cast<size_t>(Topic::Count);
static_assert(TopicCount == Strings::NewsTopicCount);

enum class Kind : uint8_t {
	Area,
	Life, Effect, Broken, Ammunition, Charges, Stamina, StaminaPotion, Potion, Hand,
	Kill, EliteKill, NoEnemies, NextEnemy, PickedUp, Outcome, Order, ItemInHand, ItemMoved, Menu, EnemyName,
	BossLife, Mercenary, Party, Seal, Notice, Trade,
	Drop, Nearby, SecretDoor, Tutorial,
	Level, Quest, PlaceFound, Gold, WayOn, Townsfolk, Place, Worn, MercenaryLevel, EffectEnded, Mod, Hint,
	Count
};
inline constexpr size_t KindCount = static_cast<size_t>(Kind::Count);

// `about` for what is known by a longer number: a place's identity, a hash.
constexpr uint32_t About(uint64_t identity) { return static_cast<uint32_t>(identity ^ (identity >> 32)); }

struct Row {
	Kind kind;
	std::string_view name; // for the log
	Question question;
	Several several = Several::Newest;
	bool local = false;    // of the area it was noted in, and gone with it
	std::optional<Topic> topic{};
	const char* Strings::Table::* count = nullptr; // Counted: %d = how many
};
inline constexpr Row Rows[] = {
	{Kind::Area, "area", Question::Where},

	{Kind::Life, "life", Question::Safe, Several::Joined, false, Topic::LifeAlerts},
	{Kind::Effect, "status begins", Question::Safe, Several::Joined, false, Topic::StatusBegins},
	{Kind::Broken, "broken", Question::Safe, Several::Best, false, Topic::Durability},
	{Kind::Ammunition, "ammunition", Question::Safe, Several::Turns},
	{Kind::Charges, "charges", Question::Safe, Several::Joined},
	{Kind::Stamina, "stamina", Question::Safe},
	{Kind::StaminaPotion, "stamina potion", Question::Safe},
	{Kind::Potion, "potion", Question::Safe},
	{Kind::Hand, "skill in hand", Question::Safe},

	{Kind::Kill, "kill", Question::Outcome, Several::Counted, true, {}, &Strings::Table::killedCount},
	{Kind::EliteKill, "elite kill", Question::Outcome, Several::Turns, true},
	{Kind::NoEnemies, "no enemies", Question::Outcome, Several::Newest, true},
	{Kind::NextEnemy, "next enemy", Question::Outcome, Several::Newest, true},
	{Kind::PickedUp, "picked up", Question::Outcome, Several::Counted, true, {}, &Strings::Table::pickedUpCount},
	{Kind::Outcome, "outcome", Question::Outcome, Several::Newest, true},
	{Kind::Order, "order", Question::Outcome, Several::Newest, true},
	{Kind::ItemInHand, "item in hand", Question::Outcome},
	{Kind::ItemMoved, "item moved", Question::Outcome, Several::All},
	{Kind::Menu, "menu", Question::Outcome, Several::All}, // about the menu that is open, so it can't wait for that to close
	{Kind::EnemyName, "enemy name", Question::Outcome, Several::Newest, true, Topic::EnemyNames},

	{Kind::BossLife, "boss life", Question::Friends, Several::Turns, true, Topic::BossLife},
	{Kind::Mercenary, "mercenary life", Question::Friends, Several::Newest, false, Topic::LifeAlerts},
	{Kind::Party, "party life", Question::Friends, Several::Turns},
	{Kind::Seal, "quest seal", Question::Friends, Several::Newest, true},
	{Kind::Notice, "game message", Question::Friends, Several::All, false, Topic::GameNotices},
	{Kind::Trade, "trade", Question::Friends, Several::All},

	{Kind::Drop, "drop", Question::Here, Several::Best, true, Topic::GroundItems},
	{Kind::Nearby, "ground items", Question::Here, Several::Newest, true, Topic::GroundItems},
	{Kind::SecretDoor, "secret door", Question::Here, Several::Newest, true},
	{Kind::Tutorial, "tutorial", Question::Here, Several::All, false, Topic::Tutorial}, // it begins in a calm of its own (tutorial_player)

	{Kind::Level, "level", Question::New, Several::Newest, false, Topic::GameNotices},
	{Kind::Quest, "quest", Question::New, Several::Turns, false, Topic::QuestAlerts},
	{Kind::PlaceFound, "place found", Question::New, Several::Turns, true},
	{Kind::Gold, "gold", Question::New},
	{Kind::WayOn, "way on", Question::New, Several::Newest, true},
	{Kind::Townsfolk, "townsfolk", Question::New, Several::Newest, true},
	{Kind::Place, "place", Question::New, Several::Newest, true, Topic::Places},
	{Kind::Worn, "durability", Question::New, Several::Best, false, Topic::Durability},
	{Kind::MercenaryLevel, "mercenary level", Question::New, Several::Newest, false, Topic::LifeAlerts},
	{Kind::EffectEnded, "status ends", Question::New, Several::Joined, false, Topic::StatusEnds},
	{Kind::Mod, "mod", Question::New, Several::All},
	{Kind::Hint, "hint", Question::New, Several::All},
};
static_assert(std::size(Rows) == KindCount && [] {
	for (size_t i = 0; i < KindCount; ++i) if (Rows[i].kind != static_cast<Kind>(i)) return false;
	return true;
}(), "a row for every kind, in their order");
constexpr const Row& RowOf(Kind kind) { return Rows[static_cast<size_t>(kind)]; }

// What Kind::Life is about.
enum LifeSubject : uint32_t { OwnLife, OwnMana };

// What to say of it now; empty when it is no longer true.
using Words = std::function<std::string()>;
struct Fact {
	Kind kind;
	Words words;
	uint32_t about = 0; // which one of its kind: an item's id, an effect
	int rank = 0;       // the highest is said first of those said together
	uint64_t since = 0;
};

// Why a fact is never said.
enum class Reason : uint8_t {
	Replaced, // by a newer one about the same
	Untrue,   // no longer so by the time it could be said
	Told,     // the answer to a key said it
	AreaLeft,
	Died,
	GameLeft,
};
std::string_view Text(Reason reason);

class Board {
public:
	void Note(Fact fact, uint64_t now);
	// A key's answer has said it. Without `about`, all of the kind. Whether any waited.
	bool Told(Kind kind, std::optional<uint32_t> about = {});
	// The area noted before is left, and what was only of it goes. The name of the new one is a fact like any other, and the
	// first in order.
	void EnterArea();
	// Asked again for as long as the player lies dead: they wake elsewhere, so what was only of the area is done with. The
	// next enemy is nobody's then, though it lives (2026-12-30).
	void LieDead();
	void LeaveGame();
	bool Waits(Kind kind) const;
	bool Waits(Question question) const;
	// A fact that the next silence says, whether it is calm or not.
	bool WaitsForGap() const;

	struct Line { Kind kind; std::string text; uint64_t waited = 0; };
	// The line for this silence, if there is one. Its fact is done with.
	std::optional<Line> Next(uint64_t now, bool calm, const Strings::Table& strings);

	struct Event { Reason reason; Kind kind; uint32_t about; };
	// What was dropped since the last call, each once.
	std::vector<Event> TakeEvents();

private:
	std::optional<Line> Say(Kind kind, uint64_t now, const Strings::Table& strings);
	template <class Which> size_t Drop(Reason reason, Which which);

	std::vector<Fact> facts_; // as they came
	std::vector<Event> events_;
};
}
