// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
/* The icon's menu and the settings button's (Lightswitch/Menus.cpp), made from a menu like the
 * resource's: what an ordinary PC sees, what stays greyed, and that no menu is left behind. Menus
 * are only built, never shown. */

#include "FanOptIn.hpp"
#include "Menus.hpp"
#include "ResourceIds.h"
#include "Tray.hpp"

#include <cstdio>

namespace {

/// Fan control as HKLM has it, and this copy's helper
settings::FanControl fans_now;
bool helper_now = true, sensors_now = true;

} // namespace

/// The ticks come from the stored settings (Tray.cpp), which a test doesn't read. The fans' submenu is the real one
void tray_menu::FillSettings(HMENU menu, bool helper_busy, bool) { FillFans(menu, fans_now, helper_now, sensors_now, helper_busy); }

namespace {

int failed = 0;

void Check(bool ok, const char* what)
{
    if (!ok) {
        failed++;
        std::printf("FAIL: menus: %s\n", what);
    }
}

HMENU Popup(std::initializer_list<UINT> commands)
{
    HMENU menu = CreatePopupMenu();
    for (UINT c : commands)
        c ? AppendMenuW(menu, MF_STRING, c, L"Item") : AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    return menu;
}

void Add(HMENU to, HMENU sub)
{
    AppendMenuW(to, MF_POPUP, reinterpret_cast<UINT_PTR>(sub), L"More");
}

/// As MENU_TRAY has it
HMENU Resource()
{
    HMENU settings = Popup({ CMD_LIGHTING_SETUP, CMD_SCENE_TIMES, CMD_SCREEN_STATS, CMD_HDR_PROGRAMS, CMD_HOTKEYS, 0, CMD_SIGN_IN_START,
                             CMD_BACKLIGHT_IN_HDR });
    Add(settings, Popup({ CMD_AUTO_DARK, CMD_MONITOR_DARK, CMD_LIGHTING_TRAY, CMD_MEMORY_TEMPS }));
    Add(settings, Popup({ CMD_AUDIO_REMEMBER, CMD_AUDIO_TRAY }));
    Add(settings, Popup({ CMD_EXPORT_SETTINGS, CMD_IMPORT_SETTINGS }));
    Add(settings, Popup({ CMD_EXPERIMENTAL_MONITORS, CMD_EXPERIMENTAL_FANS }));
    HMENU menu = Popup({ CMD_HDR, CMD_MONITORS, CMD_LIGHTING_PAGE, CMD_AUDIO_PAGE, 0 });
    Add(menu, settings);
    Add(menu, Popup({ CMD_GUIDE, CMD_SELFTEST }));
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, CMD_QUIT, L"Quit");
    return menu;
}

bool Has(HMENU menu, UINT command)
{
    return GetMenuState(menu, command, MF_BYCOMMAND) != UINT(-1);
}

bool Greyed(HMENU menu, UINT command)
{
    return Has(menu, command) && (GetMenuState(menu, command, MF_BYCOMMAND) & (MF_GRAYED | MF_DISABLED));
}

/// No submenu without items, and no separator first, last or after another, at any depth
bool Tidy(HMENU menu)
{
    const int n = GetMenuItemCount(menu);
    bool before = true;
    for (int i = 0; i < n; i++) {
        if (HMENU sub = GetSubMenu(menu, i)) {
            if (!Tidy(sub))
                return false;
            before = false;
            continue;
        }
        const bool separator = (GetMenuState(menu, UINT(i), MF_BYPOSITION) & MF_SEPARATOR) != 0;
        if (separator && (before || i == n - 1))
            return false;
        before = separator;
    }
    return n > 0;
}

