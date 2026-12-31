// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
#include "Hotkeys.hpp"

#include "AppIds.h"
#include "Lang.hpp"
#include "DarkWindow.hpp"
#include "KeyNames.hpp"
#include "Modal.hpp"
#include "ResourceIds.h"
#include "SceneHotkeys.hpp"
#include "Settings.hpp"
#include "Spoken.hpp"
#include "WindowParts.hpp"
#include "WindowScroll.hpp"
#include "lighting/Lighting.hpp"
#include "lighting/Log.hpp"
#include "lighting/ReadyScenes.hpp"

#include <commctrl.h>
#include <shellscalingapi.h>

#include <algorithm>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

namespace hotkeys {

namespace {

constexpr int kCount = int(Action::Count);

struct ActionInfo
{
    const wchar_t* value; ///< the registry value under the settings key
    const wchar_t* label; ///< what the Hotkeys window calls it
    const char* log;
    bool repeats;         ///< held down, it goes on (a step at a time); the switches don't
};

const ActionInfo kActions[kCount] = {
    { L"HotkeyLightingOnOff", TLater(L"Lighting on / off"), "lighting on / off", false },
    { L"HotkeyHdrOnOff", TLater(L"HDR on / off"), "HDR on / off", false },
    { L"HotkeyNextScene", TLater(L"Next scene"), "next scene", false },
    { L"HotkeyPreviousScene", TLater(L"Previous scene"), "previous scene", false },
    { L"HotkeyBrighter", TLater(L"Lighting brighter"), "lighting brighter", true },
    { L"HotkeyDimmer", TLater(L"Lighting dimmer"), "lighting dimmer", true },
    { L"HotkeyMicMute", TLater(L"Microphone mute on / off"), "microphone mute", false },
    { L"HotkeyMonitorsOnOff", TLater(L"Monitors on / off"), "monitors on / off", false },
};

/// RegisterHotKey ids: the action's index plus one; the Hotkeys window tries a new shortcut
/// under its own id before it is stored
constexpr int kFirstId = 1;
constexpr int kFirstSceneId = 0x40;
constexpr int kTestId = 0x100;
constexpr int kScenes = int(scene_hotkeys::most);

/// Where the shortcuts are registered now (null: nowhere), and the scenes' ones among them, by their ids
HWND registered_on = nullptr;
std::vector<scene_hotkeys::Entry> registered_scenes;

std::vector<scene_hotkeys::Entry> LoadScenes()
{
    return scene_hotkeys::FromStored(settings::GetSceneHotkeys(), lighting::Engine::CleanPresetName);
}

WORD Load(int i)
{
    DWORD value = 0, size = sizeof(value);
    if (RegGetValueW(settings::UserHive(), app_ids::settings_key, kActions[i].value, RRF_RT_REG_DWORD, nullptr, &value, &size)
        != ERROR_SUCCESS)
        return 0;
    return WORD(value & 0xFFFF);
}

void Store(int i, WORD key)
{
    HKEY reg = nullptr;
    if (RegCreateKeyExW(settings::UserHive(), app_ids::settings_key, 0, nullptr, 0, KEY_SET_VALUE, nullptr, &reg, nullptr)
        != ERROR_SUCCESS)
        return;
    if (key) {
        DWORD value = key;
        RegSetValueExW(reg, kActions[i].value, 0, REG_DWORD, reinterpret_cast<const BYTE*>(&value), sizeof(value));
    } else {
        RegDeleteValueW(reg, kActions[i].value);
    }
    RegCloseKey(reg);
}

bool IsFunctionKey13To24(BYTE vk)
{
    return vk >= VK_F13 && vk <= VK_F24;
}

/// Ctrl or Alt with it, so ordinary typing (Shift included) never sets one off; F13 to F24 are
/// on no ordinary keyboard's letters and may stand alone
bool Allowed(WORD key)
{
    BYTE vk = LOBYTE(key), mods = HIBYTE(key);
    return vk && (IsFunctionKey13To24(vk) || (mods & (HOTKEYF_CONTROL | HOTKEYF_ALT)));
}

static_assert((HOTKEYF_SHIFT | HOTKEYF_CONTROL | HOTKEYF_ALT) == 0x07 && (HOTKEYF_EXT & 0x07) == 0);

/// The hotkey control's modifiers in RegisterHotKey's terms
UINT Modifiers(WORD key, bool repeats)
{
    BYTE mods = HIBYTE(key);
    UINT out = repeats ? 0 : MOD_NOREPEAT;
    if (mods & HOTKEYF_CONTROL)
        out |= MOD_CONTROL;
    if (mods & HOTKEYF_ALT)
        out |= MOD_ALT;
    if (mods & HOTKEYF_SHIFT)
        out |= MOD_SHIFT;
    return out;
}

/// "Ctrl + Alt + L", in the keyboard's own names for the key
std::wstring KeyName(WORD key, bool for_log = false)
{
    BYTE vk = LOBYTE(key), mods = HIBYTE(key);
    std::wstring s;
    if (mods & HOTKEYF_CONTROL)
        s += for_log ? L"Ctrl + " : T(L"Ctrl + "); // lang: the key, as it is on the keyboards of the language
    if (mods & HOTKEYF_ALT)
        s += for_log ? L"Alt + " : T(L"Alt + "); // lang: the key
    if (mods & HOTKEYF_SHIFT)
        s += for_log ? L"Shift + " : T(L"Shift + "); // lang: the key
    if (vk >= VK_F1 && vk <= VK_F24)
        return s + L"F" + std::to_wstring(vk - VK_F1 + 1);
    if (const wchar_t* special = key_names::Special(vk); special && !for_log)
        return s + special;
    wchar_t name[64] = {};
    UINT scan = MapVirtualKeyW(vk, MAPVK_VK_TO_VSC);
    LONG param = LONG(scan << 16) | ((mods & HOTKEYF_EXT) ? (1L << 24) : 0L);
    if (scan && GetKeyNameTextW(param, name, int(std::size(name))) > 0)
        return s + name;
    return s + lang::Fill(for_log ? L"key %1" : T(L"key %1"), { std::to_wstring(vk) }); // lang: a key without a name; %1 is its number
}

/// What a hotkey box says in the dark theme, as Windows' own box says it in the light one
std::wstring BoxText(WORD key)
{
    if (LOBYTE(key))
        return KeyName(key);
    // (only Ctrl, Alt or Shift held down so far: "Ctrl + ")
    std::wstring s;
    if (HIBYTE(key) & HOTKEYF_CONTROL)
        s += T(L"Ctrl + ");
    if (HIBYTE(key) & HOTKEYF_ALT)
        s += T(L"Alt + ");
    if (HIBYTE(key) & HOTKEYF_SHIFT)
        s += T(L"Shift + ");
    return s.empty() ? std::wstring(T(L"None")) : s; // lang: in a hotkey box: no key
}

/// What a shortcut with Ctrl and Alt types on this keyboard, where it has an AltGr key (which is Ctrl and
/// Alt to Windows): "€" for Ctrl + Alt + E on a German one. Empty: nothing
std::wstring TypedWithAltGr(WORD key)
{
    const BYTE vk = LOBYTE(key), mods = HIBYTE(key);
    if (!(mods & HOTKEYF_CONTROL) || !(mods & HOTKEYF_ALT))
        return {};
    BYTE state[256] = {};
    state[VK_CONTROL] = state[VK_LCONTROL] = state[VK_MENU] = state[VK_RMENU] = 0x80;
    if (mods & HOTKEYF_SHIFT)
        state[VK_SHIFT] = state[VK_LSHIFT] = 0x80;
    HKL layout = GetKeyboardLayout(0);
    wchar_t text[8] = {};
    // (4: a dead key isn't kept waiting for the letter after it)
    const int n = ToUnicodeEx(vk, MapVirtualKeyExW(vk, MAPVK_VK_TO_VSC, layout), state, text, int(std::size(text)), 4, layout);
    return n != 0 && text[0] > L' ' ? std::wstring(text, size_t(std::max(1, n))) : std::wstring();
}

//---------------------------------------------------------------------------------------------
// The Hotkeys window: one row per action (name, hotkey box, Clear), beside them one for each
// scene that has a shortcut (its list of scenes, hotkey box, Clear) and a free one, and a note
// under the rows when a shortcut can't be had; every change is tried with Windows and stored at once

const wchar_t class_name[] = L"LightswitchHotkeys";

enum
{
    ID_INTRO = 500,
    ID_CLOSE,
    ID_NOTE,
    ID_ROWS = 600, ///< + kParts * row + one of the Part values
};

constexpr int kRows = kCount + kScenes; ///< the actions', then the scenes'

enum Part
{
    kLabel, ///< an action's name; a scene's list
    kBox,
    kClear,
    kParts,
};

int RowId(int row, Part part)
{
    return ID_ROWS + kParts * row + part;
}

struct Window
{
    HWND hwnd = nullptr;
    window_parts::KeptFocus kept;
    window_scroll::Scroller scroll;
    spoken::Names names; ///< for the scenes' lists and boxes, which have no label, and every Clear
    HFONT font = nullptr;
    UINT dpi = 96;
    window_parts::Row field; ///< a row: label, box and Clear, their text on one line
    int note_row = -1;       ///< the row the note is about (-1: none)
    bool filling = false;
    WORD keys[kRows] = {};
    /* A row for something this PC has never had (HDR, lighting) is left out, unless it has a
     * shortcut already: that one can be seen and cleared */
    unsigned seen = availability::kEverything;
    bool shown[kRows] = {};
    /// The rows one above the other: the actions' beside the scenes', or all of them
    int Rows() const
    {
        const auto actions = std::count(shown, shown + kCount, true), of_scenes = std::count(shown + kCount, shown + kRows, true);
        return int(columns.stacked ? actions + of_scenes : std::max(actions, of_scenes));
    }
    /// The scenes to choose from (as they are stored), and each scene row's; no choices: no such rows
    std::vector<std::wstring> scenes;
    std::wstring scene[kScenes];
    WORD dropped[kScenes] = {}; ///< the shortcut that went with a row's scene: it comes back with the next one

