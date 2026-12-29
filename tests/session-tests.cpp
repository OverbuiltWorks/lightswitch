// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
/* What the program does as sessions, monitors and the desktop come and go: the pure decisions
 * (Lightswitch/SessionCore.hpp, HdrWish.hpp, HdrProgramsCore.hpp, SilentMonitors.hpp, lighting/IdlePace.hpp). Nothing on the PC is
 * switched or asked. */

#include "HdrProgramsCore.hpp"
#include "HdrWish.hpp"
#include "SessionCore.hpp"
#include "SilentMonitors.hpp"
#include "lighting/IdlePace.hpp"

#include <cstdint>
#include <cstdio>
#include <random>
#include <string>
#include <vector>

static int failures = 0;

static void Check(bool ok, const std::string& what)
{
    if (!ok) {
        failures++;
        std::printf("FAIL: %s\n", what.c_str());
    }
}

static void HdrWishTests()
{
    using hdr_wish::Wish;
    using hdrctl::State;
    {
        Wish w;
        w.Asked(true);
        Check(!w.Finished(true, true, true) && !w.Waits(), "a switch that worked leaves nothing");
        w.Asked(true);
        Check(!w.Finished(true, false, true) && !w.Waits(), "refused with the desktop there: said at once");
        w.Asked(true);
        Check(w.Finished(true, false, false) && w.Waits(), "refused as the PC was locked meanwhile: waits");
        Check(!w.Look(State::Off, false), "not while it is locked");
        Check(!w.Look(State::Unavailable, true) && w.Waits(), "not before the display is back");
        Check(w.Look(State::Off, true) == true, "then it is done");
        w.Asked(true);
        w.Again();
        Check(!w.Finished(true, false, false) && !w.Waits(), "refused again: not a third time");
    }
    {
        Wish w;
        w.Asked(false);
        Check(w.Finished(true, false, true), "asked while the screen saver showed, over by the answer");
        Check(!w.Look(State::On, true) && !w.Waits(), "switched some other way meanwhile: nothing to do");
        w.Asked(false);
        w.Finished(true, false, false);
        w.Asked(true);
        Check(!w.Waits(), "a new switch by hand replaces the wish");
        w.Finished(false, true, true);
        w.OtherAsked();
        Check(!w.Finished(true, false, false) && !w.Waits(), "a refusal of HDR for programs is not the user's wish");
    }

    using hdr_programs::Core;
    const std::wstring game = L"game.exe", none;
    {
        Core c;
        Check(!c.Look(game, State::Off, false).to, "a program that starts on a locked PC: not tried");
        Check(!c.Look(game, State::Off, false).to, "nor at the next look");
        Check(c.Look(game, State::Off, true).to == true, "HDR goes on after the unlock");
        c.Finished(true, false, true);
        Check(c.Look(none, State::On, true).to == false, "and off at the end");
    }
    {
        Core c;
        Check(c.Look(game, State::Off, true).to == true, "started just before the lock");
        c.Finished(false, true, false);
        Check(!c.Look(game, State::Off, false).to && !c.Owes(), "refused as it was locked");
        Check(c.Look(game, State::Off, true).to == true, "once more after the unlock");
        c.Finished(false, true, true);
        Check(!c.Look(game, State::Off, true).to, "refused with the desktop there: that was it");
    }
    {
        Core c;
        c.Look(game, State::Off, false);
        Check(!c.Look(none, State::Off, true).to && !c.on_owed, "ended while locked: nothing left to do");
        c.Look(game, State::Off, false);
        Check(!c.Look(game, State::On, true).to && !c.on_owed, "on already at the unlock: not this one's");
        Check(!c.Look(game, State::Off, true).to, "and a switch off by hand then stands");
    }
}

