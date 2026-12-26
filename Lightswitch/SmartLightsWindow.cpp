// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
#include "SmartLightsWindow.hpp"

#include "Lang.hpp"
#include "DarkWindow.hpp"
#include "InfoWindow.hpp"
#include "Modal.hpp"
#include "ResourceIds.h"
#include "Spoken.hpp"
#include "WindowParts.hpp"
#include "WindowScroll.hpp"
#include "lighting/net/SmartLights.hpp"

#include <commctrl.h>
#include <shellscalingapi.h>
#include <windowsx.h>

#include <algorithm>
#include <string>
#include <vector>

namespace smart_lights_window {

namespace {

const wchar_t class_name[] = L"LightswitchSmartLights";

enum
{
    ID_INTRO = 100,
    ID_LIST,
    ID_ADD,
    ID_FORGET,
    ID_DARK,
    ID_STATUS,
    ID_ADDRESS_LABEL,
    ID_ADDRESS,
    ID_BY_ADDRESS,
    ID_FIND,
    ID_CLOSE,
    ID_POWER,
};
constexpr int kColumns = 4;
constexpr int kGroupAdded = 1, kGroupFound = 2;
constexpr int kMargin = 12, kGap = 8;
constexpr UINT_PTR kTimer = 1;

using State = net::Progress::State;

/// One line of the list
struct Row
{
    std::string key; ///< the light's, or what is to be paired
    net::Kind kind = net::Kind::Wled;
    bool added = false, pair = false, dark = false, needs_pairing = false;
    bool known = false, on = false; ///< it is in the lighting's list, and its switch there
    std::wstring name, address, status;
    bool operator==(const Row&) const = default;
};

struct Window
{
    HWND hwnd = nullptr, list = nullptr, status = nullptr;
    window_parts::KeptFocus kept;
    window_scroll::Scroller scroll;
    spoken::Names names;
    State before = State::Nothing; ///< what the search was doing at the last look
    lighting::Engine* engine = nullptr;
    std::shared_ptr<net::Manager> lights;
    HFONT font = nullptr;
    UINT dpi = 96;
    window_parts::Row field;
    bool filling = false;
    std::vector<Row> rows;
    std::wstring said, asked_address;

    int Scale(int v) const { return MulDiv(v, dpi, 96); }
    HWND Item(int id) const { return GetDlgItem(hwnd, id); }

    HWND Child(const wchar_t* cls, const wchar_t* text, DWORD style, int id, DWORD ex_style = 0)
    {
        HWND h = CreateWindowExW(ex_style, cls, text, WS_CHILD | WS_VISIBLE | style, 0, 0, 10, 10, hwnd,
                                 reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), g_module, nullptr);
        SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
        return h;
    }