    static bool IsScene(int row) { return row >= kCount; }
    /// What a note calls a row
    std::wstring Name(int row) const
    {
        if (!IsScene(row))
            return T(kActions[row].label);
        const std::wstring& s = scene[row - kCount];
        return s.empty() ? std::wstring(T(L"Scene")) : lighting::ready_scenes::Shown(s);
    }

    /// The scenes' rows: those in use, and the next one
    void ShowSceneRows()
    {
        int used = 0;
        for (int i = 0; i < kScenes; i++) {
            if (!scene[i].empty())
                used = i + 1;
            else if (dropped[i])
                used = std::max(used, i); // (its shortcut waits for another scene: the row stays, and the keyboard in it)
        }
        for (int i = 0; i < kScenes; i++) {
            shown[kCount + i] = !scenes.empty() && i <= used;
            // (the keyboard goes to the last row there is, if it was in one that goes)
            for (int part = 0; part < kParts; part++)
                window_parts::ShowItem(hwnd, RowId(kCount + i, Part(part)), shown[kCount + i], GetDlgItem(hwnd, RowId(kCount + used, kLabel)));
        }
    }
    /// Names for screen readers: every row's Clear says what it clears
    void NameRow(int row)
    {
        HWND clear = GetDlgItem(hwnd, RowId(row, kClear));
        // lang: for a screen reader: a button; %1 is what the shortcut does: "Next scene"
        names.Name(clear, lang::Fill(T(L"Clear the shortcut for %1"), { Name(row) }));
        if (!IsScene(row))
            return;
        const std::wstring number = std::to_wstring(row - kCount + 1);
        // lang: for a screen reader; %1 is the row's number
        names.Name(GetDlgItem(hwnd, RowId(row, kLabel)), lang::Fill(T(L"Scene %1"), { number }));
        // lang: for a screen reader; %1 is the row's number
        names.Name(Box(row), lang::Fill(T(L"Shortcut of scene %1"), { number }));
        if (scene[row - kCount].empty())
            names.Name(clear, lang::Fill(T(L"Clear the shortcut for %1"), { lang::Fill(T(L"Scene %1"), { number }) }));
    }
    /// Each scene row's list, filled anew, with its scene chosen
    void FillLists()
    {
        for (int i = 0; i < kScenes; i++) {
            HWND list = GetDlgItem(hwnd, RowId(kCount + i, kLabel));
            SendMessageW(list, CB_RESETCONTENT, 0, 0);
            SendMessageW(list, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(T(L"No scene")));
            int chosen = 0;
            for (size_t s = 0; s < scenes.size(); s++) {
                SendMessageW(list, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(lighting::ready_scenes::Shown(scenes[s]).c_str()));
                if (scene[i] == scenes[s])
                    chosen = int(s) + 1;
            }
            SendMessageW(list, CB_SETCURSEL, WPARAM(chosen), 0);
        }
    }
    /// The choices from the user's own scenes, and the rows from what is stored. One whose scene is
    /// gone (deleted by an earlier version, say) is free
    void TakeScenes(const std::vector<std::wstring>& saved)
    {
        const auto stored = LoadScenes();
        std::vector<std::wstring> in_use;
        for (const auto& e : stored)
            in_use.push_back(e.scene);
        scenes = lighting::ready_scenes::ToChoose(saved, (seen & availability::Lights) != 0, in_use);
        int row = 0;
        for (const auto& e : stored)
            if (std::wstring now = lighting::ready_scenes::Resolve(saved, e.scene); !now.empty()) {
                scene[row] = std::move(now);
                keys[kCount + row++] = e.key;
            }
    }
    void Keep(int row)
    {
        if (!IsScene(row)) {
            Store(row, keys[row]);
            return;
        }
        std::vector<scene_hotkeys::Entry> entries;
        for (int i = 0; i < kScenes; i++)
            entries.push_back({ keys[kCount + i], scene[i] });
        settings::SetSceneHotkeys(scene_hotkeys::ToStored(entries));
    }
    /// Another scene for a row (its shortcut stays), or none: then the row is free
    void SceneChosen(int row)
    {
        const LRESULT chosen = SendMessageW(GetDlgItem(hwnd, RowId(row, kLabel)), CB_GETCURSEL, 0, 0);
        scene[row - kCount] = chosen > 0 && size_t(chosen) <= scenes.size() ? scenes[size_t(chosen) - 1] : std::wstring();
        // (the arrow keys go through "No scene" too: the shortcut isn't lost on the way)
        if (WORD& before = dropped[row - kCount]; scene[row - kCount].empty()) {
            if (keys[row])
                before = keys[row];
            keys[row] = 0;
            Put(row, 0);
        } else if (!keys[row] && before && Problem(row, before).empty()) {
            keys[row] = std::exchange(before, WORD(0));
            Put(row, keys[row]);
        }
        Keep(row);
        Note(row, L"");
        NameRow(row);
        ShowSceneRows();
        Fit();
        Layout();
    }
    /// A scene was renamed or deleted while the window is open (`to` empty)
    void SceneMoved(const std::wstring& from, const std::wstring& to)
    {
        if (scenes.empty())
            return;
        std::erase_if(scenes, [&](const std::wstring& s) { return scene_hotkeys::Same(s, from) || scene_hotkeys::Same(s, to); });
        if (!to.empty())
            scenes.insert(scenes.begin(), to);
        for (int i = 0; i < kScenes; i++)
            if (scene_hotkeys::Same(scene[i], from) || (!to.empty() && scene_hotkeys::Same(scene[i], to))) {
                scene[i] = to;
                if (to.empty()) {
                    keys[kCount + i] = 0;
                    Put(kCount + i, 0);
                }
            }
        FillLists();
        for (int i = kCount; i < kRows; i++)
            NameRow(i);
        ShowSceneRows();
        Fit();
        Layout();
    }

