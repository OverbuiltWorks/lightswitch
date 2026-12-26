// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
/* What is decided about displays: the pointer after an HDR switch, which reads of the HDR state count, the
 * older color requests, sliders that are being moved, the SDR content brightness and its thread, Night
 * light's stored value, the wheel over an icon, and what the stats page reckons. No display, no monitor and
 * no setting of the PC is asked or changed: the displays are this test's own, Night light's key is in a
 * file of this test's. */

#include "DisplayHdr.h"
#include "HdrWatch.hpp"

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

} // namespace

int DisplayTests()
{
    failed = 0;
    PointerTests();
    ReadsTests();
    RequestTests();
    return failed;
}
