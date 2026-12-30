# Lightswitch guide

How to use Lightswitch, page by page. For what it is, how to get it and what it works with, see the
[README](../README.md).

- [Install and update](#install-and-update)
- [First start](#first-start)
- [The features in detail](#the-features-in-detail)
- [The Lighting page](#the-lighting-page)
- [The color editor](#the-color-editor)
- [Key colors](#key-colors)
- [Smart lights](#smart-lights)
- [The Audio tab](#the-audio-tab)
- [The Screen tab](#the-screen-tab)
- [The stats page](#the-stats-page)
- [If the screen freezes or is not found](#if-the-screen-freezes-or-is-not-found)
- [The menus](#the-menus)
- [Keyboard and screen readers](#keyboard-and-screen-readers)
- [Settings](#settings)
- [OpenRGB](#openrgb)
- [What Lightswitch connects to](#what-lightswitch-connects-to)
- [Administrator rights in detail](#administrator-rights-in-detail)
- [Sending a self-test report](#sending-a-self-test-report)
- [Removing it](#removing-it)

## Install and update

The release has two files, plus `SHA256SUMS.txt` with their checksums:

- **`Lightswitch-<version>-Setup.exe`** is the installer. It installs Lightswitch for all users
  under Program Files, which needs administrator rights (one UAC prompt). It upgrades an earlier
  version in place and adds an uninstaller to Settings > Apps.
- **`Lightswitch-<version>-portable.zip`** needs no installation. Extract all its files to any
  folder, then run `Lightswitch.exe` there. If you run it from inside the zip, or copy it out on its
  own, it starts without support for Lian Li devices, which need `libusb-1.0.dll` next to it. The
  portable copy doesn't have the sensor helper (`lsw-sensors.exe`), which comes only with the
  installer. Without the helper you don't get memory temperatures, the CPU temperature, or fan and
  pump speeds from the motherboard, and Lightswitch can't reset the Universal Screen's USB port
  automatically when the screen drops off USB. Everything else works. See [Administrator rights in
  detail](#administrator-rights-in-detail).

**Updates.** Choose **Check for updates** in the menu, under **Help and troubleshooting**.
Lightswitch gets the latest release from GitHub and shows what's new. What **Update now** does
depends on your copy:

- **Installed copy:** it downloads the installer, checks it and starts it. Windows asks for
  administrator rights once. Lightswitch closes and restarts automatically.
- **Portable copy:** it downloads the zip, checks it, replaces the program's files in their folder
  and restarts. Other files in the folder aren't touched. If the folder can't be changed (on a
  read-only drive, for example), you get a message.
- **Scoop:** there is no **Update now**. The window shows the command to run instead: quit
  Lightswitch, then `scoop update lightswitch`.

Your settings are kept. If something goes wrong, you keep the version you have and the window shows
the reason. **Skip this version** stops notices until the next version is out.

Before installing, Lightswitch compares the file's size and SHA-256 checksum with `SHA256SUMS.txt`
on the release page and with the checksum GitHub itself keeps. A signed copy also accepts only an
update from the same signer (see [CODE-SIGNING-POLICY.md](CODE-SIGNING-POLICY.md)).

Lightswitch doesn't check for updates unless you turn that on. With **Tell me about new versions**
checked in the settings menu, it checks GitHub once a week, no sooner than 15 to 30 minutes after it
starts, and shows one notice for a new version. It never downloads an update automatically.

**By hand.** The installer upgrades an installed copy in place. For a portable copy, quit
Lightswitch, then extract the new zip over the old folder. The installer replaces either all files
or none. If another program is using one of them, it names the file and lets you try again. If you
cancel, you keep the version you had.

**From portable to installed.** Run the installer and leave **Start Lightswitch now** checked on its
last page. It quits the portable copy and starts the installed one, which also takes over **Start
when signing in**. Then delete the portable folder.

**Going back** to an earlier version: run its installer. Your settings are kept, and any that the
earlier version doesn't know are still there when you update again. Until then, an effect it doesn't
have shows as a different one.

**Silent installs.** `Lightswitch-<version>-Setup.exe /S` installs without showing anything.
`/NOSTARTMENU` leaves out the Start menu shortcut and `/DESKTOP` adds one on the desktop. An update
keeps your shortcuts as they are unless you use one of these switches, or `/STARTMENU` or
`/NODESKTOP`. To choose the folder of a first install, put `/D=C:\Program Files\<folder>` last,
without quotes.

| Exit code | Meaning |
|---|---|
| 0 | Installed |
| 1 | Canceled |
| 2 | The folder was refused |
| 3 | This version of Windows is too old |
| 4 | Another Lightswitch installer or uninstaller is open |
| 5 | Lightswitch could not be closed |
| 6 | Installed, but **Memory temperatures and CPU fan** is off and has to be turned on again |
| 8 | A file was in use or could not be written; the previous version was restored |
| 9 | Not enough room on the drive; nothing was changed |

## First start

Lightswitch appears as an icon in the notification area. You may need to open the arrow next to the
clock to see it. The icon is a yellow sun while HDR is on and a gray sun otherwise.

- **Click** the icon to open the flyout. The **Display** page has the brightness sliders and
  Redetect, plus Link displays if the PC has ever had more than one display. The **Lighting** page
  lists the lighting devices that were found. Its colors, effects and scenes appear once there is at
  least one device. The **Audio** page has the volume, devices and apps (see [The Audio
  tab](#the-audio-tab)). A **Screen** tab appears while a Lian Li Universal Screen is connected by
  USB (see [The Screen tab](#the-screen-tab)). The bar at the bottom has the HDR, Night light and
  Lighting switches, a button for Windows' display settings and the gear, which opens the settings
  menu. The HDR and Lighting switches appear once Lightswitch has seen an HDR display or a lighting
  device on this PC.
- **Middle-click** switches HDR on or off. If there is no HDR display, you get a message.
- **The mouse wheel** over the icon sets the brightness of every display, as Link displays does, in
  steps of 5%. It changes SDR content where HDR is on and the monitor backlight where it's off. The
  sun gets brighter or dimmer with the primary display's brightness.
- **Right-click** opens the menu.

**Nothing is controlled until you turn it on.** On first start the master Lighting switch and every
device switch are off, and each device keeps its own lighting. Turn on the devices you want
Lightswitch to control, or press **Turn on all** at the top of the Lighting page. That button
appears with two or more devices, unless another lighting program that may be using them is running.
A short guide is shown once, with buttons that open the flyout or the list of lights. It offers to
start Lightswitch when you sign in and to tell you about new versions. Neither box is checked.

<img src="images/lighting-first-start-dark.png" width="300" alt="The Lighting page on first start, with sample devices: devices grouped by type, every turn off">

Some controls have only an icon, such as the color dot of a group or zone, a saved-color slot or the
gear. Hold the pointer over one to see a tooltip.

## The features in detail

- **HDR switch.** Click the tray icon and use the HDR switch in the flyout's bottom bar, or
  middle-click the icon. **HDR for programs** switches HDR on automatically while a program you list
  is running (see [Settings](#settings)). Windows doesn't allow HDR to be switched while the lock
  screen or a screen saver is showing, so Lightswitch waits and switches it once, when the desktop
  is back.
- **Brightness for every display.** Laptop screens use the same control as Windows. External
  monitors use DDC/CI, which changes the monitor's own backlight setting. Each display shows only
  the slider that currently changes its brightness: **SDR content** while HDR is on (the brightness
  Windows gives SDR pictures in HDR) or **Monitor backlight** while it's off. The sliders change
  when HDR switches. A display that can't be adjusted shows the reason instead ("Not adjustable:
  turn on DDC/CI in the monitor's menu", "Not adjustable while HDR is on", "Not adjustable while
  displays are duplicated", "Not adjustable: virtual display"). Next to each display's name is a tag
  with its HDR state and, with more than one display, Primary or Secondary.

  **Link displays** at the bottom of the Display page sets all displays with one slider of each
  kind. If HDR is on for some displays and off for others, SDR content sets those with HDR on and
  Monitor backlight sets those with it off. Displays that can't be set are named under the slider,
  with the reason. **Redetect** looks for displays again, and reads **Looking…** while it does.

  If a display's note mentions DDC/CI, open the monitor's own menu with the buttons on the monitor,
  turn on **DDC/CI** (often under System or Other), then click **Redetect**. Some docks and adapters
  don't pass DDC/CI through, so try a direct cable if it still doesn't work.
- **Night light switch** in the flyout's bottom bar, for the Night light built into Windows. Windows
  has no documented way to switch it, so Lightswitch reads and writes the state Windows keeps in an
  undocumented registry value (CloudStore `bluelightreductionstate`). It only touches the value when
  it matches the layout known from Windows 11, and hides the switch otherwise. If a future Windows
  update makes the switch disappear, you'll find it under **Not available on this PC** in the
  settings menu. If Night light was never used on the PC, turn it on once in Windows' own settings
  first. On some displays Night light has no visible effect while HDR is on.
- **Audio.** The volume of the default output and microphone, default devices, enhancements, spatial
  sound and each app's volume, on the Audio tab or in its own tray icon (see [The Audio
  tab](#the-audio-tab)).
- **One place for RGB lighting.** Devices are listed by type (motherboard, memory, graphics card,
  fans and strips, keyboard, mouse, smart lights and so on), each with its own switch. There are
  nine effects: Static, Breathe, Cycle, Rainbow, Gradient, Heat, Screen, Beat and Spectrum.

  **Gradient** runs from a first color to a second along each zone. **Heat** follows the GPU or CPU
  temperature: the first color at 40 °C and below, the second at 70 °C and above, blended in
  between. You can change both temperatures under the effect. **Screen** follows the colors of the
  main display, left to right along each zone. **Beat** pulses with the bass of whatever is playing,
  and **Spectrum** shows low to high notes along each zone.

  To make something dark, turn it off or set its brightness to 0. You can set a color for
  everything, for a group or for one zone (see [The color editor](#the-color-editor)), and for
  single keys or LEDs (see [Key colors](#key-colors)).
- **Smart lights.** WLED, Philips Hue, Nanoleaf and Govee lights on your home network (see
  [Smart lights](#smart-lights)).
- **Scenes.** A scene is a saved setup with a name: your lighting and, if you want, your displays
  and sound. **Scenes…** on the Lighting page and
  **Scenes** in the icon's menu list yours first, then nine ready-made ones: Warm white, Focus (cool
  white), Evening, Night (dim red), Ocean, Forest, Sunset, Neon and Rainbow.
  - A ready-made scene changes colors, effect, speed and brightness for everything, and never
    switches a device or zone on or off. It also replaces colors you set for a group or zone. The
    colors of single keys stay, and so does a built-in mode chosen for a device.
  - **Undo** in the same menu brings back the lighting from before a scene, yours or ready-made,
    until you quit. After several scenes in a row, it goes back to the lighting before the first.
  - **Save the current settings as a scene…** saves your own. Choose what the scene changes:
    - **Change lighting** is checked at first. It saves colors, effects and brightness, including the
      colors of single keys. **Also remember which devices are on** is checked too. If you uncheck
      it, the scene holds colors only and doesn't change the devices' switches and built-in modes.
    - **Change display** saves each display's brightness and whether HDR is on. If HDR is on for only
      some of your displays, the scene leaves HDR as it is.
    - **Change audio** saves the default playback device, its volume and whether it's muted.

    A scene never changes what you left unchecked. Scenes from earlier versions change only the
    lighting, as before. To add more to one, apply it, set the display and sound the way you want
    them, and choose **Update with the current settings**.
  - If a display or sound device in the scene isn't connected, the rest of the scene still applies
    and Lightswitch tells you. **Undo** brings back lighting only.
  - **Save a copy** makes your own copy of any scene. **Update with the current settings**,
    **Rename** and **Delete** are for your own scenes. Lightswitch asks before it updates or deletes
    one.
  - A scene that changes colors switches the lighting on if it's off. If no device is turned on, Lightswitch explains
    what to do.
  - Scenes can also come on with a hotkey, at a time of day, on an event, or with `lsw`.
- **Lights out while you're away.** All lights that are turned on go dark, and come back when you
  return. Two options in the settings menu, under **Lighting options**, control this. Both are on by
  default.
  - **Turn off lighting when locked or asleep** applies when the PC is locked or goes to sleep. With
    it on, the lights also stay dark after you sign out or shut down.
  - **Turn off lighting when the monitors are off** applies when Windows switches the displays off,
    or when no display is on any more: you turned the monitors off with their own buttons, or only
    the virtual display of a streaming or remote desktop program is left. Uncheck this option if you
    want your lights on while you use the PC remotely.

  Smart lights light the room, so they follow their own rule (see [Smart lights](#smart-lights)).
- **Experimental: monitors off while you use the PC remotely.** This is off by default. Turn it on
  in the settings menu under **Experimental**. While a remote desktop or streaming program shows the
  PC on a virtual display, the Display page then has a **Monitors** switch. When you switch it off,
  the PC's own monitors are removed from the Windows desktop and go to sleep, and everything moves
  to the virtual display. A message there asks whether to keep them off. If you don't answer, they
  come back after 15 seconds. They also come back, each in its old position, when the virtual
  display disconnects, before the PC sleeps, when Lightswitch quits and when the PC restarts.

  On the lock screen, Windows doesn't let any program turn them on. If the PC locks while they're
  off, unlock it through the virtual display, or restart it. Lightswitch keeps trying, and tries
  again as soon as you unlock. The switch is also in the icon's menu, as a hotkey and as
  `lsw monitors off`. Leave the monitors turned on when you go: no program can turn on a monitor
  that is off at its own power button, and the switch then shows a message about it. If you're
  sitting in front of dark monitors, **Win+P** brings them back too.

  You don't need any of this with Windows' own Remote Desktop, which blanks the monitors itself.
  This feature hasn't been tried with real monitors yet.
- **Experimental: Fan control (Beta).** This is off by default, and **it has only been tested on
  simulated hardware, not on a real motherboard**. It sets the CPU fan and case fans based on the CPU
  temperature. It comes only with the installer and works on some motherboards with an ITE sensor
  chip.
  1. In the settings menu, under **Experimental**, choose **Fan control (Beta)…**, read what it says
     and choose **Turn on**. Windows asks for administrator rights. No fan changes yet. If
     Lightswitch doesn't know your motherboard, it says so and fan control stays off.
  2. Turn on **Memory temperatures and CPU fan** under **Lighting options**, if it's off.
  3. Under **Experimental** > **Case and CPU fans**, choose **Quieter** or **Cooler**. **Motherboard
     (BIOS)** gives the fans back.

  Lightswitch never sets the pump, and never sets a fan below 30%. The motherboard gets its fans back
  if the CPU reaches 90 °C, if its temperature can't be read for 6 seconds or doesn't change for
  5 minutes, if a fan stops, if another program sets a fan, and before the PC sleeps. If Windows
  itself freezes, the fans stay at their last speed until you restart the PC. Choose **Fan control
  (Beta)…** again to turn it off, which also gives the fans back. [How it
  works](HOW-IT-USES-RIGHTS.md#fan-control-beta-off-by-default) has the details.
- **Hotkeys** for lighting on or off, HDR on or off, the next and the previous scene, single
  scenes, lighting brighter or dimmer, and microphone mute. They work in every program.
- **Lian Li Universal Screen.** Show a picture, a GIF or a live stats page (clock, CPU, graphics
  card, memory, network) on the 8.8 inch screen, from its own **Screen** tab in the flyout.
- **Export and import** of all your settings, as one text file, for a reinstall or a second
  PC.
- **Quitting returns control.** When you quit from the menu, each device goes back to its own
  software. This doesn't happen at sign-out or shutdown (see Lights out above). A device you turn
  off goes dark (see [DEVICES.md](DEVICES.md)).
- **Two people signed in.** Only the Lightswitch of the person using the PC controls the lights,
  sound devices, HDR and scenes. The other one releases everything until its user returns.
- **`lsw` command-line tool** for scripts, shortcuts and Stream Deck buttons. It is in the
  installation folder (`C:\Program Files\Lightswitch\lsw.exe`, not on the PATH) and in the portable
  zip. `lsw --help` lists everything.
  - **HDR:** `lsw hdr on`, `lsw hdr off`, `lsw hdr toggle`,
    `lsw hdr status [-m short|long|exitcode]` (`hdr` may be left out). `on` and `off` exit with 1 if
    a display that supports HDR did not end up in the requested state. If a switch fails, one line
    on stderr gives the reason.
  - **Scenes:** `lsw scene "Warm white"` applies one, `lsw scene list` lists them, and `lsw scenes`
    also shows what each one changes. If a saved scene and a ready-made one have the same name, the
    saved one is used. The English names of the ready-made scenes work in any language.
  - **Lighting:** `lsw lights on`, `off`, `toggle` or `status`, and `lsw brightness 0-100`, which
    changes the main brightness. A group or zone with its own color or brightness keeps its own level.
  - **Displays:** `lsw display status` lists them with their numbers. `lsw display brightness 60` sets
    them all, and `lsw display brightness 60 2` or `lsw display brightness 60 DELL` sets one, by its
    number or a part of its name. While HDR is on for a display, this is its SDR content brightness.
    For the monitors there is also `lsw monitors off`, `on`, `toggle` or `status` (experimental).
  - **Audio:** `lsw audio status`, `lsw audio volume 0-100`, `lsw audio mute on`, `off` or `toggle`,
    and `lsw audio device Headphones` (a part of the name is enough).
  - **Everything:** `lsw status all` prints the state of HDR, lighting, displays and sound.
  - Everything except HDR works only while Lightswitch is running, signed in as the same user.
  - **Exit codes** (for `lsw hdr`, see `lsw --help`): 0 done, 1 done but no lighting device is turned
    on, 3 the command line was not understood, 4 Lightswitch isn't running or doesn't answer, 5 no
    scene of that name, 9 the scene is on except for a display or sound device that isn't connected
    or can't be set, 10 no display or playback device fits, or more than one does, 11 Windows didn't
    accept the change.

## The Lighting page

The Lighting card at the top has the master switch. Next to it, **Scenes…** saves the lighting as a
scene or brings one back. Below it, devices are grouped by type. Each group, device and zone has its
own switch. You can also turn a Razer keyboard down to 0 with its own brightness keys. Its level in
Lightswitch then goes to 0 too, and pressing the brightness-up key or moving the slider lights it
again.

Click the color dot of a group or zone to open a color editor just for it. A small dot on it means
it has its own color. If you only move its brightness slider, it keeps following the main color and
effect, at that brightness. In a group with a single light, the group's editor and the light's
change the same thing.

If a group, device or zone differs from what it follows, its row has an arrow. Click the arrow to
make it follow again. **Match all** at the top does that for every light, except for the colors of
single keys. **Undo** then takes its place and brings the previous looks back.

Click the arrowhead in front of a device with several zones to hide or show them. A device with more
than four zones starts collapsed. Your switches are kept when Windows gives a USB device a new
number, for example after you plug it into another port, or after a hub or driver above it changes.

<img src="images/lighting-many-devices-light.png" width="300" alt="The Lighting page in light mode with many sample devices, a notice about Corsair iCUE and one about Windows Dynamic Lighting">

Devices with the same name, such as four memory modules, are numbered. **Identify** shows which is
which. If you split several headers of one device and two parts have the same name, each name
includes its header.

If two or more lighting programs that may be using your devices are running, one line at the top of
the page names them, and Lighting setup explains what to do about each.

A zone row has a **…** button if it has any options. You can also open its menu by right-clicking
the button, or with the menu key while the button has the focus:

- **Identify (flash for 10 seconds)** shows you which LEDs belong to the zone. It's there for zones
  Lightswitch is controlling.
- **Key colors…** (**LED colors…** on a zone without keys) gives single keys or LEDs their own color
  (see [Key colors](#key-colors)). A check mark means some have one.
- **Number of LEDs…** is there for zones whose LED count can be set, such as an addressable header
  (most fans have 12 LEDs each).
- **Split into parts…** divides a header that chains several fans into a row per fan, each with its
  own switch and color.

The last two open **Lighting setup** at that zone (**Split into parts…** also opens its Split
window). You can also open it with **Lighting setup…** at the bottom of the page or from the gear's
menu. Next to that link is **Find smart lights…** (**Smart lights…** once you've added one).

Lighting setup lists every device and zone with its switch, LED count, connection and notes. Its
buttons switch a zone on or off, identify it, make it use the group's color, set its LED count
(**Set**), split it (**Split…**) and color its keys or LEDs (**Key colors…** or **LED colors…**). It
also has **Smart lights…**, **Rescan**, **Open diagnostics log** and **Run the self-test**.

Some parts of the window appear only on PCs they apply to:

- A status line each for OpenRGB, Razer and Lian Li, if you have them.
- The check box **Drive Razer devices directly (not through Synapse’s Chroma SDK)**, with a Razer
  device and Synapse 3 running. Synapse 4 doesn't show other programs' colors, so there is no choice
  with it.
- **Restart OpenRGB**, with OpenRGB installed. It reads **Start OpenRGB** when there is none for
  Lightswitch to restart.
- **Close them…**, while a lighting program that Lightswitch can close is in the way (see [Programs
  that get in the way](DEVICES.md#programs-that-get-in-the-way)).
- **Reconnect the screen**, while a Universal Screen is connected by USB.

If OpenRGB stops responding, a **Restart OpenRGB** button also appears at the bottom of the Lighting
page. During a restart you see its progress: closing, starting again, "Initializing" with the number
of devices found so far, and "Restart complete" once OpenRGB has as many devices as before. That
last message stays for ten seconds. If OpenRGB doesn't come back, you get a message instead.

With two or more Lian Li wireless receivers, the cables of all of them are in one row, **Lian Li
wireless receiver**. A second Universal Screen shows the same picture as the first, at the same
brightness, and its ring and its LCD are **LED ring 2** and **LCD 2**. This was tried with simulated
receivers and screens only.

**Untested** in a row means that Lightswitch can control the device based on what is publicly known
about it, but nobody has tried it yet. It stays off until you turn it on. **Turn on all** skips it,
and so does turning on a group that has other devices too. If you try one, please report on GitHub
whether it works, with [a self-test report](#sending-a-self-test-report).

## The color editor

- **Ten base colors** in a row. Click one to use it at full saturation.
- **A second row**, the same in every color editor, with a name and two arrows above it. It shows
  **My colors**, ten slots for your own colors, or one of eight ready-made palettes: Pastel, Neon,
  Gothic, Sunset, Ocean, Forest, Ice and White tones (from candlelight to daylight). Use the arrows
  to switch between them.
- **My colors:** click an empty slot to save the current color, or a saved one to use it.
  Middle-click a slot to put the current color there, or to empty the slot if it already holds that
  color. Right-click opens a menu with the same two choices.
- **A color bar** for any color, and **a saturation slider** that takes it from white to the
  full color.
- **The effects**: Static, Breathe, Cycle, Rainbow, Gradient, Heat, Screen, Beat and Spectrum. If
  the effect uses two colors (Gradient, Heat, Beat and Spectrum), choose **First color / Second
  color** at the top. The color tools then change the one you chose.
- **Brightness**, and **Speed** for the effects that move. Screen has no speed because it follows
  the display. For Beat and Spectrum the slider is **Reaction**, from calm to fast.

**Heat** reads the graphics card's temperature every two seconds, but only while the effect is in
use and the lights are on. It can follow the CPU instead. Windows doesn't provide a CPU temperature,
so that reading comes from the sensor helper (**Memory temperatures and CPU fan**), MSI Afterburner
or LibreHardwareMonitor. If there is no reading, the lights show the first color and the editor
shows a note.

**Screen** copies the main display's picture about 30 times a second, but only while the effect is
in use and the lights are on. It doesn't store any of it. Each zone shows the colors from the left
of the picture to the right. Vivid parts count most, and changes are smoothed so the lights don't
flicker. With HDR on, the picture is read in HDR and brought down to the display's SDR white. On
some laptops with two graphics cards Windows doesn't allow that, and the picture is copied five
times a second. If there is no picture to follow, the lights show the color you set and the editor
shows a note. If part of the picture flashes more than three times a second, the lights show an even
light for that part until the flashing stops. Cuts and movement aren't affected.

**Beat** and **Spectrum** follow the sound of the default output, from any app, but only while one
of them is in use and the lights are on. They listen to the output, never to a microphone, and don't
store or send anything. So far they've been tried with a test beat, not with much music.

- **Beat** pulses with the bass, in the second color on strong beats.
- **Spectrum** goes from low notes in the first color to high notes in the second. A zone with a
  single LED shows the overall loudness.
- Slow devices (memory, most graphics cards and motherboards, Alienware monitors and wireless Lian Li
  devices) show the overall loudness, smoothed.
- The lights adapt to how loud the music is, so moving the volume sliders may change little. In
  silence they keep a low glow.
- No light flashes more than three times a second, so with fast music (above about 176 beats a
  minute) the lights skip a pulse now and then.
- If a program uses the sound output in exclusive mode, or no output is connected, the editor shows
  a note and the lights show the first color.

## Key colors

**Key colors** gives single keys of a keyboard, or single LEDs of any zone, their own color. The
rest keeps its current look, whatever the effect. Key colors follow the brightness of that look and
go dark with it. Open the window with the **Keys** or **LEDs** button next to a zone's name on the
Lighting page, from its **…** button or from Lighting setup. The Razer Pro Type Ergo is the only
keyboard tried so far, so please report any key that is in the wrong place on yours.

<img src="images/key-colors-dark.png" width="600" alt="The Key colors window with a sample keyboard: WASD in red, the numbers in yellow, the F keys in purple and the arrows in blue, buttons that select a group of keys, and the color choices below">

- **Select:** click a key, or drag a box around several. **Ctrl**-click adds or removes one key, and
  dragging a box with **Ctrl** adds the keys in it. **Shift**-click selects everything up to that
  key. The buttons above select many keys at once: All, Letters, Numbers, WASD, Arrows, F keys,
  Modifiers and Number pad on a keyboard, or All, Every other, First half and Second half on other
  zones. Both also have **Colored**, which selects everything with its own color. With **Ctrl**,
  these buttons add to the selection.
- **Press a key** selects the keys you press. It ends when you click, or a few seconds after the
  last key. To end it right away, press **Esc** twice or **Shift+Esc**.
- **Color:** the base colors, black (the key stays dark), your saved colors or a palette, and the
  hue and saturation bars. The arrow at the end of the second row chooses what that row shows.
- **Clear** removes the color of the selected keys, so they follow the zone's look again. **Clear
  all** does it for every key, whatever is selected. **Undo** and **Redo** step through your
  changes.
- **Clear all key colors…** (**Clear all LED colors…**) in a zone's **…** menu on the Lighting page
  clears all zones of the device without opening the window. It asks first.
- The device shows the colors while you choose, if it's turned on. **Save** keeps them, and
  **Cancel** discards them.

You see a picture of the keys if OpenRGB, Razer or the keyboard itself reports where they are. The
keys are labeled according to your Windows keyboard layout. For a Razer keyboard the picture is
always full size, so on a smaller model some places have no key. The Razer Pro Type Ergo has 19
lights under all its keys, so keys that share a light are selected and change together. A keyboard
that doesn't report its layout shows numbered LEDs, without **Press a key**. One controlled through
Windows Dynamic Lighting may report it only once it's turned on.

Key colors aren't available for zones run through Razer's Chroma SDK (Synapse), for devices with
built-in modes only, or for a screen's backlight. At most 256 zones can have them, with up to 4,096
LEDs each.

## Smart lights

Lightswitch can control WLED, Philips Hue, Nanoleaf and Govee lights on your home network along with
the PC's lighting. So far this has been tried with simulated lights only, so please report how yours
work.

1. Press **Find smart lights…** at the bottom of the Lighting page, then **Find smart lights** in
   the window. The search takes about ten seconds and stays inside your network. Windows may ask
   whether to allow Lightswitch to use the network. You only need to allow it for Govee lights, on
   private networks.
2. Select the lights that were found.
   - **WLED:** press **Add**. In WLED, **Receive UDP realtime** (Config > Sync Interfaces) has to be
     on, which is its default.
   - **Govee:** turn on **LAN Control** for the light in the Govee Home app first, then press
     **Add**. Not every Govee model has it.
   - **Philips Hue:** press **Pair**, then the round button on the bridge, within a minute. Then
     select the lamps you want (**Ctrl+A** selects all) and press **Add**.
   - **Nanoleaf:** press **Pair**, then hold the controller's power button for 5 to 7 seconds, until
     its light flashes.
3. Press **Turn on** there, or turn the light on under **Smart lights** on the Lighting page.
   Lightswitch doesn't change the light until you do. The group's switch turns all of them on or
   off.

A light has the same name as in its own app. If you rename it there, Lightswitch picks up the new
name the next time it connects to the light.

**Not found?** Type or paste its IP address and press **Check**. You can find the address in the
light's own app or your router's list of devices. Only home network addresses are accepted. If the
router gives the light another address later, Lightswitch finds it again.

**When you are away from the PC.** Smart lights light the room, so they stay as they are while the
PC is locked or its displays are off. (With the Screen effect, the last colors stay.) When you turn
Lighting off, the PC sleeps or shuts down, or Lightswitch quits, each light goes back to what it
showed before. After sleep the lights come on again once you unlock the PC. If you'd rather have a
light go off with the PC's own lights, check **Off with the PC (when it is locked, asleep or shut
down)**.

**Forget** asks first, then returns the light to what it showed before and removes it from this PC.
Its key is removed too, unless another lamp needs it. A Hue Bridge keeps Lightswitch in its list of
apps, and you can remove it there in the Hue app.

What to expect:

- You can add up to 64 lights. Hue and Govee lamps accept only a few changes a second, so fast
  effects look calmer on them.
- A Govee light shows one color for the whole light. If it was running a scene, Lightswitch can't
  restart that scene afterwards. It does restore whether the light was on, its brightness and its
  color.
- The brightness limit set in WLED may still apply on top.
- Another program that sends colors to the same light, such as a Hue Sync session, competes with
  Lightswitch.
- **Light up when microphone is muted** doesn't include smart lights, even with **All lighting**.

For what is sent over the network, see [What Lightswitch connects
to](#what-lightswitch-connects-to).

## The Audio tab

The Audio tab has the most-used controls from Windows' own sound settings and volume mixer. It reads
them from Windows, and changes you make are saved in Windows. Lightswitch itself stores only which
devices you chose and their volume (see **Remembering devices** below).

- **Output.** The heading has an **Enhancements** and a **Spatial** button. Under it are the volume,
  mute button and name of the default output device, followed by every output device. Devices are
  named by their hardware ("Arctis Nova Pro Wireless") where Windows' own name only gives the kind
  of device. Speakers and headphones on one sound chip keep their own names. A level bar along the
  bottom of a device shows when sound is playing through it.
  - Click a device to make it the default, the one sound plays through.
  - The icon of the default device, the communications device or any muted device mutes or unmutes
    it. On any other device, the icon makes it the default.
  - The **star** is filled green on the default device. Click it on another device to make that one
    the default, for calls too if one device has both roles.
  - The **phone** is filled green on the default communications device (for calls). Click it on
    another device to use that one for calls.
  - Clicking a filled star or phone gives the role to another device, which the tooltip names.
- **Order.** Drag a device up or down, or press **Alt+Up** or **Alt+Down** on it, to put the list in
  your order. Devices also take over in this order when the one in use disconnects or a better one
  comes back (see **Remembering devices** below). Moving a device doesn't switch the sound. A device
  with both an output and a microphone, such as a headset, moves in both lists. The order for calls
  follows, unless you gave calls their own.
- **Enhancements** switches the device's audio enhancements on (tinted, with a check mark) or off.
  **Spatial** shows the spatial sound format in use. Click it for a menu of the formats Windows
  offers. A button is grayed out if the device has no such setting.
- **The … menu** of a device sets or unsets either default, mutes it, switches enhancements and
  spatial sound, disables it, and opens its properties in Windows. **Default device order** and
  **Device order for calls** show the order in which devices get the role back (see below), with
  this device checked, and have **Move up**, **Move down** and **Forget this device**.
- **Devices that can't be used now** (disabled, or with nothing plugged into their jack) are folded
  into one line under the others. Open it to find **Enable** on a disabled device.
- **Input.** The same for microphones. A microphone's level shows while an app records from it, and
  for 30 seconds after you change its volume here. Lightswitch listens to it only during those
  times, and records nothing. Windows shows its microphone-in-use icon meanwhile. Lightswitch never
  listens to Bluetooth microphones, because that would switch the headset to call quality.
- **Volume mixer.** Each app playing sound, with its volume and mute. An app's **…** button, or a
  right-click on the app, has **Play through** and **Record from**, which send that app to a device
  other than the default, or back. Windows keeps the choice for the program, as its own "App volume
  and device preferences" page does (the same undocumented interface).
- **Folding.** Under the Output and Input devices, **Show only the device in use** folds the list to
  that device. Click the line under it (**2 more devices**) to see the others again. Click **Volume
  mixer** to fold the mixer to its heading, which then shows how many apps are in it. Lightswitch
  remembers what is folded.
- **Sound settings** at the bottom opens Windows' Sound settings.

**Nova Lite.** The SteelSeries Arctis Nova Pro Wireless base station tells Windows that its volume
can't change, so Windows always shows 100% for it and changing that does nothing. Nova Lite is a
controller program for that headset. While it runs and reports that it sets the volume of the
default output, the Output slider and the audio icon show the headset's real volume. The slider and
the mouse wheel over the icon then set it through Nova Lite. Mute still goes through Windows.
Without Nova Lite, Windows' volume is used as before. If Nova Lite also reports the headset, the
Output card shows its battery and the spare's, with **Noise control** (Off, Transparency, ANC) and
**Sidetone** (Off, Low, Medium, High), and the audio icon's tooltip shows the battery level.

**Remembering devices.** When the device you chose as the default (or for calls) is unplugged,
disabled or leaves Bluetooth range, Windows gives its role to another device, and often doesn't give
it back when the device returns. Lightswitch remembers the devices you choose, here or in Windows'
Sound settings. When a higher-priority device returns or Windows switches on its own, it gives the
role back to the first usable device in your order. Switching to a device already in the list keeps
your order until you drag a device or use **Move up**, **Move down** or **Forget this device**.

A newly connected Bluetooth device not yet in the list gets the role right away when Windows
switches to it. Automatic switching skips a Nova Lite headset that reports itself powered off,
though you can still pick it yourself. If a device comes back at a different volume than it had when
it left (some reset to full when they connect), its volume is restored too. When Lightswitch starts,
the device you picked last stays the default, or gets the role back. The order decides only if that
device isn't there. **Remember audio devices** in the settings menu, under **Audio options**,
switches all of this off.

To set a default device, disable or enable one, or switch enhancements and spatial sound,
Lightswitch uses the same interface as Windows' own Sound control panel. It is undocumented,
unchanged since Windows 7, and needs no administrator rights. Windows refuses a spatial format whose
app is not installed or licensed (Dolby Atmos, DTS), and the page then shows a message.

**Its own icon.** The button at the right end of the Audio tab, or **Audio in its own notification
icon** in the settings menu, under **Audio options**, moves the page to its own tray icon. Windows
puts a new icon under the ^ arrow next to the clock. Drag it onto the taskbar to keep it visible.
The icon's tooltip names the default output and its volume, and a bar at its right edge shows the
volume, empty while muted. With the pointer on the icon, the mouse wheel sets the volume in steps of
2% and a middle-click mutes or unmutes. Its right-click menu has **Back into Lightswitch**, **Sound
settings…**, **Volume mixer…** and **Quit Lightswitch**.

**Lighting in its own icon.** The Lighting tab has the same pop-out button, and the settings menu
has **Lighting in its own notification icon** under **Lighting options**. The bulb is drawn as
bright as the lighting, and fainter still while the lighting is off. Middle-click it to switch the
lighting on or off, or use the mouse wheel to set the brightness in steps of 10%, as the hotkeys do.
To move the page back, choose **Back into Lightswitch** at the bottom of the page or in the icon's
right-click menu. Display always stays with the sun icon, and so does Screen if you have one.

## The Screen tab

This tab is for the Lian Li Universal Screen. It has:

- **Off**, **Picture** or **Stats**
- **Picture…** to choose a picture or GIF
- **Background…** for the picture behind the stats page
- **Stats page…** to choose what the stats page shows and in what order, °C or °F, the clock and the
  colors
- **Rotation** and **Backlight**

On the Lighting page, the screen's LCD row has only its switch. The tab is there while the screen is
connected by USB, even when it's switched Off. It also stays through a short disconnection while
Lightswitch is bringing the screen back (Reconnect, or the sensor helper's port reset). A line under
the screen's name shows its current status.

<img src="images/screen-tab-dark.png" width="300" alt="The Screen tab: Off, Picture or Stats, the picture, background and stats page buttons, rotation, backlight and Reconnect">

## The stats page

Five tiles, in the order you choose (**Stats page…** on the Screen tab): clock and date, CPU,
graphics card, memory and network.

- **Clock and date.** The time, in a 12-hour or 24-hour clock, and the date.
- **CPU, graphics card, memory.** Each tile has two rings, one for load and one for temperature. The
  temperature stays in the tile's color at normal temperatures, turns amber when warm and red when
  hot. The memory ring shows the hottest module.
  - **Under the temperature:** the fan speed as a percentage with a fan mark, or in RPM, or the word
    "Temp" when only the temperature is known. The CPU tile shows the fans and the pump (a drop
    mark), the graphics card tile the fastest fan its driver lists, and the memory tile the case
    fans (a fan in a square frame).
  - **Below the rings:** the CPU's average and fastest core clock, the graphics card's core clock
    (MHz) and memory clock (GHz), or the memory's speed (MT/s).
  - **Then a bar:** one small bar per CPU thread ("3 of 16 busy"), the video memory in use, or the
    memory in use, with the part used only as a cache drawn paler.
  - **At the bottom:** a graph of the last minute's load.
- **Network.** Two rings for download and upload, each with its arrow, on a logarithmic scale in
  bits a second (Kb, Mb or Gb a second, two digits at most). A ring is full at the fastest speed
  this PC has reached in that direction, rounded up to a common internet plan speed, so it adjusts
  to your connection. Under each ring is the same rate in MB/s. Below that are the last minute's
  peaks, a bar of today's download against upload with both totals, and a graph of the last minute.
  The totals count from midnight and leave out traffic from before Lightswitch started.

The graphics card's numbers come from its driver, and the clocks from Windows. The memory
temperatures come from the sensor helper (see [Administrator rights in
detail](#administrator-rights-in-detail)), and so do the CPU temperature, the CPU fan and pump and
the case fans on motherboards with an ITE or a Nuvoton sensor chip. On others the CPU temperature
comes from MSI Afterburner, and the CPU fan and pump from LibreHardwareMonitor or Open Hardware
Monitor, while one of them is running.

## If the screen freezes or is not found

If the screen's picture freezes, or the screen is not found, press **Reconnect** on the Screen tab
(or **Reconnect the screen** in Lighting setup). It restarts the screen's USB connection, like
unplugging its cable and plugging it in again. Windows asks for administrator rights for that. If
the whole screen is gone from USB, Reconnect is grayed out and the line under the screen's name
tells you what to do instead (see below).

If the screen drops off USB, the sensor helper can reset its USB port automatically, as if you had
replugged the cable. This works while **Memory temperatures and CPU fan** is on (installed copy
only, see [Administrator rights in detail](#administrator-rights-in-detail)). It tries 15 seconds
after the drop (a minute when only the LCD dropped off the screen's own hub), then after 1, 5 and 15
minutes and every hour, at most 27 times in a day. The log and the Screen tab show what it did. It
does nothing while the screen is disabled in Device Manager, or while anything else, such as a
firmware updater, is on its port. With two screens it takes care of both, once both have been
connected at the same time. If you don't have the screen any more, choose it under **Not available
on this PC**, and the helper stops resetting the port.

If that doesn't bring the screen back, or the setting is off, switch the PC's power supply off for a
minute, or unplug the screen's USB cable and plug it in again. Restarting Windows doesn't help,
since the USB ports keep their power.

## The menus

The gear in the flyout's bottom bar opens the settings menu:

- **Lighting setup…**, **Scenes by time and event…**, **Stats page…**, **HDR for programs…**,
  **Hotkeys…**
- **Start when signing in**, **Tell me about new versions**, **Monitor backlight while HDR is on**
- **Lighting options**: Turn off lighting when locked or asleep, Turn off lighting when the monitors
  are off, Lighting in its own notification icon, Memory temperatures and CPU fan
- **Audio options**: Remember audio devices, Light up when microphone is muted, Audio in its own
  notification icon
- **Export and import**: Export settings…, Import settings…
- **Experimental**: Turn off monitors while using a virtual display, Fan control (Beta)…, and Case
  and CPU fans once that is on
- **Help and troubleshooting**: Quick guide…, Full guide (opens in browser), Check for updates… (it
  reads **New version** and its number once a newer one was found), Run the self-test, Open
  diagnostics log, About Lightswitch…
- **Not available on this PC**
- **Quit Lightswitch**

[Settings](#settings) explains each one.

**Not available on this PC** holds the items for things this PC has never had (an HDR display,
lighting, a Lian Li Universal Screen, the sensor helper of an installed copy), and Night light if
Windows' setting can't be read. Click one to read what it needs. It moves to its normal place once
Lightswitch sees such a device. Something that was there before and isn't now, such as a monitor
that is turned off, stays in its place, grayed out, with the reason. If you don't have it any more,
choose it under **Not available on this PC**. Lightswitch asks first, then hides its controls until
one is connected again.

Right-click the tray icon to open the icon's menu: **Use HDR**, **Lighting…** (the flyout at its
Lighting page), **Scenes**, **Audio…** (its Audio page, unless audio has its own icon), then the
same items as the gear's menu under **Settings** and **Help and troubleshooting**, and **Quit
Lightswitch**. **Not available on this PC** is at the end of **Settings** there.

## Keyboard and screen readers

- If you open the flyout with the keyboard (**Win+B**, the arrows, then **Enter**), or while a
  screen reader is running, it starts on its first control. If you open it with the mouse, the first
  key you press shows where you are.
- **Tab** and **Shift+Tab** move through the flyout's controls from top to bottom: the page, the
  tabs, then the bottom bar. So do the up and down arrows, except on a display's slider, where they
  change it. **Space** or **Enter** presses the control with the frame.
- On a slider, the left and right arrows change it by 1 and **Page up** and **Page down** by 10.
  **Home** and **End** go to its ends.
- On a tab, the left and right arrows choose another. **Ctrl+Tab** and **Ctrl+Shift+Tab** do that
  anywhere.
- **Page up**, **Page down**, **Home** and **End** scroll a page that is taller than the screen,
  unless a slider has the focus. With the mouse, drag the scroll bar at its right edge or use the
  wheel.
- On the Audio page, **Alt+Up** and **Alt+Down** move the device you are on in its list.
- The **menu key** or **Shift+F10** opens the menu of a zone's **…** button, a saved color or an
  audio device. **Delete** empties a saved color.
- **Esc** closes the flyout.
- Screen readers such as Narrator and NVDA can read and use the flyout's controls. Nothing extra is
  loaded until a screen reader needs it.
- In **Key colors**, **Tab** goes from one group of controls to the next and the arrow keys move
  over the keys. **Space** selects, **Shift** with an arrow key selects several, and **Ctrl+A**
  selects all. **Delete** clears, **Ctrl+Z** and **Ctrl+Y** undo and redo, and **Esc** or **Cancel**
  closes the window, asking first if something isn't saved. Screen readers read each key with its
  color and whether it is selected.
- When the next step in the Smart lights window changes, screen readers read it out ("Press the
  round button on the Hue Bridge within one minute.").

## Settings

**Lighting setup…** is described under [The Lighting page](#the-lighting-page), **Stats page…**
under [The stats page](#the-stats-page). To find an item in the menu, see [The menus](#the-menus).

- **HDR for programs…** is a list of programs, by file name. Add one from its open window (**Add a
  running program…**) or by its file (**Add a file…**). HDR turns on while one of them is running in
  your Windows session. When the last of them has closed, HDR goes back off, unless you switched HDR
  yourself in between or it was on already. With an empty list, Lightswitch doesn't check for
  programs at all. If Lightswitch or the PC restarts in the meantime, HDR is turned off once
  Lightswitch is running again and the program isn't.
- **Scenes by time and event…** sets times of day at which a scene comes on, for example 07:00 Day
  and 22:30 Night. Each entry can also set a default sound device and microphone (**Sound** and
  **Mic**). You can choose either or both, with or without a scene. You can also pick ready-made
  scenes, which are marked (ready-made). Each entry runs once when its time is reached, even if the
  PC was asleep or off at that moment. Changes you make by hand afterwards stay until the next time.
  A device that isn't connected at that time is skipped. If the scene has a sound device of its own,
  the entry's **Sound** is the one used. **When** can also be an event: a program
  starting or closing (pick a running one or type its file name, such as game.exe), the PC locking
  or unlocking, or an audio device connecting. Lightswitch checks for programs every two seconds,
  and only while a rule needs it.
- **Hotkeys…** sets keyboard shortcuts for lighting on or off, HDR on or off, next scene, previous
  scene, lighting brighter, lighting dimmer (in steps of 10) and microphone mute. None are set by
  default. A PC without HDR or lighting shows only the shortcuts it can use. A shortcut needs Ctrl
  or Alt, but F13 to F24 also work alone. You can't use a shortcut that another program already
  uses. Hotkeys work in every program while Lightswitch is running.
  - **Next and previous scene** continue from the scene that came on last and show its name by the
    icon. If you have no saved scenes, they go through the ready-made ones.
  - **Single scenes:** up to eight scenes, your own or ready-made, can have a shortcut each. On the
    right, choose the scene, then press the keys in the box next to it. If you rename a scene, it
    keeps its shortcut. If you delete it, the shortcut is free again.
  - **Microphone mute** mutes every microphone, including any that connect while they're muted.
    Press it again to unmute the ones it muted. The default one is always unmuted too, and if it had
    muted none, all of them are. While muted, the audio icon has a red dot and the lights picked
    under **Light up when microphone is muted** (in the settings menu under **Audio options**; the
    keyboard by default) turn red.
- **Start when signing in** is off by default (the guide shown on first start offers it too). It
  starts Lightswitch when you sign in to Windows, for your account only.
- **Tell me about new versions** is off by default. It checks GitHub once a week for the latest
  version and shows one notice when there is a newer one (see [Install and
  update](#install-and-update)).
- **Turn off lighting when locked or asleep** and **Turn off lighting when the monitors are off**
  are on by default. [The features in detail](#the-features-in-detail) describes both. Up to 0.11.1
  they were one option, and an update sets both the way that one was set. If a monitor has never
  answered DDC/CI, Lightswitch can't tell whether it's on or off. While such a monitor is connected,
  the lights stay on when the displays go off. For how Lightswitch decides that a display is off,
  and what happens at sign-out and shutdown, see [DEVICES.md](DEVICES.md). While another person is
  signed in and using the PC, your Lightswitch releases its lights until you return, whatever these
  settings are.
- **Audio in its own notification icon** and **Lighting in its own notification icon** are off by
  default. When one is on, that page moves from the flyout to its own tray icon (see [The Audio
  tab](#the-audio-tab)).
- **Monitor backlight while HDR is on** is off by default. Most monitors ignore their backlight
  setting in HDR mode, so only the SDR content slider is shown while HDR is on. If yours does
  respond to it, check this option to show its Monitor backlight slider in HDR too, under SDR
  content. If Lightswitch sees that a monitor ignores the setting, it removes that slider again.
- **Memory temperatures and CPU fan** is off by default and comes only with the installer. It adds
  the memory temperatures, and the CPU temperature and fan speeds from the motherboard, to the stats
  page. It also resets the Universal Screen's USB port when the screen drops off USB. See
  [Administrator rights in detail](#administrator-rights-in-detail).
- **Export settings…** writes everything Lightswitch stores for you to one text file: the switches,
  colors, scenes, hotkeys, the HDR for programs list, the scenes by time and the other options. The
  file holds your devices' serial numbers, the names of the displays and sound devices in your scenes,
  the names and addresses of your smart lights and the full paths of the pictures you chose, so look through it before you post it anywhere. It doesn't
  include:
  - the keys of Hue and Nanoleaf lights, because anyone who has them could control the lights (on
    another PC, pair them again under Smart lights), and what each smart light showed before;
  - what Lightswitch detects again automatically: how this PC's Razer devices responded when they
    were first queried, and which monitors have answered DDC/CI;
  - what the network tile measured on this PC (its fastest speeds and today's traffic);
  - sign-in start, and the Memory temperatures and CPU fan setting (it applies to the whole PC);
  - the Alienware AW2725QF key file and the log.
- **Import settings…** reads such a file, replaces the current settings with it and restarts
  Lightswitch. It first saves your current settings to
  `%LOCALAPPDATA%\Lightswitch\Settings before import.txt`, which you can import to go back. If they
  can't be saved, you get a message. The files of earlier imports stay there under their date and
  time. If an import is interrupted, it's undone at the next start.

  Import checks the whole file before anything changes. It refuses a file that was cut short (the
  last line counts what the file holds). It leaves out a Universal Screen picture on a network
  share, a network drive or a device. A message tells you before the import starts, and you can
  choose the picture again afterwards.

## OpenRGB

Lightswitch controls most hardware through [OpenRGB](https://openrgb.org), a separate open-source
project that supports thousands of devices.

OpenRGB is not included. If Lightswitch finds hardware that only OpenRGB can reach and OpenRGB is
missing, the Lighting page offers **Install OpenRGB**. After you confirm, it runs
`winget install OpenRGB.OpenRGB` (or opens openrgb.org if winget is not there). If that fails, the
page shows a message.

If OpenRGB is already running, Lightswitch connects to it. If it is installed under Program Files
but not running, Lightswitch starts it in the background, without a window, once you switch lighting
on. It stops that copy when you quit Lightswitch (at sign-out or shutdown Windows ends it). That
copy accepts connections from this PC only. If your OpenRGB is too old to support that restriction,
Lightswitch doesn't start it. Update it, or start its server yourself. Lightswitch doesn't stop an
OpenRGB you started yourself, or one that runs as a Windows service.

**Is it an OpenRGB problem or a Lightswitch problem?** Quit Lightswitch and open OpenRGB's own
window. If the device is missing there, or doesn't change color from there, report it to
[OpenRGB](https://gitlab.com/CalcProgrammer1/OpenRGB/-/work_items). If it works in OpenRGB but not
in Lightswitch, report it [here](https://github.com/OverbuiltWorks/lightswitch/issues/new/choose).

For how Lightswitch reaches each device, and the programs that get in the way, see
[DEVICES.md](DEVICES.md).

## What Lightswitch connects to

Unless you ask it to, Lightswitch connects to nothing outside your PC. These are all the connections
it can make:

| Where | When | How to keep it off |
|---|---|---|
| GitHub (github.com, api.github.com and \*.githubusercontent.com) | You choose **Check for updates**, click the notice about a new version, or press **Update now** | Don't choose it |
| The servers that report whether a signing certificate was revoked (Microsoft's, for Lightswitch's own) | You press **Update now** in a signed copy, and Windows doesn't know yet | Don't choose it |
| GitHub (api.github.com) | Once a week while **Tell me about new versions** is checked | Leave it unchecked, as it is by default |
| Your home network, to look for smart lights | You press **Find smart lights** or **Check**. Also when a light you added and turned on doesn't answer, as it may have another address now | Don't press them, and add no smart lights |
| The smart lights you added | While they are turned on in Lightswitch, and to pair, restore or forget them | Turn them off on the Lighting page, or press **Forget** |
| OpenRGB on this PC (127.0.0.1) | While Lightswitch runs. This never leaves the PC | Nothing to turn off |

The request to GitHub contains nothing about you, your PC or your version. GitHub sees your IP
address, as any website does. Lightswitch sends no usage statistics and no crash reports.

**Full guide** and **Release page** open a page in your browser. **Install OpenRGB** has Windows'
package manager (winget) download OpenRGB after you confirm.

## Administrator rights in detail

Lightswitch never runs with administrator rights. If you start it with "Run as administrator", it
restarts itself with your normal rights. With User Account Control turned off, or in Windows'
built-in Administrator account, every program gets administrator rights. There, Lightswitch restarts
itself with those rights removed (not tried on such a PC yet). Features that need them (**Memory
temperatures and CPU fan**, restarting an OpenRGB service, **Reconnect**, closing a background
service) may then not work from Lightswitch. Starting at sign-in uses a normal per-user entry.

- **Memory temperatures and CPU fan** shows the memory temperature on the Universal Screen's stats
  page, along with the CPU's temperature and the CPU fan's and pump's speed and percentage from the
  motherboard's sensor chip.
  - **What it needs:** memory temperatures need DDR5 modules, or DDR4 modules with a sensor (many
    have none), on an AMD or Intel chipset. The motherboard's chip can be an ITE or a Nuvoton one.
    Intel memory, DDR4 and Nuvoton chips were tried with simulated hardware only. It also needs
    [PawnIO](https://pawnio.eu), a separate driver, and OpenRGB, whose folder has the PawnIO modules
    it uses. If your motherboard's chip has no CPU temperature, an administrator can put PawnIO's
    module `AMDFamily17.bin` (AMD Ryzen) or `IntelMSR.bin` (Intel) from
    [PawnIO.Modules](https://github.com/namazso/PawnIO.Modules/releases) in the same folder as
    `lsw-sensors.exe`. The helper then reads the CPU's own sensor.
  - **The helper:** reading these sensors needs administrator rights, so a small separate program,
    `lsw-sensors.exe`, does it. It sets a fan's speed only if you turned on Fan control (Beta) and
    chose Quieter or Cooler. Lightswitch itself only reads what the
    helper publishes and sends it nothing.
  - **Resetting the screen's USB port:** the helper also resets the Lian Li Universal Screen's USB
    port when the screen drops off USB (see [If the screen freezes or is not
    found](#if-the-screen-freezes-or-is-not-found)). It finds that one port itself in Windows'
    device list, next to the screen's own USB hub. If Windows' entries for the screen have been
    uninstalled, it uses the port where it last saw that hub. It never resets anything that works.
    To see which port the helper would reset right now and why, run `lsw-sensors.exe look` in a
    command prompt without administrator rights. It changes nothing.
  - **Turning it on or off:** it is off by default and comes only with the installer. Checking it in
    the menu shows one UAC prompt, which installs a scheduled task that starts the helper at
    sign-in. Unchecking it removes the task (one prompt).
- **Restarting OpenRGB** when it runs as a Windows service asks for administrator rights each time.
- **Reconnect** for the Universal Screen asks for administrator rights each time. The prompt is for
  Windows' own `pnputil.exe`, which restarts the screen's USB hub.
- **Close them** asks for administrator rights each time you confirm it, if it has to close a
  program's Windows services or a window that runs with administrator rights. The prompt is for
  Windows' own `cmd.exe` with `sc.exe`, `timeout.exe` and `taskkill.exe`. The command line contains
  only names built into Lightswitch and the ids of the processes found. It ends each process by its
  id, and stops services without disabling them. On an account that is not an administrator, Windows
  asks for an administrator's password.
- **Install OpenRGB** starts winget, which asks for administrator rights itself.
- Installing, updating an installed copy and uninstalling need administrator rights (one UAC prompt
  each). The uninstaller leaves your settings and log in place and tells you where they are.

For details, including everything Lightswitch writes and where, see
[HOW-IT-USES-RIGHTS.md](HOW-IT-USES-RIGHTS.md). To report a security problem, see
[SECURITY.md](../SECURITY.md).

## Sending a self-test report

Please send a self-test report. The self-test only reads. It sends nothing to any device and changes
no settings.

1. Run the self-test: click the gear in the flyout, then **Run the self-test**. You can also
   right-click the tray icon and choose **Help and troubleshooting** > **Run the self-test**, or use
   the button in Lighting setup. It runs a second copy of Lightswitch that only reads. After about
   half a minute the report, `selftest.txt`, opens. It is in `%LOCALAPPDATA%\Lightswitch`, next to
   the log, with a few `selftest-*.png` preview pictures. These are drawn off screen and show only
   Lightswitch's flyout. If that folder can't be written to, the files go to `%TEMP%\Lightswitch`
   instead, and the report opens from there.

   You can also run it from a Command Prompt that is not "Run as administrator" (the self-test does
   not run with administrator rights). For the installed copy:

   ```
   "C:\Program Files\Lightswitch\Lightswitch.exe" --selftest "%USERPROFILE%\Desktop"
   ```

   For the portable copy, run `Lightswitch.exe --selftest "%USERPROFILE%\Desktop"` in its folder.
   The report and the pictures then appear on your desktop.
2. Open `selftest.txt` and read it before you share it. Every line goes through a filter that
   removes user names, the PC name, paths under your user folder, account SIDs, serial numbers, MAC
   addresses, home network addresses, the names and ids of smart lights, USB instance ids and device
   paths (only vendor and product ids are kept), but check it yourself too.
3. [Open a device report](https://github.com/OverbuiltWorks/lightswitch/issues/new/choose) and
   attach `selftest.txt` (the pictures are not needed). Describe what you expected and what
   happened.

[DEVICES.md](DEVICES.md#reading-a-self-test-report) explains what the report contains.

## Removing it

- **Installed copy:** Settings > Apps > Installed apps > Lightswitch > Uninstall (one UAC prompt).
  This removes the program, its shortcuts, the sensor helper's scheduled task and its record of the
  screen's USB port, and the sign-in entries of the accounts that are signed in at that moment. It
  leaves your settings and log. To remove them too, delete the registry key
  `HKEY_CURRENT_USER\Software\Lightswitch` and the folder `%LOCALAPPDATA%\Lightswitch`, for each
  account that used it. Two more folders exist only if they were used: `%APPDATA%\Lightswitch`, if
  you put the Alienware AW2725QF key file or a translation there, and `%TEMP%\Lightswitch`, if the
  self-test ever wrote its report there.
- **Portable copy:** if you checked **Start when signing in**, uncheck it in the settings menu
  (otherwise the sign-in entry stays). Then quit Lightswitch from its menu and delete the folder.
  Your settings, log and the other folders stay as above.
