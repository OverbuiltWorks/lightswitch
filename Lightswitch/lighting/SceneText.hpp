// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
#ifndef LIGHTING_SCENETEXT_HPP_
#define LIGHTING_SCENETEXT_HPP_

/**
 * A saved scene as it is stored: text of one item a line, tab between its fields. Every version
 * skips the lines it doesn't know, so a scene of 0.13 and earlier is read here as it was (lighting
 * alone), and those versions apply the lighting of one saved here. No device and no registry in
 * here: the unit tests read and write scenes with exactly this.
 */
#include "KeyColors.hpp"
#include "Lighting.hpp"
#include "SceneParts.hpp"

#include "WinSdk.h"

#include <algorithm>
#include <array>
#include <cwchar>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace lighting {

inline std::wstring Widen(const std::string& s)
{
    if (s.empty())
        return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), nullptr, 0);
    std::wstring w(n, 0);
    MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), w.data(), n);
    return w;
}

inline std::string Narrow(const std::wstring& s)
{
    if (s.empty())
        return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, s.data(), int(s.size()), nullptr, 0, nullptr, nullptr);
    std::string r(n, 0);
    WideCharToMultiByte(CP_UTF8, 0, s.data(), int(s.size()), r.data(), n, nullptr, nullptr);
    return r;
}

inline Look Sanitize(Look l)
{
    l.brightness = std::clamp(l.brightness, 0, 100);
    if (l.effect == Effect::Off) { // (from before the Off choice went: dark, as it was)
        l.effect = Effect::Static;
        l.brightness = 0;
    }
    l.color &= 0xFFFFFF;
    l.color2 &= 0xFFFFFF;
    if (int(l.effect) < 0 || int(l.effect) >= int(Effect::Count))
        l.effect = Effect::Static;
    l.speed = std::clamp(l.speed, 1, 100);
    return l;
}

/// Look::level_only as it is stored, above the second color: earlier versions take only the color
/// from there, and show the look with the colors it had
inline constexpr uint32_t kLevelOnly = 0x01000000;

namespace preset_text {

inline std::wstring Escape(const std::wstring& s)
{
    std::wstring o;
    for (wchar_t c : s) {
        if (c == L'\\')
            o += L"\\\\";
        else if (c == L'\t')
            o += L"\\t";
        else if (c == L'\n')
            o += L"\\n";
        else if (c == L'\r')
            o += L"\\r";
        else
            o += c;
    }
    return o;
}

inline std::wstring Unescape(const std::wstring& s)
{
    std::wstring o;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] != L'\\' || i + 1 == s.size()) {
            o += s[i];
            continue;
        }
        wchar_t n = s[++i];
        o += n == L't' ? L'\t' : n == L'n' ? L'\n' : n == L'r' ? L'\r' : n;
    }
    return o;
}

inline std::wstring LookText(const Look& l)
{
    wchar_t b[64];
    swprintf(b, 64, L"%d\t%06X\t%d\t%d\t%06X", l.brightness, unsigned(l.color & 0xFFFFFF), int(l.effect), l.speed,
             unsigned((l.color2 & 0xFFFFFF) | (l.level_only ? kLevelOnly : 0)));
    return b;
}

inline bool ParseLook(const std::vector<std::wstring>& f, size_t at, Look& out)
{
    if (f.size() < at + 4)
        return false;
    Look l;
    l.brightness = _wtoi(f[at].c_str());
    l.color = uint32_t(wcstoul(f[at + 1].c_str(), nullptr, 16));
    l.effect = Effect(_wtoi(f[at + 2].c_str()));
    l.speed = _wtoi(f[at + 3].c_str());
    if (f.size() > at + 4) // (a scene saved before there was a second color has four fields)
        l.color2 = uint32_t(wcstoul(f[at + 4].c_str(), nullptr, 16));
    l.level_only = (l.color2 & kLevelOnly) != 0;
    out = Sanitize(l);
    return true;
}

inline std::vector<std::wstring> Split(const std::wstring& line)
{
    std::vector<std::wstring> f;
    size_t pos = 0;
    while (true) {
        size_t tab = line.find(L'\t', pos);
        f.push_back(Unescape(line.substr(pos, tab == std::wstring::npos ? std::wstring::npos : tab - pos)));
        if (tab == std::wstring::npos)
            break;
        pos = tab + 1;
    }
    return f;
}

} // namespace preset_text

