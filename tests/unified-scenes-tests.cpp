// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
/* Scenes that change the displays and the sound too (Lightswitch/lighting/SceneText.hpp,
 * SceneParts.hpp, SceneRun.hpp): that scenes from 0.13 and earlier are what they were, that nothing
 * is changed that wasn't ticked, and what is set, in which order, on displays and devices there aren't. */

#include "AudioReads.hpp"
#include "HdrWish.hpp"
#include "SceneRun.hpp"
#include "lighting/SceneText.hpp"

#include <cstdio>

namespace {

using namespace lighting;
using namespace scene_run;
using brightness::DisplayState;
using brightness::Kind;
using brightness::Method;
using hdrctl::State;

int failed = 0;

void Check(bool ok, const char* what)
{
    if (!ok) {
        failed++;
        std::printf("FAIL: unified scenes: %s\n", what);
    }
}

/// A scene as 0.13.2 writes it: everything it can hold
const wchar_t kFrom013[] = L"lightswitch-preset\t1\n"
                           L"master\t1\n"
                           L"look\t80\tFF7A1E\t0\t50\tFF0000\n"
                           L"group\tkeyboard\t40\t00FF00\t5\t30\t0000FF\n"
                           L"adopted\tkeyboard\n"
                           L"zonelook\torgb|board|header 1\t60\t123456\t3\t70\t1ABCDEF\n"
                           L"device\torgb|board\t1\n"
                           L"device\trazer|1532:02A5\t0\n"
                           L"zone\torgb|board|header 1\t1\n"
                           L"mode\torgb|board\tDirect\n"
                           L"keycolors\n";

void EarlierScenes()
{
    PresetData p;
    Check(p.Decode(kFrom013), "a scene of 0.13 is read");
    Check(p.parts == scene_parts::Parts {} && p.parts.lighting && !p.parts.display && !p.parts.audio, "it changes the lighting and nothing else");
    Check(p.master && p.global.brightness == 80 && p.global.color == 0xFF7A1E && p.groups[int(Group::Keyboard)] && p.groups[int(Group::Keyboard)]->effect == Effect::Gradient
              && p.adopted[int(Group::Keyboard)] && p.zone_look.at("orgb|board|header 1").level_only && p.device_on.at("orgb|board") && !p.device_on.at("razer|1532:02A5")
              && p.zone_on.size() == 1 && p.device_mode.at("orgb|board") == L"Direct" && p.key_colors.named && !p.looks_only,
          "with all its lighting as it was");
    Check(p.Encode() == kFrom013, "and written again it is the same to the letter");
    // As the window that updates it opens
    Now now;
    now.display.emplace().hdr = true;
    now.audio = AudioPart { L"id", L"Speakers", 40, false };
    const SceneContents saved { p.parts, !p.looks_only };
    const Choice boxes = FirstChoice(saved, now);
    Check(boxes == Choice { true, true, false, false }, "display and audio aren't ticked for it");
    Check(ContentsFor(boxes, now, saved).parts == scene_parts::Parts {}, "so updating it adds neither");

    Check(p.Decode(L"lightswitch-preset\t1\nmaster\t1\nlook\t50\t112233\t1\t50\nlooksonly\t1\n") && p.looks_only && p.parts.lighting && p.global.color2 == Look {}.color2,
          "one of colors only, from before there was a second color");
    Check(p.Decode(L"lightswitch-preset\t1\nsomething\tnew\nlook\t50\t112233\t1\t50\n") && p.global.brightness == 50, "a line nobody knows is skipped");
    Check(!p.Decode(L"") && !p.Decode(L"look\t50\t112233\t1\t50\n") && !p.Decode(L"another-program\t1\nmaster\t1\n"), "what is no scene isn't read as one");
}

SceneContents Whole()
{
    SceneContents c;
    c.parts.display = DisplayPart { true, { { L"\\\\?\\DISPLAY#DEL\t1", L"DELL\\U27\nX", 40, {} }, { L"b", L"\u4E2D", {}, 65 }, { L"c", L"", 0, 100 } } };
    c.parts.audio = AudioPart { L"{0.0.0.00000000}.{guid}", L"Speakers (Realtek\tAudio)", 35, false };
    return c;
}

void StoredAndRead()
{
    PresetData p, back;
    Check(p.Decode(kFrom013), "lighting to begin with");
    p.parts = Whole().parts;
    const std::wstring text = p.Encode();
    Check(back.Decode(text) && back.parts == p.parts && back.Encode() == text, "displays and sound come back as they were, whatever is in their names");
    Check(text.starts_with(kFrom013), "after the lighting, which 0.13 reads as ever and skips the rest");

    p.parts.lighting = false;
    const std::wstring without = p.Encode();
    Check(without.starts_with(L"lightswitch-scene\t1\n") && without.find(L"look\t") == std::wstring::npos && without.find(L"device\t") == std::wstring::npos,
          "without lighting there is none in it, and 0.13 can't take it for a scene of lighting");
    Check(back.Decode(without) && !back.parts.lighting && back.parts == p.parts && back.Encode() == without, "and it is read back");
    Check(back.Decode(L"lightswitch-scene\t1\nhdr\t0\nmaster\t1\nlook\t10\t000000\t0\t50\n") && !back.master && back.global == Look {}, "lighting in one of these isn't taken");
    Check(!back.Decode(L"lightswitch-scene\t1\n") && !back.Decode(L"lightswitch-scene\t1\naudio\t\t\t\t\n"), "one that changes nothing is none");

    // A settings file somebody else made
    std::wstring odd = L"lightswitch-preset\t1\nhdr\t2\nhdr\ndisplay\ta\tA\t101\t-1\ndisplay\ta\tA\t999999999999\tx\ndisplay\t\tA\t5\t5\ndisplay\tb\tB\t7\t-\n"
                       L"display\tb\tB\t9\t-\naudio\t\tx\t5\t0\naudio\ti\tn\t500\tyes\naudio\tj\tn\t5\t0\n";
    Check(back.Decode(odd) && back.parts.display && !back.parts.display->hdr && back.parts.display->levels == std::vector<DisplayLevel> { { L"b", L"B", 7, {} } }
              && back.parts.audio == AudioPart { L"i", L"n", {}, {} },
          "numbers and switches that aren't any are left out, and a display counts once");
    std::wstring many = L"lightswitch-scene\t1\n";
    for (int i = 0; i < 500; i++)
        many += L"display\tk" + std::to_wstring(i) + L"\tn\t5\t-\n";
    Check(back.Decode(many) && back.parts.display->levels.size() == scene_parts::most_displays, "no end of displays has one");
}

DisplayState Display(const wchar_t* key, State hdr, std::optional<int> backlight, std::optional<int> sdr)
{
    DisplayState d;
    d.key = d.name = key;
    d.hdr_state = hdr;
    if (backlight)
        d.backlight = { Method::DDC, backlight, hdr != State::On };
    if (sdr)
        d.sdr = { Method::SdrWhite, sdr, hdr == State::On };
    return d;
}

void TakenFromNow()
{
    auto part = TakeDisplays({ Display(L"a", State::On, 80, 30), Display(L"b", State::Unavailable, 55, {}), Display(L"v", State::Unavailable, {}, {}) });
    Check(part && part->hdr == true && part->levels == std::vector<DisplayLevel> { { L"a", L"a", {}, 30 }, { L"b", L"b", 55, {} } },
          "each display's brightness that applies now, and HDR");
    part = TakeDisplays({ Display(L"a", State::On, 80, 30), Display(L"b", State::Off, 55, 20) });
    Check(part && !part->hdr && part->levels.size() == 2, "HDR on for some only isn't kept");
    part = TakeDisplays({ Display(L"a", State::Unavailable, 80, {}) });
    Check(part && !part->hdr, "nor where no display has it");
    Check(!TakeDisplays({}) && !TakeDisplays({ Display(L"v", State::Unavailable, {}, {}) }), "nothing to set, nothing to keep");
    audio::Device d;
    d.id = L"id", d.name = L"Speakers", d.full_name = L"Speakers (Realtek)", d.has_volume = true, d.volume = 35, d.muted = true;
    Check(TakeAudio(&d) == AudioPart { L"id", L"Speakers (Realtek)", 35, true } && !TakeAudio(nullptr), "the default device and its volume");
    d.has_volume = false;
    Check(TakeAudio(&d) == AudioPart { L"id", L"Speakers (Realtek)", {}, {} }, "a volume that can't be read isn't made up");

    // What is ticked, and nothing else
    Now now { DisplayPart { false, {} }, AudioPart { L"id", L"n", 5, false }, true };
    Check(FirstChoice(std::nullopt, now) == Choice { true, true, false, false }, "a new scene: the lighting, and the rest is for the user to tick");
    now.lights = false;
    Check(!FirstChoice(std::nullopt, now).lighting, "without lights there is nothing ticked");
    for (int bits = 0; bits < 8; bits++) {
        const Choice c { bool(bits & 1), true, bool(bits & 2), bool(bits & 4) };
        const auto parts = ContentsFor(c, now, std::nullopt).parts;
        Check(parts.lighting == c.lighting && parts.display.has_value() == c.display && parts.audio.has_value() == c.audio && parts.Any() == c.Any(), "what is ticked is in it");
    }
    const auto saved = Whole();
    Check(ContentsFor({ true, true, true, true }, {}, saved).parts == saved.parts, "a display or device that isn't there now stays as the scene has it");
    Check(!ContentsFor({ true, true, false, false }, {}, saved).parts.display, "but not once it is unticked");
}

void DisplaysOnTheirWay()
{
    using Level = Displays::Level;
    using Levels = std::vector<Level>;
    const DisplayPart to_hdr { true, { { L"a", L"a", {}, 60 }, { L"b", L"b", 25, {} } } };
    const std::vector sdr_now { Display(L"a", State::Off, 80, 30), Display(L"b", State::Unavailable, 55, {}) };
    const std::vector hdr_now { Display(L"a", State::On, 80, 30), Display(L"b", State::Unavailable, 55, {}) };

    Displays d;
    Check(!d.Waiting() && d.Take({ hdr_now, State::On, false, 0 }).levels.empty(), "no scene, nothing to do");
    d.Start(to_hdr, 1000);
    auto due = d.Take({ sdr_now, State::Off, false, 1000 });
    Check(due.hdr == true && due.levels.empty(), "HDR first");
    Check(!Displays::Lacks(to_hdr, { sdr_now, State::Off, false, 1000 }), "with everything there");
    due = d.Take({ sdr_now, State::Off, true, 1500 });
    Check(!due.hdr && due.levels.empty(), "waited for while it switches");
    due = d.Take({ sdr_now, State::On, false, 3000 });
    Check(!due.hdr && due.levels == Levels { { L"b", Kind::Backlight, 25 } }, "a display without HDR at once, one whose list is from before not yet");
    due = d.Take({ hdr_now, State::On, false, 5000 });
    Check(due.levels == Levels { { L"a", Kind::SdrContent, 60 } } && !d.Waiting(), "then its SDR brightness, and that is all");
    Check(d.Take({ hdr_now, State::On, false, 6000 }).levels.empty(), "nothing is set twice: what the user sets afterwards stays");

    d.Start(to_hdr, 1000);
    due = d.Take({ hdr_now, State::On, false, 1000 });
    Check(!due.hdr && due.levels.size() == 2 && !d.Waiting(), "HDR on already: everything at once");

    d.Start(to_hdr, 1000);
    d.Take({ sdr_now, State::Off, false, 1000 });
    due = d.Take({ sdr_now, State::Off, false, 3000 });
    Check(!due.hdr && due.levels.empty(), "Windows refused: not asked again and again, and no brightness meant for HDR is set without it");
    d.Take({ sdr_now, State::Off, false, 1000 + Displays::patience });
    Check(!d.Waiting() && d.Take({ hdr_now, State::On, false, 90000 }).levels.empty(), "given up after a while, for good");

    const DisplayPart levels_only { {}, { { L"a", L"a", 40, {} } } };
    d.Start(levels_only, 0);
    due = d.Take({ sdr_now, State::Off, false, 0 });
    Check(!due.hdr && due.levels == Levels { { L"a", Kind::Backlight, 40 } }, "a scene without HDR never switches it");
    d.Start(levels_only, 0);
    Check(d.Take({ {}, State::Unavailable, false, 0 }).levels.empty() && d.Waiting() && d.Take({ sdr_now, State::Off, false, 8000 }).levels.size() == 1,
          "at the start of the program: once the displays are found");
    d.Start(to_hdr, 0);
    d.Start(levels_only, 100);
    due = d.Take({ sdr_now, State::Off, false, 100 });
    Check(!due.hdr && due.levels.size() == 1 && !d.Waiting(), "the next scene takes the place of one still on its way");
    d.Start({ true, {} }, 0);
    Check(!d.Take({ sdr_now, State::Unavailable, false, 0 }).hdr && d.Take({ sdr_now, State::Off, false, 4000 }).hdr == true, "a monitor that is waking up is waited for");

    Check(Displays::Lacks(levels_only, { {}, State::Off, false, 0 }) && Displays::Lacks(levels_only, { hdr_now, State::On, false, 0 }), "a display that is gone, or can't be set now");
    Check(Displays::Lacks({ true, {} }, { sdr_now, State::Unavailable, false, 0 }) && !Displays::Lacks({ false, {} }, { sdr_now, State::Unavailable, false, 0 }),
          "HDR where there is none; to have it off is no trouble");

    // HDR on already, and a display that isn't connected keeps the scene waiting: HDR switched by hand meanwhile
    // stays as the user has it
    for (const bool want : { true, false }) {
        const State as_wanted = want ? State::On : State::Off, other = want ? State::Off : State::On;
        const std::vector as_it_is { Display(L"a", as_wanted, 80, 30) }, by_hand { Display(L"a", other, 80, 30) };
        const DisplayPart part { want, { { L"a", L"a", {}, {} }, { L"gone", L"gone", 50, {} } } };
        d.Start(part, 0);
        Check(!d.Take({ as_it_is, as_wanted, false, 0 }).hdr && d.Waiting(), "HDR as the scene wants it, and a display to wait for");
        bool again = false;
        for (uint64_t tick = 1000; tick < 40000; tick += 1000)
            again |= d.Take({ by_hand, other, false, tick }).hdr.has_value();
        Check(!again, "HDR switched by hand after it: not switched back");
    }

    // Two monitors, HDR on for one of them: Windows says of the PC that it is on
    const std::vector one_of_two { Display(L"a", State::On, 80, 30), Display(L"b", State::Off, 55, 20) }, both { Display(L"a", State::On, 80, 30), Display(L"b", State::On, 55, 20) };
    const DisplayPart on_both { true, { { L"a", L"a", {}, 60 }, { L"b", L"b", {}, 70 } } };
    Check(!Displays::Lacks(on_both, { one_of_two, State::On, false, 0 }), "nothing is missing: the other one can have it too");
    d.Start(on_both, 0);
    due = d.Take({ one_of_two, State::On, false, 0 });
    Check(due.hdr == true && due.levels.empty(), "so it is switched on for the other");
    due = d.Take({ both, State::On, false, 4000 });
    Check(!due.hdr && due.levels.size() == 2 && !d.Waiting(), "and both get their brightness");
    d.Start(on_both, 0);
    d.Take({ one_of_two, State::On, false, 0 });
    due = d.Take({ one_of_two, State::On, false, 4000 });
    Check(!due.hdr && due.levels == Levels { { L"a", Kind::SdrContent, 60 } }, "Windows refused it for that one: asked once, and the first has its brightness all the same");
    d.Start({ false, {} }, 0);
    Check(d.Take({ one_of_two, State::On, false, 0 }).hdr == false, "a scene with HDR off takes it from the one that has it");

    // A switch refused on the lock screen waits for the desktop: not after a scene wanted it as it is
    hdr_wish::Wish wish;
    wish.Asked(false);
    Check(wish.Finished(false, false, false) && wish.Waits(), "a switch that waits");
    wish.Drop();
    Check(!wish.Waits() && !wish.Look(State::On, true), "dropped");
}

/// Playback devices there aren't; notes what is done to them, in order
struct Sound
{
    std::vector<audio::Device> devices;
    std::wstring did;
    bool refuses_default = false, only_as_default = false, off = false;

