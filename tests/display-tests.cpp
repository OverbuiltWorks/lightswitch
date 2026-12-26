// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
/* What is decided about displays: the pointer after an HDR switch, which reads of the HDR state count, the
 * older color requests, sliders that are being moved, the SDR content brightness and its thread, Night
 * light's stored value, the wheel over an icon, and what the stats page reckons. No display, no monitor and
 * no setting of the PC is asked or changed: the displays are this test's own, Night light's key is in a
 * file of this test's. */

#include "Brightness.hpp"
#include "DisplayHdr.h"
#include "HdrWatch.hpp"
#include "IconWheel.hpp"
#include "NightLight.hpp"
#include "SdrWriter.hpp"
#include "lighting/StatsRules.hpp"

#include <atomic>
#include <cstdio>
#include <cwctype>
#include <string>
#include <vector>

namespace {

int failed = 0;
void Check(bool ok, const char* what)
{
    if (!ok) {
        failed++;
        std::printf("FAIL: displays: %s\n", what);
    }
}

template<typename F> bool Within(DWORD ms, F there)
{
    for (const ULONGLONG end = GetTickCount64() + ms; GetTickCount64() < end; Sleep(2))
        if (there())
            return true;
    return there();
}

void PointerTests()
{
    hdr_watch::Pointer p;
    p.monitors = { { 0, 0, 3840, 2160 }, { 3840, 200, 6400, 1640 } };
    p.before = { 100, 200 };
    p.now = { 1920, 1080 };
    Check(PutPointerBack(p), "Windows has put the pointer in the middle of the screen: back");
    p.now = { 5120, 920 };
    Check(PutPointerBack(p), "or of another one");
    p.taken = true;
    Check(!PutPointerBack(p), "in a game: never");
    p.taken = false;
    p.now = { 640, 900 };
    Check(!PutPointerBack(p), "it is somewhere else: somebody moved it during the switch");
    p.now = p.before = { 1920, 1080 };
    Check(!PutPointerBack(p), "it was there all the time");
}

void ReadsTests()
{
    hdr_watch::Reads reads;
    const unsigned first = reads.Number();
    Check(reads.Want(false) && !reads.Want(false), "one read at a time");
    Check(reads.Take(first) && !reads.Again(), "its answer counts, and none follows");
    Check(reads.Want(false) && !reads.Want(true), "a display change while one is under way");
    Check(reads.Take(first) && reads.Again() && !reads.Again(), "one more follows it, once");
    Check(reads.Want(false), "a read begins ...");
    reads.Outdate();
    Check(!reads.Take(first) && reads.Want(false) && reads.Take(reads.Number()), "... and HDR is switched: what was read before says nothing any more");
}

void RequestTests()
{
    Check(!hdrctl::OlderRequestHelps(ERROR_SUCCESS), "Windows answers the HDR request: the older one is never sent");
    Check(!hdrctl::OlderRequestHelps(ERROR_ACCESS_DENIED) && !hdrctl::OlderRequestHelps(ERROR_GEN_FAILURE), "nor when it can't say for the moment");
    Check(hdrctl::OlderRequestHelps(ERROR_INVALID_PARAMETER) && hdrctl::OlderRequestHelps(ERROR_NOT_SUPPORTED), "only where it doesn't know the request");
    Check(hdrctl::IsBuiltInConnection(DISPLAYCONFIG_OUTPUT_TECHNOLOGY_LVDS) && hdrctl::IsBuiltInConnection(DISPLAYCONFIG_OUTPUT_TECHNOLOGY_INTERNAL)
              && !hdrctl::IsBuiltInConnection(DISPLAYCONFIG_OUTPUT_TECHNOLOGY_HDMI),
          "a panel on LVDS is built in");
}

void SliderTests()
{
    using namespace brightness;
    DisplayState was, now;
    was.key = now.key = L"a";
    was.backlight = { Method::DDC, 40, true };
    now = was;
    now.backlight.applies = false; // (it ignores its backlight in HDR, noticed while it is being set)
    DisplayState later = now;
    Check(KeepWhileSet(was, now, Kind::Backlight, true) && now.backlight.applies && now.backlight.percent == 40, "a slider that is held stays");
    Check(!KeepWhileSet(was, later, Kind::Backlight, false) && !later.backlight.applies, "let go of, it goes");
    now = was;
    now.backlight = {};
    Check(KeepWhileSet(was, now, Kind::Backlight, true) && now.backlight.method == Method::DDC, "also when the monitor doesn't answer for a moment");
    now = was;
    now.backlight.percent = 70;
    Check(!KeepWhileSet(was, now, Kind::Backlight, true) && now.backlight.percent == 70, "one that is still there is as it was found");
}

/// Displays that take a value, refuse it, or take their time
struct Desk
{
    std::mutex mutex;
    std::vector<std::pair<std::wstring, int>> written;
    std::atomic<int> took { 0 }, told { 0 };
    std::atomic<bool> hold { false }, refuse { false }, refusal_said { false };
    SdrWriter writer { { [this](const SdrWriter::Target& t, int percent) {
                            took++;
                            while (hold)
                                Sleep(1);
                            std::lock_guard lock(mutex);
                            if (refuse)
                                return false;
                            written.emplace_back(t.key, percent);
                            return true;
                        },
                         [this](bool refused) { refusal_said = refused; },
                         [this](SdrNotice::Send) { told++; },
                         [](const SdrWriter::Target&, int, bool) {} } };