    void Create()
    {
        dpi = GetDpiForWindow(hwnd);
        NONCLIENTMETRICSW ncm = { sizeof(ncm) };
        SystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0, dpi);
        font = lang::UiFont(ncm.lfMessageFont);
        field = window_parts::Measure(hwnd, font);
        Child(L"STATIC",
              T(L"Control WLED, Philips Hue, Nanoleaf and Govee lights on your home network. Lightswitch searches this network when you "
                L"press “Find smart lights”. After that, it only connects to the lights you add.\n\nWindows may ask whether to allow "
                L"Lightswitch on the network. Allow it on private networks if you have Govee lights. The others work without it."),
              SS_NOPREFIX, ID_INTRO);
        list = Child(WC_LISTVIEWW, T(L"Smart lights"), LVS_REPORT | LVS_SHOWSELALWAYS | WS_TABSTOP, ID_LIST, WS_EX_CLIENTEDGE);
        ListView_SetExtendedListViewStyle(list, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
        const wchar_t* headers[kColumns] = { T(L"Light"), T(L"Type"), T(L"Address"), T(L"Status") };
        const int widths[kColumns] = { 190, 90, 105, 185 };
        for (int i = 0; i < kColumns; i++) {
            LVCOLUMNW col = {};
            col.mask = LVCF_TEXT | LVCF_WIDTH;
            col.pszText = const_cast<wchar_t*>(headers[i]);
            col.cx = Scale(widths[i]);
            ListView_InsertColumn(list, i, &col);
        }
        ListView_EnableGroupView(list, TRUE);
        // (what was found comes first: under two dozen lights added already nobody would see it)
        for (auto [id, text] : { std::pair { kGroupFound, T(L"Found on your network") }, std::pair { kGroupAdded, T(L"Added") } }) {
            LVGROUP lg = { sizeof(lg) };
            lg.mask = LVGF_HEADER | LVGF_GROUPID;
            lg.pszHeader = const_cast<wchar_t*>(text);
            lg.iGroupId = id;
            ListView_InsertGroup(list, -1, &lg);
        }
        Child(WC_BUTTONW, T(L"Add"), BS_PUSHBUTTON | WS_TABSTOP, ID_ADD);
        Child(WC_BUTTONW, T(L"Turn on"), BS_PUSHBUTTON | WS_TABSTOP, ID_POWER); // lang: a button: the selected light
        Child(WC_BUTTONW, T(L"Forget"), BS_PUSHBUTTON | WS_TABSTOP, ID_FORGET);
        Child(WC_BUTTONW, T(L"Off with the PC (when it is locked, asleep or shut down)"), BS_AUTOCHECKBOX | WS_TABSTOP, ID_DARK);
        status = Child(L"STATIC", L"", SS_NOPREFIX, ID_STATUS);
        Child(L"STATIC", T(L"Not found? IP address:"), SS_CENTERIMAGE, ID_ADDRESS_LABEL);
        HWND address = Child(WC_EDITW, L"", ES_AUTOHSCROLL | WS_TABSTOP, ID_ADDRESS, WS_EX_CLIENTEDGE);
        SendMessageW(address, EM_SETLIMITTEXT, kAddressLimit, 0);
        SendMessageW(address, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(L"192.168.1.20"));
        Child(WC_BUTTONW, T(L"Check"), BS_PUSHBUTTON | WS_TABSTOP, ID_BY_ADDRESS); // lang: a button: whether there is a light at that address
        Child(WC_BUTTONW, T(L"Find smart lights"), BS_PUSHBUTTON | WS_TABSTOP, ID_FIND);
        Child(WC_BUTTONW, T(L"Close"), BS_PUSHBUTTON | WS_TABSTOP, ID_CLOSE);
        // A screen reader reads the status line when it changes ("Press the button on the bridge")
        names.Live(status);
        // (without a name of its own the list would get the text above it for one, all of it)
        names.Name(list, T(L"Smart lights"));
        MeasureButtons();
        Update();
        window_parts::GiveKeys(hwnd, { ID_CLOSE });
        scroll.Attach(hwnd);
        SetFocus(Item(ID_FIND));
    }

    void Destroyed()
    {
        names.Clear();
        // (what was asked of the lights themselves goes on)
        lights->Leave();
        DeleteObject(font);
    }