    Sound()
    {
        for (const wchar_t* id : { L"s", L"h" }) {
            audio::Device d;
            d.id = d.name = id;
            d.has_volume = true;
            d.volume = 50;
            d.default_audio = *id == L's';
            devices.push_back(d);
        }
    }
    audio::Device* At(const std::wstring& id)
    {
        for (auto& d : devices)
            if (d.id == id)
                return &d;
        return nullptr;
    }
    const audio::Device* Find(const std::wstring& id) { return At(id); }
    bool SwitchedOff(const std::wstring&) const { return off; }
    bool SetDefault(const std::wstring& id, audio::Role)
    {
        did += L"default ";
        if (refuses_default)
            return false;
        // (the list is read anew: nothing found in it before is good any more)
        std::vector<audio::Device> again = devices;
        for (auto& d : again)
            d.default_audio = d.id == id;
        devices = std::move(again);
        return true;
    }
    bool SetVolume(const std::wstring& id, int percent)
    {
        if (only_as_default && !At(id)->default_audio)
            return false;
        did += L"volume ";
        At(id)->volume = percent;
        return true;
    }
    bool SetMute(const std::wstring& id, bool on)
    {
        did += on ? L"mute " : L"unmute ";
        At(id)->muted = on;
        return true;
    }
};

void SoundSet()
{
    const AudioPart part { L"h", L"Headphones", 20, false };
    Sound s;
    Check(SetAudio(part, s) && s.did == L"volume default " && s.At(L"h")->default_audio && s.At(L"h")->volume == 20 && s.At(L"s")->volume == 50,
          "the volume before the sound goes there, and no other device's");
    s.did.clear();
    Check(SetAudio(part, s) && s.did.empty(), "all of it so already: nothing is touched");
    s.At(L"h")->muted = true, s.At(L"h")->volume = 90, s.did.clear();
    Check(SetAudio(part, s) && s.did == L"volume unmute ", "quiet first, then heard");
    s = {};
    Check(SetAudio({ L"h", L"", 100, true }, s) && s.did == L"mute volume default ", "muted before it is turned up");
    s = {};
    s.only_as_default = true;
    Check(SetAudio(part, s) && s.did == L"default volume " && s.At(L"h")->volume == 20, "a headset that takes a volume only as the default");
    s = {};
    Check(SetAudio({ L"h", L"", {}, {} }, s) && s.did == L"default ", "no volume in the scene: as it is");
    s = {};
    s.refuses_default = true;
    Check(!SetAudio(part, s), "Windows refuses: said so");
    for (int how = 0; how < 4; how++) {
        s = {};
        if (how == 0)
            s.devices.pop_back();
        else if (how == 1)
            s.At(L"h")->state = audio::State::Unplugged;
        else if (how == 2)
            s.off = true;
        else
            s.At(L"h")->flow = audio::Flow::Input;
        Check(!SetAudio(part, s) && s.did.empty(), "a device that isn't there: nothing is changed, least of all another one's volume");
    }
}

/// HDR switched by hand while the scene still waits for a monitor with HDR to wake up
void ByHand()
{
    Displays d;
    const std::vector off { Display(L"a", State::Off, 80, 30) };
    d.Start({ true, {} }, 0);
    Check(!d.Take({ {}, State::Unavailable, false, 0 }).hdr && d.Waiting(), "a monitor to wait for");
    d.HdrByHand();
    Check(!d.Take({ off, State::Off, false, 3000 }).hdr, "switched by hand meanwhile: that stands");
}

/// The part of a scene that is done at once, also in the middle of a message lsw waits for
void AtOnce()
{
    struct Late : Sound
    {
        bool owed = false;
        bool ReadOwed() const { return owed; }
    } s;
    scene_parts::Parts parts;
    parts.display = DisplayPart { true, { { L"a", L"a", {}, 60 } } };
    parts.audio = AudioPart { L"h", L"Headphones", 20, false };
    const std::vector displays { Display(L"a", State::Off, 80, 30) };
    Displays d;
    const Displays::Seen now { displays, State::Off, false, 1000 };
    Begun b = Begin(parts, &s, d, now, true);
    Check(b.all && !b.again && s.At(L"h")->default_audio && s.At(L"h")->volume == 20, "the sound is set");
    Check(d.Waiting() && d.Take(now).hdr == true, "HDR isn't: it is still to be switched, from the message loop");
    Late in_message;
    in_message.owed = true;
    b = Begin(parts, &in_message, d, now, true);
    Check(b.all && b.again == parts.audio, "devices still to be read: the sound is set once more after it");
    parts.audio->id = L"gone";
    Check(!Begin(parts, &s, d, now, true).all && d.Waiting(), "a device that isn't there is told, and the displays go on");
    parts.audio.reset();
    parts.display->levels.push_back({ L"gone", L"", 5, {} });
    Check(!Begin(parts, &s, d, now, true).all && Begin(parts, &s, d, now, false).all, "a display that isn't there counts only once they have been detected");
    parts.display.reset();
    parts.audio = AudioPart { L"h", L"", {}, {} };
    Check(!Begin(parts, static_cast<Late*>(nullptr), d, now, true).all, "no sound at all");
}

/// When everything about the sound devices is read anew
void WhenRead()
{
    audio::Reads reads;
    Check(reads.May(false) && !reads.Owed(), "any time");
    {
        const audio::Reads::Scope outer(reads);
        Check(!reads.May(false) && reads.Owed(), "not while something goes through them");
        {
            const audio::Reads::Scope inner(reads);
        }
        Check(!reads.May(false), "nor when only the inner one of two has ended");
    }
    Check(reads.Owed() && reads.May(false) && !reads.Owed(), "after it, what was owed");
    Check(!reads.May(true) && reads.Owed(), "nor while another program waits for an answer");
}

} // namespace

int UnifiedScenesTests()
{
    ByHand();
    AtOnce();
    WhenRead();
    EarlierScenes();
    StoredAndRead();
    TakenFromNow();
    DisplaysOnTheirWay();
    SoundSet();
    return failed;
}
