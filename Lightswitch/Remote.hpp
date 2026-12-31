// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
#ifndef REMOTE_HPP_
#define REMOTE_HPP_

#include "Audio.hpp"
#include "Brightness.hpp"
#include "IconWheel.hpp"
#include "lighting/Lighting.hpp"

#include "RemoteControl.h"

#include <functional>

/**
 * Requests from lsw (common/RemoteControl.h): a scene, the lights on or off, their brightness, the
 * displays' brightness, the playback device and its volume, the monitors off or on.
 */
namespace remote {

/// What the requests are carried out with. Null services are parts that don't run.
struct Reach
{
    lighting::Engine* engine = nullptr;
    brightness::Service* brightness = nullptr;
    audio::Service* audio = nullptr;
    bool drives = true; ///< false: another user is in front of the PC, and nothing is set or switched
    // What shows them is to follow a change
    std::function<void()> lighting_changed, displays_changed, audio_changed;
    std::function<Answer(Verb)> monitors; ///< carries out what is about them
};

/// Where a change is told: the main window, by these messages, and what the wheel over an icon remembers
struct Follow
{
    HWND window = nullptr;
    UINT lighting = 0, displays = 0, audio = 0;
    icon_wheel::Hold* wheel = nullptr;
};
/// A Reach whose changes are posted and never carried out at once: the asker waits for the answer meanwhile.
/// The wheel goes on from a brightness or volume that lsw set
Reach Following(const Follow& follow);

/// The main window's WM_COPYDATA. The result is the message's (an Answer; 0 for anything that isn't
/// a request).
LRESULT Carry(HWND from, const COPYDATASTRUCT* data, const Reach& reach);

} // namespace remote

#endif // REMOTE_HPP_