/// "Case and CPU fans", below "Fan control (Beta)": there only for a copy that can carry the choice out
void FansTests(HMENU source)
{
    using tray_menu::HolderOf;
    for (int bits = 0; bits < 32; bits++) {
        const bool unlocked = bits & 1, busy = bits & 8;
        helper_now = bits & 2, sensors_now = bits & 4;
        fans_now = {};
        fans_now.unlocked = unlocked;
        fans_now.profile = bits & 16 ? 2 : 0;
        menus::Shape s;
        s.fans = unlocked, s.sensors_missing = !helper_now, s.sensors_on = sensors_now, s.helper_busy = busy;
        for (HMENU menu : { menus::ForButton(source, s), menus::ForIcon(source, s, nullptr) }) {
            const bool there = Has(menu, CMD_FANS_BOARD);
            Check(there == (unlocked && helper_now), "the fans can be chosen only once it is on, and never in a copy without the helper");
            Check(!Greyed(menu, CMD_EXPERIMENTAL_FANS) || !there || busy, "nothing to click below an item that says it can't be used");
            if (there) {
                HMENU holder = HolderOf(menu, CMD_EXPERIMENTAL_FANS), fans = HolderOf(menu, CMD_FANS_BOARD);
                int at = -1;
                for (int i = 0; i < GetMenuItemCount(holder); i++)
                    if (GetMenuItemID(holder, i) == CMD_EXPERIMENTAL_FANS)
                        at = i;
                Check(GetSubMenu(holder, at + 1) == fans, "right below Fan control (Beta)");
                Check(Greyed(menu, CMD_FANS_BOARD) == busy && Greyed(menu, CMD_FANS_QUIETER) == (busy || !sensors_now) && Greyed(menu, CMD_FANS_COOLER) == (busy || !sensors_now),
                      "the board any time, the others with the sensors on");
                const UINT chosen = CMD_FANS_BOARD + UINT(sensors_now ? fans_now.profile : 0);
                for (UINT c : { CMD_FANS_BOARD, CMD_FANS_QUIETER, CMD_FANS_COOLER })
                    Check(bool(GetMenuState(menu, c, MF_BYCOMMAND) & MF_CHECKED) == (c == chosen), "what is chosen is marked");
                // Locked again while the menu is kept: it goes
                tray_menu::FillFans(menu, {}, true, true, false);
                Check(!Has(menu, CMD_FANS_BOARD) && Has(menu, CMD_EXPERIMENTAL_FANS), "gone once it is off again");
            }
            Check(Tidy(menu), "tidy");
            DestroyMenu(menu);
        }
    }
    fans_now = {};
    helper_now = sensors_now = true;

    // What is said of turning it on or off: nothing that isn't there yet, and nothing of another command
    using namespace fan_opt_in;
    const auto text = [](bool wanted, bool unlocked, bool started, unsigned long code) { return Text(Judge(wanted, unlocked, true, started, code), wanted, code); };
    const auto has = [](const std::wstring& t, const wchar_t* part) { return t.find(part) != std::wstring::npos; };
    Check(has(text(true, false, true, kNoAnswerYet), L"within a minute") && !has(text(true, false, true, kNoAnswerYet), L"Case and CPU fans"),
          "a helper that takes long: not sent to a submenu that isn't there");
    Check(has(text(true, false, false, kNoAnswerYet), L"administrator rights") && has(text(false, true, false, kNoAnswerYet), L"administrator rights"), "no at Windows' prompt");
    Check(has(text(true, false, true, 8), L"turn on Fan control") && has(text(false, true, true, 8), L"turn off Fan control") && has(text(false, true, true, 0), L"turn off"), "what failed is named");
    Check(has(text(false, false, true, 14), L"Restart the PC") && has(text(false, false, true, 12), L"service"), "fans that weren't given back, and the service");
    Check(has(text(true, true, true, 0), L"is on") && has(text(false, false, true, 0), L"is off") && has(text(true, false, true, kNoFans), L"stays off"), "what went well, and a PC that can't");
    for (Outcome o : { Outcome::On, Outcome::OnNoSensors, Outcome::OnNoFansNow, Outcome::Off, Outcome::CantBeUsed, Outcome::NotAllowed, Outcome::Unfinished, Outcome::Failed })
        Check(Went(o) == (o == Outcome::On || o == Outcome::OnNoSensors || o == Outcome::OnNoFansNow || o == Outcome::Off), "the rest are warnings");
    Check(has(ProfileProblem(true, kNoAnswerYet), L"Case and CPU fans") && has(ProfileProblem(true, 13), L"Memory temperatures"), "a choice of who runs the fans has its own");
}

} // namespace

