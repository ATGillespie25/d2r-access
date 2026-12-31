// The runner's pipe (test_pipe.h) with real clients: this user, this user with less, nobody, and one from the network.
#include "test_pipe.h"
#include "test_support.h"

#include <windows.h>
#include <aclapi.h>
#include <sddl.h>

#include <functional>
#include <string>
#include <vector>

using D2RAccess::TestPipe;

namespace {
bool Within(DWORD ms, const std::function<bool()>& done) {
	for (const auto end = GetTickCount64() + ms; GetTickCount64() < end; Sleep(2)) if (done()) return true;
	return done();
}
HANDLE Open(const std::wstring& path, DWORD& error) {
	const HANDLE pipe = CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, SECURITY_SQOS_PRESENT | SECURITY_IDENTIFICATION, nullptr);
	error = pipe == INVALID_HANDLE_VALUE ? GetLastError() : ERROR_SUCCESS;
	return pipe;
}
DWORD Try(const std::wstring& path) {
	DWORD error = 0;
	if (const HANDLE pipe = Open(path, error); pipe != INVALID_HANDLE_VALUE) CloseHandle(pipe);
	return error;
}
void Say(HANDLE pipe, const std::string& text) {
	DWORD written = 0;
	Check(WriteFile(pipe, text.data(), static_cast<DWORD>(text.size()), &written, nullptr) && written == text.size(), "a line goes in");
}
std::string Hear(HANDLE pipe, size_t size) {
	std::string text(size, '\0');
	DWORD got = 0, all = 0;
	while (all < size && ReadFile(pipe, text.data() + all, static_cast<DWORD>(size - all), &got, nullptr)) all += got;
	text.resize(all);
	return text;
}
// The error of opening the pipe with this token in place of our own.
DWORD As(HANDLE primary, const std::wstring& path) {
	HANDLE token = nullptr;
	Check(DuplicateTokenEx(primary, MAXIMUM_ALLOWED, nullptr, SecurityImpersonation, TokenImpersonation, &token), "a token to act with");
	Check(SetThreadToken(nullptr, token), "acting with it");
	const DWORD error = Try(path);
	RevertToSelf();
	CloseHandle(token);
	return error;
}

struct Seen {
	std::vector<TestPipe::Event> events;
	size_t Count(TestPipe::Kind kind) const { size_t n = 0; for (const auto& event : events) n += event.kind == kind; return n; }
	bool Take(TestPipe& pipe, TestPipe::Kind kind, size_t count) {
		return Within(5000, [&] { for (auto& event : pipe.Take()) events.push_back(std::move(event)); return Count(kind) >= count; });
	}
};
}

