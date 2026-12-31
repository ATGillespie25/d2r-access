#include "test_pipe.h"

#include <windows.h>
#include <sddl.h>

#include <cstdio>
#include <memory>
#include <utility>

#pragma comment(lib, "Advapi32.lib")

namespace D2RAccess {
namespace {
constexpr DWORD BufferBytes = 4096; // of the pipe, each way; a longer answer waits for the client to read

struct CloseIt { void operator()(void* handle) const { CloseHandle(handle); } };
using Handle = std::unique_ptr<void, CloseIt>;
struct FreeIt { void operator()(void* memory) const { LocalFree(memory); } };

std::string Failed(const char* what) {
	char text[96]{};
	std::snprintf(text, sizeof(text), "%s failed with error %lu", what, GetLastError());
	return text;
}
}

// Protected, so nothing is inherited. Anyone who comes over the network is refused, the same user too, and beside the
// user nobody is named at all, which leaves out administrators, services and apps in a sandbox. A program that runs at
// a lower integrity level, such as a browser's page, can neither read nor write.
std::wstring TestPipe::Rights() {
	HANDLE opened = nullptr;
	if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &opened)) return {};
	const Handle token(opened);
	alignas(TOKEN_USER) unsigned char user[sizeof(TOKEN_USER) + SECURITY_MAX_SID_SIZE]{};
	DWORD size = 0;
	if (!GetTokenInformation(token.get(), TokenUser, user, sizeof(user), &size)) return {};
	wchar_t* text = nullptr;
	if (!ConvertSidToStringSidW(reinterpret_cast<const TOKEN_USER*>(user)->User.Sid, &text)) return {};
	const std::unique_ptr<wchar_t, FreeIt> sid(text);
	return L"D:P(D;;GA;;;NU)(A;;GRGW;;;" + std::wstring(text) + L")S:(ML;;NWNRNX;;;ME)";
}

bool TestPipe::Open(const std::wstring& name, std::string& why) {
	if (IsOpen()) return true;
	const auto rights = Rights();
	PSECURITY_DESCRIPTOR descriptor = nullptr;
	if (rights.empty() || !ConvertStringSecurityDescriptorToSecurityDescriptorW(rights.c_str(), SDDL_REVISION_1, &descriptor, nullptr)) {
		why = Failed("describing who may use the pipe");
		return false;
	}
	const std::unique_ptr<void, FreeIt> owned(descriptor);
	SECURITY_ATTRIBUTES security{sizeof(security), descriptor, FALSE};
	// The first and only instance: a pipe somebody else has made under this name is not joined.
	const HANDLE pipe = CreateNamedPipeW((L"\\\\.\\pipe\\" + name).c_str(), PIPE_ACCESS_DUPLEX | FILE_FLAG_OVERLAPPED | FILE_FLAG_FIRST_PIPE_INSTANCE,
		PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT | PIPE_REJECT_REMOTE_CLIENTS, 1, BufferBytes, BufferBytes, 0, &security);
	if (pipe == INVALID_HANDLE_VALUE) {
		why = Failed("making the pipe");
		return false;
	}
	pipe_ = pipe;
	stop_ = CreateEventW(nullptr, TRUE, FALSE, nullptr);
	answers_ = CreateEventW(nullptr, FALSE, FALSE, nullptr);
	if (!stop_ || !answers_) why = Failed("making the pipe's events");
	else try { thread_ = std::thread([this] { Serve(); }); }
	catch (...) { why = "the pipe's thread could not be started"; }
	if (!thread_.joinable()) Close();
	return IsOpen();
}

void TestPipe::Close() {
	if (stop_) SetEvent(stop_);
	if (thread_.joinable()) thread_.join();
	for (void** handle : {&pipe_, &stop_, &answers_}) if (*handle) CloseHandle(std::exchange(*handle, nullptr));
	std::lock_guard lock(mutex_);
	events_.clear();
	toSend_.clear();
}

std::vector<TestPipe::Event> TestPipe::Take() {
	std::lock_guard lock(mutex_);
	return std::exchange(events_, {});
}