    int Scale(int v) const { return MulDiv(v, dpi, 96); }

    HWND Child(const wchar_t* cls, const wchar_t* text, DWORD style, int id, DWORD ex_style = 0)
    {
        HWND h = CreateWindowExW(ex_style, cls, text, WS_CHILD | WS_VISIBLE | style, 0, 0, 10, 10, hwnd,
                                 reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), g_module, nullptr);
        SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
        return h;
    }

    HWND Box(int row) const { return GetDlgItem(hwnd, RowId(row, kBox)); }

    void Put(int row, WORD key)
    {
        filling = true;
        SendMessageW(Box(row), HKM_SETHOTKEY, key, 0);
        filling = false;
    }

    /// The note under the rows, about row `row`; empty: the note goes, whichever row it was about.
    /// The window grows by the note's lines while it shows, and shrinks again when it goes.
    void Note(int row, const std::wstring& text)
    {
        if (text.empty() && note_row < 0)
            return;
        note_row = text.empty() ? -1 : row;
        SetDlgItemTextW(hwnd, ID_NOTE, text.empty() ? L"" : lang::Fill(T(L"%1: %2"), { Name(row), text }).c_str());
        Fit();
        // (where the window scrolls, the note under all rows would be out of sight)
        scroll.Show(text.empty() ? GetFocus() : GetDlgItem(hwnd, ID_NOTE));
        if (!text.empty())
            spoken::Names::Say(GetDlgItem(hwnd, ID_NOTE));
    }

