// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
#include "Presets.hpp"

#include "DarkWindow.hpp"
#include "Hotkeys.hpp"
#include "InfoWindow.hpp"
#include "Modal.hpp"
#include "Lang.hpp"
#include "SceneTimes.hpp"
#include "WindowParts.hpp"
#include "lighting/ReadyScenes.hpp"
#include "lighting/SceneNames.hpp"

#include <commctrl.h>

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>

namespace presets_ui {

namespace {

// Offsets inside the id range
constexpr UINT apply_base = first_id;           // + preset index
constexpr UINT update_base = first_id + 0x100;  // + preset index: save what is set now into it
constexpr UINT rename_base = first_id + 0x200;  // + preset index
constexpr UINT delete_base = first_id + 0x300;  // + preset index
constexpr UINT save_new = first_id + 0x400;
constexpr UINT undo = first_id + 0x401;
constexpr UINT ready_base = first_id + 0x410;      // + ready scene index
constexpr UINT ready_copy_base = first_id + 0x430; // + ready scene index: save a copy of it
constexpr UINT copy_base = first_id + 0x500;       // + preset index: the same
constexpr size_t max_listed = 0x100, max_ready = 0x20;

/// The names as the menu was built: the command comes back after the menu has closed
std::vector<std::wstring> listed;

//---------------------------------------------------------------------------
// Swatches: a disc in a ready scene's colors, in the check mark's column of its item

/// Kept once made, by their size (one for each scale the menu has opened at): a menu that is still
/// open shows them
std::map<int, std::vector<HBITMAP>> swatches;

/// The scene's color at x (0-1 across the disc)
uint32_t SwatchColor(const lighting::Look& look, float x)
{
    auto part = [](uint32_t c, int shift) { return float((c >> shift) & 0xFF); };
    float r, g, b;
    if (look.effect == lighting::Effect::Rainbow) {
        auto wave = [x](float at) { return 255.f * std::clamp(std::fabs(std::fmod(x * 6.f + at, 6.f) - 3.f) - 1.f, 0.f, 1.f); };
        r = wave(0.f), g = wave(4.f), b = wave(2.f);
    } else {
        float t = look.effect == lighting::Effect::Gradient ? x : 0.f;
        r = part(look.color, 16) + (part(look.color2, 16) - part(look.color, 16)) * t;
        g = part(look.color, 8) + (part(look.color2, 8) - part(look.color, 8)) * t;
        b = part(look.color, 0) + (part(look.color2, 0) - part(look.color, 0)) * t;
    }
    // A dim scene looks dimmer, and still has its color
    float level = 0.45f + 0.55f * float(look.brightness) / 100.f;
    return (uint32_t(r * level) << 16) | (uint32_t(g * level) << 8) | uint32_t(b * level);
}

/// A 32-bit bitmap with its transparency (premultiplied, as menus want it), `size` pixels square
HBITMAP Swatch(const lighting::Look& look, int size)
{
    BITMAPINFO info {};
    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    info.bmiHeader.biWidth = size;
    info.bmiHeader.biHeight = -size;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    void* pixels = nullptr;
    HBITMAP bitmap = CreateDIBSection(nullptr, &info, DIB_RGB_COLORS, &pixels, nullptr, 0);
    if (!bitmap)
        return nullptr;
    auto* out = static_cast<uint32_t*>(pixels);
    const float middle = float(size) / 2.f, radius = middle - 1.f;
    for (int y = 0; y < size; y++)
        for (int x = 0; x < size; x++) {
            float from_middle = std::hypot(float(x) + 0.5f - middle, float(y) + 0.5f - middle);
            float cover = std::clamp(radius - from_middle + 0.5f, 0.f, 1.f);
            uint32_t c = SwatchColor(look, std::clamp((float(x) + 0.5f - middle + radius) / (2.f * radius), 0.f, 1.f));
            // (a slightly darker edge: white is seen on a white menu too)
            float edge = from_middle > radius - 1.f ? 0.7f : 1.f;
            auto premultiplied = [&](int shift) { return uint32_t(float((c >> shift) & 0xFF) * cover * edge) << shift; };
            out[y * size + x] = (uint32_t(255.f * cover) << 24) | premultiplied(16) | premultiplied(8) | premultiplied(0);
        }
    return bitmap;
}

//---------------------------------------------------------------------------
// A one-line name prompt, from an in-memory dialog template (no resource needed)

struct Prompt
{
    std::wstring text, value;
};

constexpr int id_edit = 1001, id_text = 1002;

INT_PTR CALLBACK PromptProc(HWND dlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_INITDIALOG:
        {
            SetWindowLongPtrW(dlg, DWLP_USER, lParam);
            window_parts::ShowProgramIcon(dlg);
            dark_window::Follow(dlg);
            auto* p = reinterpret_cast<Prompt*>(lParam);
            SetDlgItemTextW(dlg, id_text, p->text.c_str());
            SetDlgItemTextW(dlg, id_edit, p->value.c_str());
            // The question has room for two lines; when it needs one, what is under it moves up
            {
                RECT rc;
                GetClientRect(GetDlgItem(dlg, id_text), &rc);
                if (int spare = int(rc.bottom) - window_parts::HeightFor(dlg, id_text, int(rc.right), 0); spare > 0) {
                    SetWindowPos(GetDlgItem(dlg, id_text), nullptr, 0, 0, int(rc.right), int(rc.bottom) - spare,
                                 SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
                    for (int id : { id_edit, int(IDOK), int(IDCANCEL) })
                        if (HWND child = GetDlgItem(dlg, id)) {
                            RECT at;
                            GetWindowRect(child, &at);
                            MapWindowPoints(nullptr, dlg, reinterpret_cast<POINT*>(&at), 2);
                            SetWindowPos(child, nullptr, at.left, at.top - spare, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
                        }
                    RECT frame;
                    GetWindowRect(dlg, &frame);
                    SetWindowPos(dlg, nullptr, 0, 0, frame.right - frame.left, frame.bottom - frame.top - spare,
                                 SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
                }
            }
            SendDlgItemMessageW(dlg, id_edit, EM_LIMITTEXT, 60, 0);
            SendDlgItemMessageW(dlg, id_edit, EM_SETSEL, 0, -1);
            EnableWindow(GetDlgItem(dlg, IDOK), !p->value.empty());
            SetForegroundWindow(dlg);
            SetFocus(GetDlgItem(dlg, id_edit));
        }
        return FALSE; // focus set above
    case WM_COMMAND:
        // (no name, no OK: it would close the window and save nothing)
        if (LOWORD(wParam) == id_edit && HIWORD(wParam) == EN_CHANGE)
            EnableWindow(GetDlgItem(dlg, IDOK), !lighting::Engine::CleanPresetName(window_parts::TextOf(GetDlgItem(dlg, id_edit))).empty());
        if (LOWORD(wParam) == IDOK) {
            if (!IsWindowEnabled(GetDlgItem(dlg, IDOK)))
                return TRUE;
            auto* p = reinterpret_cast<Prompt*>(GetWindowLongPtrW(dlg, DWLP_USER));
            wchar_t buf[128] = {};
            GetDlgItemTextW(dlg, id_edit, buf, 128);
            p->value = buf;
            EndDialog(dlg, IDOK);
            return TRUE;
        }
        if (LOWORD(wParam) == IDCANCEL) {
            EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

/// Appends to a dialog template: WORD-aligned strings, DWORD-aligned items
struct TemplateWriter
{
    std::vector<WORD> words;
    void Align() { if (words.size() % 2) words.push_back(0); }
    void Word(WORD w) { words.push_back(w); }
    void Dword(DWORD d) { words.push_back(LOWORD(d)), words.push_back(HIWORD(d)); }
    void String(const wchar_t* s)
    {
        for (; *s; s++)
            words.push_back(WORD(*s));
        words.push_back(0);
    }
    void Item(DWORD style, short x, short y, short cx, short cy, WORD id, WORD cls_atom, const wchar_t* text)
    {
        Align();
        Dword(style | WS_CHILD | WS_VISIBLE);
        Dword(0); // ex style
        Word(WORD(x)), Word(WORD(y)), Word(WORD(cx)), Word(WORD(cy));
        Word(id);
        Word(0xFFFF), Word(cls_atom);
        String(text);
        Word(0); // no creation data
    }
};

/// Asks for a name
bool AskName(HWND owner, const std::wstring& title, const std::wstring& text, std::wstring& value)
{
    TemplateWriter t;
    // DLGTEMPLATE
    // (no modal frame: the title bar shows the program's icon, as the settings windows' do)
    t.Dword(DS_SETFONT | DS_CENTER | WS_POPUP | WS_CAPTION | WS_SYSMENU);
    t.Dword(0);
    t.Word(4); // items
    t.Word(0), t.Word(0), t.Word(240), t.Word(78);
    t.Word(0); // no menu
    t.Word(0); // default class
    t.String((L"Lightswitch - " + title).c_str());
    t.Word(9);
    t.String(lang::DialogFace());
    t.Item(SS_LEFT | SS_NOPREFIX, 8, 8, 224, 20, id_text, 0x0082, L"");
    t.Item(ES_AUTOHSCROLL | WS_BORDER | WS_TABSTOP, 8, 32, 224, 14, id_edit, 0x0081, L"");
    t.Item(BS_DEFPUSHBUTTON | WS_TABSTOP, 128, 56, 50, 14, IDOK, 0x0080, T(L"OK")); // lang: a button; max 10
    t.Item(BS_PUSHBUTTON | WS_TABSTOP, 182, 56, 50, 14, IDCANCEL, 0x0080, T(L"Cancel")); // lang: a button; max 12
    t.Align();
    Prompt p { text, value };
    INT_PTR r;
    {
        modal::Scope scope;
        r = DialogBoxIndirectParamW(g_module, reinterpret_cast<LPCDLGTEMPLATEW>(t.words.data()), owner, PromptProc,
                                    reinterpret_cast<LPARAM>(&p));
    }
    if (r != IDOK)
        return false;
    value = lighting::Engine::CleanPresetName(p.value);
    return !value.empty();
}

//---------------------------------------------------------------------------
// What a scene is to change: its name (a new one), and a box for each domain with what it would save

struct SceneForm
{
    std::wstring name;
    bool new_scene = true;
    scene_run::Choice choice;
    bool can_display = false, can_audio = false;
};

constexpr int id_name_label = 1010, id_lighting = 1011, id_lighting_note = 1012, id_switches = 1013, id_display = 1014, id_display_note = 1015,
              id_audio = 1016, id_audio_note = 1017;

/// What is ticked goes together: no name or nothing to change, no OK
void FollowForm(HWND dlg, const SceneForm& form)
{
    const bool lighting = IsDlgButtonChecked(dlg, id_lighting) == BST_CHECKED;
    EnableWindow(GetDlgItem(dlg, id_switches), lighting);
    const bool any = lighting || IsDlgButtonChecked(dlg, id_display) == BST_CHECKED || IsDlgButtonChecked(dlg, id_audio) == BST_CHECKED;
    const bool named = !form.new_scene || !lighting::Engine::CleanPresetName(window_parts::TextOf(GetDlgItem(dlg, id_edit))).empty();
    EnableWindow(GetDlgItem(dlg, IDOK), any && named);
}

INT_PTR CALLBACK SceneFormProc(HWND dlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    auto* form = reinterpret_cast<SceneForm*>(msg == WM_INITDIALOG ? lParam : GetWindowLongPtrW(dlg, DWLP_USER));
    auto tick = [&](int id, bool on) { CheckDlgButton(dlg, id, on ? BST_CHECKED : BST_UNCHECKED); };
    auto ticked = [&](int id) { return IsDlgButtonChecked(dlg, id) == BST_CHECKED; };
    switch (msg) {
    case WM_INITDIALOG:
        SetWindowLongPtrW(dlg, DWLP_USER, lParam);
        window_parts::ShowProgramIcon(dlg);
        dark_window::Follow(dlg);
        if (form->new_scene)
            SendDlgItemMessageW(dlg, id_edit, EM_LIMITTEXT, 60, 0);
        tick(id_lighting, form->choice.lighting);
        tick(id_switches, form->choice.switches);
        tick(id_display, form->choice.display);
        tick(id_audio, form->choice.audio);
        EnableWindow(GetDlgItem(dlg, id_display), form->can_display);
        EnableWindow(GetDlgItem(dlg, id_audio), form->can_audio);
        FollowForm(dlg, *form);
        SetForegroundWindow(dlg);
        SetFocus(GetDlgItem(dlg, form->new_scene ? id_edit : id_lighting));
        return FALSE; // focus set above
    case WM_COMMAND:
        if (!form)
            break;
        if ((LOWORD(wParam) == id_edit && HIWORD(wParam) == EN_CHANGE)
            || ((LOWORD(wParam) == id_lighting || LOWORD(wParam) == id_display || LOWORD(wParam) == id_audio) && HIWORD(wParam) == BN_CLICKED))
            FollowForm(dlg, *form);
        if (LOWORD(wParam) == IDOK) {
            if (!IsWindowEnabled(GetDlgItem(dlg, IDOK)))
                return TRUE;
            if (form->new_scene)
                form->name = lighting::Engine::CleanPresetName(window_parts::TextOf(GetDlgItem(dlg, id_edit)));
            form->choice = { ticked(id_lighting), ticked(id_switches), ticked(id_display), ticked(id_audio) };
            EndDialog(dlg, IDOK);
            return TRUE;
        }
        if (LOWORD(wParam) == IDCANCEL) {
            EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

/// Asks what the scene is to change; `form.name` with it for a new one
bool AskScene(HWND owner, SceneForm& form, const std::wstring& displays, const std::wstring& sound)
{
    TemplateWriter t;
    std::wstring label;
    if (form.new_scene) {
        label = T(L"Scene name:");
    } else {
        std::wstring shown = form.name;
        label = lang::Fill(T(L"Update “%1” with the current settings:"), { shown });
    }
    const short top = form.new_scene ? 42 : 32; // under the name
    t.Dword(DS_SETFONT | DS_CENTER | WS_POPUP | WS_CAPTION | WS_SYSMENU);
    t.Dword(0);
    t.Word(form.new_scene ? 11 : 10); // items
    t.Word(0), t.Word(0), t.Word(260), t.Word(WORD(top + 113));
    t.Word(0); // no menu
    t.Word(0); // default class
    t.String((std::wstring(L"Lightswitch - ") + (form.new_scene ? T(L"Save scene") : T(L"Update scene"))).c_str());
    t.Word(9);
    t.String(lang::DialogFace());
    t.Item(SS_LEFT | SS_NOPREFIX, 8, 8, 244, form.new_scene ? 10 : 20, id_name_label, 0x0082, label.c_str());
    if (form.new_scene)
        t.Item(ES_AUTOHSCROLL | WS_BORDER | WS_TABSTOP, 8, 20, 244, 14, id_edit, 0x0081, form.name.c_str());
    // (each note right after its box: a screen reader reads them in this order)
    auto row = [&](short y, int id, const wchar_t* text, int note_id, const std::wstring& note) {
        t.Item(BS_AUTOCHECKBOX | WS_TABSTOP, 8, y, 244, 12, WORD(id), 0x0080, text);
        t.Item(SS_LEFT | SS_NOPREFIX | SS_ENDELLIPSIS, 20, short(y + 12), 232, 10, WORD(note_id), 0x0082, note.c_str());
    };
    row(top, id_lighting, T(L"Change &lighting"), id_lighting_note, T(L"Colors, effects and brightness of your lights")); // lang: a box to tick: the scene sets the lights
    t.Item(BS_AUTOCHECKBOX | WS_TABSTOP, 20, short(top + 23), 232, 12, id_switches, 0x0080, T(L"Also &remember which devices are on"));
    row(short(top + 39), id_display, T(L"Change &display"), id_display_note, displays.empty() ? std::wstring(T(L"No display here can be adjusted right now")) : displays); // lang: a box to tick: the scene sets the displays
    row(short(top + 65), id_audio, T(L"Change &audio"), id_audio_note, sound.empty() ? std::wstring(T(L"There is no playback device right now")) : sound); // lang: a box to tick: the scene sets the sound
    t.Item(BS_DEFPUSHBUTTON | WS_TABSTOP, 148, short(top + 93), 50, 14, IDOK, 0x0080, form.new_scene ? T(L"&Save") : T(L"&Replace"));
    t.Item(BS_PUSHBUTTON | WS_TABSTOP, 202, short(top + 93), 50, 14, IDCANCEL, 0x0080, T(L"Cancel"));
    t.Align();
    modal::Scope scope;
    return DialogBoxIndirectParamW(g_module, reinterpret_cast<LPCDLGTEMPLATEW>(t.words.data()), owner, SceneFormProc, reinterpret_cast<LPARAM>(&form)) == IDOK
        && form.choice.Any() && !form.name.empty();
}

/// `yes`: what the button that does it says. Cancel has the focus where something would be lost for good
bool Ask(HWND owner, const std::wstring& text, const wchar_t* yes, bool careful = false)
{
    return info_window::Ask(owner, T(L"Lightswitch - Scenes"), text, { { IDOK, yes }, { IDCANCEL, T(L"Cancel") } }, careful ? IDCANCEL : IDOK, IDCANCEL) == IDOK;
}

/// The name of an existing preset that matches without case, or empty
std::wstring Existing(lighting::Engine& engine, const std::wstring& name)
{
    for (const auto& n : engine.ListPresets())
        if (scene_names::Same(n, name))
            return n;
    return {};
}

} // namespace

bool OpensDialog(UINT id)
{
    return id == save_new || (id >= update_base && id < update_base + max_listed) || (id >= rename_base && id < delete_base + max_listed) || (id >= copy_base && id < copy_base + max_listed)
        || (id >= ready_copy_base && id < ready_copy_base + max_ready);
}

std::wstring DisplayText(const std::optional<lighting::scene_parts::DisplayPart>& part)
{
    if (!part || part->Empty())
        return {};
    const std::wstring hdr = !part->hdr ? std::wstring() : *part->hdr ? T(L"HDR on") : T(L"HDR off");
    if (part->levels.empty())
        return hdr;
    const std::wstring levels = TN(L"Brightness of %1 display|Brightness of %1 displays", int(part->levels.size()));
    return hdr.empty() ? levels : levels + T(L", ") + hdr;
}

std::wstring AudioText(const std::optional<lighting::scene_parts::AudioPart>& part)
{
    if (!part)
        return {};
    if (part->muted == true)
        return lang::Fill(T(L"%1, muted"), { part->name }); // lang: %1 is a sound device
    // lang: %1 is a sound device, %2 a percentage
    return part->volume ? lang::Fill(T(L"%1, volume %2"), { part->name, lang::Percent(*part->volume) }) : part->name;
}

HMENU BuildMenu(lighting::Engine& engine, UINT dpi, bool lights)
{
    listed = engine.ListPresets();
    if (listed.size() > max_listed)
        listed.resize(max_listed);
    auto ready = lighting::ready_scenes::All();
    if (!lights)
        ready.clear();
    // How many rows there is room for, on the monitor the menu opens on
    POINT pointer {};
    GetCursorPos(&pointer);
    MONITORINFO monitor = { sizeof(monitor) };
    GetMonitorInfoW(MonitorFromPoint(pointer, MONITOR_DEFAULTTOPRIMARY), &monitor);
    const int row = std::max(1, GetSystemMetricsForDpi(SM_CYMENUSIZE, dpi) + MulDiv(4, int(dpi), 96));
    const MenuFit fit = FitMenu(listed.size(), ready.size(), size_t(std::max(0L, monitor.rcWork.bottom - monitor.rcWork.top) / row));
    static_assert(ready_copy_base - ready_base >= max_ready && ready_copy_base + max_ready <= copy_base);
    HMENU menu = CreatePopupMenu();
    // An ampersand in a name would underline the next letter: doubled for the menu
    auto label = [](const std::wstring& name) {
        std::wstring s;
        for (wchar_t c : name)
            s += c == L'&' ? std::wstring(L"&&") : std::wstring(1, c);
        return s;
    };
    auto heading = [](HMENU to, const wchar_t* text) { AppendMenuW(to, MF_STRING | MF_GRAYED, 0, text); };
    auto separator = [&menu] { // (never first, nor two in a row)
        if (const int n = GetMenuItemCount(menu); n > 0 && !(GetMenuState(menu, UINT(n - 1), MF_BYPOSITION) & MF_SEPARATOR))
            AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    };

    // The user's own, then the ready-made ones, each under its heading
    if (!listed.empty()) {
        heading(menu, T(L"My scenes"));
        HMENU more = fit.saved < listed.size() ? CreatePopupMenu() : nullptr;
        for (size_t i = 0; i < listed.size(); i++)
            AppendMenuW(more && i >= fit.saved ? more : menu, MF_STRING, apply_base + UINT(i), label(listed[i]).c_str());
        if (more)
            AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(more), T(L"More scenes"));
        separator();
    }
    HMENU for_ready = fit.ready_apart && !ready.empty() ? CreatePopupMenu() : menu;
    if (for_ready == menu && !ready.empty())
        heading(menu, T(L"Ready-made scenes (colors only)"));
    const int size = GetSystemMetricsForDpi(SM_CXSMICON, dpi);
    std::vector<HBITMAP>& made = swatches[size];
    for (size_t i = made.size(); i < ready.size(); i++)
        made.push_back(Swatch(ready[i].look, size));
    for (size_t i = 0; i < ready.size() && i < max_ready; i++) {
        AppendMenuW(for_ready, MF_STRING, ready_base + UINT(i), label(ready[i].name).c_str());
        if (HBITMAP swatch = made[i]) {
            MENUITEMINFOW item {};
            item.cbSize = sizeof(item);
            item.fMask = MIIM_BITMAP;
            item.hbmpItem = swatch;
            SetMenuItemInfoW(for_ready, ready_base + UINT(i), FALSE, &item);
        }
    }
    if (for_ready != menu)
        AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(for_ready), T(L"Ready-made scenes (colors only)"));
    if (std::wstring scene = engine.UndoablePreset(); !scene.empty()) {
        separator();
        AppendMenuW(menu, MF_STRING, undo, lang::Fill(T(L"U&ndo “%1” (restore the previous lighting)"), { label(scene) }).c_str()); // lang: menu scenes
    }
    separator();
    AppendMenuW(menu, MF_STRING, save_new, T(L"&Save the current settings as a scene…")); // lang: menu scenes
    HMENU copy = CreatePopupMenu();
    if (!listed.empty()) {
        HMENU update = CreatePopupMenu(), rename = CreatePopupMenu(), remove = CreatePopupMenu();
        for (size_t i = 0; i < listed.size(); i++) {
            AppendMenuW(update, MF_STRING, update_base + UINT(i), label(listed[i]).c_str());
            AppendMenuW(rename, MF_STRING, rename_base + UINT(i), label(listed[i]).c_str());
            AppendMenuW(remove, MF_STRING, delete_base + UINT(i), label(listed[i]).c_str());
            AppendMenuW(copy, MF_STRING, copy_base + UINT(i), label(listed[i]).c_str());
        }
        if (!ready.empty())
            AppendMenuW(copy, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(update), T(L"&Update with the current settings")); // lang: behind it is the list of scenes; menu scenes
        AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(rename), T(L"&Rename")); // lang: behind it is the list of scenes; menu scenes
        AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(copy), T(L"Save a &copy")); // lang: menu scenes
        AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(remove), T(L"&Delete")); // lang: behind it is the list of scenes; menu scenes
    } else if (!ready.empty()) {
        AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(copy), T(L"Save a &copy"));
    } else {
        DestroyMenu(copy);
        copy = nullptr;
    }
    for (size_t i = 0; i < ready.size() && i < max_ready; i++)
        AppendMenuW(copy, MF_STRING, ready_copy_base + UINT(i), label(ready[i].name).c_str());
    return menu;
}

std::wstring NoticeFor(lighting::SceneResult result, const lighting::Engine& engine)
{
    if (result == lighting::SceneResult::Partly)
        return T(L"The scene is on, except for a display or sound device that isn't connected or can't be set right now.");
    if (result != lighting::SceneResult::NothingOn)
        return {};
    if (engine.GetStatus().devices.empty())
        return T(L"The scene's colors are set, but Lightswitch hasn't found a lighting device. See the Lighting page for what to do.");
    return T(L"The scene's colors are set, but none of your devices are turned on. You can turn them on from the Lighting page.");
}

/// The scene `from` (a saved one's name or a ready one's reference) saved again under another name
static void SaveCopy(HWND owner, lighting::Engine& engine, const std::wstring& from)
{
    std::wstring name = lighting::ready_scenes::CopyName(engine.ListPresets(), from);
    if (!AskName(owner, T(L"Save a copy"), T(L"Name for the copy:"), name) || name == from)
        return;
    if (std::wstring old = Existing(engine, name); !old.empty()
        && !Ask(owner, lang::Fill(T(L"A scene named “%1” already exists. Replace it?"), { old }), T(L"&Replace"))) // lang: a button: the scene gets the new contents
        return;
    engine.CopyPreset(from, name);
}

bool Handle(UINT id, HWND owner, lighting::Engine& engine, const std::function<Now()>& now, const std::function<void()>& rules_changed,
            const std::function<void(const std::wstring&)>& notice)
{
    if (id < first_id || id > last_id)
        return false;
    auto pick = [&](UINT base) -> const std::wstring* {
        size_t i = id - base;
        return i < listed.size() ? &listed[i] : nullptr;
    };
    auto pick_ready = [&](UINT base) {
        const auto all = lighting::ready_scenes::All();
        size_t i = id - base;
        return i < all.size() ? lighting::ready_scenes::Reference(all[i]) : std::wstring();
    };
    auto apply = [&](const std::wstring& scene) {
        if (std::wstring text = NoticeFor(engine.ApplyPreset(scene), engine); !text.empty() && notice)
            notice(text);
    };
    if (id == save_new) {
        const Now is = now();
        SceneForm form { {}, true, scene_run::FirstChoice(std::nullopt, is), is.display.has_value(), is.audio.has_value() };
        if (!AskScene(owner, form, DisplayText(is.display), AudioText(is.audio)))
            return true;
        if (std::wstring old = Existing(engine, form.name); !old.empty()
            && !Ask(owner, lang::Fill(T(L"A scene named “%1” already exists. Replace it?"), { old }), T(L"&Replace")))
            return true;
        engine.SavePreset(form.name, scene_run::ContentsFor(form.choice, is, std::nullopt));
    } else if (id == undo) {
        engine.UndoPreset();
    } else if (id >= ready_base && id < ready_base + max_ready) {
        if (const std::wstring scene = pick_ready(ready_base); !scene.empty())
            apply(scene);
    } else if (id >= ready_copy_base && id < ready_copy_base + max_ready) {
        if (const std::wstring scene = pick_ready(ready_copy_base); !scene.empty())
            SaveCopy(owner, engine, scene);
    } else if (id >= copy_base && id < copy_base + max_listed) {
        if (const auto* listed_name = pick(copy_base))
            SaveCopy(owner, engine, std::wstring(*listed_name)); // (a copy, as below)
    } else if (id >= delete_base && id < delete_base + max_listed) {
        // (a copy of the name: a menu opened while the question is open lists the scenes anew)
        if (const auto* listed_name = pick(delete_base)) {
            const std::wstring name = *listed_name;
            if (Ask(owner, lang::Fill(T(L"Delete the scene “%1”?\n\nThe current settings won’t change."), { name }), T(L"&Delete"), true)) // lang: a button: the scene is gone
                if (engine.DeletePreset(name))
                    hotkeys::SceneDeleted(name);
        }
    } else if (id >= rename_base && id < rename_base + max_listed) {
        if (const auto* listed_name = pick(rename_base)) {
            const std::wstring name = *listed_name; // (a copy, as above)
            std::wstring to = name;
            if (!AskName(owner, T(L"Rename scene"), lang::Fill(T(L"New name for “%1”:"), { name }), to) || to == name)
                return true;
            if (std::wstring other = Existing(engine, to); !other.empty() && !scene_names::Same(other, name)
                && !Ask(owner, lang::Fill(T(L"A scene named “%1” already exists. Replace it?"), { other }), T(L"&Replace")))
                return true;
            if (!engine.RenamePreset(name, to))
                return true;
            const std::wstring now = lighting::Engine::CleanPresetName(to);
            hotkeys::SceneRenamed(name, now);
            if (scene_times::RenameScene(name, now) && rules_changed)
                rules_changed();
        }
    } else if (id >= update_base && id < update_base + max_listed) {
        // (what it changes now is ticked: one that holds colors only goes on holding colors only)
        if (const auto* listed_name = pick(update_base)) {
            const Now is = now();
            const auto saved = engine.PresetContents(*listed_name);
            // (what it has of a display or device that isn't there now can stay)
            const auto display = is.display ? is.display : saved ? saved->parts.display : std::nullopt;
            const auto audio = is.audio ? is.audio : saved ? saved->parts.audio : std::nullopt;
            SceneForm form { *listed_name, false, scene_run::FirstChoice(saved, is), display.has_value(), audio.has_value() };
            if (AskScene(owner, form, DisplayText(display), AudioText(audio)))
                engine.SavePreset(form.name, scene_run::ContentsFor(form.choice, is, saved));
        }
    } else if (id >= apply_base && id < apply_base + max_listed) {
        if (const auto* name = pick(apply_base))
            apply(*name);
    }
    return true;
}

} // namespace presets_ui
