// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
//
// Fan control in the tray: the submenu that chooses who runs the fans, and what is said about it. No
// setting is read in here, so the unit tests build the menu as it is shipped.
#include "FanOptIn.hpp"
#include "Lang.hpp"
#include "ResourceIds.h"
#include "Tray.hpp"

namespace tray_menu {

HMENU HolderOf(HMENU menu, UINT command)
{
    for (int i = 0, n = GetMenuItemCount(menu); i < n; i++) {
        if (GetMenuItemID(menu, i) == command)
            return menu;
        if (HMENU sub = GetSubMenu(menu, i))
            if (HMENU holder = HolderOf(sub, command))
                return holder;
    }
    return nullptr;
}

void FillFans(HMENU menu, const settings::FanControl& fans, bool helper_available, bool sensors_on, bool helper_busy)
{
    // (below the item that turned it on)
    HMENU target = HolderOf(menu, CMD_EXPERIMENTAL_FANS);
    if (!target)
        return;
    // Made afresh each time, so that it is gone when fan control was locked again
    for (int i = GetMenuItemCount(target) - 1; i >= 0; i--)
        if (HMENU sub = GetSubMenu(target, i); sub && GetMenuState(sub, CMD_FANS_BOARD, MF_BYCOMMAND) != UINT(-1))
            DeleteMenu(target, UINT(i), MF_BYPOSITION);
    // (HKLM is the whole PC's: a portable copy beside an installed one reads it too, and has no helper to ask)
    if (!helper_available || !fans.unlocked)
        return;
    int at = -1;
    for (int i = 0, n = GetMenuItemCount(target); i < n && at < 0; i++)
        if (GetMenuItemID(target, i) == CMD_EXPERIMENTAL_FANS)
            at = i + 1;
    HMENU sub = CreatePopupMenu();
    if (!sub)
        return;
    const UINT state = helper_busy ? MF_GRAYED : MF_ENABLED, ours = sensors_on ? state : MF_GRAYED;
    AppendMenuW(sub, MF_STRING | state, CMD_FANS_BOARD, T(L"&Motherboard (BIOS)")); // lang: the motherboard sets the fans' speed; menu fans
    AppendMenuW(sub, MF_STRING | ours, CMD_FANS_QUIETER, T(L"&Quieter")); // lang: the fans; menu fans
    AppendMenuW(sub, MF_STRING | ours, CMD_FANS_COOLER, T(L"&Cooler"));   // lang: the fans run faster; menu fans
    CheckMenuRadioItem(sub, CMD_FANS_BOARD, CMD_FANS_COOLER, CMD_FANS_BOARD + UINT(sensors_on ? fans.profile : 0), MF_BYCOMMAND);
    // Why the board runs them although something else is chosen
    const wchar_t* why = !sensors_on                  ? T(L"Requires Memory temperatures and CPU fan")
        : !fans.profile || fans.driving || helper_busy ? nullptr
        : fans.other_program                          ? T(L"Paused: another program controls the fans. Close it, then try again.")
                                                      : T(L"The motherboard controls the fans right now");
    if (why) {
        AppendMenuW(sub, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(sub, MF_STRING | MF_GRAYED, CMD_FANS_STATE, why);
    }
    if (!InsertMenuW(target, UINT(at), MF_BYPOSITION | MF_POPUP, reinterpret_cast<UINT_PTR>(sub), T(L"&Case and CPU fans (asks for administrator rights)"))) // lang: menu experimental
        DestroyMenu(sub);
}

} // namespace tray_menu

namespace fan_opt_in {

namespace {

constexpr unsigned long kService = 12, kNoSensors = 13, kFansKept = 14;

/// What is the same whichever word the helper was given; empty: nothing here
std::wstring Common(bool started, unsigned long exit_code)
{
    // (the chip didn't answer while the fans were given back: only that calls for doing something)
    if (exit_code == kFansKept)
        return T(L"The fans may still be running at the speed Lightswitch set. Restart the PC to return control to the motherboard."); // lang: max 250
    if (exit_code == kService)
        return T(L"Couldn't change the fan control service. Try again."); // lang: max 250
    if (exit_code == kNoAnswerYet && !started)
        return T(L"Nothing was changed because administrator rights weren't granted."); // lang: max 250
    return {};
}

} // namespace

std::wstring Text(Outcome outcome, bool wanted, unsigned long exit_code)
{
    switch (outcome) {
    case Outcome::On:
        return T(L"Fan control (Beta) is on. The motherboard still controls your fans until you choose Quieter or Cooler under Case and CPU fans."); // lang: max 250
    case Outcome::OnNoSensors:
        return T(L"Fan control (Beta) is on, but no fan is set yet. Turn on Memory temperatures and CPU fan under Lighting options, then choose Quieter or Cooler under Case and CPU fans."); // lang: max 250
    case Outcome::OnNoFansNow:
        return T(L"Fan control (Beta) is on, but no fan can be set right now. Close other fan control programs, then choose Quieter or Cooler under Case and CPU fans."); // lang: max 250
    case Outcome::Off:
        return T(L"Fan control (Beta) is off. The motherboard controls the fans."); // lang: max 250
    case Outcome::CantBeUsed:
        return T(L"Fan control stays off. It needs a motherboard Lightswitch knows with an ITE sensor chip, PawnIO and OpenRGB's sensor module, or the chip didn't respond. No fan was changed."); // lang: max 250
    case Outcome::Unfinished:
        return T(L"The sensor helper didn't finish within a minute. Check whether Fan control (Beta) is checked in the menu, then try again."); // lang: max 250
    case Outcome::NotAllowed:
    case Outcome::Failed: break;
    }
    if (std::wstring text = Common(outcome == Outcome::Failed, exit_code); !text.empty())
        return text;
    return wanted ? T(L"Couldn't turn on Fan control (Beta). No fan was changed. Check the diagnostics log for details.") // lang: max 250
                  : T(L"Couldn't turn off Fan control (Beta). Check the diagnostics log for details."); // lang: max 250
}

std::wstring ProfileProblem(bool started, unsigned long exit_code)
{
    if (std::wstring text = Common(started, exit_code); !text.empty())
        return text;
    return exit_code == kNoSensors    ? T(L"Turn on Memory temperatures and CPU fan first, then try again.") // lang: max 250
        : exit_code == kNoFans      ? T(L"No fans can be controlled right now, so the motherboard still controls them. Close other fan control programs, then try again.") // lang: max 250
        : exit_code == kNoAnswerYet ? T(L"The sensor helper didn't finish within a minute. Check Case and CPU fans in the menu, then try again.") // lang: max 250
                                    : T(L"Couldn't change the fans. Check the diagnostics log for details."); // lang: max 250
}

} // namespace fan_opt_in
