// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
#pragma once

#include <algorithm>
#include <cstdint>
#include <utility>

/**
 * How long the lighting threads rest between two passes when nothing asks for one. Changes (a
 * color, a switch, a device that comes or goes) wake them at once; the passes in between only
 * resend a still color every ten seconds, and notice what Windows and the device programs don't
 * tell. A moving effect sets its own pace. Pure, for the unit tests.
 */
namespace idle_pace {

/// A frame of a moving effect
constexpr unsigned kFrameMs = 33;
/// Somebody looks at the status, or something is still settling
constexpr unsigned kBriskMs = 1000;
/// Nothing has changed for kSettledMs, and no window of the program shows
constexpr unsigned kCalmMs = 5000;
constexpr uint64_t kSettledMs = 60000;
/// The longest a driver's thread with nothing to do rests (it is woken for work before)
constexpr unsigned kDriverIdleMs = 5 * 60 * 1000;
/// How often USB is listed again although Windows tells when a device comes or goes: in case it
/// didn't, and more often while something is there that can drop out by itself
constexpr unsigned kUsbListMs = 5 * 60 * 1000;

/// Whether a program is looked for again (a walk through Windows' list of installed programs): often
/// while it is there or `expected`, seldom while it isn't and nobody waits for it
inline bool LookAgain(bool looked_before, bool found, bool expected, uint64_t since_last_look)
{
    return !looked_before || since_last_look >= (found || expected ? 30000u : 5u * 60 * 1000);
}

/// `changed_at`: when something last changed; `brisk`: something runs that needs every second
inline unsigned Rest(bool animating, bool brisk, uint64_t now, uint64_t changed_at)
{
    if (animating)
        return kFrameMs;
    return brisk || now - changed_at < kSettledMs ? kBriskMs : kCalmMs;
}

/// Wireless devices are given what happens now (the display's colors, the loudness of the music) once
/// a second, not in frames: nothing "animates", but it needs every second. `sounds`: music plays now;
/// `dark`: the lights are out (nobody looks, or Lighting is off), so there is nothing to follow
inline bool WirelessFollows(bool dark, bool screen, bool music, bool sounds)
{
    return !dark && (screen || (music && sounds));
}

/// The OpenRGB thread's while not connected: until the next try, which `next_connect` says
inline unsigned RestUntil(uint64_t now, uint64_t next_connect)
{
    if (next_connect <= now)
        return kBriskMs;
    return unsigned(std::clamp<uint64_t>(next_connect - now, kBriskMs, kDriverIdleMs));
}

/// How often OpenRGB re-asserts direct/custom (or built-in) mode while nobody is looking (away),
/// so a controller that reset to hardware effects goes dark again without spamming while lit
constexpr uint64_t kAwayModeMs = 30000;

/// Whether OpenRGB should re-assert controller modes on this pass while `away`. Returns true once
/// upon entering away and every kAwayModeMs thereafter; resets `next_at` when leaving away.
inline bool AwayModeDue(bool away, uint64_t now, uint64_t& next_at)
{
    if (!away) {
        next_at = 0;
        return false;
    }
    if (next_at != 0 && now < next_at)
        return false;
    next_at = now + kAwayModeMs;
    return true;
}

/// A device that refuses a color is left alone for a while. When what it refused was black (sent again
/// all the while nobody is looking), the first colors after it don't wait that out: somebody is back.
/// Once: refused too, they wait as any do.
class PauseAfterBlack
{
public:
    void Failed(bool black) { after_black = black; }
    /// Colors are wanted (`black`: none lit); true when the pause is over with them
    bool EndsWith(bool black) { return !black && std::exchange(after_black, false); }

private:
    bool after_black = false;
};

} // namespace idle_pace
