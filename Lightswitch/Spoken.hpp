// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
//
// What a settings window tells screen readers of its controls beyond what Windows finds out by itself:
// a name for one that has no label or shares its text with others ("Clear"), and which text is read
// aloud when it changes. Without a screen reader it costs a few calls as the window opens.

#ifndef SPOKEN_HPP_
#define SPOKEN_HPP_

#include "WinSdk.h"

#include <oleacc.h>

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace spoken {

class Names
{
public:
    Names() = default;
    ~Names() { Clear(); }
    Names(const Names&) = delete;
    Names& operator=(const Names&) = delete;

    void Name(HWND control, const std::wstring& name)
    {
        // Name_Property_GUID
        static constexpr GUID property = { 0xc3a6921b, 0x4a99, 0x44f1, { 0xbc, 0xa6, 0x61, 0x18, 0x70, 0x52, 0xc4, 0x31 } };
        if (control && Services() && SUCCEEDED(services->SetHwndPropStr(control, DWORD(OBJID_CLIENT), CHILDID_SELF, property, name.c_str())))
            Keep(control, property);
    }
    /// Its text is read when Say is called (politely: after what is being said)
    void Live(HWND control)
    {
        // LiveSetting_Property_GUID
        static constexpr GUID property = { 0xc12bcd8e, 0x2a8e, 0x4950, { 0x8a, 0xe7, 0x36, 0x25, 0x11, 0x1d, 0x58, 0xeb } };
        VARIANT polite;
        VariantInit(&polite);
        polite.vt = VT_I4;
        polite.lVal = 1;
        if (control && Services() && SUCCEEDED(services->SetHwndProp(control, DWORD(OBJID_CLIENT), CHILDID_SELF, property, polite)))
            Keep(control, property);
    }
    static void Say(HWND control) { NotifyWinEvent(EVENT_OBJECT_LIVEREGIONCHANGED, control, OBJID_CLIENT, CHILDID_SELF); }

    /// Before the window goes: Windows keeps these by the controls' handles
    void Clear()
    {
        if (services) {
            for (const auto& [control, property] : given)
                services->ClearHwndProps(control, DWORD(OBJID_CLIENT), CHILDID_SELF, &property, 1);
            services->Release();
        }
        services = nullptr;
        given.clear();
    }

private:
    IAccPropServices* services = nullptr;
    std::vector<std::pair<HWND, GUID>> given;

    bool Services()
    {
        // CLSID_AccPropServices, IID_IAccPropServices
        static constexpr GUID cls = { 0xb5f8350b, 0x0548, 0x48b1, { 0xa6, 0xee, 0x88, 0xbd, 0x00, 0xb4, 0xa5, 0xe7 } };
        static constexpr GUID iid = { 0x6e26e776, 0x04f0, 0x495d, { 0x80, 0xe4, 0x33, 0x30, 0x35, 0x2e, 0x31, 0x69 } };
        if (!services && FAILED(CoCreateInstance(cls, nullptr, CLSCTX_INPROC_SERVER, iid, reinterpret_cast<void**>(&services))))
            services = nullptr;
        return services != nullptr;
    }
    void Keep(HWND control, const GUID& property)
    {
        if (std::none_of(given.begin(), given.end(), [&](const auto& g) { return g.first == control && IsEqualGUID(g.second, property); }))
            given.push_back({ control, property });
    }
};

} // namespace spoken

#endif // SPOKEN_HPP_
