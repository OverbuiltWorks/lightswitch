// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
#ifndef SCENERUN_HPP_
#define SCENERUN_HPP_

/**
 * A scene's displays and sound (lighting/SceneParts.hpp) on this PC: taken from what is set now when
 * the scene is saved, and set again when it comes on. Decides only; the main window (App.cpp) does
 * what comes out of it, so the unit tests have displays and sound devices of their own.
 */
#include "Audio.hpp"
#include "Brightness.hpp"
#include "lighting/Lighting.hpp"
#include "lighting/SceneParts.hpp"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace scene_run {

using lighting::scene_parts::AudioPart;
using lighting::scene_parts::DisplayLevel;
using lighting::scene_parts::DisplayPart;

inline bool CanSet(const brightness::Control& c) { return c.method != brightness::Method::None && c.applies; }

/// The displays as they are now; nothing when there is none a scene could set
inline std::optional<DisplayPart> TakeDisplays(const std::vector<brightness::DisplayState>& displays)
{
    DisplayPart part;
    bool on = false, off = false;
    for (const auto& d : displays) {
        on |= d.hdr_state == hdrctl::State::On;
        off |= d.hdr_state == hdrctl::State::Off;
        DisplayLevel level { d.key, d.name, {}, {} };
        if (CanSet(d.backlight))
            level.backlight = d.backlight.percent;
        if (CanSet(d.sdr))
            level.sdr = d.sdr.percent;
        if ((level.backlight || level.sdr) && part.levels.size() < lighting::scene_parts::most_displays)
            part.levels.push_back(std::move(level));
    }
    // (on for some only: HDR is switched for all of them, so that couldn't be brought back)
    if (on != off)
        part.hdr = on;
    return part.Empty() ? std::nullopt : std::optional(std::move(part));
}

/// The default playback device as it is now; nothing when there is none
inline std::optional<AudioPart> TakeAudio(const audio::Device* output)
{
    if (!output || output->id.empty())
        return std::nullopt;
    AudioPart part { output->id, output->full_name.empty() ? output->name : output->full_name, {}, {} };
    if (output->has_volume) {
        part.volume = std::clamp(output->volume, 0, 100);
        part.muted = output->muted;
    }
    return part;
}

/// What a scene saved now would hold besides the lighting; nothing where there is nothing to set
struct Now
{
    std::optional<DisplayPart> display;
    std::optional<AudioPart> audio;
    bool lights = true; ///< this PC has, or has had, lighting
};

/// What is ticked in the window that saves a scene
struct Choice
{
    bool lighting = true, switches = true, display = false, audio = false;
    bool Any() const { return lighting || display || audio; }
    bool operator==(const Choice&) const = default;
};

/// How the boxes are at first: for a new scene (no `saved`) the lighting alone, as ever; for a saved
/// one, what it changes. One from 0.13 or earlier changes the lighting alone.
inline Choice FirstChoice(const std::optional<lighting::SceneContents>& saved, const Now& now)
{
    if (saved)
        return { saved->parts.lighting, saved->with_switches, saved->parts.display.has_value(), saved->parts.audio.has_value() };
    return { now.lights, true, false, false };
}

/// The scene to save: what is ticked, as it is now. What can't be read just now (a monitor that is
/// off) stays as the scene had it.
inline lighting::SceneContents ContentsFor(const Choice& choice, const Now& now, const std::optional<lighting::SceneContents>& saved)
{
    lighting::SceneContents contents;
    contents.with_switches = choice.switches;
    contents.parts.lighting = choice.lighting;
    if (choice.display)
        contents.parts.display = now.display ? now.display : saved ? saved->parts.display : std::nullopt;
    if (choice.audio)
        contents.parts.audio = now.audio ? now.audio : saved ? saved->parts.audio : std::nullopt;
    return contents;
}

/**
 * Makes the scene's playback device the default, at its volume. False when it isn't there (then nothing
 * is changed: its volume is not for another device) or Windows refused some of it.
 */
template <typename Service> bool SetAudio(const AudioPart& part, Service& service)
{
    const audio::Device* device = service.Find(part.id);
    if (!device || device->flow != audio::Flow::Output || device->state != audio::State::Active || service.SwitchedOff(part.id))
        return false;
    auto level = [&] {
        const audio::Device* now = service.Find(part.id);
        if (!now)
            return false;
        // (silence first, sound last: nothing is loud in between)
        const bool mute = part.muted && *part.muted != now->muted, volume = part.volume && (!now->has_volume || *part.volume != now->volume);
        bool ok = true;
        if (mute && *part.muted)
            ok &= service.SetMute(part.id, true);
        if (volume)
            ok &= service.SetVolume(part.id, *part.volume);
        if (mute && !*part.muted)
            ok &= service.SetMute(part.id, false);
        return ok;
    };
    if (device->default_audio)
        return level();
    // Before the sound goes to it, and looked at again after: a headset whose volume is another program's
    // takes it only as the default device
    level();
    return service.SetDefault(part.id, audio::Role::Audio) && level();
}

/**
 * A scene's displays on their way. HDR first, as it decides which brightness a display has; switching it
 * takes seconds, and the displays are detected anew after it. A brightness is set once its display has that
 * control, and given up when that takes too long.
 */
class Displays
{
public:
    static constexpr uint64_t patience = 30000; ///< milliseconds

