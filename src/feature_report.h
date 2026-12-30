#pragma once

#include <cstdint>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

// What a check that failed at the start switches off, as a player thinks of it. Every check has a
// tag, which is also its prefix in the log; the table says which features go with it, and the title
// screen says them once. No game types. Unit-tested (tests/feature_report_tests.cpp).
// docs/speech-design.md#7-failure-and-silence
namespace D2RAccess::Strings { struct Table; }
namespace D2RAccess::FeatureReport {
// In the order they are said, which is that of Strings::Table::featureGroups.
enum class Group : uint8_t {
	Walking, Fighting, Scanner, KeyboardMenus, Reading, Sounds,
	Details, // something smaller is missing, and the feature it belongs to works
	Count,
};
using Groups = uint32_t;
constexpr Groups Of(Group group) { return 1u << static_cast<uint32_t>(group); }

struct Entry { std::string_view tag; Groups groups; };
std::span<const Entry> Table();
// None for a tag the table does not have: it is said as a detail, and the log names it.
std::optional<Groups> Find(std::string_view tag);

// "Mod: off, walking, fighting", for the tags that failed; empty for none.
std::string Phrase(const Strings::Table& strings, std::span<const std::string> tags);
// The same words for one group, for a key that finds its feature off.
std::string Off(const Strings::Table& strings, Group group);

// Inline, so that a reader's test needs no more than the checker it already includes.
namespace Detail {
inline std::mutex mutex;
inline std::vector<std::string> noted;
}
// A check failed, or a hook was refused. Each tag once: some readers are set up by several services.
inline void Note(std::string_view tag) {
	const std::lock_guard lock(Detail::mutex);
	for (const auto& known : Detail::noted) if (known == tag) return;
	Detail::noted.emplace_back(tag);
}
inline std::vector<std::string> Noted() {
	const std::lock_guard lock(Detail::mutex);
	return Detail::noted;
}
}