/// Looks every `step` ms with the input times a scene gives; the time (from the first silent look)
/// at which each verdict first came, or -1
struct Verdicts
{
    int off = -1, in_use = -1;
};
template <typename Input>
static Verdicts Watch(Input last_input_at, int seconds, int step = 5000)
{
    using brightness::SilentMonitors;
    SilentMonitors m;
    const uint64_t start = 1000000;
    m.Start(start);
    Verdicts v;
    for (int t = 0; t <= seconds * 1000; t += t == 0 ? 3000 : step) {
        int64_t input = last_input_at(t);
        auto says = m.Look(start + t, uint64_t(t - input));
        if (says == SilentMonitors::Says::Off && v.off < 0 && t >= 3000)
            v.off = t;
        if (says == SilentMonitors::Says::InUse) {
            v.in_use = t;
            break;
        }
    }
    return v;
}

static void SilentMonitorTests()
{
    Check(Watch([](int) { return -4000; }, 60).off == 3000, "switched off by the button: dark at the confirming look");
    Check(Watch([](int t) { return std::min(t, 1500); }, 60).off == 3000, "the hand leaving the mouse doesn't hold it up");
    {
        auto v = Watch([](int t) { return t < 20000 ? -60000 : t < 21000 ? 20000 : 20500; }, 120);
        Check(v.off == 3000 && v.in_use < 0, "a bump in the dark is no use of the PC");
    }
    {
        auto v = Watch([](int t) { return t - 300; }, 120, 2000);
        Check(v.off < 0 && v.in_use > 0 && v.in_use <= 15000, "typing all the while: never dark");
    }
    {
        // Somebody reading: a scroll every 7 s
        auto v = Watch([](int t) { return t / 7000 * 7000; }, 120, 2000);
        Check(v.in_use > 0 && v.in_use <= 30000 && (v.off < 0 || v.off <= 7000), "reading: known to be in use within half a minute");
    }
    {
        auto v = Watch([](int t) { return t < 60000 ? -5000 : t - 100; }, 120, 2000);
        Check(v.off == 3000 && v.in_use >= 60000 && v.in_use <= 72000, "dark, then used: on again within seconds, not minutes");
    }
    {
        // A mouse jiggler once a minute, with the monitors off
        auto v = Watch([](int t) { return t / 60000 * 60000; }, 1800, 2000);
        Check(v.in_use < 0, "a nudge a minute (a jiggler) doesn't light the room");
    }
    // Whatever the input does, a PC nobody touches ends up dark within a quarter of a minute
    std::mt19937 random(12);
    for (int run = 0; run < 2000; run++) {
        int last = int(random() % 15000);
        auto v = Watch([&](int t) { return std::min(t, last); }, 60, 2000 + int(random() % 3) * 1000);
        Check(v.in_use >= 0 || (v.off >= 3000 && v.off <= last + 16000), "untouched ends dark");
    }
    {
        // Somebody streaming from elsewhere (Moonlight, Remote Desktop): their input says nothing of the monitors
        brightness::SilentMonitors m;
        m.Start(1000000);
        bool in_use = false;
        for (int t = 3000; t <= 120000; t += 2000)
            in_use |= m.Look(1000000 + t, brightness::SilentMonitors::kNoInput) == brightness::SilentMonitors::Says::InUse;
        Check(!in_use, "input from a remote session never counts as use of the monitors");
    }
}

/// Looks every `step` ms at a monitor doubted at 0, with the input times a scene gives (INT64_MIN:
/// none, as from a remote session); the time at which each verdict first came, or -1
struct DoubtVerdicts
{
    int off = -1, sure = -1;
};
template <typename Input>
static DoubtVerdicts Doubt(Input last_input_at, int seconds, int step = 5000)
{
    using brightness::DoubtedMonitor;
    const uint64_t start = 5000000;
    DoubtedMonitor d(start);
    DoubtVerdicts v;
    for (int t = step; t <= seconds * 1000; t += step) {
        int64_t input = last_input_at(t);
        uint64_t age = input == INT64_MIN ? brightness::SilentMonitors::kNoInput : uint64_t(t - input);
        auto says = d.Look(start + t, age);
        if (says == DoubtedMonitor::Says::Off) {
            v.off = t;
            break;
        }
        if (says == DoubtedMonitor::Says::Sure) {
            v.sure = t;
            break;
        }
    }
    return v;
}