    size_t Count()
    {
        std::lock_guard lock(mutex);
        return written.size();
    }
    std::pair<std::wstring, int> Last()
    {
        std::lock_guard lock(mutex);
        return written.empty() ? std::pair<std::wstring, int> {} : written.back();
    }
};

void SdrTests()
{
    using hdrctl::State;
    const SdrWriter::Target a { L"a", L"A", { 0, 0, 1 }, State::On, true }, b { L"b", L"B", { 0, 0, 2 }, State::On, true },
        off { L"c", L"C", { 0, 0, 3 }, State::Off, false };
    {
        Desk desk;
        desk.writer.Displays({ a, b, off });
        desk.writer.Set(L"c", 50);
        desk.writer.Set(L"nobody", 50);
        desk.hold = true;
        const unsigned read_at = desk.writer.Now();
        desk.writer.Set(L"a", 10);
        Check(Within(3000, [&] { return desk.took == 1; }), "a value is written at once");
        for (int percent = 11; percent <= 60; percent++)
            desk.writer.Set(L"a", percent);
        Check(desk.writer.Shown(L"a", read_at) == 60, "the last value is shown while an earlier one is being written");
        desk.hold = false;
        Check(Within(3000, [&] { return desk.Count() == 2; }) && desk.Last() == std::pair<std::wstring, int> { L"a", 60 },
              "of the values that came meanwhile only the last one is written");
        Check(Within(3000, [&] { return desk.writer.Shown(L"a", desk.writer.Now() - 1) == 60; }), "read just before that: what was written counts");
        Check(!desk.writer.Shown(L"a", desk.writer.Now()), "read after it: what was read counts");
        Check(Within(3000, [&] { return desk.told > 0; }), "other programs are told once it rests");
    }
    {
        Desk desk;
        desk.writer.Displays({ a, b });
        desk.refuse = true;
        desk.writer.SetAll(30);
        Check(Within(3000, [&] { return desk.took == 2 && desk.refusal_said; }) && desk.writer.Refused(L"a"), "refused: known, and said");
        desk.writer.Set(L"b", 31); // (on its own now)
        Sleep(30);
        Check(desk.took == 2, "a display that refuses isn't asked at every move of the slider");
        desk.refuse = false;
        desk.writer.Forget();
        desk.writer.Displays({ a, b });
        Check(Within(3000, [&] { return desk.Count() == 2; }) && desk.Last() == std::pair<std::wstring, int> { L"b", 31 },
              "found anew: the linked value reaches the one that missed it, its own value the one set alone");
        desk.writer.Displays({ a, b });
        Sleep(30);
        Check(desk.Count() == 2, "once");
    }
    // Set while the displays are being detected: refused by the display as it was, taken by it as it is now
    {
        Desk desk;
        desk.writer.Displays({ a });
        desk.writer.Forget();
        desk.refuse = true;
        desk.writer.Set(L"a", 44);
        Check(Within(3000, [&] { return desk.writer.Refused(L"a"); }), "refused in the middle of a detection");
        desk.refuse = false;
        desk.writer.Detected();
        Check(!desk.writer.Refused(L"a"), "that says nothing of the display as it is after it");
        desk.writer.Displays({ a });
        Check(Within(3000, [&] { return desk.Count() == 1; }) && desk.Last() == std::pair<std::wstring, int> { L"a", 44 }, "and it gets its value");
    }
    // Set while its control is missing for a moment
    {
        Desk desk;
        SdrWriter::Target without = a;
        without.applies = false;
        desk.writer.Displays({ without });
        desk.writer.Set(L"a", 20);
        desk.writer.Set(L"a", 21);
        Sleep(30);
        Check(desk.Count() == 0, "no control: nothing is written");
        desk.writer.Displays({ a });
        Check(Within(3000, [&] { return desk.Count() == 1; }) && desk.Last() == std::pair<std::wstring, int> { L"a", 21 }, "it is back: the last value");
    }
}

using Bytes = std::vector<uint8_t>;

constexpr uint64_t kThen = 133'000'000'000'000'000ull; // (a FILETIME, of 2022)

/// The record alone, as Windows writes it: on or off, switched by hand
Bytes Record(bool on, const Bytes& more = {})
{
    Bytes r = { 0x43, 0x42, 0x01, 0x00 };
    if (on)
        r.insert(r.end(), { 0x10, 0x00 });
    r.insert(r.end(), { 0xD0, 0x0A, 0x02, 0xC6, 0x14 });
    for (uint64_t v = kThen; v; v >>= 7)
        r.push_back(uint8_t((v & 0x7F) | (v > 0x7F ? 0x80 : 0)));
    r.insert(r.end(), more.begin(), more.end());
    r.push_back(0x00);
    return r;
}

Bytes Before1903(const Bytes& record)
{
    Bytes v = { 0x02, 0x00, 0x00, 0x00 };
    for (int i = 0; i < 8; i++)
        v.push_back(uint8_t(kThen >> (8 * i)));
    v.insert(v.end(), 4, 0x00);
    v.insert(v.end(), record.begin(), record.end());
    return v;
}

Bytes Now(const Bytes& record)
{
    Bytes v = { 0x43, 0x42, 0x01, 0x00, 0x0A, 0x02, 0x01, 0x00, 0x2A, 0x06, 0x80, 0xA8, 0xD6, 0xB9, 0x05, 0x2A, 0x2B, 0x0E, uint8_t(record.size()) };
    v.insert(v.end(), record.begin(), record.end());
    v.insert(v.end(), 3, 0x00);
    return v;
}

void NightLightTests()
{
    using namespace nightlight;
    for (Layout layout : { Layout::Envelope, Layout::Stamped }) {
        auto stored = [&](const Bytes& record) { return layout == Layout::Stamped ? Before1903(record) : Now(record); };
        const Bytes off = stored(Record(false)), on = stored(Record(true));
        Check(Decode(off, layout) && !Decode(off, layout)->on && Decode(on, layout) && Decode(on, layout)->on, "Night light: off and on are told apart");
        const uint64_t later = kThen + 50'000'000;
        const Bytes switched = Switched(off, layout, true, later);
        Check(Decode(switched, layout) && Decode(switched, layout)->on && Decode(switched, layout)->written > Decode(off, layout)->written,
              "Night light: switched on, and written later than before");
        const Bytes back = Switched(switched, layout, false, later);
        Check(Decode(back, layout) && !Decode(back, layout)->on && Decode(back, layout)->written > Decode(switched, layout)->written,
              "Night light: and off again, later still, though the clock stood still");
        Check(!Decode(off, layout == Layout::Stamped ? Layout::Envelope : Layout::Stamped), "Night light: one layout isn't taken for the other");
        for (size_t n = 0; n < on.size(); n++)
            Check(!Decode(Bytes(on.begin(), on.begin() + ptrdiff_t(n)), layout), "Night light: a value cut short is not understood");

        // Fields a later Windows may add, of every kind Bond has: a text, a wide text, a float, a double, a list
        // of texts, a set, a map, a structure (with a base) and a number, all behind the known ones
        const Bytes more = { 0xC9, 0x28, 0x02, 'a', 'b', 0xD2, 0x29, 0x01, 'x', 0x00, 0xC7, 0x2A, 1, 2, 3, 4, 0xC8, 0x2B, 1, 2, 3, 4, 5, 6, 7, 8,
                             0xCB, 0x2C, 0x09, 0x02, 0x01, 'a', 0x00, 0xCC, 0x2D, 0x05, 0x02, 0x81, 0x01, 0x07, 0xCD, 0x2E, 0x09, 0x03, 0x01, 0x01, 'k', 0x09,
                             0xCA, 0x2F, 0x05, 0x09, 0x01, 0x25, 0x07, 0x00, 0xE5, 0x00, 0x01, 0x07 };
        const Bytes richer = stored(Record(false, more));
        Check(Decode(richer, layout) && !Decode(richer, layout)->on, "Night light: fields of other kinds are passed over");
        const Bytes richer_on = Switched(richer, layout, true, later);
        Check(Decode(richer_on, layout) && Decode(richer_on, layout)->on
                  && std::search(richer_on.begin(), richer_on.end(), more.begin(), more.end()) != richer_on.end(),
              "Night light: and kept as they were");
        Check(!Decode(stored(Record(false, { 0xDF, 0x28, 0x01 })), layout), "Night light: a kind that Bond doesn't have is not guessed at");
        Check(!Decode(stored(Record(false, { 0xCB, 0x2C, 0x03, 0xFF, 0xFF, 0xFF, 0xFF, 0x7F })), layout), "Night light: nor a list longer than the value");
        Check(!Decode(stored(Record(false, { 0xC2, 0x1E, 0x00 })), layout)->usable, "Night light: can't be used on this PC");
    }
}

/// The watch over a key in a file of this test's own
void NightLightWatchTests()
{
    wchar_t folder[MAX_PATH] = {}, file[MAX_PATH] = {};
    GetTempPathW(MAX_PATH, folder);
    GetTempFileNameW(folder, L"lsw", 0, file);
    HKEY hive = nullptr;
    if (RegLoadAppKeyW(file, &hive, KEY_ALL_ACCESS, REG_PROCESS_APPKEY, 0) != ERROR_SUCCESS) {
        Check(false, "Night light's watch: no registry file for the test");
        return;
    }
    constexpr UINT kChanged = WM_APP + 7;
    HWND window = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);
    const std::wstring path = L"Store\\State\\Data";
    DWORD value = 0;
    auto write = [&] {
        value++;
        RegSetKeyValueW(hive, path.c_str(), L"Data", REG_DWORD, &value, sizeof(value));
    };
    {
        nightlight::Watch watch(window, kChanged, hive, path);
        /// As the flyout does: at every message the watch is armed again and the value read
        auto sees = [&] {
            return Within(5000, [&] {
                MSG msg {};
                while (PeekMessageW(&msg, window, kChanged, kChanged, PM_REMOVE))
                    watch.Rearm();
                DWORD now = 0, size = sizeof(now);
                static DWORD seen = 0;
                if (RegGetValueW(hive, path.c_str(), L"Data", RRF_RT_REG_DWORD, nullptr, &now, &size) == ERROR_SUCCESS && now == value && msg.message == kChanged)
                    seen = now;
                return seen == value;
            });
        };
        write();
        Check(sees(), "Night light's watch: there was no value yet, and now there is one");
        Sleep(50);
        write();
        Check(sees(), "Night light's watch: it changed");
        for (int i = 0; i < 3; i++) { // (resetting Night light deletes all of it)
            RegDeleteTreeW(hive, L"Store");
            MSG msg {};
            Within(300, [&] {
                while (PeekMessageW(&msg, window, kChanged, kChanged, PM_REMOVE))
                    watch.Rearm();
                return false;
            });
            write();
            Check(sees(), "Night light's watch: deleted and made again, as often as it likes");
        }
        // At rest it is quiet: watching doesn't set itself off
        int messages = 0;
        Within(300, [&] {
            MSG msg {};
            while (PeekMessageW(&msg, window, kChanged, kChanged, PM_REMOVE)) {
                watch.Rearm();
                messages++;
            }
            return false;
        });
        Check(messages <= 6, "Night light's watch: quiet while nothing changes");
    }
    DestroyWindow(window);
    RegCloseKey(hive);
    for (const wchar_t* end : { L"", L".LOG1", L".LOG2" })
        DeleteFileW((std::wstring(file) + end).c_str());
}

