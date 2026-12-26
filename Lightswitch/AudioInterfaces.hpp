// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
#ifndef AUDIOINTERFACES_HPP_
#define AUDIOINTERFACES_HPP_

#include "WinSdk.h"

#include <functional>
#include <utility>

#include <audioclient.h>
#include <wrl/client.h>

namespace audio {

/// A failure that means the interface itself is dead (its device went away and came back, or the
/// Windows Audio service restarted), not just that one call was refused
inline bool InterfaceLost(HRESULT hr)
{
    return hr == AUDCLNT_E_DEVICE_INVALIDATED || hr == AUDCLNT_E_SERVICE_NOT_RUNNING || hr == RPC_E_DISCONNECTED
        || hr == RPC_E_SERVER_DIED || hr == RPC_E_SERVER_DIED_DNE || hr == CO_E_OBJNOTCONNECTED
        || hr == HRESULT_FROM_WIN32(RPC_S_SERVER_UNAVAILABLE) || hr == HRESULT_FROM_WIN32(RPC_S_CALL_FAILED);
}

/**
 * An interface of Windows' sound system that isn't a device's (the one that sets default devices,
 * spatial sound's, the apps' devices). Made when it is first needed, and kept. Where it can't be made
 * that is remembered, so that not every call tries again; but only until the devices are read anew
 * (Reread): right after signing in, or while Windows Audio restarts, it can't be made for a moment,
 * and a program that runs for weeks must not stay without it. One that turns out dead is let go
 * (Lost) and made again.
 */
template<typename T> class KeptInterface
{
public:
    using Make = std::function<HRESULT(void** made)>;
    explicit KeptInterface(Make how) : make(std::move(how)) { }

    /// Null where Windows doesn't give it (now)
    T* Get()
    {
        if (!kept && !failed)
            failed = FAILED(make(reinterpret_cast<void**>(kept.ReleaseAndGetAddressOf()))) || !kept;
        return kept.Get();
    }
    void Reread() { failed = false; }
    void Lost()
    {
        kept.Reset();
        failed = false;
    }

    /// Makes the call `with` the interface; where that finds it dead, once more with a new one
    template<typename F> HRESULT Call(F with)
    {
        for (bool again = false;; again = true) {
            T* now = Get();
            if (!now)
                return E_NOINTERFACE;
            const HRESULT hr = with(*now);
            if (!InterfaceLost(hr))
                return hr;
            Lost();
            if (again)
                return hr;
        }
    }

private:
    Make make;
    Microsoft::WRL::ComPtr<T> kept;
    bool failed = false;
};

} // namespace audio

#endif // AUDIOINTERFACES_HPP_
