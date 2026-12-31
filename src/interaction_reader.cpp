#include "interaction_reader.h"

#include "advanced_stats_reader.h"
#include "async_log.h"
#include "auto_detail.h"
#include "belt_reader.h"
#include "character_stats.h"
#include "character_stats_reader.h"
#include "control_hints.h"
#include "cube_state.h"
#include "cursor_voice.h"
#include "focus_tracker.h"
#include "game_text_reader.h"
#include "gold_moved.h"
#include "hire_stats.h"
#include "input_direction.h"
#include "inventory_arrival_service.h"
#include "inventory_census.h"
#include "inventory_cursor.h"
#include "inventory_place.h"
#include "item_hand_reader.h"
#include "item_tooltip_reader.h"
#include "item_words.h"
#include "keyboard_service.h"
#include "menu_parts.h"
#include "mercenary_reader.h"
#include "native_controller_help.h"
#include "native_ground_items.h"
#include "native_progression.h"
#include "native_tooltips.h"
#include "native_ui.h"
#include "native_widgets.h"
#include "news.h"
#include "on_demand_reader.h"
#include "panel_state.h"
#include "place_here.h"
#include "party_reader.h"
#include "phrase.h"
#include "progression_text.h"
#include "play_screen.h"
#include "screen_reader.h"
#include "skill_branch_reader.h"
#include "speech_strings.h"
#include "tab_reader.h"
#include "tooltip_delay.h"
#include "tooltip_match.h"
#include "tooltip_text.h"
#include "ui_text.h"
#include "waypoint_reader.h"
#include "world_label_reader.h"

#include <atomic>
#include <string>
#include <string_view>
#include <utility>

