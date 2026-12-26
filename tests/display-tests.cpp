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
#include "SdrWriter.hpp"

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
        Check(Within(3000, [&] { return desk.Count() == 1; }) && desk.Last() == std::pair<std::wstring, int> { L"a", 30 },
              "found anew: the linked value it missed reaches it, not the one set on its own");
        desk.writer.Displays({ a, b });
        Sleep(30);
        Check(desk.Count() == 1, "once");
    }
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
    return failed;
}
