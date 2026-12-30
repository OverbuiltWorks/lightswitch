// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
#include "Menus.hpp"

#include "Lang.hpp"
#include "ResourceIds.h"
#include "Tray.hpp"

#include <algorithm>
#include <iterator>

namespace menus {

using availability::State;

namespace {

/// Appends a copy of each of `from`'s items to `to`, submenus and all
void AppendCopies(HMENU to, HMENU from)
{
    for (int i = 0, n = GetMenuItemCount(from); i < n; i++) {
        wchar_t text[256] = {};
        MENUITEMINFOW item {};
        item.cbSize = sizeof(item);
        item.fMask = MIIM_FTYPE | MIIM_ID | MIIM_STATE | MIIM_STRING | MIIM_SUBMENU;
        item.dwTypeData = text;
        item.cch = UINT(std::size(text));
        if (!GetMenuItemInfoW(from, UINT(i), TRUE, &item))
            continue;
        item.fMask = MIIM_FTYPE | MIIM_ID | MIIM_STATE | ((item.fType & MFT_SEPARATOR) ? 0u : MIIM_STRING);
        if (item.hSubMenu) {
            HMENU copy = CreatePopupMenu();
            AppendCopies(copy, item.hSubMenu);
            item.hSubMenu = copy;
            item.fMask |= MIIM_SUBMENU;
        }
        item.dwTypeData = text;
        InsertMenuItemW(to, UINT(GetMenuItemCount(to)), TRUE, &item);
    }
}

bool Has(HMENU menu, UINT command)
{
    return GetMenuState(menu, command, MF_BYCOMMAND) != UINT(-1);
}

/// The place in `menu` of the submenu that holds this command somewhere; -1: none does
int PlaceOfSubmenuWith(HMENU menu, UINT command)
{
    for (int i = 0, n = GetMenuItemCount(menu); i < n; i++)
        if (HMENU sub = GetSubMenu(menu, i); sub && Has(sub, command))
            return i;
    return -1;
}

bool IsSeparator(HMENU menu, int at)
{
    MENUITEMINFOW item {};
    item.cbSize = sizeof(item);
    item.fMask = MIIM_FTYPE;
    return GetMenuItemInfoW(menu, UINT(at), TRUE, &item) && (item.fType & MFT_SEPARATOR);
}

/// After items were taken out: no submenu without items, no separator first, last or after another
void Tidy(HMENU menu)
{
    for (int i = GetMenuItemCount(menu) - 1; i >= 0; i--)
        if (HMENU sub = GetSubMenu(menu, i)) {
            Tidy(sub);
            if (GetMenuItemCount(sub) == 0)
                DeleteMenu(menu, UINT(i), MF_BYPOSITION);
        }
    for (int i = GetMenuItemCount(menu) - 1; i >= 0; i--)
        if (IsSeparator(menu, i) && (i == 0 || i == GetMenuItemCount(menu) - 1 || IsSeparator(menu, i - 1)))
            DeleteMenu(menu, UINT(i), MF_BYPOSITION);
}

void SetItem(HMENU menu, UINT command, std::wstring text, UINT state)
{
    MENUITEMINFOW item {};
    item.cbSize = sizeof(item);
    item.fMask = MIIM_STRING | MIIM_STATE; // (SetMenuItemInfoW copies the text)
    item.fState = state;
    item.dwTypeData = text.data();
    SetMenuItemInfoW(menu, command, FALSE, &item);
}

/// The items as this PC and the stored settings have them
void Fit(HMENU menu, const Shape& shape)
{
    auto drop = [menu](UINT command) { DeleteMenu(menu, command, MF_BYCOMMAND); };

    if (shape.hdr == State::Never) {
        drop(CMD_HDR);
        drop(CMD_HDR_PROGRAMS);
        drop(CMD_BACKLIGHT_IN_HDR);
    } else if (shape.hdr == State::Away) {
        SetItem(menu, CMD_HDR, T(L"Use &HDR: display off or not connected"), MFS_DISABLED); // lang: menu tray; place hdr
    } else {
        CheckMenuItem(menu, CMD_HDR, MF_BYCOMMAND | (shape.hdr_on ? MF_CHECKED : MF_UNCHECKED));
        EnableMenuItem(menu, CMD_HDR, MF_BYCOMMAND | (shape.hdr_switching ? MF_GRAYED : MF_ENABLED));
    }

    if (!shape.monitors)
        drop(CMD_MONITORS);
    else if (shape.monitors_off)
        SetItem(menu, CMD_MONITORS, T(L"Turn the &monitors on"), MFS_ENABLED); // lang: menu tray; place monitors

    if (shape.screen == State::Never)
        drop(CMD_SCREEN_STATS);
    else if (shape.screen == State::Away)
        SetItem(menu, CMD_SCREEN_STATS, T(L"St&ats page: the Universal Screen isn't connected"), MFS_DISABLED); // lang: menu settings; place stats

    // (Lighting setup stays: it is where devices are looked for)
    if (shape.lights == State::Never) {
        drop(CMD_AUTO_DARK);
        drop(CMD_MONITOR_DARK);
        if (!shape.lighting_has_icon)
            drop(CMD_LIGHTING_TRAY);
    }
    // The sensor helper's readings are for the lighting (Heat) and the Universal Screen
    if (shape.sensors_missing || (shape.lights == State::Never && shape.screen == State::Never && !shape.sensors_on && !shape.fans))
        drop(CMD_MEMORY_TEMPS);

    // Fan control: off until somebody turns it on here, and only where the helper that does it is
    if (shape.sensors_missing)
        SetItem(menu, CMD_EXPERIMENTAL_FANS,
                shape.sensors_untrusted ? T(L"&Fan control (Beta): program folder isn't protected") // lang: menu experimental; place fans
                                        : T(L"&Fan control (Beta): requires the installed version"), // lang: menu experimental; place fans
                MFS_DISABLED | (shape.fans ? MFS_CHECKED : MFS_UNCHECKED));
    else
        SetItem(menu, CMD_EXPERIMENTAL_FANS, T(L"&Fan control (Beta)…"),
                (shape.fans ? MFS_CHECKED : MFS_UNCHECKED) | (shape.helper_busy ? MFS_DISABLED : MFS_ENABLED));

    tray_menu::FillSettings(menu, shape.helper_busy, shape.lights != State::Never);
}

/// "Not available on this PC", or null when there is nothing to list
HMENU MissingMenu(const Shape& shape)
{
    const auto missing = NotAvailable(shape);
    if (missing.empty())
        return nullptr;
    HMENU menu = CreatePopupMenu();
    for (const Missing& m : missing)
        AppendMenuW(menu, MF_STRING, m.command, m.row.c_str());
    return menu;
}

void AppendMissing(HMENU to, const Shape& shape)
{
    if (HMENU missing = MissingMenu(shape))
        AppendMenuW(to, MF_POPUP, reinterpret_cast<UINT_PTR>(missing), T(L"&Not available on this PC")); // lang: menu settings
}

} // namespace

std::vector<Missing> NotAvailable(const Shape& shape)
{
    std::vector<Missing> list;
    if (shape.hdr == State::Never)
        // lang: menu not available
        list.push_back({ CMD_MISSING_HDR, T(L"&HDR: no HDR display found (it may be off in the monitor's menu)"),
                         T(L"Windows hasn't found an HDR display on this PC.\n\nMany monitors have HDR turned off in their own menu. Turn "
                           L"it on there, then click Redetect on the Display page.\n\nThe HDR switch and the HDR menu items will then "
                           L"appear.") });
    if (!shape.night_light)
        // lang: menu not available
        list.push_back({ CMD_MISSING_NIGHT, T(L"&Night light: Windows setting not available"),
                         T(L"Lightswitch couldn't read the Windows Night light setting, so its switch is hidden.\n\nIf you've never used "
                           L"Night light on this PC, turn it on once in Windows Settings, under System > Display. The switch should then "
                           L"appear. If it doesn't, your display or graphics driver doesn't support Night light, or this version of "
                           L"Windows stores the setting in a way Lightswitch can't read.") });
    if (shape.lighting && shape.lights == State::Never)
        // lang: menu not available
        list.push_back({ CMD_MISSING_LIGHTS, T(L"&Lighting: no lighting device found (connect one, or install OpenRGB)"),
                         T(L"Lightswitch hasn't found a lighting device on this PC.\n\nConnect one, or install OpenRGB, which adds support "
                           L"for many motherboards, graphics cards and memory modules. The Lighting page detects new devices "
                           L"automatically.\n\nThe lighting switch, colors and options will then appear.") });
    if (shape.lighting && shape.screen == State::Never)
        // lang: menu not available
        list.push_back({ CMD_MISSING_SCREEN, T(L"&Stats page: needs a Lian Li Universal Screen on USB"),
                         T(L"The stats page needs a Lian Li Universal Screen (8.8 inch), and Lightswitch didn't find one on USB.\n\nThe "
                           L"Screen tab and the Stats page item appear when you connect one.") });
    if (shape.sensors_missing && !(shape.lights == State::Never && shape.screen == State::Never))
        list.push_back({ CMD_MISSING_SENSORS,
                         shape.sensors_untrusted ? T(L"&Memory temperatures and CPU fan: program folder isn't protected") // lang: menu not available; place sensors
                                                 : T(L"&Memory temperatures and CPU fan: requires the installed version"), // lang: menu not available; place sensors
                         shape.sensors_untrusted
                             ? T(L"This feature uses a helper with administrator rights. For your security, the helper only runs from a "
                                 L"folder that standard users can't change.\n\nTo use it, install Lightswitch with its installer.")
                             : T(L"This feature needs a helper that only comes with the installed version of Lightswitch.") });
    // What was there and isn't now stays where it was, grayed. A program can't tell whether it is only
    // away: that can be said here
    if (shape.hdr == State::Away)
        // lang: menu not available
        list.push_back({ CMD_MISSING_HDR, T(L"&HDR display not connected…"),
                         T(L"Your HDR display is off or not connected, so its controls are grayed out.\n\n"
                           L"If you no longer use it, you can hide them. They reappear when you connect an HDR display.\n\n"
                           L"Hide the HDR controls?"),
                         availability::Hdr });
    if (shape.displays == State::Away)
        // lang: menu not available
        list.push_back({ CMD_MISSING_DISPLAYS, T(L"Second &display not connected…"),
                         T(L"Only one display is connected, so Link displays is grayed out.\n\n"
                           L"If you no longer use a second display, you can hide the switch. It reappears when you connect one.\n\n"
                           L"Hide Link displays?"),
                         availability::SeveralDisplays });
    if (shape.lighting && shape.lights == State::Away)
        // lang: menu not available
        list.push_back({ CMD_MISSING_LIGHTS, T(L"&Lighting devices not connected…"),
                         T(L"No lighting device is connected.\n\nIf you no longer use any, you can hide the lighting switch, ready-made scenes and "
                           L"options. They reappear when Lightswitch finds a lighting device, and you'll still have your colors and "
                           L"scenes.\n\nHide the lighting controls?"),
                         availability::Lights });
    if (shape.lighting && shape.screen == State::Away)
        // lang: menu not available
        list.push_back({ CMD_MISSING_SCREEN, T(L"&Universal Screen not connected…"),
                         T(L"The Universal Screen isn't connected on USB, so the Stats page item is grayed out.\n\n"
                           L"If you no longer use it, you can hide the item. It reappears when you connect a Universal Screen.\n\n"
                           L"Hide the Stats page item?"),
                         availability::Screen });
    return list;
}

HMENU ForButton(HMENU source, const Shape& shape)
{
    if (!source)
        return nullptr;
    HMENU all = CreatePopupMenu(), menu = CreatePopupMenu();
    AppendCopies(all, source);
    Fit(all, shape);
    if (int at = PlaceOfSubmenuWith(all, CMD_HOTKEYS); at >= 0)
        AppendCopies(menu, GetSubMenu(all, at));
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    if (int at = PlaceOfSubmenuWith(all, CMD_GUIDE); at >= 0) {
        // (moved over, not copied: the submenu goes with its item's text)
        wchar_t text[128] = {};
        GetMenuStringW(all, UINT(at), text, int(std::size(text)), MF_BYPOSITION);
        HMENU help = GetSubMenu(all, at);
        RemoveMenu(all, UINT(at), MF_BYPOSITION);
        AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(help), text);
    }
    AppendMissing(menu, shape);
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    wchar_t quit[128] = {};
    GetMenuStringW(all, CMD_QUIT, quit, int(std::size(quit)), MF_BYCOMMAND);
    AppendMenuW(menu, MF_STRING, CMD_QUIT, quit);
    DestroyMenu(all);
    Tidy(menu);
    return menu;
}