    /// The window's size to what it holds now: its top left corner kept, as far as the screen allows. Where
    /// the screen is too small it scrolls.
    void Fit()
    {
        RECT now;
        GetWindowRect(hwnd, &now);
        FitAt(now.left, now.top);
        Layout();
    }
    void FitAt(int x, int y)
    {
        const RECT work = window_parts::WorkArea(hwnd);
        const SIZE frame = FrameSize();
        const RECT to = window_parts::FitInto(work, x == CW_USEDEFAULT ? int(work.left + work.right - frame.cx) / 2 : x,
                                              y == CW_USEDEFAULT ? int(work.top + work.bottom - frame.cy) / 2 : y, frame.cx, frame.cy);
        SetWindowPos(hwnd, nullptr, to.left, to.top, to.right - to.left, to.bottom - to.top, SWP_NOZORDER | SWP_NOACTIVATE);
    }
    /// The window around all of its contents, with room for a scroll bar where it will need one
    SIZE FrameSize() const
    {
        const RECT work = window_parts::WorkArea(hwnd);
        RECT frame = { 0, 0, ClientWidth(), Measure().height };
        AdjustWindowRectExForDpi(&frame, DWORD(GetWindowLongPtrW(hwnd, GWL_STYLE)) & ~WS_VSCROLL, FALSE, 0, dpi);
        if (frame.bottom - frame.top > work.bottom - work.top)
            frame.right += GetSystemMetricsForDpi(SM_CXVSCROLL, dpi);
        return { frame.right - frame.left, frame.bottom - frame.top };
    }

