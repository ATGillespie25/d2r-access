#pragma once

#include <D2RLPlugin/api.h>

#include <string>
#include <string_view>

// Writes the game's executable code section as it exists in memory. D2R.exe's
// .text is encrypted on disk (Arxan), so offline analysis needs this in-process
// image; .pdata/.rdata on disk stay valid for it. Written next to the plugin
// (d2r-access/D2R.text.bin + D2R.text.json with base, RVA, size, game and
// loader version), and again when the game or the loader is another one: both
// change the code in memory.
namespace D2RAccess::CodeDump {

// The part of the .json that says which game and which loader the code is of.
inline std::string Stamp(std::string_view build, std::string_view loader) {
	return "\"build\": \"" + std::string(build) + "\", \"loader\": \"" + std::string(loader) + "\"";
}

// Dumps if there is no dump of this game and loader yet. Safe to call repeatedly; returns true when a
// dump file is present afterwards.
bool EnsureDumped(const D2RL::PluginContext* context);

// The dump taken on its own at the main menu: a local build only, never a published release.
void DumpInLocalBuild(const D2RL::PluginContext* context);

// Writes the WHOLE mapped image instead of one section
// (d2r-access/D2R.image.bin + D2R.image.json).
//
// Why this exists: splicing only .text into the on-disk PE leaves every data
// reference pointing at nothing. The protector expands the image as it maps
// it, so the live .rdata/.data sit about 6.2 MB above where the on-disk
// section table puts them, and several megabytes of code live past the end of
// .text entirely. The measured result is a decompile with not one string
// literal and no RTTI in 138 MB -- which is why no function can be found by
// name. Capturing the mapping whole is what makes the strings and the type
// descriptors land under the addresses the code actually points at.
// Full evidence: docs/history/decompile.md.
//
// The .json beside it carries the region map, so which bytes came from the
// exe's own allocation is a fact recorded at dump time rather than a guess
// made at import time.
bool EnsureImageDumped(const D2RL::PluginContext* context);

}
