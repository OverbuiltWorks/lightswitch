// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
#ifndef AWAYRULES_HPP_
#define AWAYRULES_HPP_

/**
 * When the lights go dark because nobody can see them, by the two options in the settings menu:
 * locked or asleep, and the monitors off. Pure, for the unit tests.
 */
namespace away {

struct Now
{
    bool locked = false;       ///< the session is locked
    bool suspending = false;   ///< the PC is going to sleep, or asleep
    bool ending = false;       ///< signing out or shutting down
    bool displays_off = false; ///< Windows has switched the displays off
    bool none_on = false;      ///< no monitor is on (their own buttons, or only a virtual display is left)
    bool others_turn = false;  ///< another person's session uses the PC and its lights
    bool lit = true;           ///< Lighting is on
};

struct Options
{
    bool locked_or_asleep = true;
    bool monitors_off = true;
};

/// Whether the monitors are worth asking: the option is on, and only their answer can still change something
inline bool Watch(const Now& n, const Options& o)
{
    return o.monitors_off && n.lit && !n.suspending && !n.ending && !n.displays_off && !n.others_turn
        && !(n.locked && o.locked_or_asleep);
}

/// Whether the lights are to be dark. (Asleep, the monitors are off too, so either option counts.)
inline bool Dark(const Now& n, const Options& o)
{
    return (o.locked_or_asleep && (n.locked || n.suspending || n.ending))
        || (o.monitors_off && (n.displays_off || n.suspending || n.none_on))
        || ((o.locked_or_asleep || o.monitors_off) && n.others_turn);
}

/// Whether nobody is at the PC, whatever the options say
inline bool Nobody(const Now& n)
{
    return n.locked || n.suspending || n.ending || n.displays_off || n.none_on || n.others_turn;
}

/// Whether `GUID_CONSOLE_DISPLAY_STATE` (0: off, 1: on, 2: dimmed) counts the displays as off.
/// Dimmed while already off (0 -> 2) is not a wake; dimmed from on (1 -> 2) leaves them on until
/// Windows turns them off (0) or the monitors themselves stop answering.
inline bool DisplaysOff(unsigned long state, bool was_off)
{
    return state == 0 || (state == 2 && was_off);
}

/// Whether turning the master switch on from off must set `away` atomically before lighting
/// threads wake up (so a schedule, hotkey or CLI command never flashes RGB while monitors are off).
inline bool StayDarkOnMasterOn(bool master_was_on, bool already_away, bool dark_now)
{
    return !master_was_on && !already_away && dark_now;
}

/// Whether starting monitor watching (or turning Lighting master on from off) should assume known
/// DDC/CI-answering physical displays are off until the immediate quick probe verifies them.
/// Never on initial startup (`!away_seen`); always when preserving an existing blackout
/// (`was_dark`); and when Lighting turns on from off without recent local desk input (e.g.
/// scheduled scenes or remote sessions). Pure, for unit tests.
inline bool AssumeKnownOff(bool away_seen, bool was_dark, bool was_lit, bool local_desk_active)
{
    if (!away_seen)
        return false;
    return was_dark || (!was_lit && !local_desk_active);
}

/// Whether a controller that is no longer driven (`touched`: it was) gets the mode it had before back now.
/// Not while nobody is looking: that mode may well be lit (a rainbow of its own), and a scene that leaves
/// the controller out must not light up a dark room. It stays black until somebody is back.
inline bool HandBackNow(bool driven, bool touched, bool away)
{
    return !driven && touched && !away;
}

} // namespace away

#endif // AWAYRULES_HPP_
