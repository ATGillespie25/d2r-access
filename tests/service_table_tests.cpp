// The runs and the checks of the table of services. The plugin's own table is held to the same checks as
// plugin.cpp is compiled.
#include "service_table.h"
#include "test_support.h"

#include <stdexcept>
#include <string>
#include <vector>

using namespace D2RAccess;
namespace {
using ServiceTable::HoldsNothing;
using ServiceTable::Row;
using ServiceTable::Update;

std::vector<std::string> done;
bool speechStarts = true, scannerThrows = false, vitalStarts = true;
void Note(const char* what) { done.push_back(what); }

namespace Speech {
bool Register(const D2RL::PluginContext*) { Note("+speech"); return speechStarts; }
void Unregister() { Note("-speech"); }
}
namespace Text {
bool Register(const D2RL::PluginContext*, bool hooks) { Note(hooks ? "+text with hooks" : "+text"); return vitalStarts; }
void Tick(Update& update) { Note("text"); update.uiOwnsSpeech = true; }
void Unregister() { Note("-text"); }
}
namespace Scanner {
void Register(const D2RL::PluginContext*) { Note("+scanner"); if (scannerThrows) throw std::runtime_error("no memory"); }
void Tick(const D2RL::PluginContext*, bool uiOwnsSpeech) { Note(uiOwnsSpeech ? "scanner waits" : "scanner speaks"); }
void Unregister() { Note("-scanner"); throw std::runtime_error("an end that throws"); }
}
namespace Hook {
bool Register(const D2RL::PluginContext*) { Note("+hook"); return true; }
void Unregister() { Note("-hook"); }
}
namespace Clock { void Tick(const D2RL::PluginContext*, uint64_t now) { Note(now == 7 ? "clock at 7" : "clock wrong"); } }
namespace Plain { void Tick() { Note("plain"); } void Reset() { Note("-plain"); } }
namespace Reader { bool Initialize(const D2RL::PluginContext*) { Note("+reader"); return false; } }

constexpr Row Rows[] = {
	{"plain", ServiceTable::Tick<Plain::Tick>, nullptr, Plain::Reset, nullptr, ServiceTable::Panels},
	{"text", Text::Tick, ServiceTable::Start<Text::Register>, Text::Unregister, "no text", ServiceTable::Vital},
	{"scanner", ServiceTable::Tick<Scanner::Tick>, ServiceTable::Start<Scanner::Register>, Scanner::Unregister, "no scanner"},
	{"clock", ServiceTable::Tick<Clock::Tick>},
	{"speech", nullptr, ServiceTable::Start<Speech::Register>, Speech::Unregister, "no speech"},
	{"reader", nullptr, ServiceTable::Start<Reader::Initialize>, HoldsNothing},
	{"hook", nullptr, ServiceTable::Start<Hook::Register>, Hook::Unregister, "no hook", ServiceTable::Hooks},
};
constexpr const char* Order[] = {"speech", "reader", "hook", "text", "plain", "scanner"};
static_assert(ServiceTable::Complete(Rows, Order) && ServiceTable::EveryStartEnds(Rows));

std::vector<std::string> told;
bool Begin(bool hooks = true) {
	done.clear(); told.clear();
	return ServiceTable::Begin(Rows, Order, nullptr, hooks, [](const Row& row, bool threw) { told.push_back(std::string(row.name) + (threw ? " threw" : "")); });
}
using Words = std::vector<std::string>;

void Checks() {
	constexpr Row endless[] = {{"a", nullptr, ServiceTable::Start<Hook::Register>}};
	Check(!ServiceTable::EveryStartEnds(endless), "a row that starts and never ends is found");
	constexpr Row twice[] = {{"a", nullptr, nullptr, HoldsNothing}, {"a", nullptr, nullptr, HoldsNothing}};
	constexpr const char* one[] = {"a"};
	constexpr const char* pair[] = {"a", "a"};
	Check(!ServiceTable::Complete(twice, one) && !ServiceTable::Complete(twice, pair), "and a name given twice");
	constexpr const char* forgot[] = {"speech", "reader", "hook", "text", "scanner"};
	constexpr const char* stranger[] = {"speech", "reader", "hook", "text", "plain", "scanner", "other"};
	constexpr const char* idle[] = {"speech", "reader", "hook", "text", "plain", "scanner", "clock"};
	Check(!ServiceTable::Complete(Rows, forgot), "one left out of the order of starting, though it only ends");
	Check(!ServiceTable::Complete(Rows, stranger), "one the table does not have");
	Check(!ServiceTable::Complete(Rows, idle), "one with nothing to start or end");
	Check(ServiceTable::Before(Rows, "plain", "text", "clock") && !ServiceTable::Before(Rows, "text", "clock", "plain"), "an order that must hold is held to every name");
	Check(!ServiceTable::Before(Rows, "gone", "text") && !ServiceTable::Before(Rows, "text", "gone"), "a name no longer there fails it");
	Check(ServiceTable::Ticking(Rows) == 4, "the parts of an update are counted for its timing");
}

void Life() {
	Check(Begin(), "without a reader that keeps quiet of it the plugin loads");
	Check(done == Words{"+speech", "+reader", "+hook", "+text with hooks", "+scanner"}, "started down the order, which is not the update's");
	Check(told == Words{"reader"}, "and the one that said no is told of");

	done.clear();
	Update update{.now = 7};
	Words timed;
	ServiceTable::RunUpdate(Rows, update, [&](const Row& row) { timed.push_back(std::string(row.name) + (row.traits & ServiceTable::Panels ? " panels" : "")); });
	Check(done == Words{"plain", "text", "scanner waits", "clock at 7"}, "an update runs down the table, and who has the speech reaches those after it");
	Check(timed == Words{"plain panels", "text", "scanner", "clock"}, "each part that ran is timed, and no other");

	done.clear();
	ServiceTable::End(Rows, Order);
	Check(done == Words{"-scanner", "-plain", "-text", "-hook", "-speech"}, "ended up the order, past one whose end throws");
}

void Refusals() {
	Check(Begin(false) && done == Words{"+speech", "+reader", "+text", "+scanner"}, "without code hooks the hook is not asked for, and the others are told");
	speechStarts = false;
	Check(Begin() && told == Words{"speech", "reader"}, "a service that does not start stops none after it");
	speechStarts = true; scannerThrows = true;
	Check(Begin() && told == Words{"reader", "scanner threw"}, "nor one that throws, which is told apart");
	scannerThrows = false; vitalStarts = false;
	Check(!Begin() && told == Words{"reader", "text"}, "without a vital one the plugin does not load");
	Check(done == Words{"+speech", "+reader", "+hook", "+text with hooks", "-text", "-hook", "-speech"}, "and what had started has ended, and nothing else");
	vitalStarts = true;
}
}

int main() {
	Checks();
	Life();
	Refusals();
	Passed();
}
