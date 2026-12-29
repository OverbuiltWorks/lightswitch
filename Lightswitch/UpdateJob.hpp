// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
//
// Thread-safe lifetime guard shared between the update dialog and its detached worker thread:
// prevents passing a destroyed/reused HWND to UAC or PostMessageW, suppresses post-exit version
// note writes after the dialog closes, and waits for portable file swaps to finish cleanly.
#ifndef UPDATEJOB_HPP_
#define UPDATEJOB_HPP_

#include "WinSdk.h"

#include <mutex>

namespace update_job {

class WindowGuard
{
public:
    void Attach(HWND h)
    {
        std::lock_guard lock(mutex);
        hwnd = h;
        detached = h == nullptr;
    }

    void Detach()
    {
        std::lock_guard lock(mutex);
        hwnd = nullptr;
        detached = true;
    }

    bool Detached() const
    {
        std::lock_guard lock(mutex);
        return detached;
    }

    /// Safe owner HWND for a synchronous prompt (e.g. UAC), or nullptr once detached or cancelled
    HWND Owner(bool cancelled = false) const
    {
        std::lock_guard lock(mutex);
        return (detached || cancelled) ? nullptr : hwnd;
    }

    /// Posts a message only while the window is still attached; false if already detached
    bool Post(UINT message, WPARAM wparam, LPARAM lparam = 0) const
    {
        std::lock_guard lock(mutex);
        if (!hwnd || detached)
            return false;
        return PostMessageW(hwnd, message, wparam, lparam) != 0;
    }

private:
    mutable std::mutex mutex;
    HWND hwnd = nullptr;
    bool detached = true;
};

/// Whether a detached worker may still update VersionNote::Running (never after cancel or dialog close)
inline bool ShouldWriteNote(bool cancelled, bool detached)
{
    return !cancelled && !detached;
}

/// Waits for a portable swap worker to finish completely so the process never exits mid-swap
inline bool WaitPortableInstall(HANDLE ended)
{
    return !ended || WaitForSingleObject(ended, INFINITE) == WAIT_OBJECT_0;
}

} // namespace update_job

#endif // UPDATEJOB_HPP_
