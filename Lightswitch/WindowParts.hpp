// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
//
// What the settings windows share so they look like one program's: the program's icon in the
// title bar, and one height for a row of fields, so its text sits on one line.

#ifndef WINDOWPARTS_HPP_
#define WINDOWPARTS_HPP_

#include "WinSdk.h"

#include "LangUse.hpp"
#include "ResourceIds.h"

#include <commctrl.h>

#include <algorithm>
#include <cwctype>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

namespace window_parts {

/// The room on the monitor that a window is on (or nearest to), without the taskbar
inline RECT WorkArea(HWND hwnd)
{
    MONITORINFO mi = { sizeof(mi) };
    GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &mi);
    return mi.rcWork;
}

/// A window's place, moved and made smaller where it has to be to lie within `work`
inline RECT FitInto(const RECT& work, int x, int y, int width, int height)
{
    width = std::min(width, int(work.right - work.left));
    height = std::min(height, int(work.bottom - work.top));
    x = std::clamp(x, int(work.left), int(work.right) - width);
    y = std::clamp(y, int(work.top), int(work.bottom) - height);
    return { x, y, x + width, y + height };
}

/// Moved to a monitor with another scale (WM_DPICHANGED): where Windows puts it, but no larger than there is room there
inline void MoveTo(HWND hwnd, const RECT& suggested)
{
    MONITORINFO mi = { sizeof(mi) };
    GetMonitorInfoW(MonitorFromRect(&suggested, MONITOR_DEFAULTTONEAREST), &mi);
    RECT to = suggested;
    // (only where it is too large: a window dragged half over the edge is where the user wants it)
    if (to.right - to.left > mi.rcWork.right - mi.rcWork.left || to.bottom - to.top > mi.rcWork.bottom - mi.rcWork.top)
        to = FitInto(mi.rcWork, to.left, to.top, to.right - to.left, to.bottom - to.top);
    SetWindowPos(hwnd, nullptr, to.left, to.top, to.right - to.left, to.bottom - to.top, SWP_NOZORDER | SWP_NOACTIVATE);
}

/// Where a window goes that gets `wider`: as far left as it takes to stay in `work`, and no wider than that
inline RECT Widened(const RECT& work, const RECT& frame, int wider)
{
    RECT at = frame;
    if (wider <= 0)
        return at;
    LONG now = frame.right - frame.left, width = std::max(now, std::min(now + LONG(wider), work.right - work.left));
    if (frame.left + width > work.right)
        at.left = std::min(frame.left, std::max(work.left, work.right - width));
    at.right = at.left + width;
    return at;
}

/// The same for one that gets `taller` too: as far up as it takes, and no higher than `work`
inline RECT Enlarged(const RECT& work, const RECT& frame, int wider, int taller)
{
    RECT at = Widened(work, frame, wider);
    if (taller <= 0)
        return at;
    LONG now = frame.bottom - frame.top, height = std::max(now, std::min(now + LONG(taller), work.bottom - work.top));
    if (frame.top + height > work.bottom)
        at.top = std::min(frame.top, std::max(work.top, work.bottom - height));
    at.bottom = at.top + height;
    return at;
}

/// Makes a window larger, for texts that need the room (see Enlarged)
inline void Grow(HWND hwnd, int wider, int taller)
{
    RECT frame;
    GetWindowRect(hwnd, &frame);
    RECT at = Enlarged(WorkArea(hwnd), frame, wider, taller);
    SetWindowPos(hwnd, nullptr, at.left, at.top, at.right - at.left, at.bottom - at.top, SWP_NOZORDER | SWP_NOACTIVATE);
}

/// The smallest size a window may be dragged to: `least`, but never more than there is room for in `work`
inline POINT LeastSize(const RECT& work, POINT least)
{
    if (work.right <= work.left || work.bottom <= work.top)
        return least;
    return { std::min(least.x, work.right - work.left), std::min(least.y, work.bottom - work.top) };
}
inline POINT LeastSize(HWND hwnd, POINT least) { return LeastSize(WorkArea(hwnd), least); }