    struct Level
    {
        std::wstring key;
        brightness::Kind kind = brightness::Kind::Backlight;
        int percent = 0;
        bool operator==(const Level&) const = default;
    };
    struct Seen
    {
        const std::vector<brightness::DisplayState>& displays;
        hdrctl::State hdr = hdrctl::State::Unavailable;
        bool switching = false; ///< HDR is being switched
        uint64_t tick = 0;
    };
    struct Due
    {
        std::optional<bool> hdr; ///< to be switched to this now
        std::vector<Level> levels;
    };

    /// A scene comes on: what is left of one before it is dropped. Due is to be asked next.
    void Start(const DisplayPart& part, uint64_t tick)
    {
        hdr = part.hdr;
        asked = false;
        until = tick + patience;
        levels.clear();
        for (const DisplayLevel& d : part.levels) {
            if (d.backlight)
                levels.push_back({ d.key, brightness::Kind::Backlight, *d.backlight });
            if (d.sdr)
                levels.push_back({ d.key, brightness::Kind::SdrContent, *d.sdr });
        }
    }

    /// HDR is as the scene wants it on every display that has it. (Windows' state of the PC says "on" when it is
    /// on for any of them.)
    static bool HdrMatches(bool want, const Seen& now)
    {
        if ((now.hdr == hdrctl::State::On) != want)
            return false;
        return !want || std::none_of(now.displays.begin(), now.displays.end(), [](const auto& d) { return d.hdr_state == hdrctl::State::Off; });
    }

    /// Whether something the scene names can't be had with the displays there are
    static bool Lacks(const DisplayPart& part, const Seen& now)
    {
        if (part.hdr == true && now.hdr == hdrctl::State::Unavailable && !now.switching)
            return true;
        const bool settled = !now.switching && (!part.hdr || HdrMatches(*part.hdr, now));
        return std::any_of(part.levels.begin(), part.levels.end(), [&](const DisplayLevel& want) {
            const auto* d = Find(now.displays, want.key);
            // (which control it has is known once HDR is as the scene wants it)
            return !d || (settled && ((want.backlight && !CanSet(d->backlight)) || (want.sdr && !CanSet(d->sdr))));
        });
    }

    bool Waiting() const { return hdr || !levels.empty(); }

    /// HDR was switched some other way since the scene came on: that stands, whatever is still to come
    void HdrByHand() { asked = true; }

    /// What can be done now: asked at the start, and whenever the displays or HDR have changed
    Due Take(const Seen& now)
    {
        Due due;
        if (now.tick >= until) {
            hdr.reset();
            levels.clear();
        }
        if (!Waiting() || now.switching)
            return due;
        if (hdr && !HdrMatches(*hdr, now)) {
            // (no display with HDR: it may be a monitor waking up)
            if (!asked && now.hdr != hdrctl::State::Unavailable) {
                asked = true;
                due.hdr = hdr;
                return due;
            }
            // (on for some: those get their brightness, and one that was refused doesn't hold them up)
            if (*hdr != (now.hdr == hdrctl::State::On))
                return due;
        }
        // As the scene wants it: from here on it is the user's to change, even while a display is waited for
        if (now.hdr != hdrctl::State::Unavailable)
            asked = true;
        std::erase_if(levels, [&](const Level& l) {
            const auto* d = Find(now.displays, l.key);
            // (a list from before HDR was switched says what the display had then)
            if (!d || !CanSet(d->Of(l.kind)) || (hdr && d->hdr_state != hdrctl::State::Unavailable && (d->hdr_state == hdrctl::State::On) != *hdr))
                return false;
            due.levels.push_back(l);
            return true;
        });
        if (levels.empty())
            hdr.reset();
        return due;
    }

private:
    std::optional<bool> hdr; ///< the state the levels are for
    bool asked = false;      ///< it has been switched once, or was so already: never again for this scene
    uint64_t until = 0;
    std::vector<Level> levels;

    static const brightness::DisplayState* Find(const std::vector<brightness::DisplayState>& displays, const std::wstring& key)
    {
        const auto it = std::find_if(displays.begin(), displays.end(), [&](const auto& d) { return d.key == key; });
        return it != displays.end() ? &*it : nullptr;
    }
};

/// What Begin did
struct Begun
{
    bool all = true;                ///< everything the scene names is there
    std::optional<AudioPart> again; ///< the sound, to be set once more after the devices have been read anew
};

/**
 * What of a scene is done at once: the sound is set, and what the displays need is noted in `displays`. A
 * scene may come on in the middle of a message that lsw waits for, so nothing here switches HDR, draws, or
 * talks to the taskbar: that follows from the message loop (Displays::Take, SetAudio with `again`).
 * `known`: the displays have been detected, so one that isn't there is missing.
 */
template <typename Service>
Begun Begin(const lighting::scene_parts::Parts& parts, Service* sound, Displays& displays, const Displays::Seen& now, bool known)
{
    Begun begun;
    if (parts.audio) {
        begun.all = sound && SetAudio(*parts.audio, *sound);
        // (whose volume a headset takes is seen only when the devices are read)
        if (sound && sound->ReadOwed())
            begun.again = parts.audio;
    }
    if (parts.display) {
        begun.all &= !known || !Displays::Lacks(*parts.display, now);
        displays.Start(*parts.display, now.tick);
    }
    return begun;
}

} // namespace scene_run

#endif // SCENERUN_HPP_
