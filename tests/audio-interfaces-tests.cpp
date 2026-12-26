// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
/* The interfaces of Windows' sound system that aren't a device's (AudioInterfaces.hpp): one that can't be
 * made for a moment, or dies with its service, comes back. No sound system is asked: the interface here is
 * this test's own. */

#include "AudioInterfaces.hpp"

#include <cstdio>

namespace {

int failed = 0;
void Check(bool ok, const char* what)
{
    if (!ok) {
        failed++;
        std::printf("FAIL: sound interfaces: %s\n", what);
    }
}

int alive = 0;

struct Pretend final : IUnknown
{
    ULONG refs = 1;
    HRESULT answers = S_OK;
    Pretend() { alive++; }
    virtual ~Pretend() { alive--; }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID, void**) override { return E_NOINTERFACE; }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs; }
    ULONG STDMETHODCALLTYPE Release() override
    {
        const ULONG left = --refs;
        if (!left)
            delete this;
        return left;
    }
};

} // namespace

int AudioInterfacesTests()
{
    using audio::KeptInterface;
    failed = 0;
    int made = 0;
    bool service = false;            // Windows Audio runs
    HRESULT first_answers = S_OK;    // ... and the first one made answers so
    {
        KeptInterface<Pretend> kept { [&](void** out) -> HRESULT {
            made++;
            if (!service)
                return HRESULT_FROM_WIN32(RPC_S_SERVER_UNAVAILABLE);
            auto* p = new Pretend;
            p->answers = made == 1 || alive > 1 ? S_OK : first_answers;
            first_answers = S_OK;
            *out = p;
            return S_OK;
        } };
        auto call = [&] { return kept.Call([](Pretend& p) { return p.answers; }); };

        // Signed in before Windows Audio was up
        Check(!kept.Get() && !kept.Get() && made == 1, "it can't be made: not tried at every call");
        Check(call() == E_NOINTERFACE && made == 1, "nor made for one");
        service = true;
        Check(!kept.Get(), "still not, before the devices are read again");
        kept.Reread();
        Check(kept.Get() && made == 2, "the devices are read again: it is there");
        kept.Reread();
        Check(kept.Get() && made == 2, "one that is there stays");

        // Windows Audio restarts (a driver update does that): the one kept is dead
        kept.Get()->answers = HRESULT_FROM_WIN32(RPC_S_SERVER_UNAVAILABLE);
        Check(call() == S_OK && made == 3 && alive == 1, "dead: made again, and the call goes through; the old one is let go");
        kept.Get()->answers = HRESULT_FROM_WIN32(RPC_S_SERVER_UNAVAILABLE);
        service = false;
        Check(call() == E_NOINTERFACE && made == 4, "dead, and its service still down: said so");
        service = true;
        kept.Reread();
        Check(call() == S_OK && made == 5, "the service is back: so is it");
        kept.Get()->answers = E_ACCESSDENIED;
        Check(call() == E_ACCESSDENIED && made == 5, "a refusal is no reason for a new one");
        // The new one is dead, too: said so, not tried for ever
        kept.Get()->answers = AUDCLNT_E_SERVICE_NOT_RUNNING;
        first_answers = RPC_E_DISCONNECTED;
        kept.Reread();
        const int before = made;
        Check(call() == RPC_E_DISCONNECTED && made == before + 1, "two dead ones in a row: enough for one call");
        Check(call() == S_OK, "and the next call begins afresh");
    }
    Check(alive == 0, "none is left behind");
    return failed;
}
