// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
//
// Scrolling for a settings window that is higher than its screen has room for (a small or highly scaled
// one). The window lays itself out in the room it needs; what is out of sight is reached with the scroll
// bar, the wheel, or simply with Tab: the control the keyboard goes to is brought into view.

#ifndef WINDOWSCROLL_HPP_
#define WINDOWSCROLL_HPP_

#include "WinSdk.h"

#include <commctrl.h>

#include <algorithm>

namespace window_scroll {

/// How far down to scroll so that what lies from `top` to `bottom` of the contents can be seen; as far as
/// now where it can already. Of something higher than the view, its top.
constexpr int Reveal(int at, int view, int content, int top, int bottom)
{
    if (bottom > at + view)
        at = bottom - view;
    if (top < at)
        at = top;
    return std::clamp(at, 0, std::max(0, content - view));
}

class Scroller
{
public:
    Scroller() = default;
    ~Scroller()
    {
        // (it goes with its window's WM_DESTROY: the controls are still there, and mustn't call on it any more)
        if (hwnd && IsWindow(hwnd))
            for (HWND child = GetWindow(hwnd, GW_CHILD); child; child = GetWindow(child, GW_HWNDNEXT))
                RemoveWindowSubclass(child, ChildProc, kSubclass);
    }
    Scroller(const Scroller&) = delete;
    Scroller& operator=(const Scroller&) = delete;

    /// Once the window's controls are made
    void Attach(HWND window)
    {
        hwnd = window;
        for (HWND child = GetWindow(hwnd, GW_CHILD); child; child = GetWindow(child, GW_HWNDNEXT))
            SetWindowSubclass(child, ChildProc, kSubclass, reinterpret_cast<DWORD_PTR>(this));
    }

    /**
     * The room to lay out in: the window's, and as much more height as `needed` (told the width) asks
     * for. The scroll bar comes and goes here, which takes from the width. Place() has to follow.
     */
    template<typename Needed>
    RECT Area(HWND window, Needed needed)
    {
        hwnd = window;
        RECT rc {};
        for (int i = 0; i < 3; i++) {
            GetClientRect(hwnd, &rc);
            view = std::max(1, int(rc.bottom));
            content = std::max(int(needed(int(rc.right))), view);
            at = std::clamp(at, 0, content - view);
            Tell();
            RECT now;
            GetClientRect(hwnd, &now);
            if (now.right == rc.right && now.bottom == rc.bottom)
                break;
        }
        return { 0, 0, rc.right, content };
    }

    /// Everything was put where it goes in that room: moved to where that is seen now
    void Place() const
    {
        if (at)
            for (HWND child = GetWindow(hwnd, GW_CHILD); child; child = GetWindow(child, GW_HWNDNEXT)) {
                const RECT rc = Of(child);
                SetWindowPos(child, nullptr, rc.left, rc.top - at, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
            }
    }

    /// True: the message was for the scroll bar
    bool Handle(UINT message, WPARAM wparam)
    {
        if ((message != WM_MOUSEWHEEL && message != WM_VSCROLL) || !Scrolls())
            return false;
        const int line = std::max(16, view / 10);
        if (message == WM_MOUSEWHEEL) {
            wheel += GET_WHEEL_DELTA_WPARAM(wparam);
            const int notches = wheel / WHEEL_DELTA;
            wheel %= WHEEL_DELTA;
            To(at - notches * line * 2);
            return true;
        }
        SCROLLINFO info = { sizeof(info), SIF_TRACKPOS, 0, 0, 0, 0, 0 };
        switch (LOWORD(wparam)) {
        case SB_LINEUP: To(at - line); break;
        case SB_LINEDOWN: To(at + line); break;
        case SB_PAGEUP: To(at - view * 9 / 10); break;
        case SB_PAGEDOWN: To(at + view * 9 / 10); break;
        case SB_TOP: To(0); break;
        case SB_BOTTOM: To(content); break;
        case SB_THUMBTRACK:
        case SB_THUMBPOSITION:
            if (GetScrollInfo(hwnd, SB_VERT, &info))
                To(info.nTrackPos);
            break;
        default: break;
        }
        return true;
    }

    bool Scrolls() const { return hwnd && content > view; }

private:
    static constexpr UINT_PTR kSubclass = 0x5C;
    HWND hwnd = nullptr;
    int at = 0, view = 0, content = 0, wheel = 0;

    RECT Of(HWND child) const
    {
        RECT rc;
        GetWindowRect(child, &rc);
        MapWindowPoints(nullptr, hwnd, reinterpret_cast<POINT*>(&rc), 2);
        return rc;
    }

    void Tell() const
    {
        SCROLLINFO info = { sizeof(info), SIF_RANGE | SIF_PAGE | SIF_POS, 0, content - 1, UINT(view), at, 0 };
        SetScrollInfo(hwnd, SB_VERT, &info, TRUE);
    }

    void To(int where)
    {
        where = std::clamp(where, 0, content - view);
        if (where == at)
            return;
        const int by = at - where;
        at = where;
        Tell();
        ScrollWindowEx(hwnd, 0, by, nullptr, nullptr, nullptr, nullptr, SW_SCROLLCHILDREN | SW_INVALIDATE | SW_ERASE);
        UpdateWindow(hwnd);
    }

    static LRESULT CALLBACK ChildProc(HWND child, UINT message, WPARAM wparam, LPARAM lparam, UINT_PTR id, DWORD_PTR self_)
    {
        if (message == WM_NCDESTROY) {
            RemoveWindowSubclass(child, ChildProc, id);
            return DefSubclassProc(child, message, wparam, lparam);
        }
        LRESULT result = DefSubclassProc(child, message, wparam, lparam);
        // (not under a click: what was clicked must not move away before the button is let go)
        if (message == WM_SETFOCUS && GetFocus() == child && GetKeyState(VK_LBUTTON) >= 0) {
            auto* self = reinterpret_cast<Scroller*>(self_);
            if (self->Scrolls()) {
                const RECT rc = self->Of(child);
                const int air = std::max(4, int(GetDpiForWindow(self->hwnd)) / 8);
                self->To(window_scroll::Reveal(self->at, self->view, self->content, int(rc.top) + self->at - air, int(rc.bottom) + self->at + air));
            }
        }
        return result;
    }
};

} // namespace window_scroll

#endif // WINDOWSCROLL_HPP_
