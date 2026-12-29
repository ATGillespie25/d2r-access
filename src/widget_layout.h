#pragma once

#include <cstddef>
#include <cstdint>

// The game functions that show where its widgets keep what is read of them, each hashed whole
// with LayoutCheck::Hash over game 3.4.95041 under loader 1.4.1-beta. The offsets are named where
// they are used (native_widgets.cpp, native_ui.cpp, native_tooltips.cpp); docs/native-ui.md says
// what each function proves. A table that fails turns off the reads that rest on it and no others.
namespace D2RAccess::WidgetLayout {
struct Evidence { uintptr_t rva; size_t size; uint64_t hash; };

// Name, children, parent, visible, enabled, class: without these there is no tree to read.
inline constexpr Evidence TreeChecks[] = {
	{0x855C90, 380, 0x9469FB6F7DCCEE55ULL},  // FindChildWidget: children +0x58, count +0x60, name +0x8
	{0x8562F0, 391, 0x4A97D683B6D10EA6ULL},  // position on the screen: parent +0x30
	{0x886840, 194, 0x96CA6A0348A0ED94ULL},  // a selector's visibility: +0x51
	{0x886420, 457, 0x96C4CAF0D8E1D185ULL},  // a list's next row: skips one whose +0x50 is zero
	{0x851030, 1185, 0xF206BDD8CC14A968ULL}, // type descriptor: name +0x8, base +0x10
	{0x89F760, 434, 0xEB4FF3DD5CFEAA84ULL},  // FindPanel: panels +0x88 and +0xA0, type getter vtable +0x58
};
inline constexpr Evidence TextChecks[] = {
	{0x86DD50, 41, 0x1CC854CFA46D0CCCULL}, // TextBoxWidget::SetText: +0x88
};
inline constexpr Evidence CaptionChecks[] = {
	{0x86EFB0, 239, 0xDB226E937BECBEA8ULL}, // a button enabled again: its text box +0x818
};
inline constexpr Evidence LegendChecks[] = {
	{0x875CB0, 1064, 0x233CB73D159E434EULL}, // FocusableWidget's registered fields: legend +0x310
};
inline constexpr Evidence LinkChecks[] = {
	{0x87DC10, 35, 0x884872D8F796038CULL}, // TextBoxWithLinksWidget's update: its text box +0x570
	{0x87EFE0, 50, 0xCFE23DF148D76B2AULL}, // and its drawing
};
inline constexpr Evidence FocusChecks[] = {
	{0x846020, 54, 0x9B99C09B29E2ADC8ULL},  // the focus manager: PanelManager +0xD0
	{0x876160, 30, 0x5BCF373D67BF65B9ULL},  // whether a widget has the focus: +0x190
	{0x867400, 726, 0x3A9F3A281C643342ULL}, // the focused panel +0x188, its widget +0x190
};
inline constexpr Evidence RectChecks[] = {
	{0x8562A0, 73, 0xC2FC2B0A8A7E24A5ULL}, // a widget's own rectangle: +0x70
};
inline constexpr Evidence TabChecks[] = {
	{0x878D30, 625, 0x3F247FF3E5229EA2ULL}, // TabBarWidget's input: the open tab +0x16C4
	{0x878CA0, 42, 0xCD11A09FD1F7754EULL},  // whether a tab is offered: count +0x558, flags +0x1788
};
inline constexpr Evidence GridChecks[] = {
	{0x2A89C0, 280, 0x2F162167498D6A45ULL}, // InventoryItemWidget: the cell in focus +0x544, the item getter's slot +0xC8
	{0x2C5FA0, 76, 0xD953465B96C22E1FULL},  // InventoryGridWidget: columns and rows +0x628
	{0x2C49F0, 197, 0x1D1C2F2ED82653AFULL}, // its item getter takes the cell
};
inline constexpr Evidence SlotChecks[] = {
	{0x2CA060, 67, 0xE076590D4E788F18ULL},  // InventorySlotWidget's item: its place on the body +0x5D8
	{0x2CF990, 348, 0x04DF988503272F4AULL}, // AdvancedStashSlotWidget's update: the count's text box +0x618
	{0x227440, 66, 0xA21A911FB44397D1ULL},  // BeltWidget's item: the cell's x is the belt slot
};
inline constexpr Evidence RowChecks[] = {
	{0x885AC0, 639, 0xC12041EFDC38CE99ULL}, // ListWidget keeps its rows' container at +0xD8
};
inline constexpr Evidence NoticeChecks[] = {
	{0x84CC70, 164, 0xECB2562763C13BEAULL}, // how many entries a chat list has: its source +0x300
	{0x84D0B0, 471, 0x095CC35D94BF8B76ULL}, // the entry at an index: 0x2E8 bytes each, of 19
	{0x850060, 137, 0x921879C330B0858CULL}, // the count of such a ring
};
inline constexpr Evidence TooltipChecks[] = {
	{0x880550, 1943, 0x64FC53297EAA8E12ULL}, // TooltipsPanel's drawing: records +0x168, 0x2E8 bytes each
	{0x8DA7E0, 747, 0xC8CD3B452904E263ULL},  // the drawing of one, which is hooked: body +0, footer +0x28
};
}
