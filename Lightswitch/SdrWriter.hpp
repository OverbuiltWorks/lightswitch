// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
#ifndef SDRWRITER_HPP_
#define SDRWRITER_HPP_

#include "DisplayHdr.h"
#include "SdrNotice.hpp"

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

/**
 * Sets the "SDR content brightness", on a thread of its own. Windows takes such a change in
 * milliseconds, while the brightness worker (Brightness.cpp) can be busy with one monitor over
 * DDC/CI for seconds: a slow monitor must not hold up another display's slider. Of the values that
 * come in faster than they are written, only the last one is.
 *
 * It is the only one that writes this brightness. The worker reads it, and asks Shown what counts:
 * a value it read just before another was written says nothing any more.
 *
 * What it does to Windows is handed in, so the unit tests have displays of their own. All of `calls`
 * run on the thread, none with the lock held. The thread starts with the first value to write.
 */
class SdrWriter
{
public:
    using clock = std::chrono::steady_clock;

    /// A display as the last detection or read found it
    struct Target
    {
        std::wstring key;
        std::wstring name; ///< for the log
        hdrctl::OutputRef output;
        hdrctl::State hdr = hdrctl::State::Unavailable;
        bool applies = false; ///< it has this control, and HDR is on
    };
    struct Calls
    {
        std::function<bool(const Target&, int percent)> write;
        std::function<void(bool refused)> written;         ///< a round is over; `refused`: a display didn't take its value
        std::function<void(SdrNotice::Send)> tell;         ///< other programs (see SdrNotice)
        std::function<void(const Target&, int percent, bool ok)> log; ///< what the last write did, once they have stopped for a moment; a refusal at once
    };

    explicit SdrWriter(Calls c) : calls(std::move(c)) { }

    ~SdrWriter()
    {
        {
            std::lock_guard lock(mutex);
            quit = true;
        }
        cond.notify_all();
        if (thread.joinable())
            thread.join();
    }
    SdrWriter(const SdrWriter&) = delete;
    SdrWriter& operator=(const SdrWriter&) = delete;

    void Set(const std::wstring& key, int percent)
    {
        std::lock_guard lock(mutex);
        waiting.erase(key); // (set on its own: it waits for no linked value)
        // (its control is missing for the moment, while the displays are being detected: once it is back)
        if (const Target* t = Find(key); t && (!t->applies || refused.contains(key)))
            waiting[key] = { percent, hdrctl::State::On, clock::now() + brief };
        Want(key, percent);
    }

    /// Every display that has the control now, and for a while the others as soon as they do: a
    /// display can drop out of a detection, or refuse, in the seconds after an HDR switch. Each only
    /// in the HDR state it has now.
    void SetAll(int percent)
    {
        std::lock_guard lock(mutex);
        waiting.clear();
        for (const Target& t : targets)
            waiting[t.key] = { percent, t.hdr, clock::now() + hold };
        for (const Target& t : targets)
            Want(t.key, percent);
    }

    /// The displays there are now
    void Displays(std::vector<Target> now)
    {
        std::lock_guard lock(mutex);
        targets = std::move(now);
        const auto at = clock::now();
        std::erase_if(waiting, [&](const auto& w) { return at >= w.second.until; });
        for (const Target& t : targets) {
            auto w = waiting.find(t.key);
            if (w == waiting.end())
                continue;
            if (w->second.hdr != t.hdr)
                waiting.erase(w); // (the value was not for that state)
            else if (!wanted.contains(t.key) && !writing.contains(t.key))
                Want(t.key, w->second.percent);
        }
    }

    /// A detection begins: a display that refused may be asked again
    void Forget()
    {
        std::lock_guard lock(mutex);
        refused.clear();
    }
    /// ... and is over: what was refused meanwhile was asked of a display as it was before. It is asked
    /// once more as it is now (Displays), for the value it was to get
    void Detected()
    {
        std::lock_guard lock(mutex);
        for (const auto& [key, percent] : std::exchange(refused, {}))
            waiting.try_emplace(key, Waiting { percent, hdrctl::State::On, clock::now() + brief });
    }
    bool Refused(const std::wstring& key) const
    {
        std::lock_guard lock(mutex);
        return refused.contains(key);
    }

