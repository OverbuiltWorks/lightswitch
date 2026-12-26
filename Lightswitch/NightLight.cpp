// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors

#include "NightLight.hpp"

#include "WinBuild.h"
#include "lighting/Log.hpp"

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

#ifndef REG_NOTIFY_THREAD_AGNOSTIC
#define REG_NOTIFY_THREAD_AGNOSTIC 0x10000000L
#endif

/* The state value, as Windows 11 writes it (Bond CompactBinary v1 in a CloudStore envelope):
 *
 *   43 42 01 00              CompactBinary v1 header
 *   0A 02 01 00              envelope field 0 (bool true)
 *   2A 06 <varint>           envelope field 1: written at, Unix seconds
 *   2A 2B 0E <varint>        the record: a list of int8 (type 14) of this many bytes
 *     43 42 01 00            the record's own header
 *     10 00                  field 0, int32 0: present only while Night light is on
 *     D0 0A 02               field 10, int32 1: the last change was manual (absent: by schedule)
 *     C6 14 <varint>         field 20, uint64: FILETIME of the last change
 *     C2 1E 00               field 30, bool false: Night light can't be used (absent: it can)
 *     00                     end of the record
 *   00 00 00                 end of the list, the envelope field and the envelope
 *
 * Field headers are (id << 5 | type) for ids up to 5, else 0xC0 | type and the id byte.
 *
 * Windows 10 before version 1903 keeps the same record at another place, after 16 bytes:
 *
 *   02 00 00 00              always 2
 *   <8 bytes>                written at, a FILETIME
 *   00 00 00 00
 *
 * (That layout is known from values that others have published, of Windows 10 1703: "Set-BlueLight" by
 * Jaap Brasser, 2017, has one of each state; the facts only are used here.) */

namespace nightlight {

namespace {

struct Place
{
    const wchar_t* key;
    Layout layout;
};
constexpr Place kPlace = { L"Software\\Microsoft\\Windows\\CurrentVersion\\CloudStore\\Store\\DefaultAccount\\Current\\"
                           L"default$windows.data.bluelightreduction.bluelightreductionstate\\"
                           L"windows.data.bluelightreduction.bluelightreductionstate",
                           Layout::Envelope };
/// Before version 1903. An update to that leaves the key where it is, unused: it is only looked at on
/// a Windows that has nothing newer
constexpr Place kPlaceBefore1903 = { L"Software\\Microsoft\\Windows\\CurrentVersion\\CloudStore\\Store\\Cache\\DefaultAccount\\"
                                     L"$$windows.data.bluelightreduction.bluelightreductionstate\\Current",
                                     Layout::Stamped };
/// (an unreadable build number counts as new, see WinBuild.h)
bool Before1903() { return !winbuild::AtLeast(winbuild::Win10_1903); }

constexpr wchar_t kValue[] = L"Data";
/// Real values are about 40 bytes; anything far bigger is not the layout this code knows
constexpr DWORD kMaxSize = 512;

// Bond CompactBinary type codes
constexpr uint8_t kStop = 0, kStopBase = 1, kBool = 2, kUInt8 = 3, kUInt16 = 4, kUInt32 = 5, kUInt64 = 6, kFloat = 7, kDouble = 8,
                  kString = 9, kStruct = 10, kList = 11, kSet = 12, kMap = 13, kInt8 = 14, kInt16 = 15, kInt32 = 16, kInt64 = 17,
                  kWString = 18;
constexpr uint64_t kTicksPerSecond = 10'000'000, kUnixEpochSeconds = 11'644'473'600ull;

constexpr uint16_t kFieldOn = 0, kFieldCause = 10, kFieldChanged = 20, kFieldUsable = 30;

struct Field
{
    uint16_t id = 0;
    uint8_t type = 0;
    std::vector<uint8_t> value; // as stored
};

struct Record
{
    uint64_t written = 0;      // the envelope's timestamp: Unix seconds, or a FILETIME (see Layout)
    std::vector<Field> fields; // in id order
    bool on = false;
    bool usable = true;
};

class Reader
{
public:
    Reader(const uint8_t* data, size_t size)
        : p(data), end(data + size)
    {
    }

    bool Expect(std::initializer_list<uint8_t> bytes)
    {
        if (size_t(end - p) < bytes.size() || !std::equal(bytes.begin(), bytes.end(), p))
            return false;
        p += bytes.size();
        return true;
    }