static void DoubtedMonitorTests()
{
    using brightness::DoubtedMonitor;
    {
        /* As on 29 December: both monitors off with their buttons, lights out; 18 s later a few
         * seconds of input (a mouse that misbehaved, or a hand) made the silent monitor count as
         * on, and in 0.13.0 the lights stayed on until the monitors were on again */
        auto v = Doubt([](int t) { return std::min(t, 4000); }, 3600);
        Check(v.off > 0 && v.off <= 4000 + int(DoubtedMonitor::kRearm) + 5000 && v.sure < 0,
              "a burst of input with the monitors off: their silence counts again within about a minute");
    }
    {
        auto v = Doubt([](int) { return INT64_MIN; }, 600);
        Check(v.off == 5000, "used only from elsewhere (Moonlight, a virtual display): dark again at the next look");
    }
    {
        auto v = Doubt([](int t) { return t - 300; }, 3600);
        Check(v.sure > 0 && v.sure >= int(DoubtedMonitor::kSure) && v.sure <= int(DoubtedMonitor::kSure) + 10000 && v.off < 0,
              "used all along for ten minutes: on and silent for good (DDC/CI switched off in its menu)");
    }
    {
        // Reading: a scroll every 20 s, never a minute's pause
        auto v = Doubt([](int t) { return t / 20000 * 20000; }, 3600);
        Check(v.off < 0 && v.sure > 0, "reading with a scroll now and then keeps it on");
    }
    {
        // A mouse that clicks by itself every 45 s (gaps longer than kGap, shorter than kRearm): on, never sure
        auto v = Doubt([](int t) { return t / 45000 * 45000; }, 7200);
        Check(v.off < 0 && v.sure < 0, "stray clicks with long gaps never make the silence count as on for good");
    }
    {
        auto v = Doubt([](int t) { return t < 300000 ? t - 100 : 300000; }, 3600);
        Check(v.sure < 0 && v.off > 300000 && v.off <= 300000 + int(DoubtedMonitor::kRearm) + 5000,
              "used for five minutes, then left with the monitors off: dark a minute later");
    }
}