int MenusTests()
{
    using availability::State;
    HMENU source = Resource();
    FansTests(source);
    const State states[] = { State::Never, State::Away, State::Here };

    // Every PC there can be: tidy, with the way out and the settings anyone uses, and nothing said twice
    for (State hdr : states)
        for (State lights : states)
            for (State screen : states)
                for (int bits = 0; bits < 64; bits++) {
                    menus::Shape s;
                    s.hdr = hdr, s.lights = lights, s.screen = screen;
                    s.audio_has_icon = bits & 1, s.lighting_has_icon = bits & 2, s.sensors_missing = bits & 4, s.sensors_on = bits & 8;
                    s.fans = bits & 16, s.helper_busy = bits & 32;
                    HMENU button = menus::ForButton(source, s), icon = menus::ForIcon(source, s, lights == State::Never ? nullptr : Popup({ 0x6000 }));
                    Check(Tidy(button) && Tidy(icon), "no empty submenu or stray separator");
                    for (HMENU m : { button, icon }) {
                        Check(Has(m, CMD_QUIT) && Has(m, CMD_HOTKEYS) && Has(m, CMD_GUIDE) && Has(m, CMD_LIGHTING_SETUP) && Has(m, CMD_SCENE_TIMES)
                                  && Has(m, CMD_SIGN_IN_START) && Has(m, CMD_EXPORT_SETTINGS) && Has(m, CMD_EXPERIMENTAL_MONITORS),
                              "what any PC can use is there");
                        Check(Has(m, CMD_HDR_PROGRAMS) == (hdr != State::Never) && Has(m, CMD_MISSING_HDR) == (hdr != State::Here), "HDR: in its place, or listed");
                        Check(Has(m, CMD_SCREEN_STATS) == (screen != State::Never) && Greyed(m, CMD_SCREEN_STATS) == (screen == State::Away)
                                  && Has(m, CMD_MISSING_SCREEN) == (screen != State::Here),
                              "the stats page: in its place, greyed while the screen is away, or listed");
                        Check(Has(m, CMD_AUTO_DARK) == (lights != State::Never) && Has(m, CMD_MONITOR_DARK) == (lights != State::Never) && Has(m, CMD_MISSING_LIGHTS) == (lights != State::Here), "lighting options");
                        Check(Has(m, CMD_EXPERIMENTAL_FANS) && Greyed(m, CMD_EXPERIMENTAL_FANS) == (s.sensors_missing || s.helper_busy)
                                  && bool(GetMenuState(m, CMD_EXPERIMENTAL_FANS, MF_BYCOMMAND) & MF_CHECKED) == s.fans,
                              "Fan control (Beta): always there, ticked only while it is unlocked, greyed without the helper");
                        Check(!s.lighting_has_icon || Has(m, CMD_LIGHTING_TRAY), "the lighting icon's switch stays while there is that icon");
                        Check(s.sensors_missing || !s.sensors_on || Has(m, CMD_MEMORY_TEMPS), "a sensor helper that was installed can be removed");
                    }
                    Check(Has(icon, CMD_HDR) == (hdr != State::Never) && Greyed(icon, CMD_HDR) == (hdr == State::Away), "Use HDR");
                    Check(!Has(icon, CMD_MONITORS) && !Has(button, CMD_MONITORS), "nothing to switch, or the option off: no such item");
                    Check(Has(icon, CMD_AUDIO_PAGE) == !s.audio_has_icon && Has(icon, 0x6000) == (lights != State::Never), "audio and scenes");
                    DestroyMenu(button);
                    DestroyMenu(icon);
                }

    menus::Shape shape;
    Check(menus::NotAvailable(shape).empty(), "a PC with everything: nothing to list");
    shape.lighting = false;
    shape.lights = shape.screen = State::Never;
    Check(menus::NotAvailable(shape).empty(), "nothing is said of devices while the lighting doesn't run");
    shape = {};
    shape.night_light = false;
    Check(menus::NotAvailable(shape).size() == 1 && menus::NotAvailable(shape)[0].command == CMD_MISSING_NIGHT, "no Night light switch: said why");
    // What was there and is away can be said to be gone; what never was has nothing to forget
    shape = {};
    shape.hdr = shape.lights = shape.screen = shape.displays = State::Away;
    unsigned gone = 0;
    for (const menus::Missing& m : menus::NotAvailable(shape))
        gone |= m.forget;
    Check(menus::NotAvailable(shape).size() == 4
              && gone == (availability::Hdr | availability::Lights | availability::Screen | availability::SeveralDisplays),
          "each thing that is away can be forgotten");
    shape.hdr = shape.lights = shape.screen = shape.displays = State::Never;
    for (const menus::Missing& m : menus::NotAvailable(shape))
        Check(!m.forget, "nothing to forget where nothing was");
    shape = {};
    shape.hdr_switching = true;
    HMENU menu = menus::ForIcon(source, shape, nullptr);
    Check(Greyed(menu, CMD_HDR), "greyed while HDR is switching");
    DestroyMenu(menu);
    Check(!menus::ForButton(nullptr, shape) && !menus::ForIcon(nullptr, shape, Popup({ 0x6000 })), "no resource, no menu");
    Check(Has(source, CMD_HDR) && Has(source, CMD_SCREEN_STATS) && !Greyed(source, CMD_HDR) && GetMenuItemCount(source) == 9, "the resource's menu isn't changed");

    // Opened again and again, nothing stays behind
    auto handles = [] { return GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS); };
    shape = {};
    shape.hdr = shape.lights = State::Never;
    const DWORD before = handles();
    for (int i = 0; i < 50; i++) {
        DestroyMenu(menus::ForButton(source, shape));
        DestroyMenu(menus::ForIcon(source, shape, Popup({ 0x6000 })));
    }
    Check(handles() <= before + 5, "menus are given back");
    DestroyMenu(source);
    return failed;
}