    void Create()
    {
        NONCLIENTMETRICSW ncm = { sizeof(ncm) };
        SystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0, dpi);
        font = lang::UiFont(ncm.lfMessageFont);
        const bool monitors = settings::GetMonitorSwitch();
        for (int i = 0; i < kCount; i++) {
            // (without the option for the monitors theirs isn't registered, and in nobody's way)
            keys[i] = Action(i) == Action::MonitorsOnOff && !monitors ? WORD(0) : Load(i);
            shown[i] = keys[i] || RowApplies(Action(i), seen, monitors);
        }
        std::wstring intro = T(L"Click a box and press the keys. Include Ctrl or Alt, or use F13 to F24 on their own. "
                               L"The shortcuts work in any program while Lightswitch is running.");
        if (std::count(shown, shown + kCount, true) < kCount - (monitors ? 0 : 1))
            intro += std::wstring(L" ") + T(L"More shortcuts appear here once this PC has an HDR display or a lighting device.");
        if (!scenes.empty())
            intro += std::wstring(L" ") + T(L"To give a scene its own shortcut, choose the scene from a list first.");
        Child(L"STATIC", intro.c_str(), 0, ID_INTRO);
        field = window_parts::Measure(hwnd, font);
        // Created in tab order: each row's box, then its Clear button
        for (int i = 0; i < kCount; i++) {
            if (!shown[i])
                continue;
            Child(L"STATIC", T(kActions[i].label), SS_CENTERIMAGE, RowId(i, kLabel));
            Child(HOTKEY_CLASSW, L"", WS_TABSTOP, RowId(i, kBox), WS_EX_CLIENTEDGE);
            Child(WC_BUTTONW, T(L"Clear"), BS_PUSHBUTTON | WS_TABSTOP, RowId(i, kClear));
            Put(i, keys[i]);
            NameRow(i);
        }
        if (!scenes.empty()) {
            for (int i = kCount; i < kRows; i++) {
                Child(WC_COMBOBOXW, L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, RowId(i, kLabel));
                Child(HOTKEY_CLASSW, L"", WS_TABSTOP, RowId(i, kBox), WS_EX_CLIENTEDGE);
                Child(WC_BUTTONW, T(L"Clear"), BS_PUSHBUTTON | WS_TABSTOP, RowId(i, kClear));
                Put(i, keys[i]);
                NameRow(i);
            }
            FillLists();
            ShowSceneRows();
        }
        for (int i = 0; i < kRows; i++)
            if (HWND box = Box(i))
                dark_window::FollowKeyText(box);
        MeasureColumns();
        names.Live(Child(L"STATIC", L"", SS_NOPREFIX, ID_NOTE));
        Child(WC_BUTTONW, T(L"Close"), BS_DEFPUSHBUTTON | WS_TABSTOP, ID_CLOSE);
        // (no access keys here: a shortcut's box takes Alt with a letter as the shortcut, and the letter would
        // move the keyboard to another row's box at the same time)
        scroll.Attach(hwnd);
        // A stored shortcut another program took first does nothing: the note says so (the
        // program's own are not registered while this window is open)
        for (int i = 0; i < kRows && note_row < 0; i++)
            if (keys[i])
                Note(i, Problem(i, keys[i]));
    }

    void Destroyed()
    {
        names.Clear();
        DeleteObject(font);
    }

    /// The columns, wider where the texts of the language in use need it
    Columns columns;
    int close_w = 0;
    void MeasureColumns()
    {
        int label = Scale(130), scene_w = 0;
        for (const ActionInfo& a : kActions)
            label = std::max(label, window_parts::TextWidth(hwnd, font, T(a.label)) + Scale(2));
        // (a very long scene name is cut in the closed list; open, the list is as wide as it needs)
        if (!scenes.empty()) {
            scene_w = window_parts::ListWidthFor(hwnd, RowId(kCount, kLabel), Scale(130));
            for (int i = kCount; i < kRows; i++)
                SendMessageW(GetDlgItem(hwnd, RowId(i, kLabel)), CB_SETDROPPEDWIDTH, WPARAM(std::min(scene_w, Scale(420))), 0);
        }
        const int clear = window_parts::ButtonWidth(hwnd, font, T(L"Clear"), Scale(70), dpi);
        RECT frame = {};
        AdjustWindowRectExForDpi(&frame, DWORD(GetWindowLongPtrW(hwnd, GWL_STYLE)) & ~WS_VSCROLL, FALSE, 0, dpi);
        const RECT work = window_parts::WorkArea(hwnd);
        const int room = int(work.right - work.left) - int(frame.right - frame.left) - GetSystemMetricsForDpi(SM_CXVSCROLL, dpi) - 2 * Scale(12);
        columns = FitColumns(label, scene_w, clear, room, int(dpi));
        close_w = window_parts::ButtonWidth(hwnd, font, T(L"Close"), Scale(90), dpi);
    }

    /// The rows' width: what the window is wide (with its margins)
    int ContentWidth() const { return columns.Width(); }
    int ClientWidth() const { return ContentWidth() + 2 * Scale(12); }

