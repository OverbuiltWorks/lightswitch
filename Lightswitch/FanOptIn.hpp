// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
#ifndef FANOPTIN_HPP_
#define FANOPTIN_HPP_

#include <string>

/**
 * "Fan control (Beta)" under Experimental: what a click on it does, and what became of it. The tray
 * keeps no setting of its own for this. The lock is in HKLM, only the sensor helper opens it, behind
 * Windows' question for administrator rights, and the helper checks it again before it sets any fan
 * (lsw-sensors/fan-service.cpp). Pure, for the unit tests.
 */
namespace fan_opt_in {

struct Now
{
    bool unlocked = false; ///< as HKLM says
    bool helper = false;   ///< the sensor helper is beside this program and can be trusted
    bool busy = false;     ///< it is at work for this program already
};

enum class Click
{
    Nothing,
    Explain, ///< say what it does and what it risks; only a yes unlocks it
    Lock,    ///< the board gets its fans back, and it is off: needs no question
};
constexpr Click OnClick(const Now& now)
{
    if (now.busy || !now.helper)
        return Click::Nothing;
    return now.unlocked ? Click::Lock : Click::Explain;
}

/// Whether the choice of who runs the fans is carried out at all
constexpr bool MaySetFans(const Now& now) { return now.unlocked && now.helper && !now.busy; }

/// The helper's exit codes that say something here (lsw-sensors.cpp)
inline constexpr unsigned long kNoFans = 11, kNoAnswerYet = ~0ul;

enum class Outcome
{
    On,            ///< unlocked; no fan is set yet
    OnNoSensors,   ///< the same, and the helper's readings are still off, which it needs
    OnNoFansNow,   ///< the same, but another program has the fans at the moment
    Off,
    CantBeUsed,    ///< this PC has no chip or board it knows, or the chip didn't answer: it stays locked
    NotAllowed,    ///< no administrator rights
    Unfinished,    ///< the helper is still at it after a minute
    Failed,        ///< anything else: Text says what
};
/// `unlocked`: read again afterwards. What it says counts, not what was asked for.
constexpr Outcome Judge(bool wanted, bool unlocked, bool sensors_on, bool started, unsigned long exit_code)
{
    if (exit_code == kNoAnswerYet)
        return started ? Outcome::Unfinished : Outcome::NotAllowed;
    if (wanted && unlocked)
        return exit_code == kNoFans ? Outcome::OnNoFansNow : sensors_on ? Outcome::On : Outcome::OnNoSensors;
    if (wanted)
        return exit_code == kNoFans ? Outcome::CantBeUsed : Outcome::Failed;
    return !unlocked && exit_code == 0 ? Outcome::Off : Outcome::Failed;
}

/// It is as it was asked for; else what is said is a warning
constexpr bool Went(Outcome outcome) { return outcome <= Outcome::Off; }

/// What the user is told (FanMenu.cpp): of fan control turned on or off (`wanted`), and of a choice of who
/// runs the fans that didn't go through
std::wstring Text(Outcome outcome, bool wanted, unsigned long exit_code);
std::wstring ProfileProblem(bool started, unsigned long exit_code);

} // namespace fan_opt_in

#endif // FANOPTIN_HPP_