/// One thing in a row (see Wrap)
struct Item
{
    int width = 0;
    int before = 0; ///< the gap to the one before it, where that one is in the same row
};
struct Spot
{
    int row = 0, x = 0;
};
/// Where things side by side go that are wrapped into further rows where `room` ends
inline std::vector<Spot> Wrap(const std::vector<Item>& items, int room)
{
    std::vector<Spot> at;
    int row = 0, x = 0;
    for (const Item& i : items) {
        if (x > 0 && x + i.before + i.width > room)
            row++, x = 0;
        const int left = x > 0 ? x + i.before : 0;
        at.push_back({ row, left });
        x = left + i.width;
    }
    return at;
}
/// How wide they are in one row
inline int RowWidth(const std::vector<Item>& items)
{
    int w = 0;
    for (size_t i = 0; i < items.size(); i++)
        w += items[i].width + (i ? items[i].before : 0);
    return w;
}

/**
 * The columns of a list, of which the last one takes what the others leave: each as wide as its texts
 * (`needed`), up to `most`. Where the last one would get less than `least_last`, the others that are
 * wider than `narrow` give way, the widest first; a list too narrow even so scrolls sideways.
 */
inline std::vector<int> FitColumns(const std::vector<int>& needed, const std::vector<int>& most, int room, int least_last, int narrow)
{
    std::vector<int> w;
    int sum = 0;
    for (size_t i = 0; i + 1 < needed.size(); i++) {
        w.push_back(std::min(needed[i], most[i]));
        sum += w.back();
    }
    while (sum + least_last > room) {
        auto widest = std::max_element(w.begin(), w.end());
        if (widest == w.end() || *widest <= narrow)
            break;
        const int less = std::min({ *widest - narrow, sum + least_last - room, std::max(1, *widest / 8) });
        *widest -= less;
        sum -= less;
    }
    w.push_back(std::max(least_last, room - sum));
    return w;
}

/// What Enter presses: the button that has the focus; from a field, the button that goes with it
/// (`fields`: a field, its button); else `otherwise`
inline int EnterPresses(int focus, bool focus_is_button, std::initializer_list<std::pair<int, int>> fields, int otherwise)
{
    if (focus_is_button && focus)
        return focus;
    for (const auto& [field, button] : fields)
        if (field == focus)
            return button;
    return otherwise;
}
/// The answer to DM_GETDEFID, by where the focus is now. (A button that got the focus by a click isn't
/// drawn as the default one, and IsDialogMessage asks.) One that can't be pressed isn't named: Enter does nothing.
/// `decide`: what Enter presses, by the control with the focus and whether that is a button.
template<typename Decide> LRESULT DefaultButton(HWND parent, Decide decide)
{
    HWND focus = GetFocus();
    const bool inside = focus && IsChild(parent, focus);
    const LRESULT code = inside ? SendMessageW(focus, WM_GETDLGCODE, 0, 0) : 0;
    const int id = decide(inside ? GetDlgCtrlID(focus) : 0, (code & (DLGC_UNDEFPUSHBUTTON | DLGC_DEFPUSHBUTTON)) != 0);
    return IsWindowEnabled(GetDlgItem(parent, id)) ? MAKELRESULT(id, DC_HASDEFID) : 0;
}
inline LRESULT DefaultButton(HWND parent, std::initializer_list<std::pair<int, int>> fields, int otherwise)
{
    return DefaultButton(parent, [&](int focus, bool is_button) { return EnterPresses(focus, is_button, fields, otherwise); });
}

inline bool TakesFocus(HWND child) { return child && IsWindowVisible(child) && IsWindowEnabled(child); }

/// The focus goes elsewhere before `child` is grayed or hidden, or the keyboard would be nowhere: to
/// `instead`, or to the next control that takes it
inline void PassFocus(HWND parent, HWND child, HWND instead = nullptr)
{
    HWND focus = GetFocus();
    if (!focus || (focus != child && !IsChild(child, focus)))
        return;
    HWND to = TakesFocus(instead) && instead != child ? instead : GetNextDlgTabItem(parent, child, FALSE);
    SetFocus(to && to != child ? to : parent);
}
inline void Enable(HWND parent, int id, bool on, HWND instead = nullptr)
{
    HWND child = GetDlgItem(parent, id);
    if ((IsWindowEnabled(child) != 0) == on)
        return;
    if (!on)
        PassFocus(parent, child, instead);
    EnableWindow(child, on);
}
inline void ShowItem(HWND parent, int id, bool on, HWND instead = nullptr)
{
    HWND child = GetDlgItem(parent, id);
    if (!on)
        PassFocus(parent, child, instead);
    ShowWindow(child, on ? SW_SHOWNA : SW_HIDE);
}

