// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
//
// The tray's view of HDR: what state the PC is in, switching it without blocking the window,
// and noticing changes made elsewhere (Settings, Win+Alt+B, a game, another display).

#ifndef HDRWATCH_HPP_
#define HDRWATCH_HPP_

#include "WinSdk.h"

#include "DisplayHdr.h"

#include <atomic>
#include <cstdlib>
#include <optional>
#include <vector>

namespace hdr_watch {

/// What tells whether the mouse pointer is to be put back after a switch
struct Pointer
{
    POINT before {}, now {};
    std::vector<RECT> monitors;
    /// Something has the whole screen (a game, a film, a presentation), or has hidden the pointer or
    /// keeps it in a part of the screen, as games do
    bool taken = false;
};

/**
 * A change of the color mode makes Windows put the pointer in the middle of the screen. It goes back
 * to where it was only when it is there now: the switch takes a second or two, and a pointer that is
 * anywhere else was moved by whoever uses it. In a game it stays, always: there a jump of the pointer
 * turns the view.
 */
inline bool PutPointerBack(const Pointer& p)
{
    if (p.taken || (p.now.x == p.before.x && p.now.y == p.before.y))
        return false;
    for (const RECT& m : p.monitors)
        if (std::abs(p.now.x - (m.left + m.right) / 2) <= 2 && std::abs(p.now.y - (m.top + m.bottom) / 2) <= 2)
            return true;
    return false;
}

/// The reads of the state, one at a time and none on the window's thread: which answers count
class Reads
{
public:
    /// A read is wanted. True: begin one now, with Number(). Else one is under way; `fresh`: that one may
    /// have looked too early, so another follows it
    bool Want(bool fresh)
    {
        if (under_way) {
            again |= fresh;
            return false;
        }
        return under_way = true;
    }
    unsigned Number() const { return number; }
    /// A switch begins or has ended: what was read before says nothing any more
    void Outdate() { number = (number + 1) & 0xFFFF; }
    /// The read with this number is over. Whether what it found counts
    bool Take(unsigned read_number)
    {
        under_way = false;
        return read_number == number;
    }
    /// Whether another one is to follow it at once
    bool Again()
    {
        const bool yes = again;
        again = false;
        return yes;
    }

private:
    bool under_way = false, again = false;
    unsigned number = 0;
};

} // namespace hdr_watch

class HdrWatch
{
public:
    /// The window that gets the results (as `done_message`: a switch's, or a read's, see TakeRead)
    /// and owns the two timers
    struct Wiring
    {
        HWND window = nullptr;
        UINT done_message = 0;
        UINT_PTR settle_timer = 0;
        UINT_PTR poll_timer = 0;
    };

    /// Reads the state once and starts looking again every couple of seconds
    explicit HdrWatch(const Wiring& wiring);
    ~HdrWatch();
    HdrWatch(const HdrWatch&) = delete;
    HdrWatch& operator=(const HdrWatch&) = delete;

    hdrctl::State Current() const { return state; }
    bool Switching() const { return switching; }

    /**
     * Switches HDR on a worker thread (the request can take a second or two): to `to`, or
     * without it off when any display is on and on otherwise. False, and nothing started, when
     * no display has HDR or a switch is already under way (a double click). `origin` names
     * what asked, for the log ("the flyout"); the request and its result are logged.
     */
    bool BeginSwitch(const char* origin, std::optional<bool> to = std::nullopt);

    /// The worker's result arrived (`done_message`). False when Windows did not switch;
    /// `moved` (if given) says whether Windows took the request for any display, rather than all
    /// being there already; `to`, which way the switch was to go.
    bool FinishSwitch(WPARAM wparam, LPARAM lparam, bool* moved = nullptr, bool* refused = nullptr, bool* to = nullptr);

    /* The state is read by a thread of the system's pool: Windows can take long to answer (a display
     * that is being switched, a graphics driver that hangs), and the window's thread draws the
     * flyout and answers the mouse. Every read ends in a `done_message`. */

    /// Whether that `done_message` is a read's (else a switch's, for FinishSwitch); `changed` then says
    /// whether the state differs from what was known
    bool TakeRead(WPARAM wparam, LPARAM lparam, bool& changed);

    /// Nobody is looking (locked, displays off): the state is read less often until somebody is
    /// back, and then at once: true when such a read has been asked for
    bool SetAway(bool away);

    /// WM_DISPLAYCHANGE: reads the state now and, if it looks unchanged, a few times more
    /// (it can take Windows a moment to report the new state)
    void OnDisplayChange();

    /// The two timers: whether `timer` was one of them
    bool OnTimer(UINT_PTR timer);

private:
    Wiring wiring;
    hdrctl::State state = hdrctl::State::Unavailable;
    std::atomic<bool> switching = false;
    hdr_watch::Reads reads;
    unsigned settle_reads_left = 0;
    bool away = false;
    UINT pace = 0; ///< the poll timer's interval now

    void Pace();
    void Read(bool fresh);

    void SettleFor(unsigned reads);
};

#endif // HDRWATCH_HPP_
