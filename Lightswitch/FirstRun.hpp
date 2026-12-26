// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors

#ifndef FIRSTRUN_HPP_
#define FIRSTRUN_HPP_

#include "InfoWindow.hpp"
#include "Lang.hpp"

#include <string>

/// The short guide shown on the first start, and from the menu afterwards
namespace first_run {

/// What the user chose at its foot
enum class Choice
{
    Nothing,
    OpenFlyout,
    ChooseLights, ///< Lighting setup, where the devices found are listed
};

/// What it says: where the icon is, what a click does, and that nothing happens to the lights
/// until they are switched on. Kept to what a first look needs: the rest is in the guide online.
/// `hdr`: this PC has, or has had, an HDR display
inline std::wstring GuideText(bool hdr = true)
{
    std::wstring text = T(L"Look for the small sun icon next to the clock. If you don't see it, select the ^ arrow and drag the icon "
                          L"onto the taskbar.");
    // lang: a line of a list, after a dot; "it" is the icon; the tabs' names are those in the program
    text += std::wstring(L"\n\n•  ") + (hdr ? T(L"Click it to open the Display (HDR and brightness), Lighting and Audio tabs.")
                                            : T(L"Click it to open the Display (brightness), Lighting and Audio tabs."));
    text += std::wstring(L"\n•  ") + T(L"Scroll over it to change the brightness of all displays at once."); // lang: "it" is the icon
    text += std::wstring(L"\n•  ") + T(L"Right-click it for scenes, hotkeys and other settings."); // lang: "it" is the icon
    if (hdr)
        text += std::wstring(L"\n•  ") + T(L"Middle-click it to turn HDR on or off."); // lang: "it" is the icon
    text += std::wstring(L"\n\n")
        + T(L"Lightswitch doesn't touch your lights until you turn them on in the Lighting tab. When you quit, their own software takes over again.");
    text += std::wstring(L"\n\n") + T(L"You don't need an account, and Lightswitch doesn't track you. It runs without administrator rights.");
    return text;
}

/// The guide's window (the pictures for review are drawn from this too)
info_window::Page GuidePage(bool first_time, bool starts_at_sign_in, bool tells_of_versions, bool hdr = true);

/**
 * Shows the guide (modal). `first_time` words it as a welcome. Its two boxes, autostart and "Tell me
 * about new versions", are ticked only when they are on already, and applied as the user leaves them.
 */
Choice Show(HWND owner, bool first_time, bool hdr);

} // namespace first_run

#endif // FIRSTRUN_HPP_