HMENU ForIcon(HMENU source, const Shape& shape, HMENU scenes)
{
    if (!source) {
        if (scenes)
            DestroyMenu(scenes);
        return nullptr;
    }
    HMENU menu = CreatePopupMenu();
    AppendCopies(menu, source);
    // "Audio…" is left out while audio has its own icon, whose menu and flyout are the way to it
    if (shape.audio_has_icon)
        DeleteMenu(menu, CMD_AUDIO_PAGE, MF_BYCOMMAND);
    if (scenes) {
        int after = 0;
        for (int i = 0, n = GetMenuItemCount(menu); i < n; i++)
            if (GetMenuItemID(menu, i) == CMD_LIGHTING_PAGE)
                after = i + 1;
        InsertMenuW(menu, UINT(after), MF_BYPOSITION | MF_POPUP, reinterpret_cast<UINT_PTR>(scenes), T(L"S&cenes")); // lang: menu tray
    }
    if (int at = PlaceOfSubmenuWith(menu, CMD_HOTKEYS); at >= 0) {
        AppendMenuW(GetSubMenu(menu, at), MF_SEPARATOR, 0, nullptr);
        AppendMissing(GetSubMenu(menu, at), shape);
    }
    Fit(menu, shape);
    Tidy(menu);
    return menu;
}

} // namespace menus
