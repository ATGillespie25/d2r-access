#pragma once
#include "speech_strings.h"
#include <cstdint>
#include <string>
#include <string_view>

namespace D2RAccess::GroundItemText {
std::string BaseName(std::string_view localized);
// The format of a magic name with a suffix and no prefix (local/lng/strings/ui.json).
inline constexpr const char* SuffixOnlyFormatKey = "ItemNameMagicFormatSuffixOnly";
// A name the game built with a suffix-only format that takes the suffix for the
// noun ("de llamas [fs]Maza" in esES), rebuilt as meant ("Maza de llamas").
// Any other text comes back unchanged. docs/native-tooltips.md
std::string RepairSuffixOnlyName(std::string_view text, std::string_view suffixOnlyFormat);
// Item data flags (ItemData + 0x18), as the name-colour function 0x2BD360 tests them.
inline constexpr uint32_t FlagBroken = 0x100, FlagSocketed = 0x800, FlagEthereal = 0x400000, FlagRuneword = 0x4000000;
// Qualities 4..9 (magic .. last) pick their own colour in 0x2BD360; every other quality is a white name.
inline constexpr uint32_t FirstColouredQuality = 4, LastColouredQuality = 9;
// True when the game draws this item's name gray: a white-name quality that is socketed or
// ethereal, not broken (red) and not a runeword (named by its own text). docs/silver-items.md
bool IsSilver(uint32_t quality, uint32_t flags);
// "socketed", "ethereal" or both, for an item the game draws gray and with the switch on; else empty. `socketsCounted`: the
// number of them is said as well, so "socketed" is not.
std::string GreyWords(uint32_t quality, uint32_t flags, bool socketsCounted, const Strings::Table& strings);
// The `silver-items` switch of the Ctrl+S list.
bool SilverEnabled();
void SetSilverEnabled(bool enabled);
// D2RLoader's "Show Ground Item Sockets" and "Show Item Levels": the speech says what its labels show.
struct LoaderLabels { bool sockets = false, levels = false; };
LoaderLabels CurrentLoaderLabels();
void SetLoaderLabels(LoaderLabels labels);
// The loader counts sockets on normal and superior items only.
bool LabelsSockets(uint32_t quality);
// The numbers said after the name; a zero is not said.
struct LabelNumbers { uint32_t level = 0, sockets = 0; };
// The quality before the name when it is one the game colours, "rare, Ring" (docs/speech-design.md, 9.10). After it
// otherwise, "Leather Armor, superior": only where the game's own words, "Superior Leather Armor", can't be had.
std::string WithQuality(std::string_view name, uint32_t quality, const Strings::Table& strings);
std::string Describe(std::string_view name, uint32_t quality, int goldAmount, uint32_t itemFlags = 0, LabelNumbers numbers = {});
const char* Enabled(bool enabled);
const char* SoundEnabled(bool enabled);
const char* ExitSoundEnabled(bool enabled);
const char* ChestSoundEnabled(bool enabled);
const char* DoorSoundEnabled(bool enabled);
const char* QuestSoundEnabled(bool enabled);
const char* StashSoundEnabled(bool enabled);
}