// Reads the focus: puts together what its parts find of the thing highlighted, and says what is
// new of it, in order. The parts own their own state: the place (inventory_place), the tooltip
// (tooltip_match, item_tooltip_reader), the hand (item_hand_reader), the skill tree's branch
// (skill_branch_reader), the world's labels (world_label_reader), and what waits to be asked for
// (on_demand_reader).
namespace D2RAccess::InteractionReader {
namespace {
using InventoryPlace::IsInventory;
using ItemWords::ItemCellsPhrase;
using OnDemandReader::OfferAside;
using OnDemandReader::OfferLines;
using Phrase::Append;

UiText::Reader g_reader;
bool g_inventory = false;
// A confirmation over a shop or the stash (buying with A): back on the cell it came
// from, nothing is new, so the panel and its tab are not said again (a tester, 2026-10-17).
uintptr_t g_modalReturnPanel = 0;
std::string g_modalReturnKey, g_lastInventoryKey;
struct StatValue { uintptr_t widget = 0; std::string value, points; };
StatValue g_stat;
std::string g_help, g_spokenHelp, g_helpContext;
// The focus the last real readout described, so a hint can tell "nothing new
// to say here" from "nothing said about here yet".
std::string g_describedFocus;
PlaceSpeech::Place g_describedPlace; // where the words Repeat says were read
PlaceSpeech::Place g_takenFrom;      // where the item in hand was taken from, while the focus has not left it
std::string g_skillHeadline, g_skillMismatch;
// The panel the last readout was about, to tell a tab change that moved focus
// to another panel from one that left it where it was.
uintptr_t g_readPanel = 0;
// The tab bar highlight last logged, so [tabs] bar is written once per move.
std::string g_tabBarLogged;
std::atomic<bool> g_itemCells{true};      // see ItemCells
// The belt slot last logged, so [belt] is written once per move, not per poll.
int g_beltSlot = -2;
}

// A tab changed. The menu switcher's is the panel the window announcer has just named. MEASURED 2026-09-21: "Character"
// was said twice, the second time with interrupt, which cut off what was queued behind the first.
PlaceSpeech::Line TabNews(const D2RL::PluginContext* context, std::string_view tab) {
	if (tab.empty()) return {};
	auto news = PlaceSpeech::Shared().TabNews(tab);
	PlaceSpeech::Shared().Under(std::string(tab));
	if (!news.interrupt) AsyncLog::InfoF(context, "[tabs] %s is named already, still to say \"%s\"", std::string(tab).c_str(), news.text.c_str());
	return news;
}

std::string ItemName(uint32_t id, uint32_t classId, uint32_t quality) { return ItemHandReader::ItemName(id, classId, quality); }
void OfferDetail(std::string_view owner, std::string detail) { OnDemandReader::OfferDetail(owner, std::move(detail)); }

bool HandlesFocus(NativeUi::Focus focus) {
	const auto type = NativeUi::Classify(focus.widget);
	const auto kind = type.kind;
	return IsInventory(kind) || kind == UiText::Kind::Button || kind == UiText::Kind::StatButton
		|| kind == UiText::Kind::TabButton || kind == UiText::Kind::Tabs || CharacterStats::HandlesFocus(focus, type)
		|| type.name == "HirelingSkillIconWidget";
}

void TickFrontEnd(const D2RL::PluginContext* context) {
	if (InputDirection::TakeRightStickPushIf(InputDirection::StickPush::Up, "detail")) {
		FocusTracker::CancelSelectHint(); // a tester, 2026-10-20: it still came after the controls
		OnDemandReader::SpeakDetail(context);
	} else (void)OnDemandReader::ReadHints(context);
}

bool Tick(const D2RL::PluginContext* context, uint64_t now, NativeUi::Focus focus, bool conversation, std::string_view tabChange) {
	SkillBranchReader::Tick(context, now);
	InventoryPlace::TickStash(context, now, focus);
	WaypointReader::LogWaypointRow(context, focus);
	// The Advanced Stats list has nothing the controller can focus, and a menu
	// reader may or may not own its scroll bar, so its stick reader runs either
	// way -- and before the character panel's, whose panel stays open behind it.
	if (AdvancedStatsReader::Tick(context, focus)) return !conversation;
	if (PartyReader::Tick(context, focus)) return !conversation;
	// The hire list's stats exist only in the game's tooltip, and a menu
	// suspends this reader and its capture; HireStats keeps capture on there
	// and takes the right stick. Its skill icons and gold lines are the
	// keyboard cursor's places whether or not the menu reader has anything to
	// say of the panel, so it is asked either way: left to the readers below, an
	// icon was read as the first row's skill of that number, or by its layout name.
	const bool hire = HireStats::Tick(context, now, focus);
	if (conversation) {
		if (!hire) Reset();
		// A vendor's LT/RT before the cursor reaches a grid: the trade menu behind still reads (a tester, 2026-10-18).
		if (const auto news = TabNews(context, tabChange); !news.text.empty()) ScreenReader::Speak(news.text, news.interrupt);
		return false;
	}
	if (hire) return true;
	// Focus that has been anywhere else since, even back in the same panel
	// after another tab, counts as moved when the next tab change comes.
	if (focus.panel != g_readPanel) g_readPanel = 0;
	SkillBranchReader::Follow(focus);
	// The character panel's own stick reader goes first: it claims all four
	// directions, and ReadDetail below would otherwise take up from it. Nothing
	// is lost by that order -- the character panel holds neither items nor
	// skills, so there is never a detail for up to read there.
	if (CharacterStatsReader::Tick(context, focus)) { CursorVoice::Waits(); return true; }
	if (OnDemandReader::Tick(context, focus, now)) return true;
	const uintptr_t tooltips = NativeWidgets::FindPanel("TooltipsPanel");
	NativeTooltips::Track(tooltips);
	TooltipDelay::Apply(context, tooltips);
	const auto type = NativeUi::Classify(focus.widget);
	const bool inventory = IsInventory(type.kind);
	// Diagnosis only, and it reads every cell: off unless items are logged.
	if (type.kind == UiText::Kind::InventoryGrid && ItemTooltipReader::ItemLogging()) InventoryCensus::Log(context, focus, now);
	const auto selection = NativeUi::FocusSelection(focus.widget);
	const auto equipmentPresence = type.kind == UiText::Kind::InventorySlot
		? NativeUi::EquipmentItemPresence(focus.widget) : NativeUi::ItemPresence::Unknown;
	const bool tabBar = type.kind == UiText::Kind::Tabs;
	const bool button = type.kind == UiText::Kind::Button || type.kind == UiText::Kind::StatButton || type.kind == UiText::Kind::TabButton
		|| tabBar;
	// The character panel's non-button rows: a label the controller stops on
	// through its focusable Tooltip child, with its value in a sibling widget.
	const bool stats = !inventory && !button && CharacterStats::HandlesFocus(focus, type);
	const auto progression = button ? NativeProgression::Read(focus, type) : NativeProgression::Details{};
	if (type.kind != UiText::Kind::StatButton) g_stat = {};
	UiText::Readout readout = inventory ? InventoryPlace::Inventory(context, focus, type)
		: stats ? CharacterStats::Read(focus, type)
		: type.name == "HirelingSkillIconWidget" ? MercenaryReader::MercenarySkill(focus) : UiText::Readout{};
	// A belt slot's item is named by the game's tooltip like any other, drawn
	// at once now the controller layout's delay is gone (TooltipDelay; the
	// user, 2026-09-22, on naming it early from the slot: "the belt fix is now
	// unnecessary"). An empty slot has no tooltip at all, so it says so itself.
	// Every cell is also told by its D-pad button, its row and its column's count (docs/belt.md).
	uintptr_t beltItem = 0;
	const auto belt = type.name == "BeltWidget" ? BeltReader::Read(context, focus.widget) : BeltReader::Readout{};
	if (type.name == "BeltWidget") {
		if (belt.item.slot != g_beltSlot) {
			g_beltSlot = belt.item.slot;
			AsyncLog::InfoF(context, "[belt] slot=%d known=%d item=%p", belt.item.slot, belt.item.known ? 1 : 0,
				reinterpret_cast<void*>(belt.item.item));
		}
		// An empty bottom cell shows, see-through, the inventory potion its
		// D-pad button would drink: name it instead of "Empty".
		if (belt.item.known && !belt.item.item)
			readout.option = belt.automatic ? NativeGroundItems::ItemBaseName(belt.automatic) : std::string(Strings::Current().slotEmpty);
		if (belt.item.known) beltItem = belt.item.item;
	} else g_beltSlot = -2;
	// Moving to another cell drops the previous item's detail even before its
	// own tooltip renders, so a push up can never answer about the last item.
	if (inventory) OfferDetail(readout.focusKey, {});
	else if (progression.skill) OfferDetail(std::to_string(focus.widget), {});
	// A stat's explanation ("Increases attack damage...") is its detail: right
	// stick up, or read with it under autodetail.
	else if (type.kind == UiText::Kind::StatButton) OfferDetail(std::to_string(focus.widget), progression.description);
	bool goldAmount = false; // the gold row is saying the amount in place of its label
	if (button) {
		const auto snapshot = NativeUi::Snapshot(focus.widget, focus.widget, focus.panel);
		readout = UiText::Describe(snapshot);
		readout.context = NativeWidgets::ReadName(focus.panel);
		readout.focusKey = std::to_string(focus.widget);
		if (!progression.readout.Empty() || progression.skill) {
			readout = progression.readout;
			// The rows' own lead, so going between a row and its "+" does not say it again.
			if (type.kind == UiText::Kind::StatButton) readout.body = CharacterStats::Identity(focus.panel);
			if (type.kind == UiText::Kind::StatButton && AutoDetail::Enabled()) Append(readout.option, progression.description);
			if (!progression.skill && !snapshot.nodes.empty() && !snapshot.nodes.front().enabled)
				Append(readout.option, Strings::Current().unavailable);
		}
		// An icon button draws no words: the catalog names it from the game's strings (the loot
		// filter's "More Options", "Import Profile"; a tester, 2026-11-02). Its tooltip still follows.
		if (readout.option.empty() && !progression.skill) readout.option = FocusTracker::CatalogLabel(focus);
		// The tab bar across the top of the menus: moving along it highlights a
		// tab without opening it, so the highlighted label is read, not the open
		// tab the bar's own text gives (the user, 2026-09-21: the list of tabs at
		// the top "is still not reading"). INFERRED, not measured: the highlight
		// is the hover index, which a live read found at 2 while the open tab was
		// 3 (docs/history/navigation-latency.md). The log line settles it.
		if (tabBar) {
			readout.option = TabReader::Caption(focus.panel, static_cast<int32_t>(selection), UiText::Clean(NativeUi::FocusedTabText(focus.widget)));
			readout.focusKey = std::to_string(focus.widget) + ":" + std::to_string(selection);
			if (readout.focusKey != g_tabBarLogged) {
				g_tabBarLogged = readout.focusKey;
				AsyncLog::InfoF(context, "[tabs] bar highlight x=%d -> \"%s\" (open: \"%s\")", static_cast<int32_t>(selection),
					readout.option.c_str(), UiText::Clean(NativeUi::SelectedTabText(focus.widget)).c_str());
			}
		} else g_tabBarLogged.clear();
		goldAmount = InventoryPlace::GoldAmount(context, focus, readout);
	}
	// The item under the cursor, for its size and, while an item is held, its name.
	const uintptr_t focusItem = type.kind == UiText::Kind::InventoryGrid ? NativeUi::GridItem(focus.widget)
		: type.kind == UiText::Kind::InventorySlot ? NativeUi::EquipmentItem(focus.widget) : beltItem;
	const auto itemLabel = inventory ? NativeGroundItems::ItemUnitLabel(focusItem) : NativeGroundItems::UnitLabel{};
	const auto size = inventory ? ItemWords::SizePhrase(focusItem) : std::string{};
	if (inventory) OfferAside(focus.widget, size);
	else if (progression.skill) OfferAside(focus.widget, progression.points);
	else OfferAside(0, {});
	const auto tooltip = NativeTooltips::Latest(now);
	bool renderedDescription = false;
	std::string skillAddition, comparisonNow, compareHint;
	std::string listedDetail; // a skill's detail under autodetail, where the cursor's own words are the line
	const std::string tableHeadline = progression.skill && !progression.name.empty()
		? ProgressionText::SkillReadout(progression.name, AutoDetail::Enabled() ? progression.points : std::string{}, progression.help).headline
		: std::string{};
	// Moving on drops the lines of what the cursor was on, as it drops its detail.
	const auto linesOwner = OnDemandReader::LinesOwner(focus.widget, selection);
	OfferLines(linesOwner, {});
	// Discard the previous focus/cell's last rendered description while the new
	// one is being built. Empty cells still expose the actual grid coordinates.
	const bool vacant = equipmentPresence == NativeUi::ItemPresence::Empty || (belt.item.known && !belt.item.item)
		|| (type.kind == UiText::Kind::InventoryGrid && NativeUi::GridItemPresence(focus.widget) == NativeUi::ItemPresence::Empty);
	if (tooltip.panel == focus.panel && tooltip.widget == focus.widget
		&& (!inventory || tooltip.selection == selection)
		&& !vacant // a tooltip there is another thing's
		&& (!inventory || TooltipMatch::NamesItem(context, tooltip.body, focusItem, focus.widget, selection, now))
		&& (!progression.skill || TooltipMatch::NamesSkill(context, tooltip.body, focus.widget))) {
		std::string description;
		if (progression.skill) {
			description = ProgressionText::SkillDescription(tooltip.body, progression.prerequisites, progression.leadsTo);
			auto lines = ProgressionText::SkillLines(tooltip.body, progression.prerequisites, progression.leadsTo);
			OfferLines(linesOwner, lines);
			OnDemandReader::OfferSkillLines(focus.widget, std::move(lines));
			Append(description, TooltipText::Joined(ItemWords::FooterLines(tooltip.footer)));
		} else if (inventory) {
			auto said = ItemTooltipReader::Describe(context, tooltip, focus.widget, itemLabel, size, linesOwner, readout.focusKey);
			description = std::move(said.description);
			comparisonNow = std::move(said.comparisonNow);
			compareHint = std::move(said.compareHint);
		} else {
			description = UiText::Clean(tooltip.body);
			Append(description, TooltipText::Joined(ItemWords::FooterLines(tooltip.footer)));
		}
		renderedDescription = !description.empty();
		if (type.kind == UiText::Kind::InventoryGrid && renderedDescription) {
			readout.option = description;
			// The cube says how it opens with its name (a tester, 2026-10-19).
			if (const auto hint = CubeState::OpenHint(focusItem); !hint.empty() && readout.option.find(hint) == std::string::npos)
				Append(readout.option, hint);
			// Its cell after its words, said together: on their own first, they were said again with
			// the description 350 ms later, cutting it (docs/native-tooltips.md).
			readout.coordinates = g_itemCells && !MenuParts::Holds() ? ItemCellsPhrase(focus.widget, focusItem) : std::string{};
		}
		else if (progression.skill) {
			// The choices left are right stick right's, and join the readout only
			// with autodetail (the user, 2026-09-21: heard on every highlight).
			auto split = ProgressionText::SkillReadout(description,
				AutoDetail::Enabled() ? progression.points : std::string{}, progression.help);
			if (!tableHeadline.empty() && split.headline == tableHeadline) {
				if (AutoDetail::Enabled()) skillAddition = split.detail;
			} else if (!tableHeadline.empty() && g_skillMismatch != progression.name + "|" + split.headline) {
				g_skillMismatch = progression.name + "|" + split.headline;
				AsyncLog::InfoF(context, "[skill-tree] table name %s differs from tooltip %s", progression.name.c_str(), split.headline.c_str());
			}
			readout.option = std::move(split.headline);
			if (AutoDetail::Enabled()) Append(readout.option, split.detail);
			if (AutoDetail::Enabled() && MenuParts::Holds()) listedDetail = split.detail;
			OfferDetail(std::to_string(focus.widget), std::move(split.detail));
		}
		// Not onto the gold amount: that row's tooltip is "Drop Gold", the A hint
		// again, and it renders ~400 ms after the row was read, so joining it
		// re-read the whole row (MEASURED 2026-09-21: "34 gold. Drop Gold").
		else if ((inventory || button) && !goldAmount && (type.kind != UiText::Kind::StatButton || progression.readout.Empty())) {
			Append(readout.option, description);
		}
		// In a menu what the pointer rests on is no news: the cursor names its own place. A skill tree with nothing
		// in focus after a change of tab was read here from the last line of its tooltip up (2026-12-27).
		else if (!focus.panel && !KeyboardService::SkillListOpen() && PlayScreen::InPlay()) { readout.context = "World target"; readout.body = GameTextReader::NameSpeaker(description); }
	}
	if (progression.skill && !renderedDescription && !tableHeadline.empty()) readout.option = tableHeadline;
	if (!progression.skill) OnDemandReader::OfferSkillLines(0, {});
	// An item there keeps its own lines; anywhere else on the panel, the mercenary's.
	if (MercenaryReader::MercenaryPanel(focus.panel) && !renderedDescription) OfferLines(linesOwner, MercenaryReader::MercenaryLines(focus.panel));
	// While an item is held the game draws no tooltip for what the cursor is
	// over -- MEASURED 2026-09-21, none in five seconds of moving a held item
	// across others -- so an occupied cell said nothing and a slot only
	// "Occupied". The item there, the one a press would swap into the hand, is
	// named from the grid or the slot. Whether an item is held is asked of the
	// game each time, never remembered.
	std::string heldOver;
	if (!renderedDescription && focusItem
		&& (type.kind == UiText::Kind::InventoryGrid || equipmentPresence == NativeUi::ItemPresence::Occupied || beltItem)
		&& InventoryCursor::HoldingItem(context).value_or(false)) {
		heldOver = ItemHandReader::RecallName(itemLabel);
		if (heldOver.empty()) heldOver = NativeGroundItems::ItemBaseName(focusItem);
		if (ItemHandReader::HoldsFiller() && itemLabel.id) Append(heldOver, ItemHandReader::SocketsUnder(context, itemLabel.id, focusItem));
		if (heldOver.empty()) heldOver = Strings::Current().slotOccupied;
		if (AutoDetail::Enabled()) Append(heldOver, size);
	}
	if ((type.kind == UiText::Kind::InventoryGrid || beltItem) && !heldOver.empty()) {
		readout.option = heldOver;
		readout.coordinates = type.kind == UiText::Kind::InventoryGrid && g_itemCells && !MenuParts::Holds() ? ItemCellsPhrase(focus.widget, focusItem) : std::string{};
		renderedDescription = true;
	}
	// An empty gem, rune or material slot draws no tooltip: its item, with a zero count.
	if (type.kind == UiText::Kind::InventoryItem && !renderedDescription && readout.option.empty()) {
		readout.option = InventoryPlace::EmptyStashSlot(context, focus.widget);
		renderedDescription = !readout.option.empty();
	}
	if (type.kind == UiText::Kind::InventorySlot && !renderedDescription) {
		if (equipmentPresence == NativeUi::ItemPresence::Empty) Append(readout.option, Strings::Current().slotEmpty);
		// An occupied slot is read with its item or not at all. "Occupied" first
		// meant hearing the slot twice, the second time with the item (the user,
		// 2026-09-21), so it waits for the game's tooltip -- or, while an item is
		// held and there is none, is named from the slot.
		else if (equipmentPresence == NativeUi::ItemPresence::Occupied) Append(readout.option, heldOver);
		// Neither a known slot nor readable contents: say what the focus is on
		// rather than let the move pass in silence.
		else if (readout.option.empty()) Append(readout.option, Strings::Current().equipment);
	}
	// The controls the focus offers. Never part of a readout: held for right
	// stick down, and spoken unasked only last and only with autodetail and
	// control tooltips on -- MEASURED 2026-09-21, a change of hints spoken on
	// its own interrupted the gold amount it followed.
	auto help = !(inventory || button || stats) ? std::string{}
		: progression.skill ? progression.controls : NativeControllerHelp::ForFocus(focus);
	if (type.kind == UiText::Kind::InventoryGrid) help = CubeState::WithOpenHint(context, help, focusItem);
	if (inventory || button || stats) ControlHints::Offer(help);
	const auto helpContext = readout.context + ":" + readout.body;
	// Button hints belong after the thing they act on. An occupied cell or slot
	// is still waiting for the game's own tooltip (~350 ms), so the hints wait
	// with it instead of arriving first. A grid cell that could not be read
	// waits too: its position alone says "empty", and only a cell known to be
	// empty may say that (the user, 2026-09-21).
	const bool occupied = type.kind == UiText::Kind::InventorySlot
		? equipmentPresence == NativeUi::ItemPresence::Occupied
		: type.kind == UiText::Kind::InventoryGrid
			? NativeUi::GridItemPresence(focus.widget) != NativeUi::ItemPresence::Empty
			: beltItem != 0;
	const bool awaitingDescription = inventory && !renderedDescription && occupied;
	std::string cursorNotice;
	if (inventory) {
		const bool held = ItemHandReader::Holding();
		cursorNotice = ItemHandReader::CursorNotice(context, now, inventory, focus, type, itemLabel.id, focusItem, heldOver.empty() ? readout.option : heldOver);
		if (!cursorNotice.empty()) {
			AsyncLog::InfoF(context, "[item] hand -> \"%s\"", cursorNotice.c_str());
			if (!held && ItemHandReader::Holding()) g_takenFrom = PlaceSpeech::PlaceOf(focus);
			// The player knows what they laid down: neither the readout, its tooltip a moment later, nor the cursor names it again.
			if (!ItemHandReader::Holding()) {
				// The reader may have nothing from the empty cell under the held item, and would take this for a new focus.
				g_reader.Told(readout);
				PlaceSpeech::Shared().SpokenFor(PlaceSpeech::PlaceOf(focus));
				PlaceSpeech::Shared().NowHolds(PlaceSpeech::PlaceOf(focus), {});
			}
		}
		ItemHandReader::PadPress(focus, type, equipmentPresence);
	}
	// A belt cell's button and row lead what it holds; its column's count follows.
	if (!belt.location.empty()) readout.option = BeltReader::Line(belt, readout.option);
	const bool helpChanged = help != g_spokenHelp || helpContext != g_helpContext;
	g_help = help;
	const bool monsterLabel = WorldLabelReader::Read(context, focus, readout, renderedDescription, g_reader);
	if (inventory != g_inventory) {
		// Leaving the inventory for play silences what it was saying; leaving it
		// for another tab does not, because that tab's title is already being
		// spoken by the time focus reaches it. INFERRED from the 13:03:28 log of
		// 2026-09-21: "Character" began at .350 and the character's name was
		// queued at .397, in the same poll as the first focus off the inventory,
		// and the user heard both cut to silence. The title interrupts an item
		// readout on its own.
		const bool toModal = g_inventory && focus.panel && InventoryPlace::PopupOverInventory(focus.panel);
		if (toModal) {
			g_modalReturnPanel = InventoryPlace::Panel();
			g_modalReturnKey = g_lastInventoryKey;
		} else if (g_inventory && PlayScreen::InPlay()) ScreenReader::Stop();
		g_reader.Reset();
	}
	g_inventory = inventory;
	if (!inventory) InventoryPlace::Leave();
	// The tab the cursor clicked is opening: where it was is not where it will be.
	if (MenuParts::Turning() && tabChange.empty()) {
		CursorVoice::Waits();
		if (!cursorNotice.empty()) ScreenReader::Speak(cursorNotice, false);
		return true;
	}
	if (!tabChange.empty()) {
		// A tab switch announces its name, and the new panel's first highlight
		// follows it, queued (the user, 2026-09-21: "tab header spoken in full,
		// then the initially highlighted choice"). Focus that stayed where it
		// was -- a stash tab changed with LT/RT while the cursor is in the
		// player's inventory -- is taken as the baseline and not read again.
		if (readout.Empty() || focus.panel != g_readPanel) g_reader.Reset();
		else (void)g_reader.Update(readout, now, 0);
		auto news = TabNews(context, tabChange);
		Append(news.text, cursorNotice);
		if (!news.text.empty()) ScreenReader::Speak(news.text, news.interrupt);
		return true;
	}
	// An occupied grid cell or equipment slot waits for the game's tooltip to
	// name its item, without speaking its position or its slot alone first;
	// other cells keep their quick coordinate feedback.
	if (occupied && !renderedDescription && heldOver.empty()) {
		CursorVoice::Waits();
		if (!cursorNotice.empty()) ScreenReader::Speak(cursorNotice, false);
		return true;
	} // the hints stay pending until the description arrives
	if (progression.skill && !renderedDescription && tableHeadline.empty()) { CursorVoice::Waits(); return true; }
	if (readout.Empty() && help.empty()) { g_reader.Reset(); if (!cursorNotice.empty()) ScreenReader::Speak(cursorNotice, false); return inventory || button || stats; }
	if (inventory) {
		const bool returned = g_modalReturnPanel == focus.panel && g_modalReturnKey == readout.focusKey;
		g_modalReturnPanel = 0;
		g_lastInventoryKey = readout.focusKey;
		if (returned) {
			(void)g_reader.Update(readout, now, 0);
			D2RAccess::AsyncLog::Info(context, "[interaction] back from a confirmation on the same cell, not repeated");
			return true;
		}
	}
	// A key on an item is answered first, and what the cursor is on after it is read behind that.
	if ((inventory && InventoryArrivalService::Owes()) || GoldMoved::Owes()) {
		CursorVoice::Hold();
		if (!cursorNotice.empty()) ScreenReader::Speak(cursorNotice, false);
		return true;
	}
	// A rendered, focus-matching item description is already complete, and a place known to be empty has none to come.
	// What else has none is given the look in which its tooltip can be there.
	// A monster name the gate admits is new by construction; waiting for it to
	// settle loses it to the auto-target's next hop (live log, 2026-10-02).
	auto announcement = progression.skill && !renderedDescription ? g_reader.Update(readout, now)
		: button || monsterLabel ? g_reader.Update(readout, now, 0)
		: inventory ? g_reader.Update(readout, now, renderedDescription || vacant || type.kind == UiText::Kind::InventorySlot ? 0 : UiText::Reader::SettleMs)
		: g_reader.Update(readout, now);
	if (g_reader.Settling()) CursorVoice::Waits();
	const auto here = PlaceSpeech::PlaceOf(focus);
	// Empty because the item was taken from it, which "In hand" has said. What fell down a column of the belt is news.
	if (here != g_takenFrom || !ItemHandReader::Holding()) g_takenFrom = {};
	else if (inventory && !occupied && !announcement.text.empty()) {
		ScreenReader::Withhold(announcement.text, "readout", "the item was just taken from there");
		PlaceSpeech::Shared().NowHolds(here, announcement.focus);
		announcement.text.clear();
	}
	if (type.kind == UiText::Kind::StatButton && !progression.readout.Empty()) {
		std::string changed;
		if (g_stat.widget == focus.widget) {
			// The new value alone: right stick right says the points left.
			if (g_stat.value != progression.value) Append(changed, progression.value);
		}
		// A point spent changes the value under a focus that stays put, which the
		// reader need not re-announce: the change is said either way (a tester,
		// 2026-10-12: only moving away and back read the new value).
		if (!changed.empty()) {
			announcement.text = std::move(changed);
			announcement.interrupt = true;
		} else if (!announcement.text.empty()) Append(announcement.text, CharacterStatsReader::PointsFor(focus.widget, now));
		g_stat = {focus.widget, progression.value, progression.points};
	}
	if ((progression.skill || inventory) && announcement.sameFocus && !announcement.text.empty()
		&& PlaceSpeech::Shared().IsSpokenFor(here)) {
		ScreenReader::Withhold(announcement.text, "readout", "already named");
		if (inventory) PlaceSpeech::Shared().NowHolds(here, announcement.focus); // what the key that asks again says
		announcement.text.clear();
	}
	// A control hint follows the thing it acts on and never leads. While the
	// focus has not been described yet the hint waits for the readout that
	// will describe it -- that is how "B: Close Menu" arrived before "Belt.
	// Empty". Once the player has heard where they are, a hint that changes
	// under them is news too (the merchant's action list), so it is offered
	// again -- queued, never interrupting.
	const bool describedNow = !announcement.text.empty();
	const bool describedHere = readout.focusKey.empty() || readout.focusKey == g_describedFocus;
	const bool helpFollows = helpChanged && !awaitingDescription && (describedNow || describedHere);
	bool skillDetailFollows = !skillAddition.empty() && describedNow && g_skillHeadline == readout.focusKey + "|" + tableHeadline;
	if (skillDetailFollows) announcement.text = skillAddition;
	if (describedNow) {
		g_describedFocus = readout.focusKey;
		g_describedPlace = here;
		g_skillHeadline = progression.skill && !renderedDescription ? readout.focusKey + "|" + readout.option : std::string{};
	}
	// The same words go with the focus to another cell of one thing.
	if (!describedNow && !readout.Empty() && readout.focusKey == g_describedFocus) g_describedPlace = here;
	// Only what was actually spoken counts as spoken. An empty hint is
	// recorded either way, so leaving a panel does not leave the last hint
	// looking unchanged when the player comes back to it.
	if (!awaitingDescription && (helpFollows || help.empty())) {
		g_spokenHelp = help;
		g_helpContext = helpContext;
	}
	if (!announcement.text.empty()) {
		SkillBranchReader::NoteTab(focus, progression, announcement.text);
		D2RAccess::AsyncLog::InfoF(context, "[interaction] %s -> \"%s\"", readout.context.c_str(), announcement.text.c_str());
		SkillBranchReader::Lead(context, focus, progression, readout.body, announcement.text);
		const bool gameWord = WorldLabelReader::Said(announcement.text, now);
		const bool behindTitle = PlaceSpeech::Shared().Follows(announcement.text, here);
		g_readPanel = focus.panel;
		// A monster name is incremental combat news, never a context change; so is an
		// inventory cell whose item left under the cursor (Y's stash notice goes first).
		if (monsterLabel) News::Note({.kind = News::Kind::EnemyName, .words = WorldLabelReader::MonsterWords(announcement.text)});
		// A shrine's gift takes the place of a "Used" still to be said, and follows one that is being said.
		else if (gameWord) News::Note(News::Kind::Outcome, announcement.text);
		else if (const auto line = PlaceSpeech::Shared().Name(PlaceSpeech::By::Readout, here, announcement.text,
			!behindTitle && !skillDetailFollows && !(inventory && announcement.sameFocus), announcement.focus); !line.text.empty())
			ScreenReader::Speak(line.text, line.interrupt);
		else if (!listedDetail.empty()) ScreenReader::Speak(listedDetail, false);
	}
	if (!comparisonNow.empty()) {
		D2RAccess::AsyncLog::InfoF(context, "[compare] aloud -> \"%s\"", comparisonNow.c_str());
		ScreenReader::Speak(comparisonNow, announcement.text.empty());
	}
	if (!compareHint.empty()) {
		D2RAccess::AsyncLog::InfoF(context, "[compare] hint -> \"%s\"", compareHint.c_str());
		ScreenReader::Speak(compareHint, false);
	}
	if (helpFollows) ControlHints::SpeakAfter(context, help);
	if (!cursorNotice.empty()) ScreenReader::Speak(cursorNotice, false);
	return inventory || button || stats;
}

void Reset() {
	g_reader.Reset();
	g_inventory = false;
	g_modalReturnPanel = 0;
	g_modalReturnKey.clear();
	g_lastInventoryKey.clear();
	g_stat = {};
	g_help.clear();
	g_spokenHelp.clear();
	g_describedFocus.clear();
	g_describedPlace = {};
	g_takenFrom = {};
	g_skillHeadline.clear();
	g_skillMismatch.clear();
	g_helpContext.clear();
	g_readPanel = 0;
	WorldLabelReader::Reset();
	SkillBranchReader::Reset();
	OnDemandReader::Reset();
	ItemHandReader::Reset();
	ItemTooltipReader::Reset();
	InventoryPlace::Reset();
	CharacterStats::Reset();
	CharacterStatsReader::Reset();
	NativeControllerHelp::Reset();
	NativeTooltips::Reset();
	ControlHints::Offer({});
}

StashCount::GoldTab OpenStashTab(const D2RL::PluginContext* context) { return InventoryPlace::OpenStashTab(context); }
bool HandSpeech() { return ItemHandReader::HandSpeech(); }
void SetHandSpeech(bool enabled) { ItemHandReader::SetHandSpeech(enabled); }
bool CompareAloud() { return ItemTooltipReader::CompareAloud(); }
void SetCompareAloud(bool enabled) { ItemTooltipReader::SetCompareAloud(enabled); }
bool CompareHint() { return ItemTooltipReader::CompareHint(); }
void SetCompareHint(bool enabled) { ItemTooltipReader::SetCompareHint(enabled); }
bool ItemCells() { return g_itemCells; }
void SetItemCells(bool enabled) { g_itemCells = enabled; }
void SetItemLogging(bool enabled) { ItemTooltipReader::SetItemLogging(enabled); }
bool ItemLogging() { return ItemTooltipReader::ItemLogging(); }

void NameAgain() { g_reader.ForgetFocus(); }

bool RepeatIsFor(const PlaceSpeech::Place& place) { return place && place == g_describedPlace && !g_reader.Repeat().empty(); }

std::string Repeat() {
	std::string text = HandSpeech() && g_inventory && ItemHandReader::Holding() ? Strings::Current().itemInHand : "";
	Append(text, g_reader.Repeat());
	if (ControlHints::Automatic()) Append(text, g_help);
	return text;
}
}