static void PresenceEdgeTests()
{
    using namespace brightness;
    // #3: Debounce incomplete display listings while already dark
    {
        IncompleteListing inc;
        Check(!inc.Wakes(false, false), "incomplete listing while already lit does not report wake");
        Check(inc.Misses() == 0, "misses stay 0 while lit");
        Check(!inc.Wakes(false, true) && inc.Misses() == 1, "first transient incomplete listing while dark is ignored");
        Check(!inc.Wakes(false, true) && inc.Misses() == 2, "second consecutive incomplete listing while dark is ignored");
        Check(!inc.Wakes(true, true) && inc.Misses() == 0, "a complete listing resets the miss counter");
        Check(!inc.Wakes(false, true) && !inc.Wakes(false, true) && inc.Wakes(false, true),
              "three consecutive incomplete listings fail safe and wake lights");
        Check(inc.Misses() == 0, "miss counter resets after fail-safe wake");
        inc.Wakes(false, true);
        inc.Reset();
        Check(inc.Misses() == 0, "Reset clears miss counter");
    }

    // #4: Switched-off Windows DXVA2 monitor with null physical handle counts as silent unless duplicated
    Check(CountsAsSilent(false, false, false), "Windows DXVA2 known monitor with null handle (not duplicated) counts as silent");
    Check(!CountsAsSilent(false, false, true), "Windows DXVA2 duplicated display cannot be told apart, counts as on");
    Check(CountsAsSilent(true, true, false), "NVIDIA route no-answer / no-output counts as silent");
    Check(!CountsAsSilent(true, false, false), "NVIDIA route not asked (ambiguous/no driver) counts as on");

    // #2: ListedNoneOn consistency with Judge (empty list + standby EDID + silent monitors)
    const std::set<std::wstring> none;
    const std::set<std::wstring> known { L"\\\\?\\DISPLAY#DEL41A3#1" };
    const std::set<std::wstring> silent { L"\\\\?\\DISPLAY#DEL41A3#1" };
    std::wstring why;
    Check(!ListedNoneOn(false, {}, none, none, true, why), "incomplete list never says none on");
    Check(ListedNoneOn(true, {}, none, none, false, why) && why == L"Windows lists no display",
          "complete empty display list says no display on (consistent with Judge)");
    const ListedDisplay standby { L"AW3225QF", L"\\\\?\\DISPLAY#DEL41A3#1", false, false, false };
    const ListedDisplay unknown { L"Plain Monitor", L"\\\\?\\DISPLAY#UNK0001#1", false, false, false };
    const ListedDisplay laptop { L"Built-in display", L"\\\\?\\DISPLAY#BOE0900#1", false, false, true };
    const ListedDisplay virt { L"Virtual Display", L"DISPLAY2/1", true, false, false };
    const ListedDisplay no_edid { L"DP Monitor", L"DISPLAY1/0", false, true, false };
    Check(ListedNoneOn(true, { virt, no_edid }, none, none, false, why), "virtual + no-monitor-device counts as none on");
    Check(ListedNoneOn(true, { standby }, none, silent, false, why),
          "standby physical monitor already known silent counts as off even without assume_known_off");
    Check(!ListedNoneOn(true, { standby }, known, none, false, why),
          "known-answering monitor not yet silent counts as on when not preserving dark (no blink when toggling option)");
    Check(ListedNoneOn(true, { standby }, known, none, true, why),
          "standby physical monitor in known-answering set preserves dark across 0 -> 1 wake or master-on");
    Check(ListedNoneOn(true, { virt, standby }, known, none, true, why),
          "Moonlight virtual display + known standby physical monitor preserves dark");
    Check(HasVirtualDisplay({ virt, standby }) && !HasVirtualDisplay({ standby }),
          "HasVirtualDisplay detects streaming virtual display");
    Check(ListedNoneOn(true, { virt, standby }, known, none, false, why, true),
          "assume_if_virtual stays dark when streaming virtual display is present alongside known standby monitor");
    Check(!ListedNoneOn(true, { standby }, known, none, false, why, true),
          "assume_if_virtual does not black out normal desk monitor when no virtual display is present");
    Check(!ListedNoneOn(true, { virt, standby }, known, none, false, why, false),
          "startup (both assume flags false) does not black out physical monitor even with a virtual display adapter");
    Check(!ListedNoneOn(true, { standby, unknown }, known, silent, true, why),
          "unknown (never-DDC/CI) physical monitor still counts as on");
    Check(!ListedNoneOn(true, { laptop }, { laptop.key }, { laptop.key }, true, why),
          "built-in internal display never counts as DDC/CI-silent");
}

/// The pause after a refused color, which somebody coming back doesn't wait out
static void PauseAfterBlackTests()
{
    idle_pace::PauseAfterBlack p;
    Check(!p.EndsWith(false), "nothing was refused");
    p.Failed(true);
    Check(!p.EndsWith(true), "black again waits");
    Check(p.EndsWith(false), "the first colors after a refused black don't");
    Check(!p.EndsWith(false), "the next ones do, so a monitor that refuses isn't asked over and over");
    p.Failed(true);
    p.Failed(false);
    Check(!p.EndsWith(false), "refused colors are waited out");
}