int main() {
	const std::wstring name = L"d2r-access-pipe-test-" + std::to_wstring(GetCurrentProcessId()), path = L"\\\\.\\pipe\\" + name;
	std::string why;
	DWORD error = 0;

	TestPipe pipe;
	Check(!pipe.IsOpen() && Try(path) == ERROR_FILE_NOT_FOUND, "there is no pipe until it is opened");
	Check(pipe.Take().empty(), "and nothing has come");
	Check(pipe.Open(name, why), "it opens: " + why);

	{	// The rights, read back from the pipe itself.
		const HANDLE client = Open(path, error);
		Check(client != INVALID_HANDLE_VALUE, "this user may use it");
		PSECURITY_DESCRIPTOR descriptor = nullptr;
		PACL list = nullptr;
		Check(GetSecurityInfo(client, SE_KERNEL_OBJECT, DACL_SECURITY_INFORMATION, nullptr, nullptr, &list, nullptr, &descriptor) == ERROR_SUCCESS, "its rights can be read");
		Check(list && list->AceCount == 2, "they name two, the network and one user");
		SECURITY_DESCRIPTOR_CONTROL control{};
		DWORD revision = 0;
		Check(GetSecurityDescriptorControl(descriptor, &control, &revision) && (control & SE_DACL_PROTECTED), "and inherit none");
		void *first = nullptr, *second = nullptr;
		GetAce(list, 0, &first);
		GetAce(list, 1, &second);
		Check(static_cast<ACE_HEADER*>(first)->AceType == ACCESS_DENIED_ACE_TYPE && IsWellKnownSid(&static_cast<ACCESS_DENIED_ACE*>(first)->SidStart, WinNetworkSid),
			"whoever comes over the network is refused first");
		wchar_t* sid = nullptr;
		Check(static_cast<ACE_HEADER*>(second)->AceType == ACCESS_ALLOWED_ACE_TYPE && ConvertSidToStringSidW(&static_cast<ACCESS_ALLOWED_ACE*>(second)->SidStart, &sid)
			&& TestPipe::Rights().find(sid) != std::wstring::npos, "and only the user the game runs as is let in");
		LocalFree(sid);
		LocalFree(descriptor);

		// One client, its lines in order, and answers to it.
		Seen seen;
		Check(Try(path) == ERROR_PIPE_BUSY, "a second one is not let in beside the first");
		TestPipe other;
		Check(!other.Open(name, why) && !why.empty() && !other.IsOpen(), "nor is a second pipe made under the name");
		Say(client, "settle\r\nsta");
		Say(client, "tus\n");
		Check(seen.Take(pipe, TestPipe::Kind::Line, 2) && seen.events.size() == 3 && seen.events[0].kind == TestPipe::Kind::Connected && seen.events[1].line == "settle"
			&& seen.events[2].line == "status", "lines come in order, however they were cut up");
		pipe.Answer("1 settled");
		pipe.Answer("2 playing=0");
		Check(Hear(client, 22) == "1 settled\n2 playing=0\n", "answers go back in order");
		const std::string longest(9000, 'x'); // more than the pipe holds: it is sent as the client reads
		pipe.Answer(longest);
		Check(Hear(client, 9001) == longest + "\n", "a long one arrives whole");
		CloseHandle(client);
		Check(seen.Take(pipe, TestPipe::Kind::Gone, 1), "a client that goes is noticed");
	}
	{	// Another client, one that sends no lines.
		Seen seen;
		HANDLE client = INVALID_HANDLE_VALUE;
		Check(Within(2000, [&] { return (client = Open(path, error)) != INVALID_HANDLE_VALUE; }), "the next one is let in");
		Say(client, std::string(TestPipe::MaxLine + 1, 'y'));
		Check(seen.Take(pipe, TestPipe::Kind::Gone, 1) && seen.Count(TestPipe::Kind::Line) == 0, "a line that never ends is no command, and its client is sent away");
		CloseHandle(client);
	}

	// Somebody else. There is no second account to try with, so: ourselves without our own name, which leaves every
	// group this user is in, administrators too; nobody at all; and a program at low integrity.
	{
		Check(Within(2000, [&] { return Try(path) == ERROR_SUCCESS; }), "the pipe is free again");
		Check(Within(2000, [&] { return Try(path) == ERROR_SUCCESS; }), "and again");
		HANDLE own = nullptr, less = nullptr, low = nullptr;
		Check(OpenProcessToken(GetCurrentProcess(), TOKEN_ALL_ACCESS, &own), "our token");
		alignas(TOKEN_USER) unsigned char user[256]{};
		DWORD size = 0;
		Check(GetTokenInformation(own, TokenUser, user, sizeof(user), &size), "our name");
		SID_AND_ATTRIBUTES ours{reinterpret_cast<TOKEN_USER*>(user)->User.Sid, 0};
		Check(CreateRestrictedToken(own, 0, 1, &ours, 0, nullptr, 0, nullptr, &less), "a token that is not us");
		Check(As(less, path) == ERROR_ACCESS_DENIED, "another user is refused, whatever groups they are in");
		Check(ImpersonateAnonymousToken(GetCurrentThread()), "being nobody");
		const DWORD nobody = Try(path);
		RevertToSelf();
		Check(nobody == ERROR_ACCESS_DENIED, "nobody is refused");
		Check(DuplicateTokenEx(own, MAXIMUM_ALLOWED, nullptr, SecurityImpersonation, TokenPrimary, &low), "a token to lower");
		PSID level = nullptr;
		Check(ConvertStringSidToSidW(L"S-1-16-4096", &level), "the low level");
		TOKEN_MANDATORY_LABEL label{{level, SE_GROUP_INTEGRITY}};
		Check(SetTokenInformation(low, TokenIntegrityLevel, &label, sizeof(label) + GetLengthSid(level)), "lowered");
		Check(As(low, path) == ERROR_ACCESS_DENIED, "and so is a program of this user's at low integrity, such as a browser's page");
		LocalFree(level);
		for (const HANDLE token : {own, less, low}) CloseHandle(token);
	}

	// From the network, which this computer can be to itself. Only worth something if an ordinary pipe can be reached so.
	{
		const std::wstring open = name + L"-open";
		SECURITY_ATTRIBUTES everyone{sizeof(everyone)};
		Check(ConvertStringSecurityDescriptorToSecurityDescriptorW(L"D:(A;;GA;;;WD)", SDDL_REVISION_1, &everyone.lpSecurityDescriptor, nullptr), "rights for all");
		const HANDLE control = CreateNamedPipeW((L"\\\\.\\pipe\\" + open).c_str(), PIPE_ACCESS_DUPLEX, PIPE_TYPE_BYTE, 1, 512, 512, 0, &everyone);
		LocalFree(everyone.lpSecurityDescriptor);
		Check(control != INVALID_HANDLE_VALUE, "an ordinary pipe");
		const DWORD ordinary = Try(L"\\\\127.0.0.1\\pipe\\" + open), ours = Try(L"\\\\127.0.0.1\\pipe\\" + name);
		CloseHandle(control);
		if (ordinary == ERROR_SUCCESS) std::printf("over the network: an ordinary pipe opens, ours gives error %lu\n", ours);
		else std::printf("NOT CHECKED over the network: an ordinary pipe can't be reached here either, error %lu\n", ordinary);
		Check(ours != ERROR_SUCCESS, "a client from the network is refused");
	}

	const auto before = GetTickCount64();
	pipe.Close();
	Check(!pipe.IsOpen() && Try(path) == ERROR_FILE_NOT_FOUND, "closed, it is gone");
	Check(GetTickCount64() - before < 2000, "at once, though it was waiting for a client");
	Check(pipe.Open(name, why), "and it can be opened anew");
	const HANDLE silent = Open(path, error);
	pipe.Close();
	Check(!pipe.IsOpen(), "a client that says nothing holds nothing up");
	CloseHandle(silent);
	Passed();
	return 0;
}
