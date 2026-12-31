// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
/* What lsw may ask of the running Lightswitch (common/RemoteControl.h, lsw/Lights.h): a command
 * line's words, and that nothing but a whole, sensible request is taken. The window tests send one
 * to a message-only window of this process and get the answer back the way lsw does; the second goes
 * through all of Lightswitch's side (Remote.cpp), with an engine, displays and sound there aren't: the
 * services' functions that it calls are defined here, in place of the real ones. */

#include "../lsw/Lights.h"
#include "AudioReads.hpp"
#include "Remote.hpp"
#include "RemoteTargets.hpp"
#include "SceneRun.hpp"
#include "lighting/ReadyScenes.hpp"

#include <cstdio>
#include <thread>

// ---- The services as Remote.cpp sees them: what was asked of them is noted

namespace {
std::wstring noted; ///< what was done to the services, in order
}

struct audio::Service::Impl
{
    Snapshot now;
    Reads reads;
    std::set<std::wstring> off;
    Device* Find(const std::wstring& id)
    {
        for (auto& d : now.outputs)
            if (d.id == id)
                return &d;
        return nullptr;
    }
};
audio::Service::Service(HWND, UINT) : impl(std::make_unique<Impl>()) { }
audio::Service::~Service() = default;
const audio::Snapshot& audio::Service::Get() const { return impl->now; }
bool audio::Service::SwitchedOff(const std::wstring& id) const { return impl->off.contains(id); }
bool audio::Service::ReadOwed() const { return impl->reads.Owed(); }
const audio::Device* audio::Service::Find(const std::wstring& id) const { return impl->Find(id); }
const audio::Device* audio::Service::Default(Flow, Role) const
{
    for (const auto& d : impl->now.outputs)
        if (d.default_audio)
            return &d;
    return nullptr;
}
bool audio::Service::SetDefault(const std::wstring& id, Role)
{
    // (as the real one decides whether everything may be read anew)
    noted += L"default:" + id + (impl->reads.May(InSendMessageEx(nullptr) != ISMEX_NOSEND) ? L",read " : L" ");
    for (auto& d : impl->now.outputs)
        d.default_audio = d.id == id;
    return true;
}
bool audio::Service::SetVolume(const std::wstring& id, int percent)
{
    noted += id + L"=" + std::to_wstring(percent) + L" ";
    impl->Find(id)->volume = percent;
    return true;
}
bool audio::Service::SetMute(const std::wstring& id, bool mute)
{
    noted += id + (mute ? L"- " : L"+ ");
    impl->Find(id)->muted = mute;
    return true;
}

struct brightness::Service::Worker
{
};
brightness::Service::Service(HWND w, UINT m, bool r) : notify_wnd(w), notify_msg(m), remember(r) { ready = true; }
brightness::Service::~Service() = default;
std::vector<brightness::DisplayState> brightness::Service::GetState() const
{
    DisplayState a, b;
    a.key = L"a", a.name = L"Left", a.backlight = { Method::DDC, 40 }, a.hdr_state = hdrctl::State::Off;
    b.key = L"b", b.name = L"Right", b.backlight = { Method::DDC, 60 };
    return { a, b };
}
bool brightness::Service::IsReady() const { return ready; }
void brightness::Service::SetBrightness(const std::wstring& key, Kind, int percent) { noted += key + L"=" + std::to_wstring(percent) + L" "; }

