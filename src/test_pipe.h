#pragma once

#include <mutex>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

// The line between a test's runner and the game: a named pipe with one client at a time, open to the user the game
// runs as and to nobody else, and on this computer only. Its thread carries lines and decides nothing.
// docs/testing.md#in-the-background
namespace D2RAccess {
class TestPipe {
public:
	enum class Kind { Connected, Line, Gone };
	struct Event { Kind kind = Kind::Line; std::string line; };

	// A line longer than this is no command: the client is sent away.
	static constexpr size_t MaxLine = 256;

	// Who may open it, in Windows' security descriptor language. Empty when the user can't be told.
	static std::wstring Rights();

	// `name` without the \\.\pipe\ before it. False when it can't be had, with the reason in `why`.
	bool Open(const std::wstring& name, std::string& why);
	bool IsOpen() const { return thread_.joinable(); }
	// What has come since the last call, in order.
	std::vector<Event> Take();
	// A line back to the client that is there now.
	void Answer(std::string_view line);
	// Ends the thread, whatever it waits for. Never from DllMain.
	void Close();

private:
	void Serve() noexcept;
	void Talk();
	bool Done(void* overlapped, unsigned long& bytes);
	bool WriteAll(const std::string& text);
	void Push(Kind kind, std::string line = {});

	void* pipe_ = nullptr;
	void* stop_ = nullptr;
	void* answers_ = nullptr; // something waits in toSend_
	std::thread thread_;
	std::mutex mutex_;
	std::vector<Event> events_;
	std::string toSend_;
};
}