/// A plain window doesn't keep its focus as a dialog does: where it was, for when the window is activated
/// again; what can't take it any more by then passes it to the first control that can
struct KeptFocus
{
    HWND was = nullptr;

    /// To be given every message first; true: it was this one's
    bool Handle(HWND hwnd, UINT message, WPARAM wparam)
    {
        if (message == WM_ACTIVATE && LOWORD(wparam) == WA_INACTIVE) {
            if (HWND focus = GetFocus(); focus && IsChild(hwnd, focus))
                was = focus;
        } else if (message == WM_SETFOCUS) {
            HWND to = was && IsChild(hwnd, was) && TakesFocus(was) ? was : GetNextDlgTabItem(hwnd, nullptr, FALSE);
            if (to && to != hwnd)
                SetFocus(to);
            return true;
        }
        return false;
    }
};

/// A text without the "&" of its access key ("&&" stands for one that is shown)
inline std::wstring WithoutKey(const std::wstring& text)
{
    std::wstring out;
    for (size_t i = 0; i < text.size(); i++) {
        if (text[i] == L'&' && i + 1 < text.size())
            i++;
        out += text[i];
    }
    return out;
}
/// The letter after its "&", 0: none
inline wchar_t KeyOf(const std::wstring& text)
{
    for (size_t i = 0; i + 1 < text.size(); i++)
        if (text[i] == L'&') {
            if (text[i + 1] != L'&')
                return wchar_t(towupper(text[i + 1]));
            i++;
        }
    return 0;
}
/**
 * Access keys for the texts that have none: a letter no other one has, the first of a word where there
 * is one. Found here and not written into the texts, so that they are there, and differ, in each language.
 * A text without letters (Chinese, Japanese, Korean), or whose letters are all taken, stays without.
 */
inline std::vector<std::wstring> WithKeys(std::vector<std::wstring> texts)
{
    std::wstring taken;
    for (const auto& text : texts)
        if (wchar_t key = KeyOf(text))
            taken += key;
    for (auto& text : texts) {
        if (text.find(L'&') != std::wstring::npos)
            continue;
        size_t at = std::wstring::npos;
        for (int pass = 0; pass < 2 && at == std::wstring::npos; pass++)
            for (size_t i = 0; i < text.size() && at == std::wstring::npos; i++) {
                const wchar_t c = text[i];
                if (c < 0x1100 && iswalpha(c) && (pass || !i || !iswalnum(text[i - 1])) && taken.find(wchar_t(towupper(c))) == std::wstring::npos)
                    at = i;
            }
        if (at == std::wstring::npos)
            continue;
        taken += wchar_t(towupper(text[at]));
        text.insert(at, 1, L'&');
    }
    return texts;
}

/// A row with a field in it (see Measure)
struct Row
{
    int height = 0; ///< of everything in the row
    int drop = 0;   ///< how much lower an edit or a hotkey box starts (and so is shorter)
};

/**
 * The row for a one-line field in `font`. Its height is the one Windows gives a drop-down list,
 * which can't be changed; a label (SS_CENTERIMAGE) and a button of that height centre their text
 * on the drop-down list's line. An edit and a hotkey box draw their text a fixed distance under
 * their top edge instead, a pixel or so above that line: they start `drop` lower, so their text
 * is on it too, and end where the row ends (their top border is the faint one).
 */
inline Row Measure(HWND parent, HFONT font)
{
    Row row;
    HWND combo = CreateWindowExW(WS_EX_NOPARENTNOTIFY, WC_COMBOBOXW, L"", WS_CHILD | CBS_DROPDOWNLIST, 0, 0, 100, 200, parent,
                                 nullptr, g_module, nullptr);
    if (!combo)
        return row;
    SendMessageW(combo, WM_SETFONT, reinterpret_cast<WPARAM>(font), FALSE);
    RECT rc {};
    GetWindowRect(combo, &rc);
    DestroyWindow(combo);
    row.height = rc.bottom - rc.top;
    HWND edit = CreateWindowExW(WS_EX_NOPARENTNOTIFY | WS_EX_CLIENTEDGE, WC_EDITW, L"", WS_CHILD, 0, 0, 100, row.height, parent,
                                nullptr, g_module, nullptr);
    if (!edit)
        return row;
    SendMessageW(edit, WM_SETFONT, reinterpret_cast<WPARAM>(font), FALSE);
    HDC dc = GetDC(edit);
    HGDIOBJ old = SelectObject(dc, font);
    TEXTMETRICW tm {};
    GetTextMetricsW(dc, &tm);
    SelectObject(dc, old);
    ReleaseDC(edit, dc);
    RECT window {}, client {}, text {};
    GetWindowRect(edit, &window);
    GetClientRect(edit, &client);
    SendMessageW(edit, EM_GETRECT, 0, reinterpret_cast<LPARAM>(&text));
    DestroyWindow(edit);
    int edit_top = ((window.bottom - window.top) - client.bottom) / 2 + text.top; // where its text starts
    int centred_top = (row.height - int(tm.tmHeight)) / 2;                       // where a label's does
    row.drop = std::clamp(centred_top - edit_top, 0, row.height / 4);
    return row;
}