    bool Byte(uint8_t& out)
    {
        if (p == end)
            return false;
        out = *p++;
        return true;
    }

    /// Unsigned LEB128, at most 64 bits
    bool Varint(uint64_t& out)
    {
        out = 0;
        for (int shift = 0; shift < 64; shift += 7) {
            uint8_t b;
            if (!Byte(b))
                return false;
            if (shift == 63 && (b & 0x7e))
                return false;
            out |= uint64_t(b & 0x7f) << shift;
            if (!(b & 0x80))
                return true;
        }
        return false;
    }

    bool Skip(uint64_t bytes)
    {
        if (bytes > Left())
            return false;
        p += bytes;
        return true;
    }

    size_t Left() const { return size_t(end - p); }
    const uint8_t* Here() const { return p; }

private:
    const uint8_t* p;
    const uint8_t* end;
};

void PutVarint(std::vector<uint8_t>& out, uint64_t v)
{
    do {
        uint8_t b = v & 0x7f;
        v >>= 7;
        out.push_back(v ? uint8_t(b | 0x80) : b);
    } while (v);
}

std::vector<uint8_t> Varint(uint64_t v)
{
    std::vector<uint8_t> out;
    PutVarint(out, v);
    return out;
}

/// A field's id and type, or the end of a structure (kStop, kStopBase: both without an id)
bool ReadHead(Reader& r, uint16_t& id, uint8_t& type)
{
    uint8_t head, lo = 0, hi = 0;
    if (!r.Byte(head))
        return false;
    type = head & 0x1f;
    id = head >> 5;
    if (type == kStop || type == kStopBase)
        return id == 0;
    if (id == 7 ? !r.Byte(lo) || !r.Byte(hi) : id == 6 && !r.Byte(lo))
        return false;
    if (id >= 6)
        id = uint16_t(lo | (hi << 8));
    return true;
}

/// Passes over one value, of any type Bond has
bool SkipValue(Reader& r, uint8_t type, int depth = 0)
{
    uint64_t n = 0;
    uint8_t key = 0, item = 0;
    if (depth > 8)
        return false;
    switch (type) {
    case kBool:
    case kUInt8:
    case kInt8: return r.Skip(1);
    case kUInt16:
    case kUInt32:
    case kUInt64:
    case kInt16:
    case kInt32:
    case kInt64: return r.Varint(n);
    case kFloat: return r.Skip(4);
    case kDouble: return r.Skip(8);
    case kString: return r.Varint(n) && r.Skip(n);
    case kWString: return r.Varint(n) && n <= r.Left() && r.Skip(n * 2);
    case kList:
    case kSet:
    case kMap:
        if ((type == kMap && !r.Byte(key)) || !r.Byte(item) || !r.Varint(n))
            return false;
        // (each takes at least one byte, so a made-up number ends with the bytes)
        for (; n; n--)
            if ((type == kMap && !SkipValue(r, key, depth + 1)) || !SkipValue(r, item, depth + 1))
                return false;
        return true;
    case kStruct:
        for (;;) {
            uint16_t id;
            uint8_t field;
            if (!ReadHead(r, id, field))
                return false;
            if (field == kStop)
                return true;
            if (field != kStopBase && !SkipValue(r, field, depth + 1))
                return false;
        }
    default: return false; // no type of Bond's: how long it is can't be known
    }
}

bool ParseRecord(const uint8_t* data, size_t size, Record& rec)
{
    Reader r(data, size);
    if (!r.Expect({ 0x43, 0x42, 0x01, 0x00 }))
        return false;
    int last_id = -1;
    for (;;) {
        Field f;
        if (!ReadHead(r, f.id, f.type))
            return false;
        if (f.type == kStop) {
            // The record ends here, and so must the bytes the envelope gave it
            if (r.Left() != 0)
                return false;
            break;
        }
        if (int(f.id) <= last_id)
            return false;
        last_id = f.id;
        const uint8_t* from = r.Here();
        if (!SkipValue(r, f.type))
            return false;
        f.value.assign(from, r.Here());
        rec.fields.push_back(std::move(f));
    }

    bool has_changed = false;
    for (const auto& f : rec.fields) {
        switch (f.id) {
        case kFieldOn:
            if (f.type != kInt32 || f.value != std::vector<uint8_t> { 0 })
                return false;
            rec.on = true;
            break;
        case kFieldCause:
            if (f.type != kInt32)
                return false;
            break;
        case kFieldChanged:
            if (f.type != kUInt64)
                return false;
            has_changed = true;
            break;
        case kFieldUsable:
            if (f.type != kBool || f.value[0] > 1)
                return false;
            rec.usable = f.value[0] != 0;
            break;
        }
    }
    return has_changed;
}

bool Parse(const std::vector<uint8_t>& blob, Layout layout, Record& rec)
{
    rec = {};
    Reader r(blob.data(), blob.size());
    if (layout == Layout::Stamped) {
        uint8_t b = 0;
        if (!r.Expect({ 0x02, 0x00, 0x00, 0x00 }))
            return false;
        for (int i = 0; i < 8; i++) {
            if (!r.Byte(b))
                return false;
            rec.written |= uint64_t(b) << (8 * i);
        }
        return r.Expect({ 0x00, 0x00, 0x00, 0x00 }) && ParseRecord(r.Here(), r.Left(), rec);
    }
    uint64_t length = 0;
    if (!r.Expect({ 0x43, 0x42, 0x01, 0x00, 0x0a, 0x02, 0x01, 0x00, 0x2a, 0x06 }) || !r.Varint(rec.written)
        || !r.Expect({ 0x2a, 0x2b, 0x0e }) || !r.Varint(length))
        return false;
    if (r.Left() < 3 || length != r.Left() - 3)
        return false;
    const uint8_t* record = r.Here();
    Reader tail(record + length, 3);
    if (!tail.Expect({ 0x00, 0x00, 0x00 }))
        return false;
    return ParseRecord(record, size_t(length), rec);
}

std::vector<uint8_t> Serialize(const Record& rec, Layout layout)
{
    std::vector<uint8_t> record = { 0x43, 0x42, 0x01, 0x00 };
    for (const auto& f : rec.fields) {
        if (f.id <= 5) {
            record.push_back(uint8_t(f.id << 5 | f.type));
        } else if (f.id <= 0xff) {
            record.push_back(uint8_t(0xc0 | f.type));
            record.push_back(uint8_t(f.id));
        } else {
            record.push_back(uint8_t(0xe0 | f.type));
            record.push_back(uint8_t(f.id & 0xff));
            record.push_back(uint8_t(f.id >> 8));
        }
        record.insert(record.end(), f.value.begin(), f.value.end());
    }
    record.push_back(kStop);

    if (layout == Layout::Stamped) {
        std::vector<uint8_t> out = { 0x02, 0x00, 0x00, 0x00 };
        for (int i = 0; i < 8; i++)
            out.push_back(uint8_t(rec.written >> (8 * i)));
        out.insert(out.end(), 4, 0x00);
        out.insert(out.end(), record.begin(), record.end());
        return out;
    }
    std::vector<uint8_t> out = { 0x43, 0x42, 0x01, 0x00, 0x0a, 0x02, 0x01, 0x00, 0x2a, 0x06 };
    PutVarint(out, rec.written);
    out.insert(out.end(), { 0x2a, 0x2b, 0x0e });
    PutVarint(out, record.size());
    out.insert(out.end(), record.begin(), record.end());
    out.insert(out.end(), { 0x00, 0x00, 0x00 });
    return out;
}

/// The value's bytes; empty when there is none
std::vector<uint8_t> ReadBlob(const Place& place)
{
    std::vector<uint8_t> blob(kMaxSize);
    DWORD size = kMaxSize;
    if (RegGetValueW(HKEY_CURRENT_USER, place.key, kValue, RRF_RT_REG_BINARY, nullptr, blob.data(), &size) != ERROR_SUCCESS)
        return {};
    blob.resize(size);
    return blob;
}

/// The value of one place, if it is one this code knows; logs an unknown layout once
bool LoadFrom(const Place& place, std::vector<uint8_t>& blob, State& state)
{
    blob = ReadBlob(place);
    if (blob.empty())
        return false;
    if (auto known = Decode(blob, place.layout)) {
        state = *known;
        return true;
    }
    static std::atomic<bool> logged = false;
    if (!logged.exchange(true)) {
        std::string hex;
        for (size_t i = 0; i < blob.size() && i < 64; i++) {
            char buf[4];
            snprintf(buf, sizeof(buf), "%02X", blob[i]);
            hex += buf;
        }
        hdrlog::Write("Night light: the state value has a layout this version doesn't know (%zu bytes: %s); "
                      "not offering the switch",
                      blob.size(), hex.c_str());
    }
    return false;
}

/// The value this Windows uses: where it may have either, the one written last
const Place* Load(std::vector<uint8_t>& blob, State& state)
{
    const Place* found = LoadFrom(kPlace, blob, state) ? &kPlace : nullptr;
    if (Before1903()) {
        std::vector<uint8_t> old_blob;
        State old_state;
        if (LoadFrom(kPlaceBefore1903, old_blob, old_state) && (!found || old_state.written > state.written)) {
            blob = std::move(old_blob);
            state = old_state;
            found = &kPlaceBefore1903;
        }
    }
    return found;
}

void Put(Record& rec, uint16_t id, uint8_t type, std::vector<uint8_t> value)
{
    auto it = std::find_if(rec.fields.begin(), rec.fields.end(), [id](const Field& f) { return f.id >= id; });
    if (it != rec.fields.end() && it->id == id) {
        it->type = type;
        it->value = std::move(value);
    } else {
        rec.fields.insert(it, Field { id, type, std::move(value) });
    }
}

void Remove(Record& rec, uint16_t id)
{
    std::erase_if(rec.fields, [id](const Field& f) { return f.id == id; });
}

} // namespace

std::optional<State> Decode(const std::vector<uint8_t>& value, Layout layout)
{
    Record rec;
    if (!Parse(value, layout, rec))
        return std::nullopt;
    return State { rec.on, rec.usable, layout == Layout::Stamped ? rec.written : (rec.written + kUnixEpochSeconds) * kTicksPerSecond };
}

std::vector<uint8_t> Switched(const std::vector<uint8_t>& value, Layout layout, bool on, uint64_t now)
{
    Record rec;
    if (!Parse(value, layout, rec))
        return {};
    if (on)
        Put(rec, kFieldOn, kInt32, { 0 });
    else
        Remove(rec, kFieldOn);
    Put(rec, kFieldCause, kInt32, { 2 }); // zigzag 1: manual
    Put(rec, kFieldChanged, kUInt64, Varint(now));
    // Like Settings and Quick Settings: later than the last write, even when that is ahead of the clock
    rec.written = layout == Layout::Stamped ? std::max(now, rec.written + 2 * kTicksPerSecond)
                                            : std::max(now / kTicksPerSecond - kUnixEpochSeconds, rec.written + 2);
    return Serialize(rec, layout);
}

std::optional<bool> Read()
{
    std::vector<uint8_t> blob;
    State state;
    if (!Load(blob, state) || !state.usable)
        return std::nullopt;
    return state.on;
}

bool IsSupported()
{
    return Read().has_value();
}

bool IsOn()
{
    return Read().value_or(false);
}

bool Set(bool on)
{
    std::vector<uint8_t> was;
    State state;
    const Place* place = Load(was, state);
    if (!place) {
        hdrlog::Write("Night light: not switching %s; the state value is missing or not understood", on ? "on" : "off");
        return false;
    }
    if (!state.usable) {
        hdrlog::Write("Night light: not switching %s; Windows says it can't be used on this PC", on ? "on" : "off");
        return false;
    }
    if (state.on == on)
        return true;

    FILETIME ft;
    GetSystemTimeAsFileTime(&ft);
    const auto blob = Switched(was, place->layout, on, (uint64_t(ft.dwHighDateTime) << 32) | ft.dwLowDateTime);
    if (const auto check = Decode(blob, place->layout); !check || check->on != on) {
        hdrlog::Write("Night light: the new state value didn't come out as expected; not writing it");
        return false;
    }

    HKEY key = nullptr;
    LSTATUS status = RegOpenKeyExW(HKEY_CURRENT_USER, place->key, 0, KEY_SET_VALUE, &key);
    if (status != ERROR_SUCCESS) {
        hdrlog::Write("Night light: can't open the state key for writing (error %ld)", long(status));
        return false;
    }
    status = RegSetValueExW(key, kValue, 0, REG_BINARY, blob.data(), DWORD(blob.size()));
    RegCloseKey(key);
    if (status != ERROR_SUCCESS) {
        hdrlog::Write("Night light: writing the state value failed (error %ld)", long(status));
        return false;
    }
    return true;
}

//---------------------------------------------------------------------------

/// Where Windows refuses to tell of changes, the value is looked at this often instead
static constexpr DWORD kRetryMs = 5000;

/// The key to watch: the one in use, or where Windows would put it
static const wchar_t* KeyInUse()
{
    std::vector<uint8_t> blob;
    State state;
    const Place* place = Load(blob, state);
    return (place ? *place : Before1903() ? kPlaceBefore1903 : kPlace).key;
}

Watch::Watch(HWND window_, UINT message_)
    : Watch(window_, message_, HKEY_CURRENT_USER, KeyInUse())
{
}

Watch::Watch(HWND window_, UINT message_, HKEY root_, std::wstring path_)
    : window(window_), message(message_), root(root_), path(std::move(path_))
{
    event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (!event) {
        hdrlog::Write("Night light: can't watch for changes (CreateEvent error %lu)", GetLastError());
        return;
    }
    Listen(Arm() ? INFINITE : kRetryMs);
}

/// Has Signalled called at every change, and after so long without one
void Watch::Listen(DWORD ms)
{
    if (wait && wait_ms == ms)
        return;
    // (called on the window's thread only; the callback just posts, so it is over in no time)
    if (wait)
        UnregisterWaitEx(std::exchange(wait, nullptr), INVALID_HANDLE_VALUE);
    wait_ms = ms;
    if (!RegisterWaitForSingleObject(&wait, event, Signalled, this, ms, WT_EXECUTEDEFAULT)) {
        wait = nullptr;
        hdrlog::Write("Night light: can't watch for changes (RegisterWaitForSingleObject error %lu)", GetLastError());
    }
}

Watch::~Watch()
{
    // Waits for a callback that is running, so none can use this object afterwards
    if (wait)
        UnregisterWaitEx(wait, INVALID_HANDLE_VALUE);
    if (key)
        RegCloseKey(key);
    if (event)
        CloseHandle(event);
}

bool Watch::Arm()
{
    LSTATUS status = ERROR_SUCCESS;
    /* The key itself while there is one; else the nearest one above it that there is, for the key
     * below that to be made. Every round looks from the start again: between the look and the watch
     * the key can be deleted, or made. (Closing a watched key signals the event, so the key that is
     * watched already is kept: a new one each time would never come to rest.) */
    for (int round = 0; round < 8; round++) {
        std::wstring at = path;
        HKEY found = nullptr;
        while ((status = RegOpenKeyExW(root, at.c_str(), 0, KEY_NOTIFY, &found)) == ERROR_FILE_NOT_FOUND && !at.empty()) {
            const size_t up = at.rfind(L'\\');
            at.resize(up == std::wstring::npos ? 0 : up);
        }
        if (status != ERROR_SUCCESS)
            break;
        if (key && watched == at) {
            RegCloseKey(found);
        } else {
            if (key)
                RegCloseKey(key);
            key = found;
            watched = at;
        }
        const bool itself = at == path;
        status = RegNotifyChangeKeyValue(key, FALSE, (itself ? REG_NOTIFY_CHANGE_LAST_SET : REG_NOTIFY_CHANGE_NAME) | REG_NOTIFY_THREAD_AGNOSTIC,
                                         event, TRUE);
        if (status != ERROR_SUCCESS) {
            RegCloseKey(std::exchange(key, nullptr)); // (deleted since, and perhaps made again: opened afresh)
            continue;
        }
        if (itself)
            return true;
        // (made while the one above was not watched yet?)
        const std::wstring next = path.substr(0, path.find(L'\\', at.empty() ? 0 : at.size() + 1));
        if (RegOpenKeyExW(root, next.c_str(), 0, KEY_NOTIFY, &found) != ERROR_SUCCESS)
            return true;
        RegCloseKey(found);
    }
    if (wait_ms != kRetryMs) // (said once, not at every try)
        hdrlog::Write("Night light: can't watch the state key for changes (error %ld); tried again every few seconds", long(status));
    return false;
}

void Watch::Rearm()
{
    if (event)
        Listen(Arm() ? INFINITE : kRetryMs);
}

void CALLBACK Watch::Signalled(void* context, BOOLEAN)
{
    auto* self = static_cast<Watch*>(context);
    PostMessageW(self->window, self->message, 0, 0);
}

} // namespace nightlight
