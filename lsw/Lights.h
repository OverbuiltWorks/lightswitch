// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
//
// lsw's words for what the running Lightswitch does: "scene", "scenes", "lights" (or "lighting"), "brightness", "display", "audio",
// "monitors" and "status all". Lightswitch does the work (common/RemoteControl.h); this program never opens a device.
#pragma once

#include "RemoteControl.h"

#include <optional>
#include <string>
#include <vector>

namespace lights {

/// Exit codes of these commands (0 and 1 mean what they do for HDR)
inline constexpr int kNoDeviceOn = 1;
inline constexpr int kNotRunning = 4; ///< Lightswitch isn't running, or doesn't answer
inline constexpr int kNoSuchScene = 5;
inline constexpr int kNoVirtualDisplay = 6;
inline constexpr int kNoMonitor = 7;
inline constexpr int kNotEnabled = 8;
inline constexpr int kScenePartly = 9; ///< the scene is on, but for a display or sound device
inline constexpr int kNoSuchTarget = 10; ///< no display or playback device fits, or more than one does
inline constexpr int kRefusedByWindows = 11;

/// A command line's words after "lsw", understood; or nothing, with the reason in `why`
struct Parsed
{
    bool ours = false; ///< the first word is one of these commands
    std::optional<remote::Request> request;
    std::string why;
};

inline std::wstring Lower(std::wstring s)
{
    for (wchar_t& c : s)
        if (c >= L'A' && c <= L'Z')
            c = wchar_t(c + (L'a' - L'A'));
    return s;
}

/// "0" to "100", with or without a percent sign
inline std::optional<int> Percent(std::wstring text)
{
    if (!text.empty() && text.back() == L'%')
        text.pop_back();
    if (text.empty() || text.size() > 3)
        return std::nullopt;
    int value = 0;
    for (wchar_t c : text) {
        if (c < L'0' || c > L'9')
            return std::nullopt;
        value = value * 10 + (c - L'0');
    }
    return value <= 100 ? std::optional<int>(value) : std::nullopt;
}

/// Words from `at` on as one name (it may come without quotes), into the request. False: `why` says what is wrong
inline bool TakeName(const std::vector<std::wstring>& words, size_t at, const char* what, remote::Request& r, std::string& why)
{
    std::wstring name;
    for (size_t i = at; i < words.size(); i++)
        name += (i > at ? L" " : L"") + words[i];
    if (name.size() >= std::size(r.name)) {
        why = std::string(what) + " is too long";
        return false;
    }
    for (size_t i = 0; i < name.size(); i++) {
        if (name[i] < 0x20 || name[i] == 0x7F) {
            why = std::string(what) + " has no such characters";
            return false;
        }
        r.name[i] = name[i];
    }
    return true;
}

/// "display ..." and "audio ...", each with a word for what is wanted
inline Parsed ParseTargets(const std::vector<std::wstring>& words, bool display)
{
    using remote::Verb;
    Parsed p;
    p.ours = true;
    remote::Request r;
    const std::wstring what = words.size() > 1 ? Lower(words[1]) : std::wstring();
    const std::optional<int> value = words.size() > 2 ? Percent(words[2]) : std::nullopt;
    if (display) {
        if (what == L"status" && words.size() == 2) {
            r.verb = Verb::DisplayStatus;
        } else if (what == L"brightness") {
            if (!value) {
                p.why = "\"display brightness\" needs a number from 0 to 100";
                return p;
            }
            r.verb = Verb::DisplayBrightness;
            r.value = *value;
            if (words.size() > 3 && (words[3].empty() || !TakeName(words, 3, "a display's name", r, p.why))) {
                if (p.why.empty())
                    p.why = "a display is chosen by its number or its name";
                return p;
            }
        } else {
            p.why = "\"display\" needs status, or brightness and a number from 0 to 100";
            return p;
        }
    } else if (what == L"status" && words.size() == 2) {
        r.verb = Verb::AudioStatus;
    } else if (what == L"volume") {
        if (!value || words.size() != 3) {
            p.why = "\"audio volume\" needs a number from 0 to 100";
            return p;
        }
        r.verb = Verb::AudioVolume;
        r.value = *value;
    } else if (what == L"mute") {
        const std::wstring how = words.size() == 3 ? Lower(words[2]) : std::wstring();
        if (how != L"on" && how != L"off" && how != L"toggle") {
            p.why = "\"audio mute\" needs one of on, off or toggle";
            return p;
        }
        r.verb = how == L"on" ? Verb::AudioMute : how == L"off" ? Verb::AudioUnmute : Verb::AudioMuteToggle;
    } else if (what == L"device") {
        if (words.size() < 3 || words[2].empty()) {
            p.why = "\"audio device\" needs a playback device's name, or a part of it";
            return p;
        }
        if (!TakeName(words, 2, "a device's name (a part of it is enough)", r, p.why))
            return p;
        r.verb = Verb::AudioDevice;
    } else {
        p.why = "\"audio\" needs one of status, volume, mute or device";
        return p;
    }
    p.request = r;
    return p;
}

inline Parsed Parse(const std::vector<std::wstring>& words)
{
    using remote::Verb;
    Parsed p;
    const std::wstring first = words.empty() ? std::wstring() : Lower(words[0]);
    if (first == L"display" || first == L"audio")
        return ParseTargets(words, first == L"display");
    const bool overview = first == L"status" && words.size() == 2 && Lower(words[1]) == L"all"; // ("status" alone is HDR's)
    const bool about_lights = first == L"lights" || first == L"lighting";
    p.ours = first == L"scene" || first == L"scenes" || about_lights || first == L"brightness" || first == L"monitors" || overview;
    if (!p.ours)
        return p;
    remote::Request r;
    if (overview) {
        r.verb = Verb::Overview;
        p.request = r;
        return p;
    }
    if (first == L"scenes") {
        if (words.size() != 1) {
            p.why = "\"scenes\" lists them; to apply one, use \"scene\" and its name";
            return p;
        }
        r.verb = Verb::ScenesInDetail;
        p.request = r;
        return p;
    }
    if (first == L"scene") {
        // (a name of several words may come without quotes)
        std::wstring name;
        for (size_t i = 1; i < words.size(); i++)
            name += (i > 1 ? L" " : L"") + words[i];
        if (name.empty()) {
            p.why = "\"scene\" needs a scene's name, or list";
            return p;
        }
        if (words.size() == 2 && Lower(name) == L"list") {
            r.verb = Verb::ListScenes;
        } else {
            r.verb = Verb::ApplyScene;
            if (name.size() >= std::size(r.name)) {
                p.why = "a scene's name has at most 60 characters";
                return p;
            }
            for (size_t i = 0; i < name.size(); i++) {
                if (name[i] < 0x20 || name[i] == 0x7F) {
                    p.why = "a scene's name has no such characters";
                    return p;
                }
                r.name[i] = name[i];
            }
        }
    } else if (first == L"monitors") {
        const std::wstring what = words.size() == 2 ? Lower(words[1]) : std::wstring();
        if (what == L"on")
            r.verb = Verb::MonitorsOn;
        else if (what == L"off")
            r.verb = Verb::MonitorsOff;
        else if (what == L"toggle")
            r.verb = Verb::MonitorsToggle;
        else if (what == L"status")
            r.verb = Verb::MonitorsStatus;
        else {
            p.why = "\"monitors\" needs one of on, off, toggle or status";
            return p;
        }
    } else if (about_lights) {
        const std::wstring what = words.size() == 2 ? Lower(words[1]) : std::wstring();
        if (what == L"on")
            r.verb = Verb::LightsOn;
        else if (what == L"off")
            r.verb = Verb::LightsOff;
        else if (what == L"toggle")
            r.verb = Verb::LightsToggle;
        else if (what == L"status")
            r.verb = Verb::LightsStatus;
        else {
            p.why = "\"lights\" needs one of on, off, toggle or status";
            return p;
        }
    } else {
        const std::optional<int> value = words.size() == 2 ? Percent(words[1]) : std::nullopt;
        if (!value) {
            p.why = "\"brightness\" needs a number from 0 to 100";
            return p;
        }
        r.verb = Verb::Brightness;
        r.value = *value;
    }
    p.request = r;
    return p;
}

/// The list of scenes as it comes: the user's own, a line each, an empty line, the ready-made ones
struct Scenes
{
    std::wstring saved, ready;
};

inline Scenes Split(const std::wstring& text)
{
    if (!text.empty() && text[0] == L'\n')
        return { {}, text.substr(1) }; // none saved
    const size_t gap = text.find(L"\n\n");
    if (gap == std::wstring::npos)
        return { text, {} };
    return { text.substr(0, gap + 1), text.substr(gap + 2) };
}

/// Sends the request to this user's running Lightswitch, prints what comes back, and gives the exit code
int Run(const remote::Request& request);

} // namespace lights
