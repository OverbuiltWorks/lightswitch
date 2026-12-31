// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
#ifndef REMOTETARGETS_HPP_
#define REMOTETARGETS_HPP_

/**
 * lsw's requests about the displays and the sound (common/RemoteControl.h): which display or device a
 * name means, what is set, and the states as text. In English, as all of lsw is. Only decides and
 * calls what it is handed, so the unit tests have displays and devices of their own.
 */
#include "Audio.hpp"
#include "Brightness.hpp"
#include "RemoteControl.h"
#include "SceneRun.hpp"

#include <algorithm>
#include <cwctype>
#include <string>
#include <vector>

namespace remote {

inline std::wstring InLowerCase(std::wstring s)
{
    for (wchar_t& c : s)
        c = wchar_t(towlower(c));
    return s;
}

/// Which of `names` a person means: the one of that name, else the only one with it as a part.
/// `several`: it fits more than one, and none is given.
inline std::optional<size_t> Meant(const std::vector<std::wstring>& names, const std::wstring& typed, bool& several)
{
    several = false;
    const std::wstring want = InLowerCase(typed);
    for (const bool whole : { true, false }) {
        std::optional<size_t> found;
        for (size_t i = 0; i < names.size(); i++) {
            const std::wstring name = InLowerCase(names[i]);
            if (whole ? name != want : name.find(want) == std::wstring::npos)
                continue;
            if (found) {
                several = true;
                return std::nullopt;
            }
            found = i;
        }
        if (found)
            return found;
    }
    return std::nullopt;
}

// ---- Displays ----

/// The control a brightness goes to: SDR content while HDR is on, else the display's own; null: none
inline const brightness::Control* MainControl(const brightness::DisplayState& d)
{
    return scene_run::CanSet(d.sdr) ? &d.sdr : scene_run::CanSet(d.backlight) ? &d.backlight : nullptr;
}

inline std::wstring DisplayLines(const std::vector<brightness::DisplayState>& displays)
{
    if (displays.empty())
        return L"  none found\n";
    std::wstring text;
    for (size_t i = 0; i < displays.size(); i++) {
        const auto& d = displays[i];
        text += L"  " + std::to_wstring(i + 1) + L"  " + d.name + L": ";
        const brightness::Control* c = MainControl(d);
        if (!c)
            text += L"brightness can't be set";
        else
            text += (c == &d.sdr ? L"SDR content " : L"brightness ") + (c->percent ? std::to_wstring(*c->percent) + L"%" : std::wstring(L"not known"));
        text += d.hdr_state == hdrctl::State::On ? L", HDR on\n" : d.hdr_state == hdrctl::State::Off ? L", HDR off\n" : L"\n";
    }
    return text;
}

/// `set`: (key, kind, percent). `which`: a number from DisplayLines or a name; empty: every display
template <typename Set> Answer SetDisplays(const std::vector<brightness::DisplayState>& displays, const std::wstring& which, int percent, Set set)
{
    std::vector<const brightness::DisplayState*> meant;
    if (which.empty()) {
        for (const auto& d : displays)
            meant.push_back(&d);
    } else if (which.size() <= 2 && which.find_first_not_of(L"0123456789") == std::wstring::npos) {
        const size_t n = size_t(_wtoi(which.c_str()));
        if (n < 1 || n > displays.size())
            return Answer::NoSuchTarget;
        meant.push_back(&displays[n - 1]);
    } else {
        std::vector<std::wstring> names;
        for (const auto& d : displays)
            names.push_back(d.name);
        bool several = false;
        const auto i = Meant(names, which, several);
        if (!i)
            return several ? Answer::SeveralTargets : Answer::NoSuchTarget;
        meant.push_back(&displays[*i]);
    }
    bool any = false;
    for (const auto* d : meant)
        if (const brightness::Control* c = MainControl(*d)) {
            set(d->key, c == &d->sdr ? brightness::Kind::SdrContent : brightness::Kind::Backlight, percent);
            any = true;
        }
    return any ? Answer::Done : Answer::NoSuchTarget;
}

// ---- Sound ----

inline std::wstring NameOf(const audio::Device& d) { return d.full_name.empty() ? d.name : d.full_name; }

inline std::wstring VolumeText(const audio::Device& d)
{
    return !d.has_volume ? std::wstring(L"volume not known") : L"volume " + std::to_wstring(d.volume) + L"%" + (d.muted ? L", muted" : L"");
}

/// A device a person can choose now: a headset that is switched off isn't, though Windows still lists it
template <typename Service> bool CanPlay(const audio::Device& d, const Service& service)
{
    return d.state == audio::State::Active && !service.SwitchedOff(d.id);
}

/// The default playback device in a line
template <typename Service> std::wstring AudioLine(const Service& service)
{
    const audio::Device* d = service.Default(audio::Flow::Output);
    return d ? NameOf(*d) + L", " + VolumeText(*d) : std::wstring(L"no playback device");
}

/// ... and the others that can be chosen
template <typename Service> std::wstring AudioLines(const Service& service)
{
    std::wstring text = L"Audio: " + AudioLine(service) + L"\n";
    std::wstring devices;
    for (const auto& d : service.Get().outputs)
        if (CanPlay(d, service) || d.default_audio)
            devices += (d.default_audio ? L"  * " : L"    ") + NameOf(d) + L"\n";
    return devices.empty() ? text : text + L"Playback devices (* the default)\n" + devices;
}

template <typename Service> Answer DoAudio(const Request& request, Service& service)
{
    auto done = [](bool ok) { return ok ? Answer::Done : Answer::TargetRefused; };
    if (request.verb == Verb::AudioDevice) {
        std::vector<std::wstring> ids, full, brief;
        for (const auto& d : service.Get().outputs)
            if (CanPlay(d, service)) {
                ids.push_back(d.id);
                full.push_back(NameOf(d));
                brief.push_back(InLowerCase(d.name));
            }
        bool several = false;
        auto i = Meant(full, request.name, several);
        if (!i) // ("Speakers" alone, where only one is called that)
            for (size_t n = 0; n < brief.size(); n++)
                if (brief[n] == InLowerCase(request.name) && std::count(brief.begin(), brief.end(), brief[n]) == 1)
                    i = n;
        if (!i)
            return several ? Answer::SeveralTargets : Answer::NoSuchTarget;
        const audio::Device* d = service.Find(ids[*i]);
        return done(d && (d->default_audio || service.SetDefault(ids[*i], audio::Role::Audio)));
    }
    const audio::Device* output = service.Default(audio::Flow::Output);
    if (!output)
        return Answer::NoSuchTarget;
    const std::wstring id = output->id; // (a change reads the devices anew)
    switch (request.verb) {
    case Verb::AudioVolume: return done(service.SetVolume(id, request.value));
    case Verb::AudioMute: return done(service.SetMute(id, true));
    case Verb::AudioUnmute: return done(service.SetMute(id, false));
    case Verb::AudioMuteToggle: return done(service.SetMute(id, !output->muted));
    default: return Answer::NotUnderstood;
    }
}

// ---- Scenes ----

/// What a scene changes, in words: "lighting, display (HDR on), audio (Speakers)"
inline std::wstring PartsText(const lighting::SceneContents& scene)
{
    std::wstring text;
    auto add = [&](const std::wstring& part) { text += (text.empty() ? L"" : L", ") + part; };
    if (scene.parts.lighting)
        add(scene.with_switches ? L"lighting" : L"lighting (colors only)");
    if (scene.parts.display)
        add(!scene.parts.display->hdr ? L"display" : *scene.parts.display->hdr ? L"display (HDR on)" : L"display (HDR off)");
    if (scene.parts.audio)
        add(L"audio (" + scene.parts.audio->name + L")");
    return text;
}

} // namespace remote

#endif // REMOTETARGETS_HPP_
