#include "test_mode.h"

#include <windows.h>

#include <algorithm>

namespace D2RAccess::TestMode {
namespace {
constexpr size_t MaxModName = 32;  // Policy
constexpr size_t TokenLength = 32; // 128 random bits in hex, as tools/background_run/session.py makes them

bool Hex(char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); }
bool NameLetter(char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || c == '-'; }
}

// Both become parts of a path or of a pipe's name, so nothing but plain letters is taken.
std::optional<Request> Parse(std::string_view value) {
	const size_t slash = value.find('/');
	if (slash == std::string_view::npos) return std::nullopt;
	const auto mod = value.substr(0, slash), token = value.substr(slash + 1);
	if (mod.empty() || mod.size() > MaxModName || !std::ranges::all_of(mod, NameLetter)) return std::nullopt;
	if (token.size() != TokenLength || !std::ranges::all_of(token, Hex)) return std::nullopt;
	return Request{std::string(mod), std::string(token)};
}

void Read() {
	wchar_t value[128]{};
	SetLastError(ERROR_SUCCESS);
	const DWORD length = GetEnvironmentVariableW(Variable, value, static_cast<DWORD>(std::size(value)));
	const bool there = length != 0 || GetLastError() != ERROR_ENVVAR_NOT_FOUND;
	Detail::g_on = there;
	Detail::g_request.reset();
	if (!there || length >= std::size(value)) return;
	std::string narrow;
	for (DWORD i = 0; i < length; ++i) narrow.push_back(value[i] < 0x80 ? static_cast<char>(value[i]) : '?');
	Detail::g_request = Parse(narrow);
}
}
