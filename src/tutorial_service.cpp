#include "tutorial_service.h"
#include "tutorial_inventory.h"
#include "tutorial_level_up.h"
#include "tutorial_player.h"
#include "tutorial_start.h"
#include "tutorial_watch.h"
#include "tutorial_words.h"

#include "async_log.h"
#include "game_session.h"
#include "input_actions.h"
#include "input_direction.h"
#include "play_screen.h"
#include "service_keys.h"
#include "test_mode.h"
#include "tutorial.h"
#include "tutorial_offer.h"
#include "tutorial_records.h"
#include "typing_guard.h"

#include <windows.h>

#include <atomic>
#include <cstdint>
#include <filesystem>
#include <utility>
#include <vector>

// The guide through the steps, and what runs the rest each tick: the messages (tutorial_player), who is offered
// the tutorial (tutorial_start), the watchers (tutorial_watch) and the two lessons beside the steps.
namespace D2RAccess::TutorialService {
namespace {
using Play::Lifecycle;
using Tutorial::Bit;
using Tutorial::Signal;
using Tutorial::Step;
// No enemy near this long is calm (CalmRadius, tutorial_watch.cpp).
constexpr uint64_t CalmMs = 2000;
// Quest flags, gold and the roster are read at most this often.
constexpr uint64_t PollMs = 500;
// After their lesson the world's sounds play around the player this long before the scanner's step.
constexpr uint64_t ListenMs = 8000;

const D2RL::PluginContext* g_context = nullptr;
const D2RL::InputService* g_input = nullptr;
std::vector<D2RL::Input::ActionHandle> g_actions;
std::atomic<Command> g_command{Command::None};
std::atomic<bool> g_enabled{true};

Tutorial::Guide g_guide;
uint64_t g_session = 0, g_lastPoll = 0;
bool g_active = false;
Tutorial::Signals g_did = 0; // lessons already practised out of turn, which count as states
bool g_worldQuiet = false; // the world's sounds wait for their lesson (Tutorial::QuietWorld)
uint64_t g_calmSince = 0; // since no enemy has been near; 0 while one is
Tutorial::Signals g_states = 0;

auto OnKey(const D2RL::PluginContext*, const D2RL::Input::ActionEvent* event, void* data) noexcept -> D2RL::Input::ActionResult {
	if (!D2RL::Input::HasActionEventField(event, D2RL::Input::ActionEventRequiredSize)
		|| event->kind != D2RL::Input::ActionEventKind::Pressed) return D2RL::Input::ActionResult::Ignored;
	if (TypingGuard::Takes(event->binding.modifier)) return D2RL::Input::ActionResult::Ignored;
	g_command = static_cast<Command>(reinterpret_cast<uintptr_t>(data));
	return D2RL::Input::ActionResult::Handled;
}

// A step already given, kept unspoken for reading back, its sounds with it.
void KeepStep(Step step) {
	Keep(StepText(step));
	for (auto& cue : SoundsOf(step)) KeepCue(std::move(cue));
	if (const auto* task = TaskAfterSounds(step)) Keep(RenderFor(ForPad(), *task));
}

// A step's message. One with sounds plays them, each after its name, then says what to do; the
// world's then lets the sounds around the player in and, after a while, ends its step.
void QueueStep(Step step, uint64_t delay, bool chime = true) {
	const auto text = StepText(step);
	Message(text, delay, chime);
	if (step == Step::Shop) ShopAgain();
	if (auto cues = SoundsOf(step); !cues.empty()) {
		Push({.kind = ActionKind::Audition, .delay = ReadMs(text), .cues = std::move(cues), .afterWords = true});
		const auto task = RenderFor(ForPad(), *TaskAfterSounds(step));
		Message(task, 0);
		if (step == Step::Sounds) {
			Push({.kind = ActionKind::Do, .delay = ReadMs(task), .run = [] { g_worldQuiet = false; }, .afterWords = true});
			Push({ActionKind::Do, ListenMs, {}, [] { Tutorial::Post(Signal::HeardSounds); }});
		}
	}
	// The quick way back, on the button the game bound it to (a tester, 2026-10-21).
	if (step == Step::ReturnToTown && ForPad() && !PortalButton().empty()) Message(RenderFor(true, Texts().portalButton), 0, false);
}

// The step reached by the tutorial running now.
void Save() {
	if (Who().key.empty() || !g_active) return;
	TutorialRecords::SetStep(Who().key, static_cast<int>(g_guide.Current()));
}

void Stop() {
	g_active = false;
	DropQuestion();
	DropMessages();
	ForgetSpeech();
	Tutorial::SetQuietWorld(false);
	Tutorial::SetBusy(false);
}

void Begin(Step step, uint64_t arrival) {
	g_active = true;
	TakeDevice();
	SetHurry(false);
	g_did = 0;
	// Only the pad has a lesson on the world's sounds to keep them for.
	g_worldQuiet = step <= Step::Sounds && Tutorial::Offered(Step::Sounds, ForPad());
	g_calmSince = 0;
	ResetLevelUp();
	ResetKit();
	ResetWorld();
	g_guide.Start(step);
	// Saved on the other device's step.
	g_guide.Skip(ForPad());
	step = g_guide.Current();
	ClearHistory();
	DropMessages();
	(void)Tutorial::TakePosted();
	const auto& texts = Texts();
	// A resumed tutorial keeps the messages already given, unspoken, for reading back.
	const bool fresh = step == Step::Vitals;
	if (fresh) Message(RenderFor(ForPad(), texts.welcome), arrival);
	else {
		Keep(RenderFor(ForPad(), texts.welcome));
		for (size_t done = 0; done < static_cast<size_t>(step); ++done)
			if (Tutorial::Offered(static_cast<Step>(done), ForPad())) KeepStep(static_cast<Step>(done));
	}
	QueueStep(step, fresh ? 0 : arrival, !fresh);
	Save();
	AsyncLog::InfoF(g_context, "[tutorial] %s at step %u for %s", step == Step::Vitals ? "begins" : "resumes",
		static_cast<unsigned>(step), Who().name.c_str());
}

// Calm: no enemy near since g_calmSince, while a lesson waits for its moment.
void WatchCalm(Poll& poll, uint64_t now) {
	if ((!LevelUpWaits() && !KitWaits() && !GoldWaits()) || EnemyNear(poll)) g_calmSince = 0;
	else if (!g_calmSince) g_calmSince = now;
}

// A lesson being followed through its menus: another waits until it is done. One only said in play
// does not hold the other back, as the player may never open its menu.
bool LessonUnderWay() { return LevelUpUnderWay() || KitUnderWay(); }
bool Calm(uint64_t now) { return g_calmSince && now - g_calmSince >= CalmMs && Spoken(now) && !LessonUnderWay(); }

// The next step, once this one is done or, by the player's own key, left.
void Advance(bool done) {
	TakeDevice();
	g_guide.Advance();
	g_guide.Skip(ForPad());
	// A step the player is already past is kept for reading back, not said (Tutorial::PassedBy).
	while (g_guide.Passed(g_states)) {
		KeepStep(g_guide.Current());
		g_guide.Advance();
		g_guide.Skip(ForPad());
	}
	Save();
	const auto step = g_guide.Current();
	if (step > Step::Sounds) g_worldQuiet = false; // its lesson left before it let them in
	if (done) Push({ActionKind::StepDone, 0});
	AsyncLog::InfoF(g_context, "[tutorial] step %u reached%s", static_cast<unsigned>(step), done ? "" : ", the one before left");
	const uint64_t delay = done ? AfterStepMs : 0;
	if (g_guide.Finished()) Message(StepWords(step), delay);
	else QueueStep(step, delay);
	SetHurry(!done);
}

// "Next message", which also leaves a lesson: nothing the tutorial waits for can hold the player.
void Next(uint64_t now) {
	if (!g_active) { Browse(Command::Next); return; }
	const auto forward = Tutorial::OnNext(AtNewest(), Queued(), g_guide.Finished());
	if (forward == Tutorial::Forward::Browse) { Browse(Command::Next); return; }
	CutShort(now);
	if (forward == Tutorial::Forward::Leave) { Advance(false); return; }
	Hurry(now);
}

// The settings list says the change itself; on, the next poll decides again.
void Toggle(bool on) {
	if (!on) Stop();
	DecideAgain();
}
}

bool Register(const D2RL::PluginContext* context) {
	if (!context) return false;
	g_context = context;
	if (!GameSession::Available()) { Unregister(); return false; }
	if (context->QueryService(&g_input) == D2RL::ServiceQueryResult::Success
		&& D2RL::HasInputServiceField(g_input, D2RL::InputServiceRequiredSize)) {
		const auto data = [](Command command) { return reinterpret_cast<void*>(static_cast<uintptr_t>(command)); };
		const D2RL::Input::ActionRegistration actions[]{
			Registration(ServiceKeys::TutorialPrevious, OnKey, data(Command::Previous)),
			Registration(ServiceKeys::TutorialNext, OnKey, data(Command::Next)),
			Registration(ServiceKeys::TutorialFirst, OnKey, data(Command::First))};
		for (const auto& action : actions) {
			D2RL::Input::ActionHandle handle = D2RL::Input::InvalidHandle;
			if (InputActions::Register(g_input, context, &action, &handle) == D2RL::Input::Result::Success) g_actions.push_back(handle);
			else AsyncLog::WarnF(context, "[tutorial] key %s not registered.", action.logicalId);
		}
	}
	const auto records = TutorialRecords::Load(context, TestMode::DataFolder(context->pluginDirectory) / "tutorial.txt");
	AsyncLog::InfoF(context, "[tutorial] registered, %zu character record(s)", records);
	return true;
}

void Tick(const D2RL::PluginContext* context, bool uiOwnsSpeech) {
	// The chords and keys are taken every tick, in a menu too, so none is answered late.
	const auto side = InputDirection::TakeBackWithRightStickSide();
	const bool first = InputDirection::TakeBackWithDpadUp();
	auto command = g_command.exchange(Command::None);
	if (command == Command::On || command == Command::Off) { Toggle(command == Command::On); command = Command::None; }
	if (side == InputDirection::StickPush::Left) command = Command::Previous;
	else if (side == InputDirection::StickPush::Right) command = Command::Next;
	else if (first) command = Command::First;
	const auto posted = Tutorial::TakePosted();

	const Lifecycle state = GameSession::Now();
	// Each game decides again, and the history belongs to the game it was said in.
	if (!state.ready || state.session != g_session) {
		Stop();
		DecideAgain();
		ClearHistory();
		ForgetCharacter();
		ForgetQuestLog();
		g_session = state.session;
		if (!state.ready) { TutorialRecords::DropDeleted(GetTickCount64()); return; }
	}
	const uint64_t now = GetTickCount64();
	// Read in a dialogue too: talking to Akara is a step.
	if (g_enabled && now - g_lastPoll >= PollMs) {
		g_lastPoll = now;
		if (const auto step = Decide(context, state)) Begin(*step, ArrivalMs);
		if (g_active) {
			g_states = States(context, state) | g_did;
			Poll poll{.context = context, .state = state, .step = g_guide.Current(), .states = g_states};
			WatchWorld(poll);
			WatchLevelUp(poll);
			WatchKit(poll);
			WatchCalm(poll, now);
		}
	}
	const auto answer = Question(context, now);
	if (answer == TutorialOffer::Reply::Yes) Begin(Step::Vitals, AnsweredMs);
	if (answer == TutorialOffer::Reply::Never) g_enabled = false;
	if (g_active) {
		g_guide.Notice(posted);
		g_did |= posted & (Bit(Signal::SkillAssigned) | Bit(Signal::SkillCast));
	}
	// While a lesson's sounds play, the world's keep quiet so they are heard alone, and previous and
	// next steer them; otherwise those browse the messages.
	const bool auditioning = g_active && Auditioning();
	const bool asking = Asking();
	Tutorial::SetQuietWorld(asking || (g_active && (g_worldQuiet || auditioning)));
	Tutorial::SetBusy(asking || (g_active && (Queued() || !Spoken(now))));
	// The in-play gate walks the panel tree: only when there is something to do.
	if (command == Command::None && !g_active) return;
	const bool inPlay = PlayScreen::InPlay();
	if (command != Command::None && inPlay) {
		if (auditioning && command != Command::First) Steer(command, now);
		else if (command == Command::Next) Next(now);
		else Browse(command);
	}
	PlayBrowsed(now, inPlay);
	if (!g_active) return;
	PlayMessages(context, now, inPlay, uiOwnsSpeech);
	if (Queued() || !inPlay) return;
	if (g_guide.Finished()) { Stop(); AsyncLog::InfoF(context, "[tutorial] finished for %s", Who().name.c_str()); return; }
	if (g_guide.Done(g_states)) Advance(true);
	else if (LevelUpWaits() && Calm(now)) TellLevelUp(context);
	else if (KitWaits() && Calm(now)) TellKit(context);
	else if (GoldWaits() && Calm(now)) TellGold(context);
}

bool Enabled() { return g_enabled; }
void SetEnabled(bool on) {
	g_enabled = on;
	g_command = on ? Command::On : Command::Off;
}

void Unregister() {
	if (g_input && g_context) for (auto handle : g_actions) (void)InputActions::Unregister(g_input, g_context, handle);
	g_actions.clear();
	Stop();
	TutorialOffer::Remove();
	ClearHistory();
	TutorialRecords::Clear();
	g_context = nullptr; g_input = nullptr;
	g_command = Command::None;
	g_enabled = true;
	g_session = g_lastPoll = 0;
	DecideAgain();
	ForgetCharacter();
	g_states = 0;
	ForgetQuestLog();
}
}
