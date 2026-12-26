// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
//
// Windows Night light: reading and switching it through the state value Windows keeps in the
// CloudStore part of the registry. Windows documents no API for this, and the value's format is
// undocumented too, so it is only read or written when it looks exactly like the layout known
// from Windows 11 (a Bond CompactBinary record in a CloudStore envelope), or from Windows 10 before
// version 1903 (the same record at another place, in another envelope). Anything else counts as "not
// supported" and is never written.

#ifndef NIGHTLIGHT_HPP_
#define NIGHTLIGHT_HPP_

#include "WinSdk.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace nightlight {

/// What is around the record
enum class Layout
{
    Envelope, ///< Windows 10 1903 and later: a record of its own, with the time in Unix seconds
    Stamped,  ///< Windows 10 before 1903: 02 00 00 00, the time as a FILETIME, 00 00 00 00
};

struct State
{
    bool on = false;
    bool usable = true;   ///< false: Windows says Night light can't be used on this PC
    uint64_t written = 0; ///< when the value was written, as a FILETIME
};

/// What a stored value says; nothing when it isn't laid out as known. Fields this program doesn't
/// know, of whatever kind, are passed over (and kept, see Switched).
std::optional<State> Decode(const std::vector<uint8_t>& value, Layout layout);
/// The value with Night light switched `on` or off by hand, `now` (a FILETIME); empty when it isn't
/// laid out as known
std::vector<uint8_t> Switched(const std::vector<uint8_t>& value, Layout layout, bool on, uint64_t now);

/// On or off now; nullopt when the value is missing, has an unknown layout, or Windows says
/// Night light can't be used on this PC
std::optional<bool> Read();

bool IsSupported();
bool IsOn();

/// Switches Night light on or off (a manual change, as from Quick Settings). False when the
/// value is not one this code knows, or writing failed (logged).
bool Set(bool on);

/**
 * Posts `message` to `window` whenever the state value changes (Quick Settings, the schedule,
 * Settings, another program). Call Rearm() when the message arrives, before reading. Where there is
 * no value yet, or it has gone (resetting Night light deletes it), it posts as soon as there is one.
 */
class Watch
{
public:
    Watch(HWND window, UINT message);
    /// Of another key (the unit tests')
    Watch(HWND window, UINT message, HKEY root, std::wstring path);
    ~Watch();
    Watch(const Watch&) = delete;
    Watch& operator=(const Watch&) = delete;

    void Rearm();

private:
    HWND window = nullptr;
    UINT message = 0;
    HKEY root = nullptr;
    std::wstring path;
    HKEY key = nullptr;
    std::wstring watched; ///< the path of `key`: `path`, or the nearest key above it that there is
    HANDLE event = nullptr;
    HANDLE wait = nullptr;
    DWORD wait_ms = 0; ///< how long `wait` waits before it posts without a change

    bool Arm();
    void Listen(DWORD ms);
    static void CALLBACK Signalled(void* context, BOOLEAN timed_out);
};

} // namespace nightlight

#endif // NIGHTLIGHT_HPP_