    /// Before the brightness is read: when that is, for Shown
    unsigned Now() const
    {
        std::lock_guard lock(mutex);
        return writes;
    }
    /// What to show for a display whose brightness was last read at `read_at`; nothing: what was read
    std::optional<int> Shown(const std::wstring& key, unsigned read_at) const
    {
        std::lock_guard lock(mutex);
        if (auto it = wanted.find(key); it != wanted.end())
            return it->second;
        if (auto it = writing.find(key); it != writing.end())
            return it->second;
        if (auto it = done.find(key); it != done.end() && it->second.second > read_at)
            return it->second.first;
        return std::nullopt;
    }

private:
    static constexpr auto hold = std::chrono::seconds(45);
    /// How long a display's own value waits: over the late look after a detection (8 s)
    static constexpr auto brief = std::chrono::seconds(12);
    static constexpr auto quiet = std::chrono::seconds(1);

    struct Waiting
    {
        int percent = 0;
        hdrctl::State hdr = hdrctl::State::Unavailable;
        clock::time_point until;
    };
    struct Said
    {
        Target target;
        int percent = 0;
        bool ok = true, said = false;
        clock::time_point at;
    };

    Calls calls;
    mutable std::mutex mutex;
    std::condition_variable cond;
    std::thread thread;
    bool quit = false;
    std::vector<Target> targets;
    std::map<std::wstring, int> wanted;                       ///< to be written
    std::map<std::wstring, int> writing;                      ///< taken by the thread, not written yet
    std::map<std::wstring, std::pair<int, unsigned>> done;    ///< written last, and when (`writes`)
    std::map<std::wstring, Waiting> waiting;                  ///< a value that hasn't reached them
    std::map<std::wstring, int> refused;                      ///< and what they were to get
    unsigned writes = 0;

    const Target* Find(const std::wstring& key) const
    {
        auto it = std::find_if(targets.begin(), targets.end(), [&](const Target& t) { return t.key == key; });
        return it != targets.end() ? &*it : nullptr;
    }

    void Want(const std::wstring& key, int percent)
    {
        const Target* t = Find(key);
        if (!t || !t->applies || refused.contains(key))
            return;
        wanted[key] = percent;
        if (!thread.joinable())
            thread = std::thread([this] { Run(); });
        cond.notify_all();
    }

    void Run()
    {
        SetThreadDescription(GetCurrentThread(), L"Lightswitch SDR brightness");
        SdrNotice notice;
        std::map<std::wstring, Said> said;
        std::unique_lock lock(mutex);
        while (true) {
            std::optional<clock::time_point> due = notice.DueAt();
            for (const auto& [key, s] : said)
                if (!due || s.at + quiet < *due)
                    due = s.at + quiet;
            auto wake = [&] { return quit || !wanted.empty(); };
            if (due)
                cond.wait_until(lock, *due, wake);
            else
                cond.wait(lock, wake);
            if (quit)
                break;
            writing = std::exchange(wanted, {});
            std::vector<std::pair<Target, int>> round;
            for (const auto& [key, percent] : writing)
                if (const Target* t = Find(key))
                    round.emplace_back(*t, percent);
            lock.unlock();
            bool any_refused = false;
            for (const auto& [target, percent] : round) {
                const bool ok = calls.write(target, percent);
                any_refused |= !ok;
                const auto at = clock::now();
                if (ok)
                    notice.Written(at);
                Said& s = said[target.key];
                const bool at_once = !ok && (s.ok || !s.said);
                s = { target, percent, ok, at_once || (!ok && s.said), at };
                if (at_once)
                    calls.log(target, percent, false);
                std::lock_guard relock(mutex);
                writing.erase(target.key);
                if (ok) {
                    done[target.key] = { percent, ++writes };
                    if (auto w = waiting.find(target.key); w != waiting.end() && w->second.percent == percent)
                        waiting.erase(w);
                } else {
                    refused[target.key] = percent;
                    wanted.erase(target.key);
                }
            }
            if (!round.empty())
                calls.written(any_refused);
            const auto now = clock::now();
            if (const auto to = notice.Take(now); to != SdrNotice::Send::none)
                calls.tell(to);
            std::erase_if(said, [&](const auto& e) {
                if (now - e.second.at < quiet)
                    return false;
                if (!e.second.said)
                    calls.log(e.second.target, e.second.percent, e.second.ok);
                return true;
            });
            lock.lock();
            writing.clear();
        }
        lock.unlock();
        // A change not yet followed by a "rested" notice gets it on the way out, or an idle window
        // would keep the old level until it is clicked
        if (notice.RestedOwed())
            calls.tell(SdrNotice::Send::rested);
    }
};

#endif // SDRWRITER_HPP_
