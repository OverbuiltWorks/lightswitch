// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
#ifndef ICONWHEEL_HPP_
#define ICONWHEEL_HPP_

#include "WinSdk.h"

#include <algorithm>
#include <cstdint>

/**
 * Where a notification icon is, in one number: the mouse hook that reads the wheel over the icon has
 * a thread of its own, and must neither wait for the window's thread nor see half of a new place.
 * Pure, for the unit tests.
 */
namespace icon_wheel {

/// 0 is no place (an empty one). Windows' screen coordinates fit in 16 bits
inline uint64_t Pack(const RECT& r)
{
    auto part = [](LONG v) { return uint64_t(uint16_t(int16_t(std::clamp<LONG>(v, INT16_MIN, INT16_MAX)))); };
    return part(r.left) | part(r.top) << 16 | part(r.right) << 32 | part(r.bottom) << 48;
}

/// Whether a turn of the wheel at `at` is the icon's
inline bool Over(uint64_t place, POINT at)
{
    auto part = [&](int n) { return LONG(int16_t(uint16_t(place >> (16 * n)))); };
    return at.x >= part(0) && at.y >= part(1) && at.x < part(2) && at.y < part(3);
}

/// The volume and the brightness the wheel set last count for a moment, as Windows and the displays report
/// them late. Until then (GetTickCount64); dropped when something else sets them, so the wheel goes on from that
struct Hold
{
    ULONGLONG volume_until = 0, brightness_until = 0;
};

} // namespace icon_wheel

#endif // ICONWHEEL_HPP_
