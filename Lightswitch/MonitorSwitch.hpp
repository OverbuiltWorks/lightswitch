// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
#ifndef MONITORSWITCH_HPP_
#define MONITORSWITCH_HPP_

#include "DisplayHdr.h"
#include "WinSdk.h"

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

/**
 * The PC's monitors off and on again while it is used through a virtual display (a remote desktop
 * or streaming program's). Off, they are taken out of Windows' desktop: without a picture they go
 * to sleep by themselves, whatever make they are. On, they are put back as they were.
 *
 * Nobody may be left with every screen dark. So they only go off while a virtual display is there,
 * and come back when that goes, when the program ends, and when nobody answers the question that
 * then shows on the virtual display. Windows is never told to store it: a restart brings them back.
 */
namespace monitor_switch {

/// A display Windows knows of
struct Display
{
    hdrctl::OutputRef id;
    bool active = false;    ///< part of the desktop
    bool connected = false; ///< there, part of the desktop or not
    bool is_virtual = false;
};

/// What can be done now
enum class Offer
{
    Nothing, ///< no virtual display to use instead, or no monitor
    Off,
    On,
};
Offer OfferFrom(const std::vector<Display>& displays);

/// Windows' own description of the desktop: which displays, where, in what mode
struct Desktop
{
    std::vector<DISPLAYCONFIG_PATH_INFO> paths;
    std::vector<DISPLAYCONFIG_MODE_INFO> modes;
    /// Its monitors, in what SwitchOff keeps for the way back: once a display has gone with its
    /// adapter, nothing can be asked about it any more
    std::vector<hdrctl::OutputRef> monitors;
};

/// `now` without its real displays; nothing where that would leave none, or change nothing. The
/// virtual display nearest to the main one's place becomes the main one (at 0, 0), the others stay
/// where they are around it.
std::optional<Desktop> WithoutMonitors(const Desktop& now, const std::function<bool(const DISPLAYCONFIG_PATH_INFO&)>& is_virtual);

/**
 * `before` without the displays that aren't `there` any more (a virtual display that went first, a
 * monitor that hasn't reported in yet): everything else keeps its place, its mode and its scale.
 * Where the main one has gone, the one nearest to it takes its place. Nothing where all are there,
 * or none.
 */
std::optional<Desktop> WithoutGone(const Desktop& before, const std::vector<Display>& there);
/// Whether every display of `want` shows, and where it is to be
bool InPlace(const Desktop& now, const Desktop& want);

/// The three calls to Windows; the unit tests have a Windows of their own
class System
{
public:
    virtual ~System() = default;
    virtual bool Read(Desktop& now) = 0;
    /// Every display that is connected or active; false when Windows doesn't say
    virtual bool List(std::vector<Display>& displays) = 0;
    /// SetDisplayConfig; `to` null for the topologies Windows keeps itself
    virtual LONG Set(const Desktop* to, UINT32 flags) = 0;
    virtual bool IsVirtual(const DISPLAYCONFIG_PATH_INFO& path) = 0;
    /// Whether this PC falls asleep as soon as Windows turns the picture off (Modern Standby)
    virtual bool SleepsWithPicture() { return false; }
};
System& Windows();

struct Outcome
{
    bool done = false;
    LONG error = 0;  ///< Windows' last answer when it refused
    std::string how; ///< for the log
    /// Switched on: the monitors of `before` that Windows doesn't list yet (one that sleeps
    /// deeply takes seconds to report in)
    std::vector<hdrctl::OutputRef> late;
};
/// `before` gets the desktop as it was, for On
Outcome SwitchOff(System& system, Desktop& before);
/// As it was (`before`, without what has gone since), else as Windows remembers it, else every display
/// side by side. `only_before`: nothing but the first (monitors are on already, and one more has come).
Outcome SwitchOn(System& system, const Desktop& before, bool only_before = false);

/// What is to follow when the displays have changed while the monitors are off
class Keeper
{
public:
    enum class Next
    {
        Nothing,
        On,       ///< no display is left, or somebody wants them on: the monitors have to come back
        OffAgain, ///< they came back by themselves after going off (one reported in again as it fell asleep)
        Over,     ///< they are on again, by Windows or by hand: so be it
    };
    void WentOff(uint64_t now)
    {
        off = true;
        since = now;
        again = 0;
        wanted = false;
        fewest = -1;
        arrived_at.reset();
    }
    void WentOn() { off = false; }
    /// Somebody has asked for them. It stays so until one is on: one that sleeps comes on once it reports in
    void WantOn() { wanted = off; }
    bool Wanted() const { return off && wanted; }
    bool Off() const { return off; }
    /// Windows says that a monitor was connected just now
    void Arrived(uint64_t now) { arrived_at = now; }
    Next Look(const std::vector<Display>& displays, uint64_t now);