void WheelTests()
{
    const uint64_t place = icon_wheel::Pack({ -1200, 1040, -1160, 1080 }); // (a taskbar left of the main display)
    Check(icon_wheel::Over(place, { -1200, 1040 }) && icon_wheel::Over(place, { -1161, 1079 }), "the wheel over the icon is the icon's");
    Check(!icon_wheel::Over(place, { -1160, 1050 }) && !icon_wheel::Over(place, { 1180, 1050 }) && !icon_wheel::Over(place, { -1180, 1039 }), "beside it, it is not");
    Check(!icon_wheel::Over(0, { 0, 0 }), "with no icon, it is nobody's");
}

void StatsTests()
{
    using namespace stats_rules;
    // Two groups of 64, one of them idle: half the PC, whichever group the program runs in
    std::vector<Times> before(128, { 1000, 1000 }), now;
    for (int i = 0; i < 128; i++)
        now.push_back(i < 64 ? Times { 1000, 2000 } : Times { 2000, 2000 });
    Check(Load(Sum(before), Sum(now)) == 50, "stats: the load of all processor groups");
    Check(Load({}, { 5, 10 }) == -1 && Load({ 5, 10 }, { 5, 10 }) == -1, "stats: no load before the second reading");

    std::vector<int> threads(128, 0);
    for (int i = 0; i < 128; i += 2)
        threads[size_t(i)] = 100;
    const auto bars = Bars(threads, 330.f);
    Check(bars.size() == 64 && bars[0] == 50 && bars[63] == 50, "stats: with 128 threads two share a bar");
    Check(Bars(std::vector<int>(32, 7), 330.f).size() == 32 && Bars({ 1, 2, 3 }, 1.f).size() == 1 && Bars({}, 330.f).empty(), "stats: 32 have one each");
    Check(330.f / float(Bars(std::vector<int>(384, 7), 330.f).size()) >= 5.f, "stats: bars never run into one another");

    using Parts = std::pair<std::wstring, std::wstring>;
    Check(SplitTime(L"3:05 PM", L"3:05") == Parts { L"3:05", L"PM" } && SplitTime(L"3:05\x202FPM", L"3:05") == Parts { L"3:05", L"PM" }, "stats: the marker behind the time");
    Check(SplitTime(L"\xC624\xD6C4 3:05", L"3:05") == Parts { L"3:05", L"\xC624\xD6C4" }, "stats: ... or before it");
    Check(SplitTime(L"15:05", L"15:05") == Parts { L"15:05", L"" } && SplitTime(L"15.05", L"") == Parts { L"15.05", L"" }, "stats: ... or none");
    Check(Weekday(L"Mon") == L"Mon." && Weekday(L"lun.") == L"lun." && Weekday(L"\x6708") == L"\x6708" && Weekday(L"") == L"", "stats: one point behind a weekday, or none");

    TryAgain again;
    int tries = 0;
    for (uint64_t t = 0; t < 3'600'000; t += 1000)
        tries += again.Due(t);
    Check(tries >= 10 && tries <= 13, "stats: counters that aren't there are asked for again, ever less often");
}

} // namespace

int DisplayTests()
{
    failed = 0;
    PointerTests();
    ReadsTests();
    RequestTests();
    SliderTests();
    SdrTests();
    NightLightTests();
    NightLightWatchTests();
    WheelTests();
    StatsTests();
    return failed;
}
