// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
#ifndef LIGHTING_SCENEPARTS_HPP_
#define LIGHTING_SCENEPARTS_HPP_

/**
 * What a saved scene may change besides the lighting: the displays and the sound. Each is there only
 * when it was ticked when the scene was saved; a scene from 0.13 or earlier has neither. What these
 * mean on this PC, and carrying them out, is in SceneRun.hpp.
 */
#include <algorithm>
#include <cwchar>
#include <optional>
#include <string>
#include <vector>

namespace lighting::scene_parts {

/// One display's brightness: the control or controls it had when the scene was saved
struct DisplayLevel
{
    std::wstring key;  ///< brightness::DisplayState::key
    std::wstring name; ///< to say which one is missing
    std::optional<int> backlight, sdr; ///< percent
    bool operator==(const DisplayLevel&) const = default;
};

struct DisplayPart
{
    std::optional<bool> hdr; ///< nothing: as it is (no display had it, or only some had it on)
    std::vector<DisplayLevel> levels;
    bool Empty() const { return !hdr && levels.empty(); }
    bool operator==(const DisplayPart&) const = default;
};

/// The playback device to make the default, and how loud
struct AudioPart
{
    std::wstring id, name;
    std::optional<int> volume; ///< percent; nothing: it couldn't be read
    std::optional<bool> muted;
    bool operator==(const AudioPart&) const = default;
};

/// What a scene changes. (With `lighting` alone it is what every scene was up to 0.13.)
struct Parts
{
    bool lighting = true;
    std::optional<DisplayPart> display;
    std::optional<AudioPart> audio;
    bool Any() const { return lighting || display || audio; }
    bool operator==(const Parts&) const = default;
};

/// (far more than a PC has; a scene's text may have come with somebody else's settings file)
inline constexpr size_t most_displays = 32;

namespace detail {

inline std::wstring Number(const std::optional<int>& v) { return v ? std::to_wstring(*v) : std::wstring(L"-"); }

/// 0 to 100 written in digits, else nothing
inline std::optional<int> Percent(const std::wstring& s)
{
    if (s.empty() || s.size() > 3 || s.find_first_not_of(L"0123456789") != std::wstring::npos)
        return std::nullopt;
    const int v = _wtoi(s.c_str());
    return v <= 100 ? std::optional(v) : std::nullopt;
}

inline std::optional<bool> Switch(const std::wstring& s)
{
    return s == L"1" ? std::optional(true) : s == L"0" ? std::optional(false) : std::nullopt;
}

} // namespace detail

/// The lines of a scene's text that hold these. `text`: a string as it goes into a field
template <typename Text> std::wstring Lines(const Parts& parts, Text text)
{
    using namespace detail;
    std::wstring out;
    if (parts.display) {
        if (parts.display->hdr)
            out += *parts.display->hdr ? L"hdr\t1\n" : L"hdr\t0\n";
        for (const DisplayLevel& d : parts.display->levels)
            out += L"display\t" + text(d.key) + L"\t" + text(d.name) + L"\t" + Number(d.backlight) + L"\t" + Number(d.sdr) + L"\n";
    }
    if (parts.audio) {
        const AudioPart& a = *parts.audio;
        out += L"audio\t" + text(a.id) + L"\t" + text(a.name) + L"\t" + Number(a.volume) + L"\t" + (!a.muted ? L"-" : *a.muted ? L"1" : L"0") + L"\n";
    }
    return out;
}

/// One line's fields; false when it is none of these. A line that makes no sense is left out.
inline bool Read(const std::vector<std::wstring>& f, Parts& parts)
{
    using namespace detail;
    if (f[0] == L"hdr") {
        if (const auto on = f.size() >= 2 ? Switch(f[1]) : std::nullopt) {
            if (!parts.display)
                parts.display.emplace();
            parts.display->hdr = on;
        }
        return true;
    }
    if (f[0] == L"display") {
        if (f.size() < 5 || f[1].empty())
            return true;
        DisplayLevel d { f[1], f[2], Percent(f[3]), Percent(f[4]) };
        if (!d.backlight && !d.sdr)
            return true;
        if (!parts.display)
            parts.display.emplace();
        auto& levels = parts.display->levels;
        // (one display, one line)
        if (levels.size() < most_displays && std::none_of(levels.begin(), levels.end(), [&](const DisplayLevel& l) { return l.key == d.key; }))
            levels.push_back(std::move(d));
        return true;
    }
    if (f[0] == L"audio") {
        if (f.size() >= 5 && !f[1].empty() && !parts.audio)
            parts.audio = AudioPart { f[1], f[2], Percent(f[3]), Switch(f[4]) };
        return true;
    }
    return false;
}

} // namespace lighting::scene_parts

#endif // LIGHTING_SCENEPARTS_HPP_