inline std::wstring TextOf(HWND control)
{
    std::wstring text(size_t(GetWindowTextLengthW(control)) + 1, L'\0');
    text.resize(size_t(GetWindowTextW(control, text.data(), int(text.size()))));
    return text;
}

/// Another text on a control, only where it is another: nothing flickers, a screen reader isn't told the
/// same again, and the access key stays (see GiveKeys, which is due after a change)
inline bool SetText(HWND control, const std::wstring& text)
{
    if (WithoutKey(TextOf(control)) == WithoutKey(text))
        return false;
    SetWindowTextW(control, text.c_str());
    return true;
}

/// Access keys for the window's buttons, and for the labels before fields, that have none (see WithKeys);
/// not for those in `without` (what Escape does, or the same button in every row)
inline void GiveKeys(HWND parent, const std::vector<int>& without)
{
    std::vector<HWND> controls;
    std::vector<std::wstring> texts;
    auto is = [](HWND h, const wchar_t* cls) {
        wchar_t name[32] = {};
        return h && GetClassNameW(h, name, int(std::size(name))) && _wcsicmp(name, cls) == 0;
    };
    for (HWND child = GetWindow(parent, GW_CHILD); child; child = GetWindow(child, GW_HWNDNEXT)) {
        const LONG_PTR style = GetWindowLongPtrW(child, GWL_STYLE);
        if (!is(child, WC_BUTTONW)) {
            // (a label: Alt and its key go to the field after it)
            HWND next = GetWindow(child, GW_HWNDNEXT);
            if (!is(child, WC_STATICW) || (style & SS_NOPREFIX) || !(style & SS_CENTERIMAGE) || !next || is(next, WC_STATICW) || is(next, WC_BUTTONW)
                || !(GetWindowLongPtrW(next, GWL_STYLE) & WS_TABSTOP))
                continue;
        }
        if (std::find(without.begin(), without.end(), GetDlgCtrlID(child)) != without.end())
            continue;
        controls.push_back(child);
        texts.push_back(TextOf(child));
    }
    const std::vector<std::wstring> with = WithKeys(texts);
    for (size_t i = 0; i < controls.size(); i++)
        if (with[i] != texts[i])
            SetWindowTextW(controls[i], with[i].c_str());
}

/// The width of `text` in one line, "&" for an access key left out (as labels and buttons show it)
inline int TextWidth(HWND hwnd, HFONT font, const wchar_t* text)
{
    HDC dc = GetDC(hwnd);
    HGDIOBJ old = SelectObject(dc, font);
    RECT rc {};
    DrawTextW(dc, text, -1, &rc, DT_CALCRECT | DT_SINGLELINE);
    SelectObject(dc, old);
    ReleaseDC(hwnd, dc);
    return int(rc.right);
}

/// A push button's width: `least`, or what its text needs in the language in use
inline int ButtonWidth(HWND hwnd, HFONT font, const wchar_t* text, int least, UINT dpi)
{
    return std::max(least, TextWidth(hwnd, font, text) + MulDiv(20, int(dpi), 96));
}

/// The width of a child of `parent` for its text in one line: `least`, or more where the language in
/// use needs it. A label's is its text's; a button's has air beside it.
inline int WidthFor(HWND parent, int id, int least)
{
    HWND child = GetDlgItem(parent, id);
    wchar_t cls[16] = {}, text[256] = {};
    GetClassNameW(child, cls, int(std::size(cls)));
    GetWindowTextW(child, text, int(std::size(text)));
    auto font = reinterpret_cast<HFONT>(SendMessageW(child, WM_GETFONT, 0, 0));
    int dpi = int(GetDpiForWindow(parent)), air = _wcsicmp(cls, WC_BUTTONW) == 0 ? 20 : 2;
    return std::max(least, TextWidth(parent, font, text) + MulDiv(air, dpi, 96));
}

