#pragma once

#include <D2RLPlugin/api.h>

// Test mode's hands: takes a runner's lines from the pipe (test_pipe.h), presses the mod's keys in its name through the
// same callbacks the loader uses, and answers each line when it is done. Nothing here sends real input, and what
// reaches other players is refused (test_command.h). In the log "[test] begins <number> <command>" stands before all that
// comes of a command, and "[test] <number> <command>: <outcome>" after what came of it at once; what comes later comes
// before the next "begins". docs/testing.md#in-the-background
namespace D2RAccess::TestDriver {
// Without test mode it opens nothing and says yes. In test mode no pipe means no: the plugin does not load.
bool Register(const D2RL::PluginContext* context);
void Tick(const D2RL::PluginContext* context);
// Once every other service has had its turn: lets go of a tapped key, and answers what is done.
void AfterUpdate(const D2RL::PluginContext* context);
void Unregister();
// What `settle` measures its silence with, in milliseconds: Windows' tick count, unless a unit test sets its own, so that
// what it checks doesn't hang on how busy the computer is. None gives Windows' back.
using ClockFn = unsigned long long (*)();
void UseClock(ClockFn clock);
// Says in the log why test mode does not start, for the runner. At once: the log's own thread may be about to end.
void Refuse(const D2RL::PluginContext* context, const char* why) noexcept;
}
