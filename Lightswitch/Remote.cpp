// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
#include "Remote.hpp"

#include "RemoteControl.h"
#include "RemoteTargets.hpp"
#include "lighting/Log.hpp"
#include "lighting/ReadyScenes.hpp"

namespace remote {

namespace {

Answer Lights(lighting::Engine& engine, bool on)
{
    engine.SetMaster(on);
    hdrlog::Write("lsw: lights %s", on ? "on" : "off");
    return on && !engine.AnyDeviceSwitchedOn() ? Answer::NothingOn : Answer::Done;
}

/// The scenes' names, a line each: the user's own, an empty line, the ready-made ones. `detail`: with
/// what each changes
std::wstring SceneLines(const lighting::Engine& engine, bool detail)
{
    std::wstring text;
    for (const auto& name : engine.ListPresets()) {
        text += name;
        if (detail) {
            const auto scene = engine.PresetContents(name);
            text += L": " + (scene ? PartsText(*scene) : std::wstring(L"can't be read"));
        }
        text += L"\n";
    }
    text += L"\n"; // (then the ready-made ones)
    for (const auto& ready : lighting::ready_scenes::All())
        text += ready.name + L"\n";
    return text;
}

/// Everything at a glance
std::wstring Overview(const Reach& reach)
{
    std::wstring text;
    if (reach.engine)
        text += std::wstring(L"Lighting: ") + (reach.engine->GetMaster() ? L"on" : L"off") + L", brightness " + std::to_wstring(reach.engine->GetLook().brightness)
            + L"%\n";
    if (reach.brightness)
        text += L"Displays\n" + (reach.brightness->IsReady() ? DisplayLines(reach.brightness->GetState()) : std::wstring(L"  still being detected\n"));
    if (reach.audio)
        text += L"Audio: " + AudioLine(*reach.audio) + L"\n";
    if (reach.engine) {
        const std::wstring last = reach.engine->LastPreset();
        const auto ready = lighting::ready_scenes::Find(last);
        text += L"Last scene: " + (last.empty() ? std::wstring(L"none since Lightswitch started") : ready ? std::wstring(ready->english) : last) + L"\n";
    }
    return text;
}

/// A text to the asker's window, which waits for the answer to its own message and takes this one
/// meanwhile. Not for long: a program that asks and then hangs must not hold this one up.
Answer SendText(HWND to, std::wstring text)
{
    if (text.size() > kMostText)
        text.resize(kMostText);
    COPYDATASTRUCT data { kTextMark, DWORD(text.size() * sizeof(wchar_t)), text.data() };
    DWORD_PTR taken = 0;
    if (SendMessageTimeoutW(to, WM_COPYDATA, WPARAM(0), reinterpret_cast<LPARAM>(&data), SMTO_ABORTIFHUNG | SMTO_BLOCK, 500, &taken)
        && taken)
        return Answer::Done;
    hdrlog::Write("lsw: the text of an answer wasn't taken");
    return Answer::Refused;
}

Answer Do(HWND from, const Request& request, lighting::Engine& engine, bool& moved)
{
    switch (request.verb) {
    case Verb::ApplyScene: {
        const std::wstring scene = lighting::ready_scenes::ByName(engine.ListPresets(), request.name);
        if (scene.empty())
            return Answer::NoSuchScene;
        const auto result = engine.ApplyPreset(scene);
        moved = result != lighting::SceneResult::Failed;
        // (never a scene's name in the log)
        hdrlog::Write(moved ? "lsw: a scene applied" : "lsw: a scene couldn't be applied");
        return result == lighting::SceneResult::Applied ? Answer::Done
            : result == lighting::SceneResult::NothingOn ? Answer::NothingOn
            : result == lighting::SceneResult::Partly    ? Answer::ScenePartly
                                                         : Answer::Refused;
    }
    case Verb::ListScenes:
    case Verb::ScenesInDetail:
        return SendText(from, SceneLines(engine, request.verb == Verb::ScenesInDetail));
    case Verb::LightsOn:
    case Verb::LightsOff:
        moved = true;
        return Lights(engine, request.verb == Verb::LightsOn);
    case Verb::LightsToggle:
        moved = true;
        return Lights(engine, !engine.GetMaster());
    case Verb::LightsStatus:
        return Answer(StatusOf(engine.GetMaster(), engine.GetLook().brightness));
    case Verb::Brightness: {
        lighting::Look look = engine.GetLook();
        look.brightness = request.value;
        engine.SetLook(look);
        moved = true;
        hdrlog::Write("lsw: lighting brightness %d%%", int(request.value));
        return Answer::Done;
    }
    default: break;
    }
    return Answer::NotUnderstood;
}

} // namespace

Reach Following(const Follow& follow)
{
    Reach reach;
    reach.lighting_changed = [follow] { PostMessageW(follow.window, follow.lighting, 0, 0); };
    reach.displays_changed = [follow] {
        if (follow.wheel)
            follow.wheel->brightness_until = 0;
        PostMessageW(follow.window, follow.displays, 0, 0);
    };
    reach.audio_changed = [follow] {
        if (follow.wheel)
            follow.wheel->volume_until = 0;
        PostMessageW(follow.window, follow.audio, 0, 0);
    };
    return reach;
}

LRESULT Carry(HWND from, const COPYDATASTRUCT* data, const Reach& reach)
{
    const std::optional<Request> request = Read(data);
    if (!request)
        return LRESULT(Answer::NotUnderstood);
    if (!OfThisUser(from)) {
        hdrlog::Write("lsw: a request from a program of another user, or none that can be told, was refused");
        return LRESULT(Answer::Refused);
    }
    if (AboutMonitors(request->verb))
        return LRESULT(reach.monitors ? reach.monitors(request->verb) : Answer::NotUnderstood);
    if (request->verb == Verb::Overview)
        return LRESULT(SendText(from, Overview(reach)));
    if (AboutDisplays(request->verb) || AboutAudio(request->verb)) {
        const bool displays = AboutDisplays(request->verb), only_asks = GivesText(request->verb);
        if (displays ? !reach.brightness : !reach.audio)
            return LRESULT(Answer::NoSuchTarget);
        if (only_asks)
            return LRESULT(SendText(from, displays ? L"Displays\n" + (reach.brightness->IsReady() ? DisplayLines(reach.brightness->GetState()) : std::wstring(L"  still being detected\n"))
                                                   : AudioLines(*reach.audio)));
        if (!reach.drives) {
            hdrlog::Write("lsw: another user is in front of the PC; no display or sound device was set");
            return LRESULT(Answer::Refused);
        }
        const Answer answer = displays
            ? SetDisplays(reach.brightness->GetState(), request->name, request->value,
                          [&](const std::wstring& key, brightness::Kind kind, int percent) { reach.brightness->SetBrightness(key, kind, percent); })
            : DoAudio(*request, *reach.audio);
        hdrlog::Write("lsw: %s: %s", displays ? "the displays' brightness" : "the playback device or its volume",
                      answer == Answer::Done ? "set" : answer == Answer::TargetRefused ? "Windows refused" : "nothing fits");
        if (const auto& follow = displays ? reach.displays_changed : reach.audio_changed; answer == Answer::Done && follow)
            follow();
        return LRESULT(answer);
    }
    if (!reach.engine)
        return LRESULT(Answer::NoLighting);
    bool moved = false;
    const Answer answer = Do(from, *request, *reach.engine, moved);
    if (moved && reach.lighting_changed)
        reach.lighting_changed();
    return LRESULT(answer);
}

} // namespace remote