namespace net {
class Manager
{
};
}
struct lighting::Engine::Impl
{
    bool master = true, devices = true;
    Look look;
    std::wstring last;
    std::map<std::wstring, SceneContents> scenes;
    std::function<bool(const scene_parts::Parts&)> parts;
};
lighting::Engine::Engine(HWND, UINT, bool, bool) : impl(std::make_unique<Impl>()) { }
lighting::Engine::~Engine() = default;
bool lighting::Engine::GetMaster() const { return impl->master; }
void lighting::Engine::SetMaster(bool on) { impl->master = on; }
bool lighting::Engine::AnyDeviceSwitchedOn() const { return impl->devices; }
lighting::Look lighting::Engine::GetLook() const { return impl->look; }
void lighting::Engine::SetLook(const Look& look) { impl->look = look; }
std::wstring lighting::Engine::LastPreset() const { return impl->last; }
void lighting::Engine::SetSceneParts(std::function<bool(const scene_parts::Parts&)> apply) { impl->parts = std::move(apply); }
bool lighting::Engine::SavePreset(const std::wstring& name, const SceneContents& contents) { return impl->scenes[name] = contents, true; }
std::vector<std::wstring> lighting::Engine::ListPresets() const
{
    std::vector<std::wstring> names;
    for (const auto& [name, contents] : impl->scenes)
        names.push_back(name);
    return names;
}
std::optional<lighting::SceneContents> lighting::Engine::PresetContents(const std::wstring& name) const
{
    const auto it = impl->scenes.find(name);
    return it != impl->scenes.end() ? std::optional(it->second) : std::nullopt;
}
lighting::SceneResult lighting::Engine::ApplyPreset(const std::wstring& name)
{
    impl->last = name;
    noted += L"lights ";
    const auto scene = PresetContents(name);
    if (!scene || (!scene->parts.display && !scene->parts.audio))
        return impl->devices ? SceneResult::Applied : SceneResult::NothingOn;
    return impl->parts && impl->parts(scene->parts) ? SceneResult::Applied : SceneResult::Partly;
}

