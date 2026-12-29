#include "code_dump.h"
#include "layout_check.h"
#include "test_support.h"

#include <array>
#include <cstdarg>
#include <cstdio>
#include <string>
#include <vector>

using namespace D2RAccess;
namespace {
std::vector<std::string> warnings, notes;
struct Evidence { uintptr_t rva; size_t size; uint64_t hash; bool mayBeDetoured = false; };
struct Body { size_t size; uint64_t hash; };

// A made-up game of two functions. The first calls (E8) and jumps (E9), the second stores a field.
constexpr uintptr_t Caller = 0x10, Store = 0x40;
constexpr size_t CallerSize = 14, StoreSize = 8;
constexpr size_t CallOperand = Caller + 3, JumpOperand = Caller + 9;
std::array<uint8_t, 0x80> game{};
const uintptr_t base = reinterpret_cast<uintptr_t>(game.data());

void Fresh() {
	game.fill(0xCC);
	const uint8_t caller[CallerSize] = {0x40, 0x53, 0xE8, 1, 2, 3, 4, 0x5B, 0xE9, 5, 6, 7, 8, 0xC3};
	const uint8_t store[StoreSize] = {0xC6, 0x81, 0x7A, 0x06, 0, 0, 1, 0xC3};
	std::copy(std::begin(caller), std::end(caller), game.begin() + Caller);
	std::copy(std::begin(store), std::end(store), game.begin() + Store);
	warnings.clear();
	notes.clear();
}
uint64_t HashAt(uintptr_t rva, size_t size) { return LayoutCheck::Hash(std::span<const uint8_t>(game.data() + rva, size)); }
std::string Format(const char* format, va_list values) {
	char text[512]{};
	std::vsnprintf(text, sizeof(text), format, values);
	return text;
}
}
namespace D2RAccess::AsyncLog {
void WarnF(const D2RL::PluginContext*, const char* format, ...) noexcept { va_list v; va_start(v, format); warnings.push_back(Format(format, v)); va_end(v); }
void InfoF(const D2RL::PluginContext*, const char* format, ...) noexcept { va_list v; va_start(v, format); notes.push_back(Format(format, v)); va_end(v); }
}

int main() {
	Fresh();
	const Evidence shop[] = {{Caller, CallerSize, HashAt(Caller, CallerSize)}, {Store, StoreSize, HashAt(Store, StoreSize)}};
	const auto verify = [&] { return LayoutCheck::Verify(nullptr, base, shop, "shop", "the shop is not read"); };
	Check(verify() && warnings.empty(), "the code the hashes were taken of passes, in silence");
	for (const size_t operand : {CallOperand, JumpOperand}) for (size_t byte = 0; byte < 4; ++byte) {
		Fresh();
		game[operand + byte] ^= 0xFF;
		Check(verify(), "a call or a jump the loader sends elsewhere is the same function");
	}
	for (const Evidence& check : shop) for (size_t at = 0; at < check.size; ++at) {
		const size_t rva = check.rva + at;
		if ((rva >= CallOperand && rva < CallOperand + 4) || (rva >= JumpOperand && rva < JumpOperand + 4)) continue;
		Fresh();
		game[rva] ^= 0x01;
		Check(!verify() && warnings.size() == 1, "any other byte that changed refuses, and says so once");
	}
	Fresh();
	game[Caller] = 0; game[Store] = 0;
	Check(!verify() && warnings.size() == 1 && warnings[0].starts_with("[shop] Unsupported layout on game")
		&& warnings[0].find("the shop is not read. 2 of 2 checks changed at RVA 10, 40.") != std::string::npos,
		"the warning names what is off and every function that changed");
	Check(FeatureReport::Noted() == std::vector<std::string>{"shop"}, "and the feature is noted for the title, once however often it is checked");

	// A function that is only called may be one the loader took over with a jump.
	Fresh();
	const Evidence called[] = {{Caller, CallerSize, HashAt(Caller, CallerSize), true}};
	game[Caller] = 0xE9;
	Check(LayoutCheck::Verify(nullptr, base, called, "shop", "off") && warnings.empty() && notes.size() == 1, "a detoured function that is only called passes");
	const Evidence read[] = {{Caller, CallerSize, called[0].hash, false}};
	Check(!LayoutCheck::Verify(nullptr, base, read, "shop", "off"), "one that a field was read from does not");
	const Evidence nowhere[] = {{static_cast<uintptr_t>(0) - base + 1, 8, 1}};
	warnings.clear();
	Check(!LayoutCheck::Verify(nullptr, base, nowhere, "shop", "off") && warnings.size() == 1
		&& warnings[0].find("1 unreadable") != std::string::npos, "code that cannot be read refuses without a fault");

	// The loader's own code, of which each build may have another body.
	Fresh();
	const Body bodies[] = {{StoreSize, 1}, {CallerSize, called[0].hash}};
	Check(LayoutCheck::VerifyAny(nullptr, base + Caller, bodies, "pages", "off") && warnings.empty(), "any of the known bodies will do");
	game[CallOperand] ^= 0xFF;
	Check(LayoutCheck::VerifyAny(nullptr, base + Caller, bodies, "pages", "off"), "with its calls sent elsewhere too");
	Check(!LayoutCheck::VerifyAny(nullptr, base + Store, bodies, "pages", "no page keys") && warnings.size() == 1
		&& warnings[0].find("no page keys. The loader's code at") != std::string::npos, "a body nobody read refuses");
	Check(!LayoutCheck::VerifyAny(nullptr, 0, bodies, "pages", "off"), "and so does none");

	const std::string info = "{ \"textRva\": 4096, " + CodeDump::Stamp("3.4.95041", "1.4.1-beta") + " }";
	Check(info.find(CodeDump::Stamp("3.4.95041", "1.4.1-beta")) != std::string::npos
		&& info.find(CodeDump::Stamp("3.4.95041", "1.4.2")) == std::string::npos
		&& info.find(CodeDump::Stamp("3.5.1", "1.4.1-beta")) == std::string::npos, "a dump of another game or loader is not taken for this one's");
	Passed();
}