static void IdlePaceTests()
{
    using namespace idle_pace;
    Check(Rest(true, false, 1000000, 0) == kFrameMs, "a moving effect keeps its pace");
    Check(Rest(false, false, 1000000, 990000) == kBriskMs, "just changed: every second");
    Check(Rest(false, true, 1000000, 0) == kBriskMs, "looked at: every second");
    Check(Rest(false, false, 1000000, 0) == kCalmMs, "settled and nobody looks: calm");
    // Ten minutes of a song (or of the Screen effect) on wireless devices alone: nothing has changed since it began
    for (bool screen : { false, true }) {
        unsigned longest = 0;
        for (uint64_t now = 1000; now < 600000;) {
            unsigned rest = Rest(false, WirelessFollows(false, screen, !screen, true), now, 1000);
            longest = std::max(longest, rest);
            now += rest;
        }
        Check(longest == kBriskMs, "wireless devices follow the music and the display every second, however long it goes on");
    }
    Check(!WirelessFollows(false, false, true, false) && !WirelessFollows(false, false, false, true), "... and nothing is woken while it is silent");
    Check(!WirelessFollows(true, true, true, true), "... nor all night for lights that are out");
    Check(LookAgain(false, false, false, 0), "a program is looked for at the start");
    Check(!LookAgain(true, false, false, 60000) && LookAgain(true, false, false, 300000), "... seldom while it isn't there");
    Check(LookAgain(true, false, true, 30000) && LookAgain(true, true, false, 30000), "... and soon when it is waited for, or there");
    Check(kCalmMs * 2 <= 10000, "a still color is still resent every ten seconds");
    Check(RestUntil(5000, 4000) == kBriskMs && RestUntil(5000, 5010) == kBriskMs, "a try that is due");
    Check(RestUntil(5000, 9000) == 4000 && RestUntil(5000, 65000) == 60000, "asleep until the next try");

    // #5c: OpenRGB periodic blackout mode re-assertion cadence (only while away)
    uint64_t next_mode = 0;
    Check(!AwayModeDue(false, 1000, next_mode) && next_mode == 0, "never re-asserts OpenRGB mode while lit");
    Check(AwayModeDue(true, 1000, next_mode) && next_mode == 1000 + kAwayModeMs, "re-asserts once on entering away");
    Check(!AwayModeDue(true, 1000 + kAwayModeMs - 1, next_mode), "does not spam before kAwayModeMs");
    Check(AwayModeDue(true, 1000 + kAwayModeMs, next_mode) && next_mode == 1000 + 2 * kAwayModeMs, "re-asserts again after kAwayModeMs while away");
    Check(!AwayModeDue(false, 1000 + 2 * kAwayModeMs, next_mode) && next_mode == 0, "leaving away resets cadence");
    Check(AwayModeDue(true, 90000, next_mode), "entering away again re-asserts right away");
}

namespace { // (another test file has a type of the same name)

/// One PC, a lock, and the copies of several people signed in to it
struct Pc
{
    struct Copy
    {
        sessions::Core core;
        bool holding_devices = false; ///< until its hand-back is through
        uint64_t handed_back_at = 0;
        bool hangs = false;
    };
    std::vector<Copy> copies;
    std::vector<sessions::Session> list;
    uint32_t console = 0;
    int lock_owner = -1;
    uint64_t now = 1000;

    explicit Pc(size_t n) : copies(n)
    {
        for (uint32_t i = 0; i < n; i++)
            list.push_back({ i + 1, false });
    }
    void Uses(int who) ///< -1: the sign-in screen
    {
        for (size_t i = 0; i < list.size(); i++)
            list[i].active = int(i) == who;
        console = who < 0 ? 99 : uint32_t(who + 1);
    }
    void Step(size_t i)
    {
        Copy& c = copies[i];
        if (c.holding_devices && !c.core.Drives() && now >= c.handed_back_at && !c.hangs) {
            c.holding_devices = false;
            if (lock_owner == int(i))
                lock_owner = -1;
        }
        if (c.holding_devices && !c.core.Drives())
            return; // (its thread is busy handing back)
        bool may = sessions::MayDrive(list, uint32_t(i + 1), console, c.core.Drives());
        auto now_does = c.core.Step(may, now, [&] {
            if (lock_owner != -1 && lock_owner != int(i))
                return false;
            lock_owner = int(i);
            return true;
        });
        if (now_does == sessions::Core::Do::Take)
            c.holding_devices = true;
        else if (now_does == sessions::Core::Do::LetGo)
            c.handed_back_at = now + 1500;
    }
    int Holding() const
    {
        int n = 0;
        for (const Copy& c : copies)
            n += c.holding_devices;
        return n;
    }
};

} // namespace

