#pragma once

#include "key_bindings.h"

#include <cstdint>
#include <string_view>

// The keys the tutorial names. Its texts never spell a key out: they write a token, "{loot}", which is
// filled in from here in each language (TutorialText::Render). tests/tutorial_tests.cpp holds every row
// against the real layout, so a key that moves or changes meaning fails there, in every language at once.
namespace D2RAccess::TutorialKeys {
using D2RL::Input::Key;
using D2RL::Input::Modifier;

// The SDK's Key has no name for it; its codes are Windows' virtual keys (VK_ESCAPE).
inline constexpr Key EscapeKey = static_cast<Key>(0x1B);

enum class Use : uint8_t {
	Play,    // does `command` in play
	Menu,    // does `menu`, or without one `command`, in an open menu
	Service, // the action `id` of service_keys.h
	Game,    // the game's own, or the tutorial's question's: the mod's key tables leave it alone
};

struct Named {
	std::string_view token;
	Key key;
	Modifier modifier = Modifier::None;
	Use use = Use::Play;
	Play::Command command = Play::Command::None;
	KeyBindings::Menu menu = KeyBindings::Menu::None;
	std::string_view id{};
};

inline constexpr Named Built[]{
	// Choosing and acting
	{"{enemy}", Key::Tab, Modifier::None, Use::Play, Play::Command::TargetNext},
	{"{enemynear}", Key::Tab, Modifier::Control, Use::Play, Play::Command::EnemyNearest},
	{"{explore}", Key::H, Modifier::None, Use::Play, Play::Command::UnexploredNext},
	{"{loot}", Key::J, Modifier::None, Use::Play, Play::Command::LootNext},
	{"{object}", Key::K, Modifier::None, Use::Play, Play::Command::ObjectNext},
	{"{objectback}", Key::K, Modifier::Shift, Use::Play, Play::Command::ObjectPrevious},
	{"{objectnear}", Key::K, Modifier::Control, Use::Play, Play::Command::ObjectNearest},
	{"{exit}", Key::L, Modifier::None, Use::Play, Play::Command::ExitNext},
	{"{player}", Key::Semicolon, Modifier::None, Use::Play, Play::Command::PlayerNext},
	{"{town}", Key::Quote, Modifier::None, Use::Play, Play::Command::TownNext},
	{"{townback}", Key::Quote, Modifier::Shift, Use::Play, Play::Command::TownPrevious},
	{"{act}", Key::F, Modifier::None, Use::Play, Play::Command::Act},
	{"{toward}", Key::W, Modifier::None, Use::Play, Play::Command::Toward},
	{"{away}", Key::S, Modifier::None, Use::Play, Play::Command::Away},
	{"{stop}", Key::End, Modifier::None, Use::Play, Play::Command::Stop},
	{"{where}", Key::Home, Modifier::None, Use::Play, Play::Command::Repeat},
	// The Alt row and the settings list
	{"{questlog}", Key::Q, Modifier::Alt, Use::Play, Play::Command::QuestLog},
	{"{character}", Key::C, Modifier::Alt, Use::Play, Play::Command::CharacterScreen},
	{"{rightskills}", Key::S, Modifier::Alt, Use::Play, Play::Command::RightSkills},
	{"{leftskills}", Key::A, Modifier::Alt, Use::Play, Play::Command::LeftSkills},
	{"{run}", Key::R, Modifier::Alt, Use::Play, Play::Command::RunOrWalk},
	{"{settings}", Key::S, Modifier::Control, Use::Play, Play::Command::Settings},
	// In a menu
	{"{click}", Key::A, Modifier::None, Use::Menu, Play::Command::None, KeyBindings::Menu::ClickLeft},
	{"{equip}", Key::A, Modifier::Shift, Use::Menu, Play::Command::None, KeyBindings::Menu::ClickLeft},
	{"{rightclick}", Key::D, Modifier::None, Use::Menu, Play::Command::None, KeyBindings::Menu::ClickRight},
	{"{describe}", Key::J, Modifier::None, Use::Menu, Play::Command::None, KeyBindings::Menu::Detail},
	{"{tabprev}", Key::PageUp, Modifier::None, Use::Menu, Play::Command::None, KeyBindings::Menu::TabPrevious},
	{"{tabnext}", Key::PageDown, Modifier::None, Use::Menu, Play::Command::None, KeyBindings::Menu::TabNext},
	{"{pointsleft}", Key::PageDown, Modifier::Control, Use::Menu, Play::Command::ReadLast},
	// Services with keys of their own
	{"{life}", Key::Z, Modifier::None, Use::Service, Play::Command::None, KeyBindings::Menu::None, "vitals-life"},
	{"{mana}", Key::X, Modifier::None, Use::Service, Play::Command::None, KeyBindings::Menu::None, "vitals-mana"},
	{"{msgprev}", Key::K, Modifier::Alt, Use::Service, Play::Command::None, KeyBindings::Menu::None, "tutorial-previous-message"},
	{"{msgnext}", Key::L, Modifier::Alt, Use::Service, Play::Command::None, KeyBindings::Menu::None, "tutorial-next-message"},
	{"{msgfirst}", Key::J, Modifier::Alt, Use::Service, Play::Command::None, KeyBindings::Menu::None, "tutorial-first-message"},
	// The game's own
	{"{potion1}", Key::Number1, Modifier::None, Use::Game},
	{"{potion4}", Key::Number4, Modifier::None, Use::Game},
	{"{skilltree}", Key::T, Modifier::None, Use::Game},
	{"{inventory}", Key::I, Modifier::None, Use::Game},
	{"{escape}", EscapeKey, Modifier::None, Use::Game},
	{"{enter}", Key::Enter, Modifier::None, Use::Game},
	{"{backspace}", Key::Backspace, Modifier::None, Use::Game},
};

// COMING KEYS: taught already, built on other branches. This list must be empty once those are merged:
// the test fails as soon as one of them no longer does what `today` says, and the row then moves to
// Built with the command it got. With it goes the signal its lesson waits for (docs/tutorial.md, "Still
// to wire up"). An empty `today` is a key the mod leaves alone.
struct ComingKey {
	Named named;
	std::string_view today;                          // the action that has the key now
	Play::Command does = Play::Command::None;        // and what that does in play
};
inline constexpr ComingKey Coming[]{
	// The skill keys, in play
	{{"{skill1}", Key::Q}, ""},
	{{"{skill2}", Key::E}, ""},
	{{"{skill3}", Key::R}, ""},
	{{"{skill4}", Key::A}, "keyboard-attack", Play::Command::Attack},
	{{"{skill5}", Key::D}, "menu-right-click"}, // in play it is the game's already
	{{"{skill6}", Key::G}, ""},
	{{"{skill7}", Key::C}, ""},
	{{"{skill8}", Key::V}, ""},
	{{"{still1}", Key::Q, Modifier::Shift}, ""},  // in play: casts the first skill without walking
	{{"{assign1}", Key::Q, Modifier::Shift}, ""}, // in the list of skills: puts the skill on the first key
};

// "Q, E, R, A, D, G, C, V": all eight in one token.
inline constexpr std::string_view SkillKeys = "{skills}";
inline constexpr std::string_view SkillTokens[]{"{skill1}", "{skill2}", "{skill3}", "{skill4}", "{skill5}", "{skill6}", "{skill7}", "{skill8}"};

// The key a token stands for; null for a token that is no key's.
constexpr const Named* Find(std::string_view token) {
	for (const auto& named : Built) if (named.token == token) return &named;
	for (const auto& coming : Coming) if (coming.named.token == token) return &coming.named;
	return nullptr;
}
}