    int TextHeight(int id, int width) const
    {
        HWND item = Item(id);
        const std::wstring text = window_parts::TextOf(item);
        HDC dc = GetDC(item);
        HGDIOBJ old = SelectObject(dc, font);
        RECT rc = { 0, 0, width, 0 };
        DrawTextW(dc, text.c_str(), -1, &rc, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
        SelectObject(dc, old);
        ReleaseDC(item, dc);
        return rc.bottom;
    }

    int TextWidth(int id) const { return window_parts::TextWidth(hwnd, font, window_parts::TextOf(Item(id)).c_str()); }
    int ButtonWidth(int id, int least) const { return std::max(Scale(least), TextWidth(id) + Scale(24)); }

    using Items = std::vector<window_parts::Item>;
    /// The row for the selected lights: Add, Turn on, Forget and the option
    Items LightItems() const
    {
        return { { add_width, 0 }, { power_width, Scale(kGap) }, { ButtonWidth(ID_FORGET, 84), Scale(kGap) }, { TextWidth(ID_DARK) + Scale(24), 2 * Scale(kGap) } };
    }
    /// The row for an address: its label, the field and Check
    Items AddressItems() const
    {
        return { { TextWidth(ID_ADDRESS_LABEL) + Scale(4), 0 }, { Scale(130), Scale(kGap) }, { ButtonWidth(ID_BY_ADDRESS, 90), Scale(kGap) } };
    }

    /// The window's width that its rows need, in the language in use
    int LeastWidth() const
    {
        // (the frame as it is around an open window: a minimized one has another)
        RECT frame = {};
        AdjustWindowRectExForDpi(&frame, DWORD(GetWindowLongPtrW(hwnd, GWL_STYLE)) & ~(WS_MINIMIZE | WS_VSCROLL), FALSE,
                                 DWORD(GetWindowLongPtrW(hwnd, GWL_EXSTYLE)), dpi);
        return std::max(window_parts::RowWidth(LightItems()), window_parts::RowWidth(AddressItems())) + 2 * Scale(kMargin) + int(frame.right - frame.left);
    }

    /// Three lines, the longest thing said there: the list doesn't jump with what is said. (Two where the
    /// window is so low that they would push the buttons out of sight)
    int StatusHeight(int width) const
    {
        RECT rc;
        GetClientRect(hwnd, &rc);
        return std::max(TextHeight(ID_STATUS, width), Scale(rc.bottom < Scale(400) ? 32 : 48));
    }
    int RowHeight() const { return field.height ? field.height : Scale(26); }

    void Layout()
    {
        if (IsIconic(hwnd))
            return;
        const int m = Scale(kMargin), gap = Scale(kGap), fh = RowHeight();
        const Items for_lights = LightItems(), for_address = AddressItems();
        auto rows_of = [](const std::vector<window_parts::Spot>& spots) { return spots.back().row + 1; };
        auto below = [&](int width) {
            const int w = std::max(1, width - 2 * m);
            return (rows_of(window_parts::Wrap(for_lights, w)) + rows_of(window_parts::Wrap(for_address, w)) + 1) * (fh + gap) + StatusHeight(w) + gap + m;
        };
        // (on a screen with too little room for a few lights and all that is under them it scrolls)
        const RECT rc = scroll.Area(hwnd, [&](int width) { return m + TextHeight(ID_INTRO, width - 2 * m) + gap + Scale(70) + gap + below(width); });
        const int w = std::max(1, int(rc.right) - 2 * m), intro = TextHeight(ID_INTRO, w), said_h = StatusHeight(w);
        MoveWindow(Item(ID_INTRO), m, m, w, intro, TRUE);
        int y = m + intro + gap;
        const int list_h = std::max(Scale(70), int(rc.bottom) - y - gap - below(rc.right));
        MoveWindow(list, m, y, w, list_h, TRUE);
        y += list_h + gap;
        auto place = [&](std::initializer_list<int> ids, const Items& items) {
            const auto spots = window_parts::Wrap(items, w);
            size_t i = 0;
            for (int id : ids) {
                const int drop = id == ID_ADDRESS ? field.drop : 0;
                MoveWindow(Item(id), m + spots[i].x, y + spots[i].row * (fh + gap) + drop, std::min(items[i].width, w - spots[i].x), fh - drop, TRUE);
                i++;
            }
            y += rows_of(spots) * (fh + gap);
        };
        place({ ID_ADD, ID_POWER, ID_FORGET, ID_DARK }, for_lights);
        MoveWindow(status, m, y, w, said_h, TRUE);
        y += said_h + gap;
        place({ ID_ADDRESS_LABEL, ID_ADDRESS, ID_BY_ADDRESS }, for_address);
        MoveWindow(Item(ID_FIND), m, y, find_width, fh, TRUE);
        const int close = ButtonWidth(ID_CLOSE, 84);
        MoveWindow(Item(ID_CLOSE), m + w - close, y, close, fh, TRUE);
        scroll.Place();
        InvalidateRect(hwnd, nullptr, TRUE);
    }

    int add_width = 0, power_width = 0, find_width = 0;
    /// The buttons whose text changes are as wide as their longest text
    void MeasureButtons()
    {
        auto widest = [&](std::initializer_list<const wchar_t*> texts, int least) {
            int width = Scale(least);
            for (const wchar_t* text : texts)
                width = std::max(width, window_parts::TextWidth(hwnd, font, text) + Scale(24));
            return width;
        };
        add_width = widest({ T(L"Add"), T(L"Pair"), T(L"Pair again") }, 84);
        power_width = widest({ T(L"Turn on"), T(L"Turn off") }, 84);
        find_width = widest({ T(L"Find smart lights"), T(L"Stop") }, 130);
    }

    static std::wstring Condition(const net::LightView& v, bool on)
    {
        switch (v.condition) {
        case net::Condition::Connecting: return T(L"Connecting…");
        case net::Condition::Lit: return T(L"On");
        case net::Condition::Dark: return T(L"Off with the PC");
        case net::Condition::NotReachable: return T(L"Not responding");
        case net::Condition::NotPaired: return T(L"Needs to be paired again");
        case net::Condition::WrongKey: return T(L"Not the bridge that was paired");
        case net::Condition::NotListening: return T(L"Doesn’t accept colors");
        case net::Condition::PortTaken: return T(L"UDP port 4002 is in use");
        default: return on ? T(L"On (lighting off)") : T(L"Off");
        }
    }

    std::vector<Row> Rows() const
    {
        std::vector<Row> out;
        auto status_now = engine->GetStatus();
        for (const auto& v : lights->Lights()) {
            Row r;
            r.key = v.light.Key();
            r.kind = v.light.kind;
            r.added = true;
            r.dark = v.light.dark_with_pc;
            r.needs_pairing = v.condition == net::Condition::NotPaired || v.condition == net::Condition::WrongKey;
            r.name = v.light.name;
            r.address = Wide(net::AddressText(v.light.ip));
            for (const lighting::DeviceView& d : status_now.devices)
                if (d.key == r.key)
                    r.known = true, r.on = d.on;
            r.status = Condition(v, r.on);
            out.push_back(std::move(r));
        }
        for (const auto& c : lights->Candidates()) {
            Row r;
            r.pair = c.pair;
            r.key = c.pair ? c.light.Owner() : c.light.Key();
            r.kind = c.light.kind;
            r.name = c.light.name;
            r.address = Wide(net::AddressText(c.light.ip));
            r.status = c.pair ? T(L"Needs to be paired") : T(L"Ready to add");
            out.push_back(std::move(r));
        }
        return out;
    }

    static std::wstring Wide(const std::string& ascii) { return std::wstring(ascii.begin(), ascii.end()); }

    /// What the search or the pairing is doing, and what to do next
    std::wstring Say(const net::Progress& p) const
    {
        std::wstring port = p.port_taken ? std::wstring(L" ")
                + T(L"Couldn’t search for Govee lights because another program is using UDP port 4002. Close that program and search again.")
                                         : std::wstring();
        switch (p.state) {
        case State::Searching:
            return T(L"Searching for smart lights. This takes about 10 seconds.");
        case State::Searched: {
            size_t found = 0, pair = 0;
            for (const auto& r : rows) {
                found += !r.added;
                pair += !r.added && r.pair;
            }
            // (an old Windows 10: nobody is to look for the fault at the light)
            const std::wstring old = T(L"This version of Windows can’t search for WLED, Philips Hue and Nanoleaf lights. Enter the light’s "
                                       L"IP address below and press Check. You can find the address in the light’s own app or your "
                                       L"router’s device list.");
            if (!found && p.mdns_unavailable)
                return old + port;
            if (!found)
                return T(L"No new smart lights found. Check that they have power and are on the same network as this PC. For Govee, "
                         L"turn on LAN Control for the light in the Govee Home app.")
                    + port;
            return std::wstring(pair == found ? T(L"Select a light and press Pair.")
                                    : pair    ? T(L"Select a light and press Add or Pair.")
                                              : T(L"Select the lights you want (Ctrl+A for all) and press Add."))
                + (p.mdns_unavailable ? L" " + old : std::wstring()) + port;
        }
        case State::PressHue:
            return T(L"Press the round button on the Hue Bridge within one minute.");
        case State::HoldNanoleaf:
            return T(L"Hold the power button on the Nanoleaf controller for 5 to 7 seconds, until its light flashes. You have one minute.");
        case State::Paired:
            return p.about.rfind("net|hue|", 0) == 0
                ? T(L"Paired. Select the lamps you want (Ctrl+A for all) and press Add.")
                : T(L"Paired and added. To light it, press Turn on here or later on the Lighting page.");
        case State::PairingTimedOut:
            return T(L"The button wasn’t pressed in time. Press Pair to try again.");
        case State::PairingFailed:
            return T(L"Pairing failed: the light refused or stopped responding. Turn the light off and on, then try again.");
        case State::AskingAddress:
            return lang::Fill(T(L"Checking %1…"), { asked_address });
        case State::NoLightThere:
            return lang::Fill(T(L"No WLED, Hue, Nanoleaf or Govee light found at %1. Check the address and that the light has power."), { asked_address }) + port;
        case State::Added:
            return T(L"Added. To light what you added, press Turn on here or later on the Lighting page.");
        case State::TooMany:
            return T(L"The list is full. Forget a light you don’t use, then add this one.");
        default:
            return rows.empty() ? T(L"No smart lights added yet. Make sure your lights have power, then press “Find smart lights”.") : L"";
        }
    }

    static bool Busy(State s)
    {
        return s == State::Searching || s == State::PressHue || s == State::HoldNanoleaf || s == State::AskingAddress;
    }

    /// The engine makes its list of lights again when the PC goes to another user and back: the
    /// one from before has ended, and would take a change without showing it
    void Follow()
    {
        if (auto now = engine->SmartLights(); now != lights)
            lights = std::move(now);
    }

    void Update()
    {
        Follow();
        auto now = Rows();
        if (now != rows)
            Fill(std::move(now));
        auto progress = lights->GetProgress();
        std::wstring text = Say(progress);
        if (text != said)
            Tell(text);
        const wchar_t* find = Busy(progress.state) ? T(L"Stop") : T(L"Find smart lights");
        const bool other = window_parts::SetText(Item(ID_FIND), find);
        UpdateButtons();
        if (other)
            window_parts::GiveKeys(hwnd, { ID_CLOSE });
        // A search has ended: Enter goes on with what it found, rather than to search all over again
        if (Busy(before) && progress.state == State::Searched) {
            const bool found = std::any_of(rows.begin(), rows.end(), [](const Row& r) { return !r.added; });
            HWND focus = GetFocus();
            HWND& at = focus && IsChild(hwnd, focus) ? focus : kept.was; // (looking elsewhere meanwhile: for when the user is back)
            if (at == Item(ID_FIND) || at == Item(ID_BY_ADDRESS) || (found && at == Item(ID_ADDRESS)))
                if (HWND to = found ? list : progress.mdns_unavailable ? Item(ID_ADDRESS) : nullptr) {
                    if (found)
                        SelectFound(progress.about);
                    kept.was = to;
                    if (&at == &focus)
                        SetFocus(to);
                }
        }
        before = progress.state;
        // (a second's delay is fine for what the lights do; what the user waits for shows sooner)
        SetTimer(hwnd, kTimer, Busy(progress.state) ? 300 : 1000, nullptr);
    }

    /// The light that was just found is what Enter is for, not one added earlier that is still selected.
    /// `about`: the one an address led to
    void SelectFound(const std::string& about)
    {
        int first = -1, at = -1;
        bool chosen = false;
        for (int i = 0; i < int(rows.size()); i++) {
            const Row& r = rows[size_t(i)];
            if (r.added)
                continue;
            if (first < 0)
                first = i;
            if (at < 0 && !about.empty() && (r.key == about || OwnerOf(r.key) == about))
                at = i;
            chosen |= (ListView_GetItemState(list, i, LVIS_SELECTED) & LVIS_SELECTED) != 0;
        }
        if (at < 0 && !chosen)
            at = first;
        if (at < 0)
            return;
        filling = true;
        ListView_SetItemState(list, -1, 0, LVIS_SELECTED);
        ListView_SetItemState(list, at, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
        ListView_EnsureVisible(list, at, FALSE);
        filling = false;
        UpdateButtons();
    }

    void Tell(const std::wstring& text)
    {
        said = text;
        RECT rc;
        GetClientRect(hwnd, &rc);
        int width = rc.right - 2 * Scale(kMargin), before = StatusHeight(width);
        SetWindowTextW(status, text.c_str());
        if (StatusHeight(width) != before)
            Layout();
        spoken::Names::Say(status);
    }

    void Fill(std::vector<Row> now)
    {
        // The selection and the focus stay on the same lights
        std::vector<std::string> selected;
        std::string focused;
        for (int i = 0; i < int(rows.size()); i++) {
            UINT state = ListView_GetItemState(list, i, LVIS_SELECTED | LVIS_FOCUSED);
            if (state & LVIS_SELECTED)
                selected.push_back(rows[size_t(i)].key);
            if (state & LVIS_FOCUSED)
                focused = rows[size_t(i)].key;
        }
        bool same = now.size() == rows.size()
            && std::equal(now.begin(), now.end(), rows.begin(), [](const Row& a, const Row& b) { return a.key == b.key && a.added == b.added; });
        rows = std::move(now);
        filling = true;
        SendMessageW(list, WM_SETREDRAW, FALSE, 0);
        if (!same)
            ListView_DeleteAllItems(list);
        for (int i = 0; i < int(rows.size()); i++) {
            const Row& r = rows[size_t(i)];
            std::wstring type = net::KindName(r.kind);
            if (!same) {
                LVITEMW item = {};
                item.mask = LVIF_TEXT | LVIF_GROUPID | LVIF_STATE;
                item.iItem = i;
                item.pszText = const_cast<wchar_t*>(r.name.c_str());
                item.iGroupId = r.added ? kGroupAdded : kGroupFound;
                item.stateMask = LVIS_SELECTED | LVIS_FOCUSED;
                if (std::find(selected.begin(), selected.end(), r.key) != selected.end())
                    item.state |= LVIS_SELECTED;
                if (r.key == focused)
                    item.state |= LVIS_FOCUSED;
                ListView_InsertItem(list, &item);
            }
            const wchar_t* cells[kColumns] = { r.name.c_str(), type.c_str(), r.address.c_str(), r.status.c_str() };
            for (int c = 0; c < kColumns; c++)
                SetCell(i, c, cells[c]);
        }
        SendMessageW(list, WM_SETREDRAW, TRUE, 0);
        // (nothing selected yet: the first one found, so that Add works at once)
        if (!same && ListView_GetSelectedCount(list) == 0)
            for (int i = 0; i < int(rows.size()); i++)
                if (!rows[size_t(i)].added) {
                    ListView_SetItemState(list, i, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
                    break;
                }
        filling = false;
    }

    /// (only what changed: the list doesn't flicker, and a screen reader isn't told all of it again)
    void SetCell(int row, int column, const wchar_t* text)
    {
        wchar_t now[200] = {};
        ListView_GetItemText(list, row, column, now, int(std::size(now)));
        if (wcscmp(now, text) != 0)
            ListView_SetItemText(list, row, column, const_cast<wchar_t*>(text));
    }

    std::vector<const Row*> Selected() const
    {
        std::vector<const Row*> out;
        for (int i = ListView_GetNextItem(list, -1, LVNI_SELECTED); i >= 0; i = ListView_GetNextItem(list, i, LVNI_SELECTED))
            if (i < int(rows.size()))
                out.push_back(&rows[size_t(i)]);
        return out;
    }

    static bool CanPair(const Row& r) { return r.pair || (r.added && (r.kind == net::Kind::Hue || r.kind == net::Kind::Nanoleaf)); }

    void UpdateButtons()
    {
        auto chosen = Selected();
        bool add = std::any_of(chosen.begin(), chosen.end(), [](const Row* r) { return !r->added && !r->pair; });
        bool pair = !add && chosen.size() == 1 && CanPair(*chosen[0]);
        bool forget = std::any_of(chosen.begin(), chosen.end(), [](const Row* r) { return r->added; });
        // (the light's switch is the Lighting page's; it is here too, as this is where a light is new)
        const bool power = std::any_of(chosen.begin(), chosen.end(), [](const Row* r) { return r->known; });
        const bool off = std::any_of(chosen.begin(), chosen.end(), [](const Row* r) { return r->known && !r->on; });
        bool other = window_parts::SetText(Item(ID_ADD), pair ? (chosen[0]->added ? T(L"Pair again") : T(L"Pair")) : T(L"Add"));
        other |= window_parts::SetText(Item(ID_POWER), power && !off ? T(L"Turn off") : T(L"Turn on"));
        if (other)
            window_parts::GiveKeys(hwnd, { ID_CLOSE });
        turns_on = off;
        Enable(ID_ADD, add || pair);
        Enable(ID_POWER, power);
        Enable(ID_FORGET, forget);
        Enable(ID_DARK, forget);
        bool dark = forget && std::all_of(chosen.begin(), chosen.end(), [](const Row* r) { return !r->added || r->dark; });
        if ((Button_GetCheck(Item(ID_DARK)) == BST_CHECKED) != dark)
            Button_SetCheck(Item(ID_DARK), dark ? BST_CHECKED : BST_UNCHECKED);
    }

    bool turns_on = false; ///< what ID_POWER does now
    /// (a button that goes gray under the keyboard passes it to the list)
    void Enable(int id, bool on) { window_parts::Enable(hwnd, id, on, list); }

    void ByAddress()
    {
        const std::string ascii = CleanAddress(window_parts::TextOf(Item(ID_ADDRESS)));
        auto ip = net::ReadAddress(ascii);
        if (!ip) {
            Tell(T(L"That isn’t an IP address on a home network. It should look like 192.168.1.20. You can find it in the light’s own app "
                   L"or your router’s device list."));
            SetFocus(Item(ID_ADDRESS));
            SendMessageW(Item(ID_ADDRESS), EM_SETSEL, 0, -1);
            // (until something else is to be said)
            SetTimer(hwnd, kTimer, 15000, nullptr);
            return;
        }
        asked_address = Wide(ascii);
        SetWindowTextW(Item(ID_ADDRESS), asked_address.c_str()); // (what is asked is what is seen there)
        lights->AddByAddress(*ip);
        Update();
    }

    /// Asked first: lights just added stay selected, and Delete would forget them all. False too when
    /// the window has gone meanwhile (then nothing of it may be touched)
    bool MayForget(size_t count, const std::wstring& name) const
    {
        const std::wstring text = (count == 1 ? lang::Fill(T(L"Forget “%1”?"), { name }) // lang: a question; %1: a light's name
                                              : TN(L"Forget %1 light?|Forget %1 lights?", static_cast<long long>(count)))
            + L"\n\n"
            + T(L"Any light that Lightswitch turned on goes back to how it was, and its settings here are deleted. To use a Nanoleaf light "
                L"or the last light of a Hue Bridge again, you’ll have to pair it again.");
        const HWND window = hwnd;
        return info_window::Ask(window, T(L"Lightswitch - Smart lights"), text, { { IDOK, T(L"&Forget") }, { IDCANCEL, T(L"Cancel") } }, IDCANCEL, IDCANCEL) == IDOK // lang: a button: the light is not Lightswitch's any more
            && IsWindow(window);
    }

    /// Ctrl+A: every light that is found and not added yet, or every one added, as the one the keyboard is at
    void SelectAlike()
    {
        const int at = ListView_GetNextItem(list, -1, LVNI_FOCUSED);
        if (at < 0 || at >= int(rows.size()))
            return;
        filling = true;
        for (int i = 0; i < int(rows.size()); i++)
            ListView_SetItemState(list, i, rows[size_t(i)].added == rows[size_t(at)].added ? LVIS_SELECTED : 0u, LVIS_SELECTED);
        filling = false;
        UpdateButtons();
    }

    void OnCommand(int id)
    {
        Follow();
        switch (id) {
        case ID_FIND:
            if (Busy(lights->GetProgress().state))
                lights->StopSearch();
            else
                lights->Search();
            Update();
            break;
        case ID_ADD: {
            // (copies: the rows change while they are added)
            std::vector<Row> chosen;
            for (const Row* r : Selected())
                chosen.push_back(*r);
            bool adding = std::any_of(chosen.begin(), chosen.end(), [](const Row& r) { return !r.added && !r.pair; });
            for (const Row& r : chosen)
                if (adding ? !r.added && !r.pair : chosen.size() == 1 && CanPair(r))
                    adding ? lights->Add(r.key) : lights->Pair(r.added ? OwnerOf(r.key) : r.key);
            engine->DevicesChanged(); // (the Lighting page shows it at once)
            Update();
            break;
        }
        case ID_POWER: {
            std::vector<std::string> keys;
            for (const Row* r : Selected())
                if (r->known && r->on != turns_on)
                    keys.push_back(r->key);
            const bool on = turns_on;
            for (const auto& key : keys)
                engine->SetDeviceOn(key, on);
            Update();
            break;
        }
        case ID_FORGET: {
            std::vector<std::string> keys;
            std::wstring name;
            for (const Row* r : Selected())
                if (r->added) {
                    keys.push_back(r->key);
                    name = r->name;
                }
            if (keys.empty() || !MayForget(keys.size(), name))
                break;
            for (const auto& key : keys)
                engine->ForgetSmartLight(key);
            Update();
            break;
        }
        case ID_DARK: {
            bool on = Button_GetCheck(Item(ID_DARK)) == BST_CHECKED;
            for (const Row* r : Selected())
                if (r->added)
                    lights->SetDarkWithPc(r->key, on);
            Update();
            break;
        }
        case ID_BY_ADDRESS:
            ByAddress();
            break;
        case ID_CLOSE:
        case IDCANCEL:
            DestroyWindow(hwnd);
            break;
        }
    }

    /// "net|hue|<bridge>" of "net|hue|<bridge>|<lamp>"; a Nanoleaf's key is its owner's
    static std::string OwnerOf(const std::string& key)
    {
        size_t bar = key.find('|', 4);
        bar = bar == std::string::npos ? bar : key.find('|', bar + 1);
        return key.substr(0, bar);
    }

    void Rescale(UINT new_dpi, const RECT& suggested)
    {
        UINT old_dpi = dpi;
        dpi = new_dpi;
        font = window_parts::Refont(hwnd, font, dpi);
        field = window_parts::Measure(hwnd, font);
        MeasureButtons();
        for (int i = 0; i < kColumns; i++)
            ListView_SetColumnWidth(list, i, MulDiv(ListView_GetColumnWidth(list, i), int(dpi), int(old_dpi)));
        window_parts::MoveTo(hwnd, suggested);
        Layout();
    }
};

Window* instance = nullptr;

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    Window* w = instance;
    if (w && (w->kept.Handle(hwnd, msg, wParam) || w->scroll.Handle(msg, wParam)))
        return 0;
    switch (msg) {
    case WM_CREATE:
        w->hwnd = hwnd;
        dark_window::Follow(hwnd);
        w->Create();
        w->Layout();
        return 0;
    case WM_SIZE:
        if (w && w->list)
            w->Layout();
        return 0;
    case WM_DPICHANGED:
        if (w)
            w->Rescale(HIWORD(wParam), *reinterpret_cast<const RECT*>(lParam));
        return 0;
    case DM_GETDEFID: // Enter: what the keyboard is at (see TakesDialogKeys)
        if (w) {
            const int of_list = IsWindowEnabled(w->Item(ID_ADD)) ? ID_ADD : ID_POWER;
            return window_parts::DefaultButton(hwnd, { { ID_ADDRESS, ID_BY_ADDRESS }, { ID_LIST, of_list } }, ID_FIND);
        }
        return 0;
    case WM_GETMINMAXINFO:
        {
            auto* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
            UINT dpi = GetDpiForWindow(hwnd);
            LONG least = w && w->add_width ? w->LeastWidth() : 0;
            mmi->ptMinTrackSize = window_parts::LeastSize(hwnd, { std::max<LONG>(MulDiv(500, dpi, 96), least), MulDiv(440, dpi, 96) });
        }
        return 0;
    case WM_COMMAND:
        if (w && (HIWORD(wParam) == BN_CLICKED || HIWORD(wParam) == 1))
            w->OnCommand(LOWORD(wParam));
        return 0;
    case WM_NOTIFY:
        {
            auto* hdr = reinterpret_cast<NMHDR*>(lParam);
            if (!w || hdr->idFrom != ID_LIST || w->filling)
                return 0;
            if (hdr->code == LVN_ITEMCHANGED)
                w->UpdateButtons();
            else if (hdr->code == NM_DBLCLK && IsWindowEnabled(w->Item(ID_ADD)) && w->Selected().size() == 1 && !w->Selected()[0]->added)
                w->OnCommand(ID_ADD);
            else if (hdr->code == LVN_KEYDOWN && reinterpret_cast<NMLVKEYDOWN*>(lParam)->wVKey == VK_DELETE)
                w->OnCommand(ID_FORGET);
            else if (hdr->code == LVN_KEYDOWN && reinterpret_cast<NMLVKEYDOWN*>(lParam)->wVKey == 'A' && GetKeyState(VK_CONTROL) < 0)
                w->SelectAlike();
        }
        return 0;
    case WM_TIMER:
        if (w)
            w->Update();
        return 0;
    case WM_DESTROY:
        if (w) {
            KillTimer(hwnd, kTimer);
            w->Destroyed();
            delete w;
            instance = nullptr;
        }
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

} // namespace

void Show(lighting::Engine& engine)
{
    if (instance) {
        ShowWindow(instance->hwnd, SW_SHOWNORMAL);
        SetForegroundWindow(instance->hwnd);
        return;
    }
    static bool registered = false;
    if (!registered) {
        WNDCLASSEXW wc = { sizeof(wc) };
        wc.lpfnWndProc = WndProc;
        wc.hInstance = g_module;
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
        wc.hIcon = LoadIcon(g_module, MAKEINTRESOURCE(ICO_PROGRAM));
        wc.lpszClassName = class_name;
        RegisterClassExW(&wc);
        registered = true;
    }
    instance = new Window;
    instance->engine = &engine;
    instance->lights = engine.SmartLights();
    POINT pt;
    GetCursorPos(&pt);
    HMONITOR mon = MonitorFromPoint(pt, MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO mi = { sizeof(mi) };
    GetMonitorInfoW(mon, &mi);
    UINT dpi = 96, dummy;
    GetDpiForMonitor(mon, MDT_EFFECTIVE_DPI, &dpi, &dummy);
    int w = MulDiv(630, dpi, 96), h = MulDiv(560, dpi, 96);
    const RECT& work = mi.rcWork;
    RECT at = window_parts::FitInto(work, (work.left + work.right - w) / 2, (work.top + work.bottom - h) / 2, w, h);
    HWND hwnd = CreateWindowExW(0, class_name, T(L"Lightswitch - Smart lights"), WS_OVERLAPPEDWINDOW, at.left, at.top, at.right - at.left,
                                at.bottom - at.top, nullptr, nullptr, g_module, nullptr);
    if (!hwnd) {
        delete instance;
        instance = nullptr;
        return;
    }
    RECT now;
    GetWindowRect(hwnd, &now);
    if (int narrow = instance->LeastWidth() - int(now.right - now.left); narrow > 0)
        window_parts::Grow(hwnd, narrow, 0);
    ShowWindow(hwnd, SW_SHOWNORMAL);
    SetForegroundWindow(hwnd);
}

void Close()
{
    if (instance && instance->hwnd)
        DestroyWindow(instance->hwnd);
}

bool TakesDialogKeys(HWND window) { return instance && window == instance->hwnd; }

} // namespace smart_lights_window