/// The width of a drop-down list for its longest entry: `least`, or more where the language in use needs it
inline int ListWidthFor(HWND parent, int id, int least)
{
    HWND child = GetDlgItem(parent, id);
    auto font = reinterpret_cast<HFONT>(SendMessageW(child, WM_GETFONT, 0, 0));
    int dpi = int(GetDpiForWindow(parent)), width = least;
    for (LRESULT i = 0, n = SendMessageW(child, CB_GETCOUNT, 0, 0); i < n; i++) {
        LRESULT length = SendMessageW(child, CB_GETLBTEXTLEN, WPARAM(i), 0);
        if (length <= 0)
            continue;
        std::wstring text(size_t(length) + 1, L'\0');
        SendMessageW(child, CB_GETLBTEXT, WPARAM(i), reinterpret_cast<LPARAM>(text.data()));
        // (its arrow, and air)
        width = std::max(width, TextWidth(parent, font, text.c_str()) + GetSystemMetricsForDpi(SM_CXVSCROLL, UINT(dpi)) + MulDiv(12, dpi, 96));
    }
    return width;
}

/// The height of a child of `parent` for its text wrapped to `width`: `least`, or more
inline int HeightFor(HWND parent, int id, int width, int least)
{
    HWND child = GetDlgItem(parent, id);
    std::wstring text(size_t(GetWindowTextLengthW(child)) + 1, L'\0');
    GetWindowTextW(child, text.data(), int(text.size()));
    HDC dc = GetDC(parent);
    HGDIOBJ old = SelectObject(dc, reinterpret_cast<HGDIOBJ>(SendMessageW(child, WM_GETFONT, 0, 0)));
    RECT rc = { 0, 0, width, 0 };
    DrawTextW(dc, text.c_str(), -1, &rc, DT_CALCRECT | DT_WORDBREAK | DT_EXPANDTABS);
    SelectObject(dc, old);
    ReleaseDC(parent, dc);
    return std::max(least, int(rc.bottom));
}

/**
 * For a window moved to a monitor with another scale (WM_DPICHANGED): Windows' message font,
 * which the settings windows use, made again at `dpi` and given to every child of `parent`.
 * Returns the new font and frees `old`; if it can't be made, `old` stays and is returned.
 */
inline HFONT Refont(HWND parent, HFONT old, UINT dpi)
{
    NONCLIENTMETRICSW ncm = { sizeof(ncm) };
    if (!SystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0, dpi))
        return old;
    HFONT font = lang::UiFont(ncm.lfMessageFont);
    if (!font)
        return old;
    for (HWND child = GetWindow(parent, GW_CHILD); child; child = GetWindow(child, GW_HWNDNEXT))
        SendMessageW(child, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
    if (old)
        DeleteObject(old);
    return font;
}

/// What a list with nothing in it says in its middle: the answer to LVN_GETEMPTYMARKUP (the message then returns TRUE)
inline void EmptyListText(LPARAM notification, const wchar_t* text)
{
    auto* empty = reinterpret_cast<NMLVEMPTYMARKUP*>(notification);
    empty->dwFlags = EMF_CENTERED;
    lstrcpynW(empty->szMarkup, text, int(std::size(empty->szMarkup)));
}

/**
 * The program's icon in the title bar and on the taskbar, as the windows with a class of their own
 * have it. A dialog with a modal frame (a task dialog has one) is drawn without an icon: that
 * frame goes, for the thin one the other settings windows have.
 */
inline void ShowProgramIcon(HWND hwnd)
{
    LONG_PTR ex = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    if (ex & WS_EX_DLGMODALFRAME) {
        SetWindowLongPtrW(hwnd, GWL_EXSTYLE, ex & ~LONG_PTR(WS_EX_DLGMODALFRAME));
        SetWindowPos(hwnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    }
    HICON icon = LoadIconW(g_module, MAKEINTRESOURCEW(ICO_PROGRAM)); // (shared: not destroyed)
    SendMessageW(hwnd, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(icon));
    SendMessageW(hwnd, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(icon));
}

} // namespace window_parts

#endif // WINDOWPARTS_HPP_