static void SessionCoreTests()
{
    using sessions::MayDrive;
    Check(MayDrive({ { 1, true } }, 1, 1, false), "the only one signed in");
    Check(!MayDrive({ { 1, false }, { 2, true } }, 1, 2, true), "somebody else uses the PC");
    Check(MayDrive({ { 1, false }, { 2, false } }, 1, 3, true), "the sign-in screen: as it was");
    Check(!MayDrive({ { 1, false }, { 2, false } }, 1, 3, false), "... also for the one that had let go");
    Check(MayDrive({ { 1, true }, { 2, false } }, 1, 7, true), "through Remote Desktop, nobody at the PC");
    Check(!MayDrive({ { 1, true }, { 2, true } }, 1, 2, true), "through Remote Desktop, somebody else at the PC (a server)");
    Check(MayDrive({ { 1, true }, { 2, true } }, 2, 2, false), "... who has them");
    Check(MayDrive({}, 1, 1, true), "no list to be had: as it was");

    {
        Pc pc(1);
        pc.Uses(0);
        pc.Step(0);
        Check(pc.copies[0].core.Drives() && !pc.copies[0].core.WithoutLock(), "one person: at once, and for good");
        pc.Uses(-1);
        pc.Step(0);
        Check(pc.copies[0].core.Drives(), "locked to the sign-in screen: nothing is handed back");
    }
    {
        // The other copy hangs while it hands back: waited for, but not for ever
        Pc pc(2);
        pc.Uses(0);
        pc.Step(0);
        pc.copies[0].hangs = true;
        pc.Uses(1);
        pc.Step(0);
        uint64_t start = pc.now;
        while (!pc.copies[1].core.Drives() && pc.now < start + 60000) {
            pc.Step(1);
            pc.now += 500;
        }
        Check(pc.copies[1].core.Drives() && pc.copies[1].core.WithoutLock(), "a copy that hangs doesn't keep the devices");
        Check(pc.now - start >= sessions::Core::kPatienceMs && pc.now - start <= sessions::Core::kPatienceMs + 1500, "after ten seconds");
    }
    // Three people, switching at random moments, copies looking at random moments
    std::mt19937 random(7);
    int both = 0, wrong = 0;
    for (int run = 0; run < 300; run++) {
        Pc pc(3);
        int user = int(random() % 3);
        pc.Uses(user);
        for (int sw = 0; sw < 20; sw++) {
            uint64_t until = pc.now + 200 + random() % 9000;
            while (pc.now < until) {
                pc.Step(random() % 3);
                pc.now += 1 + random() % 200;
                both += pc.Holding() > 1;
            }
            user = int(random() % 4) - 1;
            pc.Uses(user);
        }
        user = int(random() % 3);
        pc.Uses(user);
        for (int i = 0; i < 40; i++, pc.now += 500)
            for (size_t c = 0; c < 3; c++) {
                pc.Step(c);
                both += pc.Holding() > 1;
            }
        for (int c = 0; c < 3; c++)
            wrong += pc.copies[c].core.Drives() != (c == user);
    }
    Check(both == 0, "never two copies on the devices at a time");
    Check(wrong == 0, "the one who uses the PC has them in the end");
}

int SessionTests()
{
    SessionCoreTests();
    IdlePaceTests();
    PauseAfterBlackTests();
    HdrWishTests();
    SilentMonitorTests();
    DoubtedMonitorTests();
    PresenceEdgeTests();
    return failures;
}