namespace {

int failed = 0;

void Check(bool ok, const char* what)
{
    if (!ok) {
        failed++;
        std::printf("FAIL: lsw's requests: %s\n", what);
    }
}

std::optional<remote::Request> Sent(const remote::Request& r, DWORD size = sizeof(remote::Request), ULONG_PTR mark = remote::kRequestMark)
{
    remote::Request copy = r;
    COPYDATASTRUCT data { mark, size, &copy };
    return remote::Read(&data);
}

std::wstring got;

/// Lightswitch's side: takes a request, sends a text back to the asker and answers
LRESULT CALLBACK Server(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    if (message != WM_COPYDATA)
        return DefWindowProcW(window, message, wparam, lparam);
    auto request = remote::Read(reinterpret_cast<const COPYDATASTRUCT*>(lparam));
    HWND from = reinterpret_cast<HWND>(wparam);
    if (!request)
        return LRESULT(remote::Answer::NotUnderstood);
    if (!remote::OfThisUser(from))
        return LRESULT(remote::Answer::Refused);
    std::wstring text = L"Evening\n\nOcean\n";
    COPYDATASTRUCT data { remote::kTextMark, DWORD(text.size() * sizeof(wchar_t)), text.data() };
    return SendMessageW(from, WM_COPYDATA, 0, reinterpret_cast<LPARAM>(&data)) ? LRESULT(remote::Answer::Done) : 0;
}

LRESULT CALLBACK Client(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    if (message == WM_COPYDATA) {
        auto text = remote::ReadText(reinterpret_cast<const COPYDATASTRUCT*>(lparam));
        got = text.value_or(L"");
        return text.has_value();
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

HWND MessageWindow(const wchar_t* cls, WNDPROC proc)
{
    WNDCLASSW wc {};
    wc.lpfnWndProc = proc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = cls;
    RegisterClassW(&wc);
    return CreateWindowExW(0, cls, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, wc.hInstance, nullptr);
}

/// Displays and playback devices there aren't: which one a name means, and what is set
int TargetTests()
{
    using namespace remote;
    const int before = failed;
    using brightness::Kind;
    using brightness::Method;
    brightness::DisplayState hdr, plain, none;
    hdr.key = L"a", hdr.name = L"AW2725QF", hdr.hdr_state = hdrctl::State::On, hdr.sdr = { Method::SdrWhite, 30 }, hdr.backlight = { Method::DDC, 80, false };
    plain.key = L"b", plain.name = L"DELL U2723QE", plain.backlight = { Method::DDC, 50 };
    none.key = L"c", none.name = L"DELL virtual";
    const std::vector displays { hdr, plain, none };
    std::wstring set;
    auto take = [&](const std::wstring& key, Kind kind, int percent) { set += key + (kind == Kind::SdrContent ? L"s" : L"b") + std::to_wstring(percent) + L" "; };
    auto with = [&](const wchar_t* which) {
        set.clear();
        return SetDisplays(displays, which, 40, take);
    };
    Check(with(L"") == Answer::Done && set == L"as40 bb40 ", "every display, each by the control that applies");
    Check(with(L"2") == Answer::Done && set == L"bb40 " && with(L"aw27") == Answer::Done && set == L"as40 " && with(L"dell u2723qe") == Answer::Done && set == L"bb40 ",
          "one, by number, a part of its name or its name");
    Check(with(L"dell") == Answer::SeveralTargets && set.empty() && with(L"0") == Answer::NoSuchTarget && with(L"4") == Answer::NoSuchTarget && with(L"LG") == Answer::NoSuchTarget
              && with(L"3") == Answer::NoSuchTarget && set.empty() && SetDisplays({}, L"", 40, take) == Answer::NoSuchTarget,
          "none that fits, several, or one that can't be set");
    Check(DisplayLines(displays) == L"  1  AW2725QF: SDR content 30%, HDR on\n  2  DELL U2723QE: brightness 50%\n  3  DELL virtual: brightness can't be set\n"
              && DisplayLines({}) == L"  none found\n",
          "the displays in words");

    struct Sound
    {
        audio::Snapshot now;
        bool refuses = false;
        std::wstring did, off;
        bool SwitchedOff(const std::wstring& id) const { return id == off; }
        const audio::Snapshot& Get() const { return now; }
        const audio::Device* Find(const std::wstring& id) const
        {
            for (const auto& d : now.outputs)
                if (d.id == id)
                    return &d;
            return nullptr;
        }
        const audio::Device* Default(audio::Flow) const
        {
            for (const auto& d : now.outputs)
                if (d.default_audio)
                    return &d;
            return nullptr;
        }
        bool Did(const std::wstring& what) { return did += what + L" ", !refuses; }
        bool SetDefault(const std::wstring& id, audio::Role) { return Did(L"default:" + id); }
        bool SetVolume(const std::wstring& id, int v) { return Did(id + L"=" + std::to_wstring(v)); }
        bool SetMute(const std::wstring& id, bool on) { return Did(id + (on ? L"-" : L"+")); }
    } sound;
    auto add = [&](const wchar_t* id, const wchar_t* name, const wchar_t* full, audio::State state, bool is_default) {
        audio::Device d;
        d.id = id, d.name = name, d.full_name = full, d.state = state, d.default_audio = is_default, d.has_volume = true, d.volume = 35, d.muted = is_default;
        sound.now.outputs.push_back(d);
    };
    add(L"s", L"Speakers", L"Speakers (Realtek Audio)", audio::State::Active, true);
    add(L"h", L"Headphones", L"Headphones (Arctis Nova)", audio::State::Active, false);
    add(L"m", L"DELL", L"DELL (NVIDIA Audio)", audio::State::Active, false);
    add(L"u", L"Headphones", L"Headphones (Unplugged)", audio::State::Unplugged, false);
    auto audio = [&](Verb verb, const wchar_t* name = L"", int value = 0) {
        remote::Request r;
        r.verb = verb, r.value = value;
        wcscpy_s(r.name, name);
        sound.did.clear();
        return DoAudio(r, sound);
    };
    Check(audio(Verb::AudioDevice, L"arctis") == Answer::Done && sound.did == L"default:h ", "by a part of its name");
    Check(audio(Verb::AudioDevice, L"headphones") == Answer::Done && sound.did == L"default:h ", "one that isn't plugged in is none");
    Check(audio(Verb::AudioDevice, L"Speakers") == Answer::Done && sound.did.empty(), "the default already: nothing to do");
    Check(audio(Verb::AudioDevice, L"audio") == Answer::SeveralTargets && audio(Verb::AudioDevice, L"Unplugged") == Answer::NoSuchTarget && sound.did.empty(), "several, and none");
    Check(audio(Verb::AudioVolume, L"", 20) == Answer::Done && sound.did == L"s=20 " && audio(Verb::AudioMute) == Answer::Done && sound.did == L"s- "
              && audio(Verb::AudioMuteToggle) == Answer::Done && sound.did == L"s+ ",
          "the default device's volume and mute");
    Check(AudioLines(sound) == L"Audio: Speakers (Realtek Audio), volume 35%, muted\nPlayback devices (* the default)\n  * Speakers (Realtek Audio)\n    Headphones (Arctis Nova)\n    DELL (NVIDIA Audio)\n",
          "the sound in words");
    // "Digital" and "DIGITAL" are one name to whoever types it, so that name alone says too little
    add(L"d1", L"Digital", L"Digital (Card A)", audio::State::Active, false);
    add(L"d2", L"DIGITAL", L"DIGITAL (Card B)", audio::State::Active, false);
    Check(audio(Verb::AudioDevice, L"digital") == Answer::SeveralTargets && sound.did.empty(), "two devices of one name, in other letters: neither is picked");
    Check(audio(Verb::AudioDevice, L"card b") == Answer::Done && sound.did == L"default:d2 ", "more of the name tells them apart");
    sound.off = L"h";
    Check(audio(Verb::AudioDevice, L"arctis") == Answer::NoSuchTarget && sound.did.empty() && AudioLines(sound).find(L"Arctis") == std::wstring::npos,
          "a headset that is switched off can't be chosen, and isn't offered");
    sound.off = L"d1";
    Check(audio(Verb::AudioDevice, L"digital") == Answer::Done && sound.did == L"default:d2 ", "nor does it stand in another one's way");
    sound.off.clear();
    sound.refuses = true;
    Check(audio(Verb::AudioVolume, L"", 20) == Answer::TargetRefused && audio(Verb::AudioDevice, L"arctis") == Answer::TargetRefused, "Windows refuses: said so");
    sound.now.outputs.clear();
    Check(audio(Verb::AudioVolume, L"", 20) == Answer::NoSuchTarget && AudioLines(sound) == L"Audio: no playback device\n", "no playback device at all");

    lighting::SceneContents scene;
    Check(PartsText(scene) == L"lighting", "a scene of the lighting");
    scene.with_switches = false;
    scene.parts.display.emplace().hdr = true;
    scene.parts.audio = { L"h", L"Headphones", 40, false };
    Check(PartsText(scene) == L"lighting (colors only), display (HDR on), audio (Headphones)", "and one of everything");
    const int here = failed - before;
    failed = before;
    return here;
}

// ---- All of Lightswitch's side, asked from another thread as lsw asks from another process

constexpr UINT kLighting = WM_APP + 1, kDisplays = WM_APP + 2, kAudio = WM_APP + 3, kScene = WM_APP + 4;
remote::Reach reach;
bool answering = false;      ///< a request is being carried out
std::wstring followed;       ///< the messages that came afterwards
bool followed_early = false; ///< ... or while lsw was still waiting

LRESULT CALLBACK Main(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    if (message == WM_COPYDATA) {
        answering = true;
        const LRESULT answer = remote::Carry(reinterpret_cast<HWND>(wparam), reinterpret_cast<const COPYDATASTRUCT*>(lparam), reach);
        answering = false;
        return answer;
    }
    if (message >= kLighting && message <= kScene) {
        followed_early |= answering;
        followed += message == kLighting ? L"lights " : message == kDisplays ? L"displays " : message == kAudio ? L"sound " : L"scene ";
        return 0;
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

/// What lsw gets for these words; `noted`, `followed` and `got` say what came of it
remote::Answer Ask(HWND main, const std::vector<std::wstring>& words, bool says_who = true)
{
    noted.clear(), followed.clear(), got.clear();
    const auto parsed = lights::Parse(words);
    if (!parsed.request)
        return remote::Answer(-1);
    DWORD_PTR result = DWORD_PTR(-1);
    std::wstring text;
    std::thread asker([&] {
        HWND client = MessageWindow(L"LightswitchTestClient", Client);
        remote::Request request = *parsed.request;
        COPYDATASTRUCT data { remote::kRequestMark, sizeof(request), &request };
        SendMessageTimeoutW(main, WM_COPYDATA, reinterpret_cast<WPARAM>(says_who ? client : nullptr), reinterpret_cast<LPARAM>(&data), SMTO_NORMAL, 5000, &result);
        DestroyWindow(client);
    });
    HANDLE thread = reinterpret_cast<HANDLE>(asker.native_handle());
    for (bool over = false; !over;) {
        over = MsgWaitForMultipleObjects(1, &thread, FALSE, INFINITE, QS_ALLINPUT) == WAIT_OBJECT_0;
        for (MSG m; PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE);)
            DispatchMessageW(&m);
    }
    asker.join();
    return remote::Answer(int(result));
}

void CarryTests()
{
    using remote::Answer;
    HWND main = MessageWindow(L"LightswitchTestMain", Main);
    lighting::Engine engine(nullptr, 0);
    brightness::Service displays(nullptr, 0);
    icon_wheel::Hold wheel;
    // The sound, and its devices as they are at first
    std::unique_ptr<audio::Service> sound;
    auto afresh = [&] {
        sound = std::make_unique<audio::Service>(nullptr, 0);
        auto& outputs = const_cast<audio::Snapshot&>(sound->Get()).outputs;
        for (const auto& [id, name] : { std::pair { L"s", L"Speakers" }, std::pair { L"h", L"Headphones" } }) {
            audio::Device d;
            d.id = id, d.name = name, d.full_name = std::wstring(name) + L" (Test)", d.has_volume = true, d.volume = 50, d.default_audio = *id == L's';
            outputs.push_back(d);
        }
        reach = remote::Following({ main, kLighting, kDisplays, kAudio, &wheel });
        reach.engine = &engine, reach.brightness = &displays, reach.audio = sound.get();
        wheel = { ~0ull, ~0ull };
    };
    afresh();

    // Displays
    Check(Ask(main, { L"display", L"brightness", L"30" }) == Answer::Done && noted == L"a=30 b=30 " && followed == L"displays ", "every display");
    Check(wheel.brightness_until == 0 && wheel.volume_until == ~0ull, "the wheel goes on from the brightness lsw set");
    Check(Ask(main, { L"display", L"brightness", L"30", L"right" }) == Answer::Done && noted == L"b=30 ", "one of them");
    Check(Ask(main, { L"display", L"brightness", L"30", L"9" }) == Answer::NoSuchTarget && noted.empty() && followed.empty(), "one that isn't there: nothing is done or told");
    Check(Ask(main, { L"display", L"status" }) == Answer::Done && got == L"Displays\n  1  Left: brightness 40%, HDR off\n  2  Right: brightness 60%\n" && noted.empty() && followed.empty(),
          "their state, which changes nothing");

    // Sound
    Check(Ask(main, { L"audio", L"volume", L"20" }) == Answer::Done && noted == L"s=20 " && followed == L"sound " && wheel.volume_until == 0, "the volume, and the wheel goes on from it");
    Check(Ask(main, { L"audio", L"mute", L"on" }) == Answer::Done && noted == L"s- " && Ask(main, { L"audio", L"mute", L"toggle" }) == Answer::Done && noted == L"s+ "
              && Ask(main, { L"audio", L"mute", L"off" }) == Answer::Done && noted == L"s+ ",
          "mute");
    Check(Ask(main, { L"audio", L"device", L"head" }) == Answer::Done && noted == L"default:h " && followed == L"sound " && sound->ReadOwed(),
          "another device: the devices aren't all read anew while lsw waits");
    Check(sound->SetDefault(L"s", audio::Role::Audio) && noted.ends_with(L"default:s,read ") && !sound->ReadOwed(), "they are when nobody waits");
    Check(Ask(main, { L"audio", L"status" }) == Answer::Done && got.starts_with(L"Audio: Speakers (Test), volume 20%\n") && followed.empty(), "the state of the sound");

    // Everything
    Check(Ask(main, { L"status", L"all" }) == Answer::Done
              && got == L"Lighting: on, brightness 100%\nDisplays\n  1  Left: brightness 40%, HDR off\n  2  Right: brightness 60%\nAudio: Speakers (Test), volume 20%\nLast scene: none since Lightswitch started\n",
          "status all");

    // Scenes, with the same steps the main window takes
    afresh();
    scene_run::Displays on_their_way;
    scene_run::Begun begun;
    engine.SetSceneParts([&](const lighting::scene_parts::Parts& parts) {
        const auto now = displays.GetState();
        begun = scene_run::Begin(parts, sound.get(), on_their_way, { now, hdrctl::State::Off, false, 0 }, true);
        PostMessageW(main, kScene, 0, 0);
        return begun.all;
    });
    lighting::SceneContents whole, lacking, plain;
    whole.parts.display = lighting::scene_parts::DisplayPart { {}, { { L"a", L"Left", 10, {} } } };
    whole.parts.audio = lighting::scene_parts::AudioPart { L"h", L"Headphones", 20, false };
    lacking = whole;
    lacking.parts.audio->id = L"gone";
    engine.SavePreset(L"Movie", whole);
    engine.SavePreset(L"Elsewhere", lacking);
    engine.SavePreset(L"Plain", plain);
    Check(Ask(main, { L"scene", L"movie" }) == Answer::Done && noted == L"lights h=20 default:h " && followed == L"scene lights ",
          "a scene: the sound at once, and nothing of the displays while lsw waits");
    Check(on_their_way.Waiting() && begun.again == whole.parts.audio, "they, and the sound once the devices are read, are still to come");
    Check(Ask(main, { L"scene", L"Elsewhere" }) == Answer::ScenePartly && noted == L"lights " && followed == L"scene lights ", "a sound device that isn't there: the scene is on in part");
    Check(Ask(main, { L"scene", L"Plain" }) == Answer::Done && followed == L"lights ", "one of the lighting alone");
    Check(Ask(main, { L"scene", L"nope" }) == Answer::NoSuchScene && noted.empty() && followed.empty(), "none of that name");
    Check(Ask(main, { L"scenes" }) == Answer::Done
              && got.starts_with(L"Elsewhere: lighting, display, audio (Headphones)\nMovie: lighting, display, audio (Headphones)\nPlain: lighting\n\nWarm white\n"),
          "what each one changes");
    Check(!followed_early, "nothing that follows a change came before lsw had its answer");

    // Another user is in front of the PC
    afresh();
    reach.drives = false;
    for (const std::vector<std::wstring>& words : { std::vector<std::wstring> { L"display", L"brightness", L"30" }, { L"audio", L"volume", L"5" }, { L"audio", L"mute", L"on" }, { L"audio", L"device", L"head" } })
        Check(Ask(main, words) == Answer::Refused && noted.empty() && followed.empty(), "somebody else's turn: nothing is set");
    Check(Ask(main, { L"display", L"status" }) == Answer::Done && Ask(main, { L"audio", L"status" }) == Answer::Done && Ask(main, { L"status", L"all" }) == Answer::Done, "asking is no harm");
    // Parts that don't run, and an asker that doesn't say who it is
    reach = {};
    Check(Ask(main, { L"display", L"status" }) == Answer::NoSuchTarget && Ask(main, { L"audio", L"volume", L"5" }) == Answer::NoSuchTarget && Ask(main, { L"scenes" }) == Answer::NoLighting
              && Ask(main, { L"monitors", L"on" }) == Answer::NotUnderstood,
          "nothing there to carry it out");
    afresh();
    Check(Ask(main, { L"audio", L"volume", L"5" }, false) == Answer::Refused && noted.empty(), "an unknown asker sets nothing");
    reach = {};
    DestroyWindow(main);
}

} // namespace

int RemoteTests()
{
    using remote::Request;
    using remote::Verb;
    using Words = std::vector<std::wstring>;

    // The words
    auto verb = [](const Words& w) {
        auto p = lights::Parse(w);
        return p.request ? p.request->verb : Verb(0);
    };
    Check(!lights::Parse({}).ours && !lights::Parse({ L"on" }).ours && !lights::Parse({ L"hdr", L"on" }).ours && !lights::Parse({ L"status" }).ours,
          "HDR's words stay HDR's");
    Check(verb({ L"lights", L"on" }) == Verb::LightsOn && verb({ L"LIGHTS", L"Off" }) == Verb::LightsOff
              && verb({ L"lights", L"toggle" }) == Verb::LightsToggle && verb({ L"lights", L"status" }) == Verb::LightsStatus,
          "lights, in any case");
    Check(!lights::Parse({ L"lights" }).request && !lights::Parse({ L"lights", L"on", L"now" }).request && !lights::Parse({ L"lights", L"dim" }).request,
          "lights with anything else is refused");
    auto scene = lights::Parse({ L"scene", L"Warm", L"white" });
    Check(scene.request && scene.request->verb == Verb::ApplyScene && std::wstring(scene.request->name) == L"Warm white", "a name without quotes");
    Check(verb({ L"scene", L"List" }) == Verb::ListScenes && verb({ L"scene", L"list", L"one" }) == Verb::ApplyScene, "scene list, and a scene that begins so");
    Check(!lights::Parse({ L"scene" }).request && !lights::Parse({ L"scene", std::wstring(64, L'a') }).request
              && !lights::Parse({ L"scene", L"a\x1b[2J" }).request && lights::Parse({ L"scene", std::wstring(60, L'a') }).request,
          "no name, one that is too long, one with control characters");
    auto level = lights::Parse({ L"brightness", L"40%" });
    Check(level.request && level.request->value == 40 && lights::Parse({ L"brightness", L"0" }).request && lights::Parse({ L"brightness", L"100" }).request,
          "brightness with and without a percent sign");
    for (const wchar_t* bad : { L"101", L"-1", L"", L"%", L"4x", L"1000", L"+5", L"5.5" })
        Check(!lights::Parse({ L"brightness", bad }).request, "a brightness that isn't one");

    auto list_both = lights::Split(L"Movie\nWork\n\nOcean\nNeon\n"), list_ready = lights::Split(L"\nOcean\n");
    Check(list_both.saved == L"Movie\nWork\n" && list_both.ready == L"Ocean\nNeon\n" && list_ready.saved.empty() && list_ready.ready == L"Ocean\n"
              && lights::Split(L"").saved.empty() && lights::Split(L"\n").ready.empty(),
          "the list of scenes, with and without saved ones");

    Check(verb({ L"monitors", L"off" }) == Verb::MonitorsOff && verb({ L"Monitors", L"ON" }) == Verb::MonitorsOn
              && verb({ L"monitors", L"toggle" }) == Verb::MonitorsToggle && verb({ L"monitors", L"status" }) == Verb::MonitorsStatus
              && !lights::Parse({ L"monitors" }).request && !lights::Parse({ L"monitors", L"off", L"now" }).request,
          "monitors");
    Check(remote::AboutMonitors(Verb::MonitorsOff) && !remote::AboutMonitors(Verb::Brightness), "which are about the monitors");

    // Scenes in detail, displays, sound, everything
    Check(verb({ L"scenes" }) == Verb::ScenesInDetail && !lights::Parse({ L"scenes", L"Movie" }).request && verb({ L"scene", L"scenes" }) == Verb::ApplyScene, "scenes");
    Check(verb({ L"Status", L"ALL" }) == Verb::Overview && !lights::Parse({ L"status", L"-m", L"long" }).ours && !lights::Parse({ L"status", L"all", L"x" }).ours,
          "status all; every other status is HDR's");
    Check(verb({ L"lighting", L"off" }) == Verb::LightsOff && !lights::Parse({ L"lighting" }).request, "lighting is another word for lights");
    auto one = lights::Parse({ L"display", L"brightness", L"35", L"My", L"monitor" }), every = lights::Parse({ L"DISPLAY", L"Brightness", L"35%" });
    Check(one.request && one.request->verb == Verb::DisplayBrightness && one.request->value == 35 && std::wstring(one.request->name) == L"My monitor"
              && every.request && every.request->value == 35 && !every.request->name[0],
          "one display, or every one");
    Check(verb({ L"audio", L"volume", L"25%" }) == Verb::AudioVolume && verb({ L"audio", L"mute", L"ON" }) == Verb::AudioMute
              && verb({ L"audio", L"mute", L"off" }) == Verb::AudioUnmute && verb({ L"audio", L"mute", L"toggle" }) == Verb::AudioMuteToggle
              && std::wstring(lights::Parse({ L"audio", L"device", L"Arctis", L"Nova" }).request->name) == L"Arctis Nova",
          "sound");
    for (const Words& w : { Words { L"display" }, Words { L"display", L"brightness" }, Words { L"display", L"brightness", L"101" }, Words { L"display", L"brightness", L"DELL" },
                            Words { L"display", L"status", L"x" }, Words { L"display", L"off" }, Words { L"display", L"brightness", L"5", L"" }, Words { L"display", L"brightness", L"5", std::wstring(64, L'a') },
                            Words { L"audio" }, Words { L"audio", L"volume" }, Words { L"audio", L"volume", L"loud" }, Words { L"audio", L"volume", L"5", L"6" }, Words { L"audio", L"mute" },
                            Words { L"audio", L"mute", L"maybe" }, Words { L"audio", L"device" }, Words { L"audio", L"device", L"" }, Words { L"audio", L"device", L"a\nb" },
                            Words { L"audio", L"device", std::wstring(64, L'a') } }) {
        const auto p = lights::Parse(w);
        Check(p.ours && !p.request && !p.why.empty(), "a display or audio command that isn't one is refused with a reason");
    }

    // What comes in
    for (const Words& w : { Words { L"lights", L"on" }, Words { L"scene", L"list" }, Words { L"scene", L"Ocean" }, Words { L"brightness", L"70" }, Words { L"monitors", L"off" },
                            Words { L"scenes" }, Words { L"status", L"all" }, Words { L"display", L"status" }, Words { L"display", L"brightness", L"40" },
                            Words { L"display", L"brightness", L"40%", L"DELL", L"U2723QE" }, Words { L"audio", L"status" }, Words { L"audio", L"volume", L"0" },
                            Words { L"audio", L"mute", L"on" }, Words { L"audio", L"mute", L"off" }, Words { L"audio", L"mute", L"toggle" },
                            Words { L"audio", L"device", L"Headphones" } })
        Check(Sent(*lights::Parse(w).request).has_value(), "what lsw sends is taken");
    Request r;
    Check(Sent(r).has_value() && !Sent(r, sizeof(r) - 1) && !Sent(r, 0) && !Sent(r, sizeof(r), 0) && !remote::Read(nullptr), "only a whole one with its mark");
    COPYDATASTRUCT empty { remote::kRequestMark, sizeof(Request), nullptr };
    Check(!remote::Read(&empty), "no data");
    r.version = 2;
    Check(!Sent(r), "a later version's");
    for (uint32_t v : { 0u, uint32_t(Verb::Last) + 1, 0xFFFFFFFFu }) {
        r = {};
        r.verb = Verb(v);
        Check(!Sent(r), "a verb there isn't");
    }
    r = {};
    r.verb = Verb::Brightness;
    for (int v : { -1, 101, 0x7FFFFFFF, int(0x80000000) }) {
        r.value = v;
        Check(!Sent(r), "a brightness out of range");
    }
    r = {};
    r.verb = Verb::ApplyScene;
    Check(!Sent(r), "a scene without a name");
    for (wchar_t& c : r.name)
        c = L'a';
    Check(!Sent(r), "a name without an end");
    r = {};
    r.verb = Verb::ApplyScene;
    r.name[0] = 1;
    r.name[1] = L'x';
    Check(!Sent(r), "a ready scene's reference is not for others to send");
    r = {};
    r.name[0] = L'x';
    Check(!Sent(r), "a name where none belongs");

    r = {};
    r.verb = Verb::AudioDevice;
    Check(!Sent(r), "a playback device without a name");
    r.verb = Verb::DisplayBrightness;
    r.value = 101;
    Check(!Sent(r), "a display's brightness out of range");
    r.verb = Verb::AudioMute;
    r.value = 1;
    Check(!Sent(r), "a number where none belongs");
    Check(uint32_t(Verb::ApplyScene) == 1 && uint32_t(Verb::ListScenes) == 2 && uint32_t(Verb::Brightness) == 7 && uint32_t(Verb::MonitorsStatus) == 11,
          "the numbers earlier versions send stay what they are");

    // The text that comes back
    std::vector<wchar_t> long_text(remote::kMostText + 1, L'a');
    COPYDATASTRUCT text { remote::kTextMark, 5, long_text.data() };
    Check(!remote::ReadText(&text), "half a character");
    text.cbData = DWORD(long_text.size() * sizeof(wchar_t));
    Check(!remote::ReadText(&text), "too long");
    text.cbData = 4;
    Check(remote::ReadText(&text) == L"aa", "text");
    text.dwData = remote::kRequestMark;
    Check(!remote::ReadText(&text), "a request isn't text");
    Check(remote::StatusOf(true, 100) == 0x1164 && remote::StatusOf(false, 0) == 0x1000 && (remote::StatusOf(true, 500) & 0xFF) == 100, "the state in a number");

    failed += TargetTests();
    CarryTests();

    // There and back, in this process
    HWND server = MessageWindow(L"LightswitchTestServer", Server), client = MessageWindow(L"LightswitchTestClient", Client);
    Request list;
    list.verb = Verb::ListScenes;
    COPYDATASTRUCT data { remote::kRequestMark, sizeof(list), &list };
    DWORD_PTR result = 0;
    Check(SendMessageTimeoutW(server, WM_COPYDATA, reinterpret_cast<WPARAM>(client), reinterpret_cast<LPARAM>(&data), SMTO_NORMAL, 2000, &result)
              && result == DWORD_PTR(remote::Answer::Done) && got == L"Evening\n\nOcean\n",
          "a request, its text and its answer");
    SendMessageTimeoutW(server, WM_COPYDATA, 0, reinterpret_cast<LPARAM>(&data), SMTO_NORMAL, 2000, &result);
    Check(result == DWORD_PTR(remote::Answer::Refused) && !remote::OfThisUser(nullptr), "an asker that doesn't say who it is is refused");
    DestroyWindow(server);
    DestroyWindow(client);
    return failed;
}
