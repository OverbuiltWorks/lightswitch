// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
#ifndef PRESETS_HPP_
#define PRESETS_HPP_

#include "Lang.hpp"
#include "SceneRun.hpp"
#include "lighting/Lighting.hpp"

#include <functional>
#include <optional>
#include <string>

/**
 * The scenes menu, shown from the tray menu ("Scenes") and from the Lighting page ("Scenes…"): the
 * saved scenes (click to apply), the ready-made ones with a swatch of their colors, Undo after one
 * that set lighting, saving what is set now, and Update / Rename / Save a copy / Delete submenus.
 * Saving and updating ask what the scene is to change: lighting, displays, sound. Commands come back through the main window's WM_COMMAND.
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
/// module). `dpi`: of the display it opens on. `lights` false: this PC has never had any, so the
/// ready-made scenes, which are colors, are left out.
HMENU BuildMenu(lighting::Engine& engine, UINT dpi, bool lights = true);
using scene_run::Now;

/// What stands on the boxes and the button of the window that saves a scene: each has an access key of its own
struct SceneFormTexts
{
    const wchar_t *lighting, *switches, *display, *audio, *save;
};
inline SceneFormTexts TextsFor(bool new_scene)
{
    return { T(L"Change &lighting"),                         // lang: a box to tick: the scene sets the lights; menu scene window
             T(L"Also remember &which devices are on"),      // lang: menu scene window
             T(L"Change &display"),                          // lang: a box to tick: the scene sets the displays; menu scene window
             T(L"Change &audio"),                            // lang: a box to tick: the scene sets the sound; menu scene window
             new_scene ? T(L"&Save") : T(L"&Replace") };
}
/// What the rows say they would save: "Brightness of 2 displays, HDR on"; empty: nothing to save
std::wstring DisplayText(const std::optional<lighting::scene_parts::DisplayPart>& part);
std::wstring AudioText(const std::optional<lighting::scene_parts::AudioPart>& part);

/// Save, rename and delete ask something first (a name or a confirmation)
bool OpensDialog(UINT id);
/// Handles a command from that menu (asks for names and confirmations); false: not one of ours
/// (`rules_changed`: the scenes by time and event were rewritten, for a scene renamed; `notice`:
/// something to tell the user, for a scene that lit nothing or lacks something; `now`: what is set,
/// for a scene that is saved)
bool Handle(UINT id, HWND owner, lighting::Engine& engine, const std::function<Now()>& now, const std::function<void()>& rules_changed,
            const std::function<void(const std::wstring&)>& notice);
/// What to tell the user about a scene that was applied; empty: nothing, the lights show it
std::wstring NoticeFor(lighting::SceneResult result, const lighting::Engine& engine);

} // namespace presets_ui

#endif // PRESETS_HPP_