/// What a preset holds
struct PresetData
{
    bool master = false;
    Look global;
    std::array<std::optional<Look>, GroupCount> groups;
    std::array<bool, GroupCount> adopted {}; ///< whose look came from a device's own brightness keys (earlier versions skip the line)
    std::map<std::string, Look> zone_look;
    std::map<std::string, bool> device_on, zone_on;
    std::map<std::string, std::wstring> device_mode;
    keycolors::InScene key_colors;
    /* Applied, it sets the looks and leaves the switches alone. The switches are written all the
     * same, as they were when it was saved: 0.11.1 and earlier skip this line and apply the scene
     * whole, and would switch off every device it didn't name. */
    bool looks_only = false;
    /* What else it changes, and whether it changes the lighting at all. One that doesn't has a first line
     * of its own and nothing of the lighting: 0.13 and earlier can't read such a scene and do nothing,
     * where they would else set lighting that nobody saved. */
    scene_parts::Parts parts;

    std::wstring Encode() const
    {
        using namespace preset_text;
        if (!parts.lighting)
            return L"lightswitch-scene\t1\n" + scene_parts::Lines(parts, Escape);
        std::wstring t = L"lightswitch-preset\t1\n";
        t += L"master\t" + std::wstring(master ? L"1" : L"0") + L"\n";
        t += L"look\t" + LookText(global) + L"\n";
        if (looks_only)
            t += L"looksonly\t1\n";
        for (int g = 0; g < GroupCount; g++)
            if (groups[g])
                t += L"group\t" + std::wstring(GroupId(Group(g))) + L"\t" + LookText(*groups[g]) + L"\n";
        for (int g = 0; g < GroupCount; g++)
            if (groups[g] && adopted[g])
                t += L"adopted\t" + std::wstring(GroupId(Group(g))) + L"\n";
        for (const auto& [k, l] : zone_look)
            t += L"zonelook\t" + Escape(Widen(k)) + L"\t" + LookText(l) + L"\n";
        for (const auto& [k, on] : device_on)
            t += L"device\t" + Escape(Widen(k)) + (on ? L"\t1\n" : L"\t0\n");
        for (const auto& [k, on] : zone_on)
            t += L"zone\t" + Escape(Widen(k)) + (on ? L"\t1\n" : L"\t0\n");
        for (const auto& [k, m] : device_mode)
            t += L"mode\t" + Escape(Widen(k)) + L"\t" + Escape(m) + L"\n";
        t += key_colors.Lines([](const std::string& k) { return Escape(Widen(k)); });
        t += scene_parts::Lines(parts, Escape);
        return t;
    }

    bool Decode(const std::wstring& text)
    {
        using namespace preset_text;
        *this = PresetData();
        size_t pos = 0;
        bool header = false;
        while (pos < text.size()) {
            size_t end = text.find(L'\n', pos);
            std::wstring line = text.substr(pos, end == std::wstring::npos ? std::wstring::npos : end - pos);
            pos = end == std::wstring::npos ? text.size() : end + 1;
            auto f = Split(line);
            if (f.empty())
                continue;
            if (!header) {
                parts.lighting = f[0] == L"lightswitch-preset";
                if (!parts.lighting && f[0] != L"lightswitch-scene")
                    return false;
                header = true;
                continue;
            }
            if (scene_parts::Read(f, parts) || !parts.lighting)
                continue;
            Look l;
            if (f[0] == L"master" && f.size() >= 2)
                master = f[1] == L"1";
            else if (f[0] == L"look")
                ParseLook(f, 1, global), global.level_only = false;
            else if (f[0] == L"looksonly" && f.size() >= 2)
                looks_only = f[1] == L"1";
            else if (f[0] == L"group" && f.size() >= 2 && ParseLook(f, 2, l)) {
                for (int g = 0; g < GroupCount; g++)
                    if (f[1] == GroupId(Group(g)))
                        groups[g] = l;
            } else if (f[0] == L"adopted" && f.size() >= 2) {
                for (int g = 0; g < GroupCount; g++)
                    if (f[1] == GroupId(Group(g)))
                        adopted[g] = true;
            } else if (f[0] == L"zonelook" && f.size() >= 2 && ParseLook(f, 2, l))
                zone_look[Narrow(f[1])] = l;
            else if (f[0] == L"device" && f.size() >= 3)
                device_on[Narrow(f[1])] = f[2] == L"1";
            else if (f[0] == L"zone" && f.size() >= 3)
                zone_on[Narrow(f[1])] = f[2] == L"1";
            else if (f[0] == L"mode" && f.size() >= 3)
                device_mode[Narrow(f[1])] = f[2];
            else
                key_colors.Read(f, Narrow);
        }
        return header && parts.Any();
    }
};

} // namespace lighting

#endif // LIGHTING_SCENETEXT_HPP_
