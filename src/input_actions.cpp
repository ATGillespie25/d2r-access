#include "input_actions.h"
#include "async_log.h"
#include "binding_store.h"
#include "news.h"
#include "panel_state.h"
#include "speech_strings.h"

#include <windows.h>
#include <algorithm>
#include <atomic>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

namespace D2RAccess::InputActions {
namespace {
// The Options window's layout, open over every one of its tabs.
constexpr std::string_view OptionsPanel = "SettingsPanel";
// The loader's file of saved plugin keys, beside the plugin's own config (READ in D2RCore.dll's strings).
constexpr std::string_view SavedFile = "input-bindings.toml";
constexpr uint64_t PollMs = 250;

struct Tracked {
	const D2RL::InputService* input;
	D2RL::Input::ActionHandle handle;
	std::string id;
	BindingStore::Keys defaults;
	struct Action* action;
};
// Never freed: the loader may be calling one as it is unregistered.
struct Action {
	std::string id;
	D2RL::Input::ActionCallback callback;
	void* userData;
	std::atomic<bool> down{false};
};

std::mutex g_mutex;
std::deque<Action> g_actions;
std::atomic<PressHook> g_hook{nullptr};
std::vector<Tracked> g_tracked;
bool g_watching = false, g_changed = false, g_hinted = false;
uint64_t g_polled = 0;
std::vector<BindingStore::Keys> g_seen;
std::filesystem::file_time_type g_stamp{};
thread_local bool g_repeats = false; // see Repeats

auto __cdecl OnAction(const D2RL::PluginContext* context, const D2RL::Input::ActionEvent* event, void* userData) noexcept
	-> D2RL::Input::ActionResult {
	using namespace D2RL::Input;
	auto& action = *static_cast<Action*>(userData);
	if (HasActionEventField(event, ActionEventRequiredSize)) {
		const bool pressed = event->kind == ActionEventKind::Pressed, held = action.down.exchange(pressed);
		g_repeats = pressed && held;
		if (const auto hook = g_hook.load(); pressed && hook && hook(action.id, !held)) return ActionResult::Handled;
	}
	return action.callback(context, event, action.userData);
}

BindingStore::Keys KeysOf(D2RL::Input::Binding primary, D2RL::Input::Binding secondary) {
	return {static_cast<uint32_t>(primary.key), static_cast<uint32_t>(primary.modifier),
		static_cast<uint32_t>(secondary.key), static_cast<uint32_t>(secondary.modifier)};
}

std::vector<BindingStore::Keys> KeysOnly(const std::vector<BindingStore::Action>& actions) {
	std::vector<BindingStore::Keys> keys;
	for (const auto& action : actions) keys.push_back(action.current);
	return keys;
}

std::filesystem::path SavedPath(const D2RL::PluginContext* context) {
	return context->pluginConfigPath ? std::filesystem::path(context->pluginConfigPath).replace_filename(SavedFile) : std::filesystem::path{};
}

std::filesystem::file_time_type Stamp(const D2RL::PluginContext* context) {
	std::error_code error;
	const auto stamp = std::filesystem::last_write_time(SavedPath(context), error);
	return error ? std::filesystem::file_time_type{} : stamp;
}

void WarnIfUnsaved(const D2RL::PluginContext* context) {
	if (!context->pluginConfigPath || !context->pluginId) return;
	std::ifstream in(SavedPath(context), std::ios::binary);
	const std::string toml{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
	const auto unsaved = BindingStore::Unsaved(Current(context), BindingStore::Parse(toml, context->pluginId));
	if (unsaved == 0) return;
	AsyncLog::InfoF(context, "[keys] Options closed with %zu key change(s) not applied; the loader keeps them until the game closes", unsaved);
	News::Note(News::Kind::Menu, Strings::Current().bindingsNotSaved);
}
}

std::vector<BindingStore::Action> Current(const D2RL::PluginContext* context) {
	std::lock_guard lock(g_mutex);
	std::vector<BindingStore::Action> actions;
	actions.reserve(g_tracked.size());
	for (const auto& tracked : g_tracked) {
		D2RL::Input::Binding primary{}, secondary{};
		if (!tracked.input->getBinding
			|| tracked.input->getBinding(context, tracked.handle, D2RL::Input::BindingSlot::Primary, &primary) != D2RL::Input::Result::Success
			|| tracked.input->getBinding(context, tracked.handle, D2RL::Input::BindingSlot::Secondary, &secondary) != D2RL::Input::Result::Success)
			continue;
		actions.push_back({tracked.id, tracked.defaults, KeysOf(primary, secondary)});
	}
	return actions;
}

D2RL::Input::Result Register(const D2RL::InputService* input, const D2RL::PluginContext* context,
	const D2RL::Input::ActionRegistration* action, D2RL::Input::ActionHandle* handle) {
	if (!action->logicalId || !action->callback) return input->registerAction(context, action, handle);
	Action* ours = nullptr;
	{
		std::lock_guard lock(g_mutex);
		ours = &g_actions.emplace_back(action->logicalId, action->callback, action->userData);
	}
	auto registration = *action;
	registration.callback = OnAction;
	registration.userData = ours;
	const auto result = input->registerAction(context, &registration, handle);
	if (result == D2RL::Input::Result::Success) {
		std::lock_guard lock(g_mutex);
		g_tracked.push_back({input, *handle, action->logicalId, KeysOf(action->defaultPrimary, action->defaultSecondary), ours});
	}
	return result;
}

void SetPressHook(PressHook hook) { g_hook = hook; }
bool Repeats() { return g_repeats; }

std::optional<bool> Fire(const D2RL::PluginContext* context, std::string_view id, D2RL::Input::Binding key, bool pressed) {
	using namespace D2RL::Input;
	ActionEvent event{.structSize = ActionEventSize, .kind = pressed ? ActionEventKind::Pressed : ActionEventKind::Released, .binding = key};
	Action* action = nullptr;
	{
		std::lock_guard lock(g_mutex);
		const auto tracked = std::ranges::find(g_tracked, id, &Tracked::id);
		if (tracked == g_tracked.end()) return std::nullopt;
		event.action = tracked->handle;
		action = tracked->action;
	}
	return OnAction(context, &event, action) == ActionResult::Handled;
}

D2RL::Input::Result Unregister(const D2RL::InputService* input, const D2RL::PluginContext* context, D2RL::Input::ActionHandle handle) {
	{
		std::lock_guard lock(g_mutex);
		std::erase_if(g_tracked, [&](const Tracked& tracked) { return tracked.handle == handle && tracked.input == input; });
	}
	return input->unregisterAction(context, handle);
}

namespace {
// Letters and digits by themselves, anything else as Windows calls it in the player's language.
std::string NameOf(uint32_t key) {
	if ((key >= 'A' && key <= 'Z') || (key >= '0' && key <= '9')) return std::string(1, static_cast<char>(key));
	const LONG code = static_cast<LONG>(MapVirtualKeyW(key, MAPVK_VK_TO_VSC) << 16);
	wchar_t name[64]{};
	if (!code || GetKeyNameTextW(code, name, static_cast<int>(std::size(name))) <= 0) return {};
	char text[192]{};
	return WideCharToMultiByte(CP_UTF8, 0, name, -1, text, static_cast<int>(sizeof(text)), nullptr, nullptr) > 0 ? text : std::string{};
}
}

std::string SpokenKey(const D2RL::PluginContext* context, std::string_view id) {
	const auto actions = Current(context);
	const auto action = std::ranges::find(actions, id, &BindingStore::Action::id);
	if (action == actions.end()) return {};
	const auto& keys = action->current;
	const bool primary = keys.primaryKey != 0;
	const uint32_t key = primary ? keys.primaryKey : keys.secondaryKey, modifier = primary ? keys.primaryModifier : keys.secondaryModifier;
	if (!key) return {};
	using D2RL::Input::Modifier;
	const uint32_t held = modifier == static_cast<uint32_t>(Modifier::Shift) ? VK_SHIFT : modifier == static_cast<uint32_t>(Modifier::Control) ? VK_CONTROL
		: modifier == static_cast<uint32_t>(Modifier::Alt) ? VK_MENU : 0;
	return held ? NameOf(held) + " " + NameOf(key) : NameOf(key);
}

void Tick(const D2RL::PluginContext* context, uint64_t now) {
	const auto& open = PanelState::OpenPanels();
	if (std::find(open.begin(), open.end(), OptionsPanel) == open.end()) {
		if (g_watching && g_changed) WarnIfUnsaved(context);
		g_watching = false;
		return;
	}
	if (now - g_polled < PollMs) return;
	g_polled = now;
	auto keys = KeysOnly(Current(context));
	if (!g_watching) {
		g_watching = true;
		g_changed = g_hinted = false;
		g_seen = std::move(keys);
		g_stamp = Stamp(context);
		return;
	}
	// Apply wrote the file: a later change needs Apply again.
	if (const auto stamp = Stamp(context); stamp != g_stamp) { g_stamp = stamp; g_hinted = false; }
	if (keys == g_seen) return;
	g_seen = std::move(keys);
	g_changed = true;
	if (g_hinted) return;
	g_hinted = true;
	AsyncLog::InfoF(context, "[keys] a key changed in Options; only Apply saves it");
	News::Note(News::Kind::Menu, Strings::Current().bindingsApplyHint);
}

}
