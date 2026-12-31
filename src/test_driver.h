#pragma once

#include <D2RLPlugin/api.h>

// Test mode's hands: takes a runner's lines from the pipe (test_pipe.h), presses the mod's keys in its name through the
// same callbacks the loader uses, and answers each line when it is done. Nothing here sends real input, and what
// reaches other players is refused (test_command.h). docs/testing.md#in-the-background
namespace D2RAccess::TestDriver {
// Without test mode it opens nothing and says yes. In test mode no pipe means no: the plugin does not load.
bool Register(const D2RL::PluginContext* context);
void Tick(const D2RL::PluginContext* context);
void Unregister();
// Says in the log why test mode does not start, for the runner. At once: the log's own thread may be about to end.
void Refuse(const D2RL::PluginContext* context, const char* why) noexcept;
}
