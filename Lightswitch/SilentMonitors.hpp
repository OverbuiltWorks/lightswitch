// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
#pragma once

#include <cstddef>
#include <cstdint>
#include <deque>
#include <set>
#include <string>
#include <vector>

namespace brightness {

/**
 * A monitor that answered DDC/CI and is silent now is either switched off, or on and no longer
 * reachable (DDC/CI switched off in its menu, a KVM switch or dock in between). What tells the
 * two apart is somebody using the PC: nobody types and points for long without a picture.
 *
 * Fed at each look that finds no display on, every silent one counted as off; Start at the first
 * of them. Pure, for the unit tests. Times in milliseconds of a clock that doesn't wrap.
 */
class SilentMonitors
{
public:
    enum class Says
    {
        Off,   ///< nobody uses the PC: they are switched off
        Wait,  ///< somebody has just used it: too early to say (keep what was judged before)
        InUse, ///< it is being used: they are on, and their silence means nothing
    };

    void Start(uint64_t now)
    {
        since = now;
        last_input = 0;
        used.clear();
    }

    /// `input_age`: how long ago the keyboard or mouse was last touched
    Says Look(uint64_t now, uint64_t input_age)
    {
        uint64_t input = now > input_age ? now - input_age : 0;
        // (the hand that goes from the mouse to the monitor's button may still move it)
        if (input > since + kHand && input > last_input) {
            last_input = input;
            used.push_back(now);
        }
        while (!used.empty() && now - used.front() > kWindow)
            used.pop_front();
        // One touch in the dark (a bump, the volume keys) is no use of the PC; touches at several
        // looks over a while are
        if (used.size() >= kLooks && used.back() - used.front() >= kSpan)
            return Says::InUse;
        return !used.empty() && input_age < kQuiet ? Says::Wait : Says::Off;
    }

    static constexpr uint64_t kHand = 2000;
    static constexpr uint64_t kQuiet = 10000;
    static constexpr uint64_t kWindow = 30000;
    static constexpr uint64_t kSpan = 8000;
    static constexpr size_t kLooks = 3;

    /// An input age that says "nobody touched it": what a remote session's input is taken for (see Worker::Judge)
    static constexpr uint64_t kNoInput = uint64_t(1) << 62;

private:
    uint64_t since = 0, last_input = 0;
    std::deque<uint64_t> used; ///< the looks that found it touched anew, of the last kWindow
};

/**
 * A silent monitor that counts as on for now, as the PC was in use while it was silent (Says::InUse).
 * Only for a while: input can come with nobody looking at the monitors (a mouse that misbehaves, a
 * cat, a program that moves the pointer), and a monitor that was switched off must not light the
 * room all night for one burst of it. Once nobody has touched the PC for kRearm, its silence
 * counts again; only use that went on with no long pause for kSure makes it sure that the monitor
 * is on and out of DDC/CI's reach (then it is forgotten until it answers, as before).
 * Pure, for the unit tests. Times in milliseconds of a clock that doesn't wrap.
 */
class DoubtedMonitor
{
public:
    enum class Says
    {
        On,   ///< still in use: it counts as on
        Off,  ///< nobody for a while: its silence counts again
        Sure, ///< used all along: on, and silent for good
    };

    explicit DoubtedMonitor(uint64_t now) : run_since(now), last_use(now) {}

    /// `input_age`: how long ago the keyboard or mouse was last touched (SilentMonitors::kNoInput: not at all)
    Says Look(uint64_t now, uint64_t input_age)
    {
        // (only used from elsewhere: nothing tells that anybody sees the monitors on the desk)
        if (input_age >= SilentMonitors::kNoInput)
            return Says::Off;
        uint64_t input = now > input_age ? now - input_age : 0;
        if (input > last_use) {
            if (input - last_use > kGap)
                run_since = input; // (a pause: the use starts afresh)
            last_use = input;
        }
        if (now - last_use >= kRearm)
            return Says::Off;
        if (last_use - run_since >= kSure)
            return Says::Sure;
        return Says::On;
    }

    static constexpr uint64_t kRearm = 60000;
    static constexpr uint64_t kGap = 30000;
    static constexpr uint64_t kSure = 600000;

private:
    uint64_t run_since, last_use;
};

/**
 * Windows' display list can briefly come back incomplete during display sleep, hotplug or a
 * virtual display handoff. While the lights are already out, a single hiccup does not wake them;
 * only kWakeLooks incomplete lists in a row fail safe to "something is on". Pure, for unit tests.
 */
class IncompleteListing
{
public:
    static constexpr int kWakeLooks = 3;

    void Reset() { misses = 0; }
    int Misses() const { return misses; }

    /// True when an incomplete display list should end "none on" (lights already out)
    bool Wakes(bool complete, bool none_on)
    {
        if (complete || !none_on) {
            misses = 0;
            return false;
        }
        if (++misses < kWakeLooks)
            return false;
        misses = 0;
        return true;
    }

private:
    int misses = 0;
};

/// Whether a known-answering monitor that did not answer DDC/CI counts as silent (switched off):
/// on NVIDIA's route when NVIDIA reported no answer or no active output; on Windows' DXVA2 route
/// whenever it is not duplicated (whether its handle failed to answer or Windows listed no
/// physical monitor handle for a switched-off monitor). Pure, for unit tests.
inline bool CountsAsSilent(bool via_nv, bool nv_asked, bool duplicated)
{
    return via_nv ? nv_asked : !duplicated;
}

/// Summary of one display from Windows' list, for ListedNoneOn
struct ListedDisplay
{
    std::wstring name;
    std::wstring key;
    bool virtual_display = false;
    bool no_monitor_device = false;
    bool internal = false;
};

/// Whether any listed display is a software/streaming virtual display (e.g. Moonlight/Apollo)
inline bool HasVirtualDisplay(const std::vector<ListedDisplay>& screens)
{
    for (const auto& s : screens)
        if (s.virtual_display)
            return true;
    return false;
}

/**
 * Whether Windows' list of displays already says no display is on (consistent with Worker::Judge).
 * An empty complete list counts as no display on ("Windows lists no display"). A physical external
 * display retaining a standby device path counts as off if it is already known silent
 * (`silent_keys`), or while preserving dark across a wake / unattended master-on transition
 * (`assume_known_off`, or `assume_if_virtual` when a streaming virtual display is present) if it
 * is in `known_keys` (known to answer DDC/CI, verified immediately by the brightness service's
 * quick probe). Pure, for unit tests.
 */
inline bool ListedNoneOn(bool complete, const std::vector<ListedDisplay>& screens,
                         const std::set<std::wstring>& known_keys,
                         const std::set<std::wstring>& silent_keys,
                         bool assume_known_off, std::wstring& why,
                         bool assume_if_virtual = false)
{
    if (!complete)
        return false;
    why.clear();
    if (screens.empty()) {
        why = L"Windows lists no display";
        return true;
    }
    const bool assume = assume_known_off || (assume_if_virtual && HasVirtualDisplay(screens));
    for (const auto& s : screens) {
        std::wstring part;
        if (s.virtual_display)
            part = s.name + L" is virtual";
        else if (s.no_monitor_device)
            part = s.name + L" is listed with no monitor behind it";
        else if (!s.internal && silent_keys.count(s.key))
            part = s.name + L" does not answer";
        else if (!s.internal && assume && known_keys.count(s.key))
            part = s.name + L" has not answered yet";
        else
            return false;
        why += (why.empty() ? L"" : L", ") + part;
    }
    return true;
}

} // namespace brightness