void TestPipe::Push(Kind kind, std::string line) {
	std::lock_guard lock(mutex_);
	if (kind != Kind::Line) toSend_.clear(); // answers are of the client that asked
	events_.push_back({kind, std::move(line)});
}

void TestPipe::Answer(std::string_view line) {
	{
		std::lock_guard lock(mutex_);
		toSend_.append(line).push_back('\n');
	}
	if (answers_) SetEvent(answers_);
}

// Waits for the pipe to finish what `overlapped` stands for. False when it failed or the pipe is being closed; then it
// is no longer under way.
bool TestPipe::Done(void* overlapped, DWORD& bytes) {
	auto* const work = static_cast<OVERLAPPED*>(overlapped);
	const HANDLE either[] = {stop_, work->hEvent};
	if (WaitForMultipleObjects(2, either, FALSE, INFINITE) != WAIT_OBJECT_0 + 1) {
		(void)CancelIoEx(pipe_, work);
		(void)GetOverlappedResult(pipe_, work, &bytes, TRUE);
		return false;
	}
	return GetOverlappedResult(pipe_, work, &bytes, FALSE) != 0;
}

bool TestPipe::WriteAll(const std::string& text) {
	const Handle event(CreateEventW(nullptr, TRUE, FALSE, nullptr));
	for (size_t sent = 0; sent < text.size();) {
		OVERLAPPED work{};
		work.hEvent = event.get();
		DWORD bytes = 0;
		if (!WriteFile(pipe_, text.data() + sent, static_cast<DWORD>(text.size() - sent), nullptr, &work) && GetLastError() != ERROR_IO_PENDING) return false;
		if (!Done(&work, bytes)) return false;
		sent += bytes;
	}
	return true;
}

// Until the client goes, sends something that is no line, or the pipe is closed.
void TestPipe::Talk() {
	const Handle event(CreateEventW(nullptr, TRUE, FALSE, nullptr));
	std::string line;
	for (;;) {
		char buffer[MaxLine]{};
		OVERLAPPED work{};
		work.hEvent = event.get();
		DWORD bytes = 0;
		if (!ReadFile(pipe_, buffer, sizeof(buffer), nullptr, &work) && GetLastError() != ERROR_IO_PENDING) return;
		for (;;) {
			const HANDLE any[] = {stop_, work.hEvent, answers_};
			if (WaitForMultipleObjects(3, any, FALSE, INFINITE) != WAIT_OBJECT_0 + 2) break;
			std::string text;
			{
				std::lock_guard lock(mutex_);
				text.swap(toSend_);
			}
			if (WriteAll(text)) continue;
			(void)CancelIoEx(pipe_, &work);
			(void)GetOverlappedResult(pipe_, &work, &bytes, TRUE);
			return;
		}
		if (!Done(&work, bytes)) return;
		for (DWORD i = 0; i < bytes; ++i) {
			if (buffer[i] == '\r') continue;
			if (buffer[i] == '\n') Push(Kind::Line, std::exchange(line, {}));
			else if (line.size() == MaxLine) return;
			else line.push_back(buffer[i]);
		}
	}
}

void TestPipe::Serve() noexcept {
	try {
		const Handle event(CreateEventW(nullptr, TRUE, FALSE, nullptr));
		while (WaitForSingleObject(stop_, 0) == WAIT_TIMEOUT) {
			OVERLAPPED work{};
			work.hEvent = event.get();
			DWORD bytes = 0;
			if (!ConnectNamedPipe(pipe_, &work)) {
				const DWORD error = GetLastError();
				if (error != ERROR_IO_PENDING && error != ERROR_PIPE_CONNECTED && error != ERROR_NO_DATA) return;
				if (error == ERROR_NO_DATA || (error == ERROR_IO_PENDING && !Done(&work, bytes))) {
					// A client that left before it was looked at, or a pipe that is being closed: the loop knows which.
					(void)DisconnectNamedPipe(pipe_);
					continue;
				}
			}
			Push(Kind::Connected);
			Talk();
			(void)DisconnectNamedPipe(pipe_);
			Push(Kind::Gone);
		}
	} catch (...) { /* out of memory: the test ends here, not the game */ }
}
}