    /// The height `text` takes wrapped to the rows' width
    int TextHeight(const wchar_t* text) const
    {
        HDC dc = GetDC(hwnd);
        HGDIOBJ old = SelectObject(dc, font);
        RECT rc = { 0, 0, ContentWidth(), 0 };
        DrawTextW(dc, text, -1, &rc, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
        int h = int(rc.bottom);
        SelectObject(dc, old);
        ReleaseDC(hwnd, dc);
        return h;
    }

    /// The height of every row and button: the field's, so Clear and Close are alike
    int RowHeight() const { return field.height ? field.height : Scale(26); }

    /// Where Layout puts things: the rows' top, the note's top and height, Close's top, and the
    /// client height. Without a note Close follows the rows; a note goes between them.
    struct Places
    {
        int intro_h, rows, note, note_h, close, height;
    };
    Places Measure() const
    {
        Places at {};
        int m = Scale(12), fh = RowHeight();
        wchar_t intro[1024] = {}, note[512] = {};
        GetDlgItemTextW(hwnd, ID_INTRO, intro, int(std::size(intro)));
        GetDlgItemTextW(hwnd, ID_NOTE, note, int(std::size(note)));
        at.intro_h = TextHeight(intro);
        at.rows = m + at.intro_h + m;
        at.note = at.rows + Rows() * fh + (Rows() - 1) * Scale(10) + m;
        at.note_h = note[0] ? TextHeight(note) : 0;
        at.close = note[0] ? at.note + at.note_h + m : at.note;
        at.height = at.close + fh + m;
        return at;
    }

    void Layout()
    {
        Places at = Measure();
        const RECT rc = scroll.Area(hwnd, [&at](int) { return at.height; });
        int w = rc.right, m = Scale(12), gap = columns.gap, fh = RowHeight();
        MoveWindow(GetDlgItem(hwnd, ID_INTRO), m, m, ContentWidth(), at.intro_h, TRUE);
        int y = at.rows;
        const int first_w = columns.stacked ? std::max(columns.label, columns.scene) : 0;
        for (int i = 0; i < kRows; i++) {
            if (i == kCount && !columns.stacked)
                y = at.rows;
            if (!shown[i])
                continue;
            int x = m, own_w = first_w ? first_w : IsScene(i) ? columns.scene : columns.label;
            if (IsScene(i) && !columns.stacked)
                x += columns.Half(columns.label) + columns.between;
            // (a drop-down list's height is that of its open list)
            MoveWindow(GetDlgItem(hwnd, RowId(i, kLabel)), x, y, own_w, IsScene(i) ? fh + Scale(260) : fh, TRUE);
            x += own_w + gap;
            MoveWindow(Box(i), x, y + field.drop, columns.box, fh - field.drop, TRUE);
            x += columns.box + gap;
            MoveWindow(GetDlgItem(hwnd, RowId(i, kClear)), x, y, columns.clear, fh, TRUE);
            y += fh + Scale(10);
        }
        MoveWindow(GetDlgItem(hwnd, ID_NOTE), m, at.note, ContentWidth(), at.note_h, TRUE);
        MoveWindow(GetDlgItem(hwnd, ID_CLOSE), w - m - close_w, at.close, close_w, fh, TRUE);
        scroll.Place();
    }

    /// Moved to a monitor with another scale: the font and the rows at that scale, the window
    /// where Windows puts it and as tall as what it holds there
    void Rescale(UINT new_dpi, const RECT& suggested)
    {
        dpi = new_dpi;
        font = window_parts::Refont(hwnd, font, dpi);
        field = window_parts::Measure(hwnd, font);
        // (moved first: the columns are measured by the room on the monitor the window is on)
        window_parts::MoveTo(hwnd, suggested);
        MeasureColumns();
        Fit();
    }

    /// Why `key` can't be the shortcut for row `row`, or empty
    std::wstring Problem(int row, WORD key) const
    {
        if (!Allowed(key))
            return T(L"Add Ctrl or Alt so the key still works for typing.");
        for (int i = 0; i < kRows; i++)
            if (i != row && SameShortcut(keys[i], key))
                return lang::Fill(T(L"Already used for %1."), { Name(i) }); // lang: %1 is what another hotkey does
        if (IsScene(row) && scene[row - kCount].empty())
            return T(L"Choose a scene first.");
        // Tried with Windows first: one another program holds is refused there
        if (!RegisterHotKey(hwnd, kTestId, Modifiers(key, !IsScene(row) && kActions[row].repeats), LOBYTE(key))) {
            if (GetLastError() == ERROR_HOTKEY_ALREADY_REGISTERED)
                return lang::Fill(T(L"Another program already uses %1."), { KeyName(key) }); // lang: %1 is a shortcut, like Ctrl + L
            return lang::Fill(T(L"Windows doesn't allow %1."), { KeyName(key) }); // lang: %1 is a shortcut
        }
        UnregisterHotKey(hwnd, kTestId);
        return {};
    }

    void Changed(int row)
    {
        WORD key = WORD(SendMessageW(Box(row), HKM_GETHOTKEY, 0, 0));
        if (key == keys[row]) {
            if (note_row == row)
                Note(row, L"");
            return;
        }
        if (!LOBYTE(key)) {
            // Only modifiers so far, or let go of without a key: the stored shortcut stays
            // (Clear is the way to remove it)
            if (GetKeyState(VK_CONTROL) >= 0 && GetKeyState(VK_MENU) >= 0 && GetKeyState(VK_SHIFT) >= 0)
                Put(row, keys[row]);
            return;
        }
        // A note goes once a shortcut is taken, also one about another row
        std::wstring problem = Problem(row, key);
        Note(row, problem);
        if (!problem.empty()) {
            MessageBeep(MB_ICONWARNING);
            Put(row, keys[row]);
            return;
        }
        keys[row] = key;
        Keep(row);
        if (const std::wstring typed = TypedWithAltGr(key); !typed.empty())
            // lang: %1 is a shortcut, like Ctrl + Alt + E; %2 the character it types: €
            Note(row, lang::Fill(T(L"Saved. On this keyboard, %1 also types “%2” (as AltGr does). Choose other keys if you need that character."),
                                 { KeyName(key), typed }));
    }

    void Clear(int row)
    {
        keys[row] = 0;
        Keep(row);
        Put(row, 0);
        Note(row, L"");
        SetFocus(Box(row));
    }

    void OnCommand(int id, int code)
    {
        if (id >= ID_ROWS && id < RowId(kRows, kLabel)) {
            int row = (id - ID_ROWS) / kParts;
            Part part = Part((id - ID_ROWS) % kParts);
            if (part == kBox && code == EN_CHANGE && !filling)
                Changed(row);
            else if (part == kLabel && IsScene(row) && code == CBN_SELCHANGE)
                SceneChosen(row);
            else if (part == kClear && code == BN_CLICKED)
                Clear(row);
            return;
        }
        switch (id) {
        case ID_CLOSE:
        case IDOK:
        case IDCANCEL:
            DestroyWindow(hwnd);
            break;
        }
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
        dark_window::SetKeyText(BoxText);
        dark_window::Follow(hwnd);
        w->Create();
        w->Layout();
        return 0;
    case WM_SIZE:
        if (w)
            w->Layout();
        return 0;
    case WM_DPICHANGED:
        if (w)
            w->Rescale(HIWORD(wParam), *reinterpret_cast<const RECT*>(lParam));
        return 0;
    case DM_GETDEFID:
        return window_parts::DefaultButton(hwnd, {}, ID_CLOSE);
    case WM_COMMAND:
        if (w)
            w->OnCommand(LOWORD(wParam), HIWORD(wParam));
        return 0;
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        if (w)
            w->Destroyed();
        return 0; // ends Show's loop (no WM_QUIT: that one belongs to the application)
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

} // namespace

void RegisterAll(HWND window)
{
    int registered = 0;
    for (int i = 0; i < kCount; i++) {
        WORD key = Load(i);
        if (!key || (Action(i) == Action::MonitorsOnOff && !settings::GetMonitorSwitch()))
            continue;
        if (!Allowed(key)) {
            hdrlog::Write("Hotkeys: the stored shortcut for %s has no Ctrl or Alt; left out", kActions[i].log);
            continue;
        }
        if (!RegisterHotKey(window, kFirstId + i, Modifiers(key, kActions[i].repeats), LOBYTE(key))) {
            hdrlog::Write("Hotkeys: %ls for %s couldn't be registered (error %lu; another program may use it)",
                          KeyName(key, true).c_str(), kActions[i].log, GetLastError());
            continue;
        }
        registered++;
    }
    registered_on = window;
    registered_scenes = LoadScenes();
    for (size_t i = 0; i < registered_scenes.size(); i++) {
        const WORD key = registered_scenes[i].key;
        // (a scene's name stays out of the log)
        if (!Allowed(key))
            hdrlog::Write("Hotkeys: the stored shortcut for a scene has no Ctrl or Alt; left out");
        else if (!RegisterHotKey(window, kFirstSceneId + int(i), Modifiers(key, false), LOBYTE(key)))
            hdrlog::Write("Hotkeys: %ls for a scene couldn't be registered (error %lu; another program may use it)", KeyName(key, true).c_str(),
                          GetLastError());
        else
            registered++;
    }
    if (registered)
        hdrlog::Write("Hotkeys: %d registered", registered);
}

void UnregisterAll(HWND window)
{
    for (int i = 0; i < kCount; i++)
        UnregisterHotKey(window, kFirstId + i);
    for (size_t i = 0; i < registered_scenes.size(); i++)
        UnregisterHotKey(window, kFirstSceneId + int(i));
    registered_scenes.clear();
    registered_on = nullptr;
}

std::optional<std::wstring> SceneFromId(WPARAM id)
{
    if (id >= WPARAM(kFirstSceneId) && id < WPARAM(kFirstSceneId) + registered_scenes.size())
        return registered_scenes[size_t(id) - kFirstSceneId].scene;
    return std::nullopt;
}

void RegisterAgain()
{
    if (HWND window = registered_on) {
        UnregisterAll(window);
        RegisterAll(window);
    }
}

void SceneRenamed(const std::wstring& from, const std::wstring& to)
{
    auto entries = LoadScenes();
    if (scene_hotkeys::Rename(entries, from, to)) {
        settings::SetSceneHotkeys(scene_hotkeys::ToStored(entries));
        RegisterAgain();
    }
    if (instance)
        instance->SceneMoved(from, to);
}

void SceneDeleted(const std::wstring& scene)
{
    auto entries = LoadScenes();
    if (scene_hotkeys::Forget(entries, scene)) {
        settings::SetSceneHotkeys(scene_hotkeys::ToStored(entries));
        RegisterAgain();
    }
    if (instance)
        instance->SceneMoved(scene, {});
}

std::optional<Action> FromId(WPARAM id)
{
    if (id >= WPARAM(kFirstId) && id < WPARAM(kFirstId + kCount))
        return Action(int(id) - kFirstId);
    return std::nullopt;
}

const char* LogName(Action action)
{
    int i = int(action);
    return i >= 0 && i < kCount ? kActions[i].log : "?";
}

lighting::SceneResult StepScene(lighting::Engine& engine, int direction)
{
    const std::vector<std::wstring> names = lighting::ready_scenes::ForStepping(engine.ListPresets());
    return engine.ApplyPreset(names[lighting::ready_scenes::StepFrom(names, engine.LastPreset(), direction)]);
}

void Show(HWND window, unsigned seen, const std::vector<std::wstring>* saved)
{
    if (instance) {
        ShowWindow(instance->hwnd, SW_SHOWNORMAL);
        SetForegroundWindow(instance->hwnd);
        return;
    }
    static bool registered = false;
    if (!registered) {
        INITCOMMONCONTROLSEX controls { sizeof(controls), ICC_HOTKEY_CLASS };
        InitCommonControlsEx(&controls);
        WNDCLASSEXW wc = { sizeof(wc) };
        wc.lpfnWndProc = WndProc;
        wc.hInstance = g_module;
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
        wc.hIcon = LoadIcon(g_module, MAKEINTRESOURCE(ICO_PROGRAM));
        wc.lpszClassName = class_name;
        registered = RegisterClassExW(&wc) != 0;
    }

    // On the monitor the pointer is on (where the tray menu was), at that monitor's scale
    POINT pt;
    GetCursorPos(&pt);
    HMONITOR mon = MonitorFromPoint(pt, MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO mi = { sizeof(mi) };
    GetMonitorInfoW(mon, &mi);
    UINT dpi = 96, dummy;
    GetDpiForMonitor(mon, MDT_EFFECTIVE_DPI, &dpi, &dummy);

    Window win;
    win.dpi = dpi;
    win.seen = seen;
    if (saved) // (no scene to choose: no rows for them)
        win.TakeScenes(*saved);
    // The frame of the other settings windows (no minimise or maximise box), as wide as the rows
    // and as tall as what it holds, which is measured once its font is made
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU;

    // Pressing a shortcut in the window assigns it, so none may be carried out meanwhile
    UnregisterAll(window);
    instance = &win;
    HWND hwnd = CreateWindowExW(0, class_name, T(L"Lightswitch - Hotkeys"), style, mi.rcWork.left, mi.rcWork.top, MulDiv(400, dpi, 96),
                                MulDiv(400, dpi, 96), nullptr, nullptr, g_module, nullptr);
    if (hwnd) {
        win.FitAt(CW_USEDEFAULT, CW_USEDEFAULT);
        win.Layout();
        ShowWindow(hwnd, SW_SHOWNORMAL);
        SetForegroundWindow(hwnd);
        // (one row, the microphone's, is always there)
        SetFocus(win.Box(int(std::find(std::begin(win.shown), std::end(win.shown), true) - std::begin(win.shown))));
        if (win.note_row >= 0)
            win.scroll.Show(GetDlgItem(hwnd, ID_NOTE));

        modal::Scope scope;
        MSG msg;
        while (IsWindow(hwnd)) {
            BOOL r = GetMessageW(&msg, nullptr, 0, 0);
            if (r <= 0) {
                // The application is quitting: hand its WM_QUIT back to the main loop
                if (r == 0)
                    PostQuitMessage(static_cast<int>(msg.wParam));
                DestroyWindow(hwnd);
                break;
            }
            if (!IsDialogMessageW(hwnd, &msg) && !modal::DialogKey(msg)) {
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
            // A quit asked for meanwhile waits for this loop: it closes as if Close was pressed
            if (modal::QuitRequested() && IsWindow(hwnd))
                DestroyWindow(hwnd);
        }
    }
    instance = nullptr;
    RegisterAll(window);
}

} // namespace hotkeys
