// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
#pragma once

#include "WinSdk.h"

#include <algorithm>

/// Keys that work the same wherever the flyout's focus is. Pure, for the unit tests.
namespace flyout_keys {

/// The key that opens the menu of what has the focus: the menu key, or Shift+F10 for the many
/// keyboards without one
inline bool IsMenuKey(WPARAM key, bool shift)
{
    return key == VK_APPS || (key == VK_F10 && shift);
}

/// The tab Ctrl+Tab goes to from the one at `at` of `count`, `back` with Shift; around at the ends
inline int NextTab(int at, int count, bool back)
{
    if (count <= 0)
        return -1;
    if (at < 0 || at >= count)
        return 0;
    return (at + (back ? count - 1 : 1)) % count;
}

/// The tab an arrow key, Home or End goes to from the one at `at` of `count`; -1: not such a key
inline int TabForKey(WPARAM key, int at, int count)
{
    if (count <= 0)
        return -1;
    switch (key) {
    case VK_LEFT: return NextTab(at, count, true);
    case VK_RIGHT: return NextTab(at, count, false);
    case VK_HOME: return 0;
    case VK_END: return count - 1;
    default: return -1;
    }
}

/// Where a page taller than its viewport is scrolled to by Page Up, Page Down, Home and End;
/// `scroll` itself for any other key. A little of what was in sight stays there.
inline float ScrollForKey(WPARAM key, float scroll, float view_height, float page_height)
{
    const float most = std::max(0.f, page_height - view_height), step = std::max(40.f, view_height - 48.f);
    switch (key) {
    case VK_PRIOR: return std::clamp(scroll - step, 0.f, most);
    case VK_NEXT: return std::clamp(scroll + step, 0.f, most);
    case VK_HOME: return 0.f;
    case VK_END: return most;
    default: return scroll;
    }
}

/// Where a flyout opens that no click on its icon asked for, when the shell can't say where the icon
/// is or it is hidden behind the ^ arrow: the end of the taskbar the notification area is at.
/// `edge`: the ABE_ one the taskbar is docked at.
inline RECT NotificationEnd(const RECT& taskbar, UINT edge)
{
    constexpr UINT left = 0, right = 2; // (ABE_LEFT, ABE_RIGHT)
    if (edge == left || edge == right)
        return { taskbar.left, taskbar.bottom - 1, taskbar.right, taskbar.bottom };
    return { taskbar.right - 1, taskbar.top, taskbar.right, taskbar.bottom };
}

/// The scroll bar of a page taller than its viewport: where its thumb is, and what a drag of it means
struct ScrollBar
{
    float track_top = 0.f, track_height = 0.f, thumb_height = 0.f;
    float most = 0.f; ///< the page's furthest scroll; 0: it fits, and there is no bar
    bool Shown() const { return most > 1.f; }
    float ThumbTop(float scroll) const
    {
        return track_top + (Shown() ? (track_height - thumb_height) * std::clamp(scroll / most, 0.f, 1.f) : 0.f);
    }
    /// The scroll that puts the thumb's top at `y`
    float ScrollAt(float y) const
    {
        const float run = track_height - thumb_height;
        return !Shown() || run <= 0.f ? 0.f : std::clamp((y - track_top) / run, 0.f, 1.f) * most;
    }
};

inline ScrollBar BarFor(float view_top, float view_height, float page_height)
{
    ScrollBar bar;
    bar.track_top = view_top + 4.f;
    bar.track_height = std::max(0.f, view_height - 8.f);
    bar.most = std::max(0.f, page_height - view_height);
    bar.thumb_height = page_height > 0.f ? std::min(bar.track_height, std::max(24.f, bar.track_height * view_height / page_height)) : 0.f;
    return bar;
}

} // namespace flyout_keys
