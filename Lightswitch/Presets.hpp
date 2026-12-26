// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
#ifndef PRESETS_HPP_
#define PRESETS_HPP_

#include "lighting/Lighting.hpp"

#include <functional>

/**
 * The scenes menu, shown from the tray menu ("Scenes") and from the Lighting page ("Scenes…"): the
 * saved scenes (click to apply), the ready-made ones with a swatch of their colors, Undo after one
 * that only set colors, saving the current lighting, and Update / Rename / Save a copy / Delete
 * submenus. Commands come back through the main window's WM_COMMAND.
 */
namespace presets_ui {

constexpr UINT first_id = 0x6000;
constexpr UINT last_id = 0x65FF;

/// What the scenes menu shows by itself, and what goes into menus of their own so that it stays on the screen
struct MenuFit
{
    size_t saved = 0;         ///< so many of the user's scenes; the others are behind "More scenes"
    bool ready_apart = false; ///< the ready-made ones have a menu of their own
};
/// `rows`: how many of a menu's rows the screen has room for
constexpr MenuFit FitMenu(size_t saved, size_t ready, size_t rows)
{
    // Besides the scenes: two headings, three lines between, Undo, Save, and the four menus behind it
    constexpr size_t others = 11, many = 10, few = 3;
    MenuFit fit { saved, saved > many || saved + ready + others > rows };
    if (const size_t with = others + 1; fit.ready_apart && saved + with > rows)
        fit.saved = rows > with + few ? rows - with : few;
    if (fit.saved > saved)
        fit.saved = saved;
    return fit;
}

/// A new popup menu with the current presets (the caller destroys it; the swatches belong to this
/// module). `dpi`: of the display it opens on.
HMENU BuildMenu(lighting::Engine& engine, UINT dpi);
/// Save, rename and delete ask something first (a name or a confirmation)
bool OpensDialog(UINT id);
/// Handles a command from that menu (asks for names and confirmations); false: not one of ours
/// (`rules_changed`: the scenes by time and event were rewritten, for a scene renamed; `notice`:
/// something to tell the user, for a scene that lit nothing)
bool Handle(UINT id, HWND owner, lighting::Engine& engine, const std::function<void()>& rules_changed,
            const std::function<void(const std::wstring&)>& notice);
/// What to tell the user about a scene that was applied; empty: nothing, the lights show it
std::wstring NoticeFor(lighting::SceneResult result, const lighting::Engine& engine);

} // namespace presets_ui

#endif // PRESETS_HPP_
