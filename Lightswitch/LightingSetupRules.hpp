// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
#ifndef LIGHTINGSETUPRULES_HPP_
#define LIGHTINGSETUPRULES_HPP_

#include "WindowParts.hpp"

#include <algorithm>
#include <vector>

/// What Lighting setup and its Split window decide without a window: what Enter presses in each field, and
/// how small they get. The windows use exactly this, and so do the unit tests.
namespace lighting_setup {

namespace main_window {

enum Id : int
{
    ID_LIST = 100,
    ID_SWITCH,
    ID_LEDS,
    ID_SPIN,
    ID_APPLY_LEDS,
    ID_IDENTIFY,
    ID_OWN_COLOUR,
    ID_REFRESH,
    ID_OPEN_LOG,
    ID_SELFTEST,
    ID_RECONNECT_SCREEN,
    ID_START_OPENRGB,
    ID_CLOSE,
    ID_STATUS,
    ID_INTRO,
    ID_LABEL_LEDS,
    ID_RAZER_OPENRGB,
    ID_SPLIT,
    ID_KEY_COLORS,
    ID_CLOSE_PROGRAMS,
    ID_SMART_LIGHTS,
};

inline int EnterPresses(int focus, bool focus_is_button)
{
    return window_parts::EnterPresses(focus, focus_is_button, { { ID_LEDS, ID_APPLY_LEDS } }, ID_CLOSE);
}

struct Button
{
    int width = 0;
    bool shown = false;
};
/// The bottom row: what repairs things, as far as it is there, and Close
inline std::vector<window_parts::Item> BottomRow(const std::vector<Button>& repair, int close_width, int gap, int group_gap)
{
    std::vector<window_parts::Item> items;
    for (const Button& b : repair)
        if (b.shown)
            items.push_back({ b.width, items.empty() ? 0 : gap });
    items.push_back({ close_width, group_gap });
    return items;
}

/// The client width that has every row in one line; `option`: the line with the Razer option and "Close them"
inline int ClientWidth(const std::vector<window_parts::Item>& zone, const std::vector<window_parts::Item>& bottom, int option, int margin)
{
    return 2 * margin + std::max({ window_parts::RowWidth(zone), window_parts::RowWidth(bottom), option });
}

/// The least size of the window on this screen: what its contents ask for (`needed`, with the frame) and 540
/// DIPs of height, but never more than the screen has
inline POINT LeastFrame(const RECT& work, POINT needed, int dpi)
{
    return window_parts::LeastSize(work, { needed.x, std::max<LONG>(needed.y, MulDiv(540, dpi, 96)) });
}

} // namespace main_window

namespace split_window {

enum Id : int
{
    ID_INTRO = 400,
    ID_EVEN_LABEL,
    ID_EVEN,
    ID_EVEN_LABEL2,
    ID_EVEN_APPLY,
    ID_PARTS,
    ID_NAME_LABEL,
    ID_NAME,
    ID_LEDS_LABEL,
    ID_PART_LEDS,
    ID_GROUP_LABEL,
    ID_GROUP,
    ID_ADD,
    ID_REMOVE,
    ID_SUM,
    ID_WHOLE,
    ID_IDENTIFY,
    ID_APPLY,
    ID_DONE,
};

inline int EnterPresses(int focus, bool focus_is_button)
{
    return window_parts::EnterPresses(focus, focus_is_button, { { ID_EVEN, ID_EVEN_APPLY } }, ID_APPLY);
}

/// What becomes of the window that is open when Split is asked for (`same`: for the LEDs it is about)
enum class Open
{
    Forward, ///< it comes to the front
    Ask,     ///< its changes first: they aren't lost with one click
    Replace,
};
inline Open AskedAgain(bool same, bool changed, bool asking)
{
    return asking || same ? Open::Forward : changed ? Open::Ask : Open::Replace;
}

} // namespace split_window

} // namespace lighting_setup

#endif // LIGHTINGSETUPRULES_HPP_