    static constexpr uint64_t restless_ms = 30000;
    static constexpr int most_again = 2;
    /* A monitor that falls asleep may drop off its cable and report in again, and Windows then
     * lights it: that is not what anybody asked for. Somebody who presses Win+P in the same half
     * minute did ask for it, and the monitors were connected all the while. So a monitor that is
     * on again counts as restless only right after it went off, or when one was connected
     * just before. */
    static constexpr uint64_t settle_ms = 5000;
    static constexpr uint64_t arrival_ms = 5000;

private:
    bool off = false, wanted = false;
    uint64_t since = 0;
    int again = 0;
    int fewest = -1; ///< monitors listed at the look that found the fewest, -1 before the first
    std::optional<uint64_t> arrived_at;
};

/// Carries the switches out on a thread of its own (Windows takes a second or more) and keeps watch
class Switch
{
public:
    /// `done_message` is posted to `window` when a switch is over (see Finish). `system` outlives this and its threads
    Switch(HWND window, UINT done_message, System& system = Windows());
    ~Switch();
    Switch(const Switch&) = delete;
    Switch& operator=(const Switch&) = delete;

    /// Asks Windows what there is now; true when the offer has changed
    bool Look();
    Offer Now() const { return offer; }
    bool VirtualHere() const { return virtual_here; }
    /// A virtual display is used and Windows sees no monitor: off at its own button, or its cable is out. Only that button helps.
    bool OutOfReach() const { return offer == Offer::Nothing && virtual_here; }
    bool OffByUs() const { return keeper.Off(); }
    bool Busy() const { return busy; }
    /// How often it has been put right since the last switch someone asked for
    int Tries() const { return tries; }

    /// False when that can't be done now, or one is under way
    bool Begin(bool on, const char* origin);
    /// The monitors on, now or as soon as they can be: also while a switch is under way
    void Back(const char* origin);
    bool BackWanted() const { return keeper.Wanted(); }
    struct Finished
    {
        bool on = false, done = false, fresh = false; ///< fresh: asked for by someone, not a second try
    };
    Finished Finish(WPARAM wparam, LPARAM lparam);
    /// The displays may have changed, or some time has passed: puts right what has to be
    void Check();
    /// Windows says that a monitor was connected just now (see Keeper)
    void Arrived();
    /// On again, but for a monitor that hasn't reported in yet: it is looked for (Check) for a while,
    /// as Windows may put it, and with it the others, elsewhere than they were
    /// (one that Windows refused to put in its place waits for Again, not for the timer)
    bool WaitsForLate() const { return !late.empty() && !late_refused; }
    bool HasLate() const { return !late.empty(); }
    static constexpr uint64_t late_ms = 20000;
    /**
     * Windows has turned the picture off, or on again. A PC with Modern Standby is asleep from then
     * on: it stops this program before it tells of the sleep, and on waking up it shows the lock
     * screen, where nobody can switch the monitors. So they come back now. Any other PC says so
     * before it sleeps (PutBack), and there a picture that Windows turns off only means that
     * nobody has touched the PC for a while: whoever uses it through the virtual display finds it
     * as it was. They are not switched off again when the picture returns: nobody knows who is
     * looking, and their coming on can itself turn the picture on.
     */
    void Picture(bool off);
    /// The program ends, the PC goes to sleep or another person's session takes over: the monitors come back.
    /// Waits at most so long. Where Windows refuses (on the lock screen, or with another person in front of the
    /// PC) that stays wanted, and Check goes on trying.
    void PutBack(DWORD wait_ms, const char* why = "Lightswitch lets go of the PC");
    /// Waits, at most so long, for the PutBack under way
    void WaitBack(DWORD wait_ms);
    /// Unlocked, awake, or this person's session is back: what was refused may work now. Looks at once,
    /// and often again from then on
    void Again();
    /// The last time the monitors were left off (the program was ended by force): they are to come on
    void LeftOff();
    /// Whether the monitors being off is to be remembered beyond the end of the program; told as it changes
    std::function<void(bool off)> on_off;

private:
    HWND window;
    UINT done_message;
    System& system;
    Offer offer = Offer::Nothing;
    bool virtual_here = false;
    bool busy = false;
    int tries = 0;
    Keeper keeper;
    unsigned run = 0; ///< the last switch started
    bool going_off = false, told_off = false;
    /// Shared with the thread, which may outlive this
    struct Shared
    {
        std::atomic<unsigned> run { 0 }; ///< a switch off that isn't this one any more is not carried out
        std::atomic<unsigned> is_back { 0 }; ///< the last PutBack that a monitor came on after
        std::mutex mutex;
        Desktop before;
        std::vector<hdrctl::OutputRef> late; ///< what the last switch on found missing
    };
    std::shared_ptr<Shared> shared = std::make_shared<Shared>();
    std::shared_ptr<void> back; ///< an event: the last PutBack is over
    std::vector<hdrctl::OutputRef> late;
    uint64_t late_until = 0;
    bool late_refused = false; ///< it is there, and Windows didn't let it be put in its place (the lock screen)
    bool for_late_now = false; ///< the switch under way is for a late one

    /// `for_late`: the monitors are on already, and one that was missing has come
    void Start(bool on, bool fresh, std::string origin, bool for_late = false);
    void LookForLate();
    void TellOff();
};

} // namespace monitor_switch

#endif // MONITORSWITCH_HPP_
