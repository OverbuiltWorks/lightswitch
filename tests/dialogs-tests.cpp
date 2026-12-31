// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
/* What the settings windows and dialogs decide: which size they take and what wraps or scrolls on a small
 * screen, what Enter presses, which letters go with Alt, and what an update does next. No window is opened. */

#include "Hotkeys.hpp"
#include "KeyNames.hpp"
#include "LightingSetupRules.hpp"
#include "Presets.hpp"
#include "SmartLightsWindow.hpp"
#include "UpdateCore.hpp"
#include "WindowParts.hpp"
#include "WindowScroll.hpp"

#include <cstdio>
#include <set>
#include <string>
#include <vector>

namespace {

int failed = 0;

void Check(bool ok, const char* what)
{
    if (!ok) {
        failed++;
        std::printf("FAIL: dialogs: %s\n", what);
    }
}

/// Screens without their taskbar: 1366x768 at 100 to 200%, and 1920x1080 at 200%
const RECT kScreens[] = { { 0, 0, 1366, 728 }, { 0, 0, 1366, 696 }, { 0, 0, 1920, 1040 }, { -1366, 40, 0, 768 } };

void SizeTests()
{
    using namespace window_parts;
    // Lighting setup's least size at 200% (every row in one line, room for the list): more than such a screen has
    for (const RECT& work : kScreens) {
        const POINT least = LeastSize(work, { 2100, 1080 });
        Check(least.x <= work.right - work.left && least.y <= work.bottom - work.top, "the least size of a window is never more than its screen");
        for (const RECT& frame : { RECT { work.left + 300, work.top + 200, work.left + 1200, work.top + 640 }, RECT { work.left, work.top, work.right, work.bottom } }) {
            const RECT at = Enlarged(work, frame, 900, 700);
            Check(at.left >= work.left && at.top >= work.top && at.right <= work.right && at.bottom <= work.bottom, "a window that grows stays on its screen, downwards too");
        }
    }
    const POINT fits = LeastSize({ 0, 0, 2560, 1392 }, { 900, 540 });
    Check(fits.x == 900 && fits.y == 540, "where there is room the least size is the one asked for");
    RECT r = Enlarged({ 0, 0, 1366, 728 }, { 100, 300, 900, 700 }, 0, 100);
    Check(r.top == 228 && r.bottom == 728 && r.left == 100, "it moves up only as far as it takes");
    r = Enlarged({ 0, 0, 1366, 728 }, { 100, 100, 900, 500 }, 0, -50);
    Check(r.top == 100 && r.bottom == 500, "and doesn't get smaller");
}

void WrapTests()
{
    using window_parts::Item;
    // (the row of buttons under Lighting setup's list)
    const std::vector<Item> row = { { 100, 0 }, { 80, 8 }, { 150, 8 }, { 166, 16 }, { 80, 16 }, { 100, 8 }, { 110, 16 } };
    const int whole = window_parts::RowWidth(row);
    Check(whole == 100 + 88 + 158 + 182 + 96 + 108 + 126, "how wide a row is");
    auto spots = window_parts::Wrap(row, whole);
    Check(spots.back().row == 0 && spots.back().x + row.back().width == whole, "what fits is in one row");
    for (int room = 170; room < whole; room += 7) {
        spots = window_parts::Wrap(row, room);
        bool inside = true, apart = true;
        for (size_t i = 0; i < row.size(); i++) {
            inside &= spots[i].x >= 0 && spots[i].x + row[i].width <= room;
            if (i)
                apart &= spots[i].row == spots[i - 1].row ? spots[i].x == spots[i - 1].x + row[i - 1].width + row[i].before
                                                          : spots[i].row == spots[i - 1].row + 1 && spots[i].x == 0;
        }
        Check(inside && apart, "what doesn't fit goes to the next row, and nothing lies over anything");
    }
    Check(window_parts::Wrap({ { 300, 0 }, { 50, 8 } }, 100)[1].row == 1, "one that is too wide by itself has a row to itself");
}

void ColumnTests()
{
    using window_parts::FitColumns;
    const std::vector<int> most = { 230, 170, 120, 130, 210, 0 };
    auto sum = [](const std::vector<int>& w) {
        int s = 0;
        for (int one : w)
            s += one;
        return s;
    };
    auto w = FitColumns({ 300, 90, 100, 70, 150, 240 }, most, 935, 160, 100);
    Check(w[0] == 230 && w[1] == 90 && sum(w) == 935, "the notes get what the other columns leave");
    w = FitColumns({ 300, 90, 100, 70, 150, 240 }, most, 640, 160, 100);
    Check(sum(w) == 640 && w[5] == 160 && w[0] >= 100 && w[1] == 90 && w[3] == 70, "with little room the widest give way, and the notes are still there");
    w = FitColumns({ 300, 90, 100, 70, 150, 240 }, most, 300, 160, 100);
    Check(w[5] == 160 && w[0] == 100, "with too little none gets too narrow to read");
}

/// The Hotkeys window: its columns fit the screen, side by side or one above the other
void HotkeyTests()
{
    for (const RECT& work : kScreens)
        for (int dpi : { 96, 120, 144, 192 })
            for (int longer : { 100, 170 }) // (percent: a language with longer words)
                for (int scene : { 0, 130, 400 }) {
                    const int label = 150 * longer / 100 * dpi / 96, clear = 70 * longer / 100 * dpi / 96, room = int(work.right - work.left) - 90;
                    const auto c = hotkeys::FitColumns(label, scene * dpi / 96, clear, room, dpi);
                    Check(c.Width() <= room, "the Hotkeys window is never wider than its screen");
                    Check(c.box >= 90 * dpi / 96 && c.label == label && (!scene || c.scene >= 90 * dpi / 96), "and every column can still be read");
                }
    const auto wide = hotkeys::FitColumns(150, 300, 70, 1800, 96);
    Check(!wide.stacked && wide.scene == 210 && wide.box == 150, "with room enough the scenes are beside the actions");
    Check(hotkeys::FitColumns(500, 420, 238, 1276, 192).stacked, "with too little they are below them");
    Check(key_names::Special(VK_MEDIA_PLAY_PAUSE) && key_names::Special(VK_VOLUME_UP) && !key_names::Special('E') && !key_names::Special(VK_UP),
          "the keys for sound have names");
}

/// Smart lights: the address that is asked is the one that was meant
void AddressTests()
{
    using smart_lights_window::CleanAddress;
    for (const wchar_t* typed : { L"192.168.100.120", L" 192.168.100.120", L"192.168.100.120 \r\n", L"\x200E" L"192.168.100.120\xA0", L"http://192.168.100.120",
                                  L"https://192.168.100.120/", L"HTTP://192.168.100.120:80/index.html?x=1", L"192.168.100.120:16021", L"192.168.100.120/settings" })
        Check(CleanAddress(typed) == "192.168.100.120", "an address with what surrounds it");
    for (const wchar_t* typed : { L"192.168.1.12 0", L"192.168.1", L"192.168.1.20.5", L"wled.local" }) {
        const std::string clean = CleanAddress(typed);
        Check(clean != "192.168.1.120" && clean != "192.168.1.20" && clean != "192.168.1.12", "a wrong one doesn't become another, valid one");
    }
    // (39: the longest an address of the new kind is; the whole of it is seen, and so refused as one)
    const std::wstring longest = L"fe80:1234:5678:9abc:def0:1234:5678:9abc";
    Check(longest.size() == 39 && CleanAddress(longest) == std::string(longest.begin(), longest.end()) && smart_lights_window::kAddressLimit >= 39 + 20,
          "nothing is cut off at the end");
    Check(CleanAddress(L"").empty() && CleanAddress(L"  http://  ").empty(), "nothing typed");
}

/// The scenes menu stays on the screen, however many scenes are saved
void ScenesMenuTests()
{
    constexpr size_t ready = 9;
    for (size_t rows : { size_t(14), size_t(18), size_t(24), size_t(33), size_t(60) })
        for (size_t saved : { size_t(0), size_t(3), size_t(8), size_t(12), size_t(28), size_t(200) }) {
            const auto fit = presets_ui::FitMenu(saved, ready, rows);
            // (as BuildMenu makes it: two headings, three lines, Undo, Save, four menus)
            const size_t shown = fit.saved + (fit.saved < saved) + (fit.ready_apart ? 1 : ready) + 11;
            Check(fit.saved <= saved && (shown <= rows + 1 || fit.saved <= 3), "the scenes menu fits the screen");
        }
    const auto few = presets_ui::FitMenu(4, ready, 33);
    Check(few.saved == 4 && !few.ready_apart, "with few scenes all of them are in it");
}

void EnterTests()
{
    using window_parts::EnterPresses;
    constexpr int leds = 102, set = 104, close = 112, identify = 105;
    Check(EnterPresses(leds, false, { { leds, set } }, close) == set, "Enter in the number of LEDs sets it, and doesn't close the window");
    Check(EnterPresses(identify, true, { { leds, set } }, close) == identify, "Enter on a button presses that one");
    Check(EnterPresses(100, false, { { leds, set } }, close) == close && EnterPresses(0, false, {}, close) == close, "anywhere else it is the window's own button");
    {
        using namespace lighting_setup::main_window;
        Check(lighting_setup::main_window::EnterPresses(ID_LEDS, false) == ID_APPLY_LEDS, "Lighting setup: Enter in LEDs is Set, not Close");
        Check(lighting_setup::main_window::EnterPresses(ID_IDENTIFY, true) == ID_IDENTIFY && lighting_setup::main_window::EnterPresses(ID_LIST, false) == ID_CLOSE,
              "Lighting setup: on a button that one, from the list Close");
    }
    {
        using namespace lighting_setup::split_window;
        Check(lighting_setup::split_window::EnterPresses(ID_EVEN, false) == ID_EVEN_APPLY, "Split: Enter in the number of even parts makes them");
        Check(lighting_setup::split_window::EnterPresses(ID_NAME, false) == ID_APPLY, "Split: elsewhere it is the window's own button");
        Check(AskedAgain(true, true, false) == Open::Forward && AskedAgain(true, false, false) == Open::Forward, "Split asked for again: the same window, its changes kept");
        Check(AskedAgain(false, true, false) == Open::Ask && AskedAgain(false, false, false) == Open::Replace, "Split for other LEDs: changes are asked about first");
        Check(AskedAgain(false, true, true) == Open::Forward, "Split: one question at a time");
    }
}

/// Lighting setup's own least size, from the widths its buttons have in English at 96 DPI
void SetupSizeTests()
{
    using namespace lighting_setup::main_window;
    for (int dpi : { 96, 120, 144, 192 }) {
        auto s = [dpi](int v) { return MulDiv(v, dpi, 96); };
        const std::vector<window_parts::Item> zone = { { s(98), 0 }, { s(80), s(8) }, { s(150), s(8) }, { s(166), s(16) }, { s(80), s(16) }, { s(100), s(8) }, { s(110), s(16) } };
        const std::vector<Button> all = { { s(90), true }, { s(130), true }, { s(170), true }, { s(170), true }, { s(130), true }, { s(130), true } };
        std::vector<Button> some = all;
        some[2].shown = some[3].shown = some[5].shown = false;
        const auto row = BottomRow(some, s(110), s(8), s(16));
        Check(row.size() == 4 && window_parts::RowWidth(row) == s(90) + s(8) + s(130) + s(8) + s(130) + s(16) + s(110), "Lighting setup: buttons that aren't there take no room");
        Check(ClientWidth(zone, row, 0, s(12)) < ClientWidth(zone, BottomRow(all, s(110), s(8), s(16)), 0, s(12)), "and don't make the window wider");
        for (const RECT& work : kScreens) {
            const POINT least = LeastFrame(work, { ClientWidth(zone, BottomRow(all, s(110), s(8), s(16)), 0, s(12)) + s(16), s(620) }, dpi);
            Check(least.x <= work.right - work.left && least.y <= work.bottom - work.top, "Lighting setup: never larger than the screen, wide or high");
        }
        Check(LeastFrame({ 0, 0, 5000, 3000 }, { 300, 100 }, dpi).y == s(540), "with room enough it keeps its height");
    }
}

void KeyTests()
{
    using namespace window_parts;
    const auto with = WithKeys({ L"Switch on", L"Identify", L"Split…", L"Set", L"Smart lights…", L"&Save", L"Start OpenRGB", L"12", L"设置", L"Löschen" });
    std::set<wchar_t> keys;
    size_t n = 0;
    for (const auto& text : with)
        if (wchar_t key = KeyOf(text)) {
            keys.insert(key);
            n++;
        }
    Check(n == 8 && keys.size() == n, "every button has a key of its own");
    Check(with[5] == L"&Save" && with[7] == L"12" && with[8] == L"设置", "a key that is there stays, and a text without letters is left alone");
    for (const bool new_scene : { true, false }) {
        const auto t = presets_ui::TextsFor(new_scene);
        std::set<wchar_t> own;
        for (const wchar_t* text : { t.lighting, t.switches, t.display, t.audio, t.save })
            own.insert(KeyOf(text));
        Check(own.size() == 5 && !own.count(0), "Save scene and Update scene: no two with the same access key");
    }
    Check(with[1] == L"&Identify" && WithoutKey(with[0]) == L"Switch on", "the first letter where it is free; the words stay the same");
    Check(WithKeys({ L"A", L"a" })[1] == L"a", "no letter twice");
    Check(WithoutKey(L"Black && white") == L"Black & white" && KeyOf(L"Black && white") == 0, "an ampersand that is meant");
}

void ScrollTests()
{
    using window_scroll::Reveal;
    Check(Reveal(0, 300, 800, 100, 130) == 0, "what can be seen stays where it is");
    Check(Reveal(0, 300, 800, 500, 530) == 230, "what is below comes into view");
    Check(Reveal(400, 300, 800, 100, 130) == 100, "and what is above");
    Check(Reveal(0, 300, 800, 780, 900) == 500 && Reveal(500, 300, 800, -10, 20) == 0, "never past an end");
    Check(Reveal(0, 300, 800, 200, 700) == 200, "of something higher than the window its top");
    Check(Reveal(50, 300, 200, 0, 20) == 0, "nothing scrolls where all fits");
}

void UpdateStepTests()
{
    using namespace update;
    const Problem limited { Error::RateLimited, 5000 };
    Check(!MayAskAgain(limited, 4999) && MayAskAgain(limited, 5000) && MayAskAgain({ Error::RateLimited, 0 }, 10) && MayAskAgain({ Error::Offline }, 10),
          "GitHub isn't asked again before the time it named");
    for (Error e : { Error::Offline, Error::TimedOut, Error::Truncated, Error::Disk, Error::InUse, Error::Refused, Error::Installer, Error::RateLimited })
        Check(GoesOnWithRelease(e), "Try again goes on with the release that is known");
    for (Error e : { Error::TooBig, Error::NoFiles, Error::Checksum, Error::OtherVersion, Error::Signature, Error::Server })
        Check(!GoesOnWithRelease(e), "where the files aren't right, the release is asked for anew");
    Check(StageOf(0, 100) == Stage::Connecting && StageOf(1, 100) == Stage::Loading && StageOf(99, 100) == Stage::Loading && StageOf(100, 100) == Stage::Checking,
          "a download says what it does before its first byte and after its last");
}

} // namespace

int DialogTests()
{
    failed = 0;
    SizeTests();
    WrapTests();
    ColumnTests();
    HotkeyTests();
    AddressTests();
    ScenesMenuTests();
    EnterTests();
    SetupSizeTests();
    KeyTests();
    ScrollTests();
    UpdateStepTests();
    return failed;
}
