// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
#ifndef LIGHTING_STATSRULES_HPP_
#define LIGHTING_STATSRULES_HPP_

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

/// What the stats page (ScreenPanel.cpp) reckons with. Pure: no Windows calls, for the unit tests.
namespace stats_rules {

/// How long a processor, or several, was idle, and in all
struct Times
{
    uint64_t idle = 0, total = 0;
};

/// The load between two readings, in percent; -1 where no time has passed
inline int Load(const Times& before, const Times& now)
{
    if (!before.total || now.total <= before.total)
        return -1;
    const double idle = double(now.idle) - double(before.idle);
    return int(std::clamp(100.0 * (1.0 - idle / double(now.total - before.total)), 0.0, 100.0));
}

/// Every processor of the PC together. (Windows' own sum, GetSystemTimes, is that of one group of at most
/// 64 on a PC with more.)
inline Times Sum(const std::vector<Times>& processors)
{
    Times all;
    for (const Times& p : processors) {
        all.idle += p.idle;
        all.total += p.total;
    }
    return all;
}

/// The bars for so many threads in `width` pixels: one each while each has at least 5 of them, 3 for the
/// bar and 2 between two. Where there are more threads, neighbors share a bar, which shows their average
/// (else the bars run into one another and nothing can be told from them).
inline std::vector<int> Bars(const std::vector<int>& threads, float width)
{
    const size_t room = size_t(std::max(1.f, width / 5.f));
    if (threads.size() <= room)
        return threads;
    const size_t each = (threads.size() + room - 1) / room;
    std::vector<int> bars;
    for (size_t i = 0; i < threads.size(); i += each) {
        const size_t end = std::min(threads.size(), i + each);
        int sum = 0;
        for (size_t k = i; k < end; k++)
            sum += threads[k];
        bars.push_back(int((size_t(sum) + (end - i) / 2) / (end - i)));
    }
    return bars;
}

/// A space of any kind, or a mark that only turns the direction of writing
inline bool Blank(wchar_t c)
{
    return c == L' ' || c == L'\t' || c == 0xA0 || c == 0x202F || c == 0x2009 || c == 0x200E || c == 0x200F || c == 0x061C;
}

/// A time as Windows writes it, apart: its digits, and the mark for morning or afternoon, which stands behind
/// them ("3:05 PM"), before them (Chinese, Korean) or nowhere. `bare`: the same time without the mark.
inline std::pair<std::wstring, std::wstring> SplitTime(const std::wstring& full, const std::wstring& bare)
{
    auto trim = [](std::wstring s) {
        while (!s.empty() && Blank(s.back()))
            s.pop_back();
        while (!s.empty() && Blank(s.front()))
            s.erase(0, 1);
        return s;
    };
    const std::wstring digits = trim(bare);
    const size_t at = digits.empty() ? std::wstring::npos : full.find(digits);
    if (at == std::wstring::npos)
        return { trim(full), L"" };
    const std::wstring before = trim(full.substr(0, at)), after = trim(full.substr(at + digits.size()));
    if (!before.empty() && !after.empty())
        return { trim(full), L"" }; // (something else than that mark)
    return { digits, before + after };
}

/// A weekday's short name with a point behind it, as it is written in most languages with letters: not a
/// second one where the name ends in one ("lun."), and none behind a sign that is no such letter
inline std::wstring Weekday(std::wstring name)
{
    if (!name.empty() && ((name.back() >= L'a' && name.back() <= L'z') || (name.back() >= 0xDF && name.back() < 0x250) || (name.back() >= 0x430 && name.back() < 0x460)))
        name += L'.';
    return name;
}

/// When something Windows couldn't give is asked for again: after 10 seconds, then after twice as long each
/// time, up to 10 minutes. (Windows' performance counters may not be there yet right after signing in, and on
/// some PCs never are.)
class TryAgain
{
public:
    /// True: now (and counted)
    bool Due(uint64_t now)
    {
        if (now < next)
            return false;
        next = now + gap;
        gap = std::min<uint64_t>(gap * 2, 600000);
        return true;
    }

private:
    uint64_t next = 0, gap = 10000;
};

} // namespace stats_rules

#endif // LIGHTING_STATSRULES_HPP_
