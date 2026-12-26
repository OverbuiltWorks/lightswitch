// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
#ifndef SMARTLIGHTSWINDOW_HPP_
#define SMARTLIGHTSWINDOW_HPP_

#include "lighting/Lighting.hpp"

#include <algorithm>
#include <cwctype>
#include <string>

/// "Smart lights": finds, pairs, adds and forgets the lights on the home network. Opening it
/// sends nothing; only its buttons do.
namespace smart_lights_window {
void Show(lighting::Engine& engine);
void Close();
/// Tab, Escape and Enter work in it as in a dialog (see lighting_setup::TakesDialogKeys)
bool TakesDialogKeys(HWND window);

/// The address in what was typed or pasted: without what surrounds it in a router's page or a browser's
/// address line (spaces, "http://", a port, a path). Never cut short: "192.168.100.120" with a space
/// before it is not 192.168.100.12.
inline std::string CleanAddress(const std::wstring& typed)
{
    std::wstring s;
    for (wchar_t c : typed)
        if (!iswspace(c) && c != 0xA0 && !(c >= 0x200B && c <= 0x200F) && !(c >= 0x202A && c <= 0x202E) && c != 0xFEFF)
            s += c;
        else if (!s.empty())
            s += L' ';
    while (!s.empty() && s.back() == L' ')
        s.pop_back();
    if (const size_t scheme = s.find(L"://"); scheme != std::wstring::npos)
        s.erase(0, scheme + 3);
    s.resize(std::min(s.size(), s.find_first_of(L"/?#")));
    // (one colon: a port; more of them are an address of another kind)
    if (const size_t colon = s.find(L':'); colon != std::wstring::npos && s.find(L':', colon + 1) == std::wstring::npos
        && std::all_of(s.begin() + ptrdiff_t(colon) + 1, s.end(), [](wchar_t c) { return c >= L'0' && c <= L'9'; }))
        s.resize(colon);
    std::string ascii;
    for (wchar_t c : s)
        ascii += c < 128 ? char(c) : '?';
    return ascii;
}
/// How much the field takes: an address with all of that around it
inline constexpr int kAddressLimit = 200;
} // namespace smart_lights_window

#endif // SMARTLIGHTSWINDOW_HPP_
