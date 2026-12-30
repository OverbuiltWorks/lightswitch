# Changelog

## 0.14.0 (beta) - 2026-12-30

### New

- **Scenes for lighting, display and sound:** when you save or update a scene, you choose what it
  changes. **Change lighting** is what scenes did so far. **Change display** saves each display's
  brightness and whether HDR is on. **Change audio** saves the playback device, its volume and mute.
  Your existing scenes still change only the lighting. If a display or sound device isn't connected,
  the rest of the scene applies and Lightswitch tells you. Scenes now also work on a PC without RGB
  lighting.
- **Fan control (Beta):** under **Experimental** in the settings menu, off by default. It sets the CPU
  and case fans by temperature on some motherboards with an ITE sensor chip, in the installed copy
  only. It has only been tested on simulated hardware so far. Turning it on explains the risks, asks
  for administrator rights and changes no fan until you choose **Quieter** or **Cooler**. If the CPU
  temperature can't be read, the motherboard gets its fans back within seconds.
- **`lsw`:** `lsw scenes` shows what each scene changes, `lsw display` and `lsw audio` read and set
  displays and sound, and `lsw status all` prints everything. New exit codes are 9, 10 and 11. The
  existing commands and codes are the same.

### Changed

- **Case and CPU fans** is now under **Experimental**, below **Fan control (Beta)**.
- **Scenes by time and event:** an entry's **Sound** and **Mic** are set after its scene, so they count
  if the scene has a sound device too.

## 0.13.2 (beta) - 2026-12-29

### Fixed

- **OpenRGB devices that save their mode by themselves:** while the lights are out, Lightswitch no
  longer sends such a device the same mode every 30 seconds, or the same colors every 10 seconds.
  Each one could be written to the device's memory.
- **Lights staying dark:** a scene that leaves an OpenRGB device out no longer brings back its own
  lit effect while nobody is looking, a Lian Li wireless light that missed the black frame is tried
  again once a minute, a mouse on its own HyperSpeed receiver is sent its colors again as it wakes,
  and lighting turned on by a schedule after another person used the PC no longer flashes first.
- **Alienware monitors:** the lights come back at once even if the monitor refused a color while
  it was dark.
- **Razer Mouse Dock Pro:** its brightness is no longer set again with every flash of an effect.
- **Motherboard sensors:** with a Nuvoton chip, reading the sensors no longer shuts out another
  fan program. Fan control (still locked) gives the fans back to the motherboard if the chip's
  readings stop.
- **Lighting setup:** changes in the Split window aren't lost without a question when you close
  Lighting setup or split another zone.
- **Installer and updates:** a first install that fails leaves no program files behind, and a
  portable update that runs out of disk space clears up after itself.
- **Settings:** after an interrupted import, pictures on a network drive are restored too.
- **Key colors:** a screen reader started later still hears what "Press a key" says.

## 0.13.1 (beta) - 2026-12-29

### Fixed

- **Lights out when the monitors are off:** a moment of mouse or keyboard input while the monitors
  were off (a hand on the desk, a mouse acting up) could turn the lights back on until the monitors
  were next switched on. Now the monitors count as on only while the PC is really being used, and
  the lights go out again a minute after it stops. Input from Moonlight or Remote Desktop no longer
  counts, because it says nothing about the monitors on the desk.
- **Lights out across monitor wakes and schedules:** lights stay off when Windows dims the display
  state while already dark, briefly wakes the displays with monitors still in standby, or
  temporarily returns an incomplete display list. Monitors that drop their Windows brightness handle
  when switched off now count as off instead of permanently on, and turning lighting on from off via
  a schedule, hotkey or `lsw` while nobody is looking no longer flashes the lights first.
- **Lights staying dark across lighting backends:** Lian Li wireless lights retry blackout frames
  even after an earlier upload exhausted its retries; the Razer Mouse Dock Pro (and other Razer
  devices reading zero brightness) no longer get turned up to full brightness while dark; and
  OpenRGB and Alienware monitor lights re-assert black periodically if a controller resets while
  nobody is looking.
- **Motherboard sensors after sleep:** ITE sensor chips (including IT8688E) now report when their
  ports stop answering after sleep, so the sensor helper re-detects them automatically.
- **Updates:** closing the update window while an installer is starting no longer writes back to a
  closed window, portable updates wait for the full file swap to finish, and recovery after an
  interrupted portable update cleans up newly added files too.

### Changed

- **Razer devices:** once they show black (lights out, or switched off), they are sent it again every
  5 seconds instead of every second, and wireless mice (both through a dock and on a standalone
  HyperSpeed receiver) every 30 seconds while lit and every 5 minutes while black.
- **Lian Li Universal Screen:** before the sensor helper resets the screen's USB port, it asks the
  hub what is on that port right now. It never resets a port with another working device on it, or
  a port that drew too much current or has too little power.

## 0.13.0 (beta) - 2026-12-26

### New

- **Keyboard:** when you open the flyout from the keyboard, the focus is on its first control. The
  arrow keys choose a tab, and **Page Up**, **Page Down**, **Home** and **End** scroll a long page.
  You can also drag its scroll bar.
- **Audio:** press **Alt+Up** or **Alt+Down** to move a sound device in its list. Each app in the
  volume mixer has a **…** button where you choose the devices it plays through and records from.
- **Smart lights** can be turned on and off in their own window.

### Changed

- The wording is simpler and in US English throughout. **Look for a new version** is now **Check for
  updates**.
- Moving a sound device up or down in its menu only changes the order, as dragging does. It doesn't
  switch the sound to another device.
- **The Audio page no longer uses your microphones when you open it.** You see a microphone's level
  for 30 seconds after you change its volume, and whenever an app records from it.
- **Scenes by time and event** asks before it replaces an entry, and **Cancel** in **Key colors**
  asks before you lose changes.
- **Update now** shows when it's connecting and when it's checking the download. **Try again**
  continues with the version it already found.
- **Redetect** shows **Looking…** until the displays have responded.
- **Tab** moves through the flyout from top to bottom: the page, the tabs, then the bottom bar.

### Fixed

- Screen readers said nothing when the flyout opened, and announced far too much while something in
  it was moving.
- On Windows 11, **Open Lightswitch** in the quick guide opened the flyout in the middle of the
  screen.
- With several displays side by side, a sound device you dragged went back to its old place if the
  pointer was far to the left.
- In contrast themes, the tray icons could be invisible, and you couldn't tell which tab or buttons
  were selected.
- On the Lighting page, a group's name ran into its **follow** button.
- The window no longer freezes while OpenRGB is starting.
- **Monitors off** (the experimental switch): on a laptop with Modern Standby, the monitors come
  back before it sleeps. If the virtual display disconnects first, they return to their old places
  with the same sizes and scale, including a second monitor that is slow to wake up. If you press
  **Win+P** after turning them off, Lightswitch no longer undoes it. The window that asks whether to
  keep them off now shows a countdown.
- Sound devices, spatial sound and the devices you chose for apps recover on their own when Windows
  Audio restarts or starts late at sign-in.
- If Windows refuses a volume or mute change, it no longer looks for a moment as if it had worked.
- A slow monitor no longer holds up the SDR content slider of another display, and sliders no longer
  disappear while you drag them.
- When you switch HDR in a game, Lightswitch no longer moves the mouse pointer. In Windows 11 24H2,
  switching HDR leaves Auto Color Management on.
- The **Night light** switch works on Windows 10 versions 1803 and 1809, and it no longer gets out
  of step with Windows.
- **Settings windows fit small and highly scaled screens**, such as 1366 x 768 at 200 %. Buttons
  wrap, and you can scroll to anything that still doesn't fit.
- **Key colors:** **Press a key** could keep capturing the keyboard. **Esc** twice, **Shift+Esc** or
  **Alt+F4** now ends it. In a small window, clicking a color could select a key behind it.
- **Lighting setup:** pressing **Enter** in the LED count closed the window without setting it. In
  the dark theme, nothing showed that you can collapse a group.
- **Smart lights:** an address pasted with a space or "http://" was cut short, so Lightswitch
  contacted a different device.
- **Hotkeys:** media keys are shown by name, and you get a note if a shortcut also types a character
  with AltGr.
- **Updates:** the administrator prompt no longer opens behind other windows, and the X is gray
  while the window can't be closed.
- Keyboard focus is no longer lost when a button turns gray. Lists and **Clear** buttons have names
  for screen readers.
- Turning the mouse wheel over a Lightswitch icon no longer scrolls other things too.
- The stats page shows the correct CPU load on PCs with more than 64 threads, and the correct clock
  and weekday in more languages.

## 0.12.1 (beta) - 2026-12-25

Lightswitch has moved. It's now by **Overbuilt Works**, at
[github.com/OverbuiltWorks/lightswitch](https://github.com/OverbuiltWorks/lightswitch) and
[overbuiltworks.com](https://overbuiltworks.com). It's the same program, and your settings stay as
they are. The old addresses take you to the new ones.

### New

- **Signed files.** The programs, the USB library, the installer and the uninstaller are code
  signed. Windows shows the person behind Overbuilt Works as the publisher. SmartScreen may still
  warn you for a while. From this version on, **Update now** installs only files with the same
  signer.
- **About Lightswitch**, under **Help and troubleshooting**, shows the version, the license and who
  makes it.

### Changed

- When you export or import settings, the questions appear in Lightswitch's own windows, which
  follow Windows' dark theme. The button that replaces your settings now says so.

### Fixed

- If you've said under **Not available on this PC** that you no longer have your Lian Li Universal
  Screen, the sensor helper stops resetting its USB port.
- **Monitors that stayed off** (the experimental switch): if Windows refused to turn them on (on the
  lock screen, while somebody else signed in or as the PC fell asleep), Lightswitch forgot that they
  were off. It now keeps trying, and tries immediately when you unlock the PC, wake it or come
  back to your session. It also turns them on before the PC sleeps, and at its next start if it was
  forced to close.
- If you renamed a scene and changed only the case of an accented or non-Latin letter, the scene was
  deleted. Saving a scene under such a name replaced the other one without asking.
- If a settings import is interrupted, by a power cut for example, Lightswitch undoes it at the next
  start. A second import no longer replaces the backup from the first.
- The Audio page could crash if the settings file listed a sound device twice.
- Smart lights no longer go missing when your home network has many devices of another kind.

### Safer

- When the portable copy updates, it locks the new files from the moment they're checked until the
  new version runs, in a folder only you can open.
- Libraries that the USB library needs are loaded only from Windows' own folder, never from the
  folder Lightswitch is in.
- The sensor helper's scheduled task is always created from scratch, replacing anything that already
  had its name.

## 0.12.0 (beta) - 2026-12-24

Your settings stay as they are. Lightswitch still doesn't connect to anything outside your PC by
itself. Two new features can, once you use them: smart lights (your home network) and updates
(GitHub).

### New

- **Smart lights.** Control WLED, Philips Hue, Nanoleaf and Govee lights on your home network, with
  the same colors and effects as your other lights. Press **Find smart lights…** at the bottom of
  the Lighting page. You don't need an account or a cloud service, and Lightswitch sends nothing
  over the network until you press that button. So far this has only been tested with simulated
  lights, so please report how yours work.
- **Beat and Spectrum**, two effects that follow whatever is playing on the PC. **Beat** pulses with
  the bass, and **Spectrum** shows low to high notes along each zone. They listen to the sound
  output, never to a microphone, and no light flashes more than three times a second. So far they've
  been tested with a test beat, but not with much music.
- **Key colors.** Give single keys of a keyboard, or single LEDs of a strip or fan, a color that
  stays on top of any effect. Use the **Keys** or **LEDs** button next to its name on the Lighting
  page. You can drag a box around several, or clear them all together. Scenes remember these colors.
  The Razer Pro Type Ergo has fewer lights than keys, so it shows which keys share one. Some Razer
  mats, mice and docks show their lights where they really are.
- **Drag sound devices into your order.** On the Audio page, drag a device up or down. When the
  device in use disconnects, the first usable one takes over. A headset's output and microphone move
  together.
- **Ready-made scenes.** The Scenes menu has nine of them, from Warm white to Rainbow. They change
  only colors and never switch a device on or off. **Undo** brings back the lighting from before a
  scene, ready-made or your own.
- **A hotkey for a scene.** You can give up to eight scenes, your own or ready-made, a keyboard
  shortcut each. Set them in the settings menu under **Hotkeys…**.
- **Update from inside Lightswitch.** **Look for a new version**, under **Help and
  troubleshooting**, shows what's new. **Update now** downloads the new version from GitHub, checks
  it and installs it. If that fails, you keep the version you have.
- **Tell me about new versions**, in the settings menu and off by default, checks GitHub once a week
  and shows one notice when there is a newer version. It doesn't download anything.
- **Screen readers.** Narrator, NVDA and others can read and use every control of the flyout.
  Before, they found an empty window.
- **Two people signed in to one PC.** Only the Lightswitch of the person using the PC controls the
  lights, sound devices, HDR and scenes. Before, both copies wrote to the same devices. So far this
  has only been checked in tests.
- **`lsw` for the lights:** `lsw scene "Warm white"`, `lsw lights on`, `lsw brightness 40` and more,
  for scripts and Stream Deck buttons.
- **More temperatures and fan speeds.** The sensor helper now reads motherboards with a Nuvoton chip
  (many from ASUS, ASRock and MSI), memory on Intel PCs, and DDR4 modules that have a sensor. This
  has only been tested with simulated chips.
- **More Lian Li devices.** Several wireless receivers and a second Universal Screen work together
  (tested only with simulated ones). Wireless fans and coolers (their colors only) and the Vision
  9.2 screen (its stats page) are listed as **Untested** and stay off until you switch them on.
- **Lightswitch runs with User Account Control turned off** and in Windows' built-in Administrator
  account. There, it restarts itself without administrator rights. It hasn't been tested on such a
  PC yet.

- **Experimental: turn the monitors off while you use the PC remotely.** This is off by default, in
  the settings menu under **Experimental**. While a remote desktop or streaming program shows the PC
  on a virtual display, a **Monitors** switch turns the PC's own monitors off and on. It has only
  been tested with simulated monitors.

### Improved

- **Shorter menus.** The settings menu has submenus for lighting, audio, export and help. Anything
  your PC has never had is under **Not available on this PC**, which explains what each item needs.
  If you no longer have something, such as a monitor you sold, you can remove it there too.
- **Only what your PC can use.** If your PC has never had a light, the Lighting page doesn't show
  colors and effects. If it has never had a second display, you don't see **Link displays**. Each
  appears once you connect a light or a second display. **Lighting setup** mentions Razer, Lian Li
  and OpenRGB only on a PC that has them.
- **Clearer pages and questions.** With four tabs, the flyout shows their names instead of only
  icons. A zone's LED count is on its **LEDs** button. Buttons in questions are named after their
  action, such as **Replace** or **Delete**, and the questions follow the dark theme.
- **Clearer effect buttons**, each with a small picture of the effect in the colors you chose.
- **A group with a single light acts as one.** Its color, effect and brightness are the same whether
  you change them for the group or for the light. Collapsing a group closes its color editor.
- **Match all** at the top of the Lighting page gives every light the main color, effect and
  brightness, and **Undo** reverses it. A group, device or zone that differs has an arrow that does
  the same for it alone. A collapsed group shows when one of its lights has its own color.
- **Two options for lights out.** **Lighting off when locked or asleep** no longer covers the
  monitors. **Lighting off when the monitors are off** is now a separate option, so the lights can
  stay on while you use the PC remotely. After the update, both are set the way the single option
  was.
- **You can also collapse devices with several zones.** Those with more than four zones start
  collapsed.
- **The settings windows follow Windows' dark theme**, even if you change it while they are open.
- **Link displays** names any display that can't be set and gives the reason.
- **Speakers and headphones on one sound chip** have their own names on the Audio page. Before, both
  were called "Realtek(R) Audio".
- **Redetect** is grayed out while it looks for displays. If there is no HDR display, a middle click
  or the HDR hotkey tells you so.
- The Lighting page has **Switch on all** until you've switched on a device.
- **Scenes:** **Save a copy** is new. If you uncheck **Also remember which devices are on**, a scene
  changes only colors. Lightswitch asks before it updates a scene. The hotkeys for the next and
  previous scene continue from the last scene applied, and show the new scene's name.
- **Many devices:** devices with the same name are numbered, and the list in Lighting setup stays
  where you scrolled it. If several lighting programs are in the way, one line names them all.
- **HDR for programs** switches HDR off again even if Lightswitch or the PC restarted while the
  program was running.
- **The microphone mute hotkey** also mutes a microphone that connects while muted. When you press
  it again, a microphone you had muted yourself stays muted, unless it's the default one.
- **Close them** also stops SignalRGB's background service.
- **Less work in the background.** When nothing is happening, Lightswitch wakes the processor far
  less often, and a still color no longer keeps a fast Windows timer running.
- **The Screen effect** works on laptops where Windows doesn't allow the fast way of copying the
  picture. It updates five times a second there, and hasn't been tested on such a laptop yet. It
  also tells you when there is no picture to follow.
- **The installer** shows which version you have and takes over from a portable copy. An update
  doesn't bring back shortcuts you deleted.
- **Keyboard:** Ctrl+Tab goes to the next tab, and Shift+F10 opens the menu of a saved color or an
  audio device.
- **The guide at first start** is shorter and opens the flyout. **Full guide** in the menu opens the
  complete guide in your browser.
- The self-test report hides home network addresses and the names and IDs of smart lights.

### Fixed

**Sound**

- **Starting Lightswitch no longer changes your default device.** It used to go back to the first
  one in the order at every start. Now the device you picked last stays the default.
- Changing one device order no longer affects the microphone or the device for calls.
- **Picking a microphone or output as the default also makes it the one for calls**, as in Windows'
  settings, unless you chose a separate device for calls. Before, programs for calls stayed on the
  old one.
- **A device higher in your order becomes the default (or the one for calls) again** even if it
  connected while Lightswitch wasn't running, or if Windows made it the default a moment before
  Lightswitch did.
- "Microphone muted" appears only when every microphone is muted. The red light doesn't come on
  until you set the hotkey or choose a light, and lights that are off stay off.
- Devices, volumes and the hotkey recover on their own after Windows' audio service restarts. A
  device that reconnects gets its volume back even if it refuses at first.
- **Nova Lite:** the sound no longer moves to a headset that is off, and scenes that wait for the
  headset run when you switch it on.

**Lighting**

- **Razer lights stay on when Synapse would switch them off** after a few minutes without input.
  Before, a keyboard stayed dark until somebody used the PC again, and so did the Mouse Dock Pro.
- **Animated effects move on every zone** of memory and motherboards with several zones, not only on
  the first. Lightswitch sends them no faster than OpenRGB can apply them, so a new color shows
  immediately instead of after several seconds of the old effect.
- **Razer:** if you turn a keyboard down to 0 with its own keys, it stays dark, and the keys work
  right after you unlock the PC. When Synapse switches a keyboard off while you're away, Lightswitch
  no longer mistakes that for a key press. A mouse connected through the Mouse Dock Pro gets its own
  brightness back if it can report it.
- **Razer devices go dark when you lock the PC**, and no longer show Synapse's rainbow. After you
  unlock it, Lightswitch repaints them for the full three minutes, even if you had locked the PC
  shortly before.
- **Drive Razer devices directly** can be switched off only with Synapse 3. Synapse 4 accepts colors
  from other programs but doesn't show them. Razer devices that are on stay on when you change the
  option, and no longer flash for several seconds when you change it back.
- **A group's brightness slider changes only the brightness.** Before, it also locked in the group's
  current color, so the group no longer followed the main color. The same applies to a single zone.
- **Lights no longer go out for two minutes** when a monitor stops answering while you use the PC.
- **Renaming a scene** no longer breaks the times and events that use it. Scenes also remember
  whether a group follows the main look.
- **Heat** no longer flickers at a steady temperature or turns cold after you unlock the PC.
  **Screen** gets the colors of a rotated display the right way around, and follows the SDR
  brightness slider in HDR.
- If your Lian Li receiver has its own cables, Lightswitch no longer mistakes a neighbor's cables
  for yours.
- One very large OpenRGB device no longer hides the others. If you install OpenRGB while Lightswitch
  is running, Lightswitch starts it.
- Program rules in **Scenes by time and event** look only at your own Windows session. A time in the
  hour that repeats when daylight saving time ends runs once.

**Displays**

- **If HDR is switched while the lock screen or a screen saver is showing**, the change is made once
  the desktop is back.
- **HDR for programs** switches HDR off even if the monitor was off when the program ended, and can
  list apps from the Microsoft Store. (If you added **ApplicationFrameHost.exe** before, it stands
  for every Store app. Remove it and add the app again.)
- When one of several displays refuses the HDR switch, the switch shows what is actually on.
- On a display with few brightness steps, each notch of the mouse wheel moves it by one step. A
  laptop's slider appears even if Windows wasn't ready at sign-in, and duplicated displays explain
  why they can't be set.

**The rest**

- Keyboard focus stays where it was when a slider or a device appears or disappears. The Audio page
  no longer jumps when the lighting changes, and windows fit on small and highly scaled displays.
- The stats page shows the video memory in use for the whole AMD or Intel graphics card. If the
  Universal Screen drops off USB, the sensor helper no longer gives up on it just because the PC
  slept.
- **If an update can't replace a file**, the old version stays intact. If an update is interrupted,
  the next installer repairs it. **Memory temperatures and CPU fan** stays on after an update.
- Uninstalling removes the sign-in entry of a standard account too.

## 0.11.1 (beta) - 2026-12-21

### Fixed

- **Razer keyboards and other Razer devices with a brightness of their own no longer detach from the
  main Lighting controls.** In 0.11.0, changing the brightness with a device's own keys gave its
  group a permanent look of its own, even if you turned it back to the main level. After that, the
  device no longer followed the main Lighting brightness slider or color and effect changes. Now its
  group follows the main look again when you return the device to the main level or move the main
  brightness slider. If you change only the main color or effect, the device keeps its own level
  with the new color. Looks you set for a group on the Lighting page stay independent. Redundant
  group looks left behind by 0.11.0 are cleared at startup.

## 0.11.0 (beta) - 2026-12-21

### Added

- **Heat can follow the CPU, at temperatures you choose.** The Heat effect has a GPU or CPU
  choice, and sliders for the temperature of each color (40 °C and 70 °C to start). The CPU temperature
  comes from the sensor helper, MSI Afterburner or LibreHardwareMonitor, the same sources as
  the stats page.
- **Default audio devices come back.** When the device you chose as the default (or for calls) is
  unplugged, disabled or leaves Bluetooth range, Windows gives its role to another device and often
  doesn't give it back when the device returns. Lightswitch now remembers the devices you chose,
  here or in Windows' Sound settings. When a higher-priority device returns or Windows switches on
  its own, the first usable device in your order gets the role back. Switching to a device already
  in the list doesn't change its rank, and newly connected Bluetooth devices take the role right
  away when Windows switches to them. A Nova Lite headset that reports it's powered off is skipped
  for automatic switching.
- **The order devices come back in.** A device's … menu has **Default device order** and **Device
  order for calls**. They list the remembered devices in order, with **Move up**, **Move down** and
  **Forget this device**. The first available one gets the role.
- **Volume comes back too.** If a device returns at a different volume than it had when it left
  (some reset to full whenever they connect), Lightswitch restores its volume.
- **Sound and microphone in Scenes by time.** Each time can also set the default sound device and
  microphone, with or without a lighting scene.
- **Remember audio devices** in the Settings menu lets you stop Lightswitch from remembering them.
  What is kept (device IDs, their order and volume) stays in Lightswitch's settings on this PC.
- **Microphone levels.** While the Audio page is open, each microphone's level bar shows what it
  picks up, even when no app is recording from it. Lightswitch listens to it during that time (and
  discards the sound), so Windows shows its microphone-in-use icon. It doesn't listen to Bluetooth
  microphones, because that would switch the headset to call quality.
- **Nova Lite.** This is for the Arctis Nova Pro Wireless. Windows can't set the volume of its base
  station, which always reads 100%. While Nova Lite runs and sets the headset's volume, the Output
  slider and the audio icon show the real volume and set it through Nova Lite's volume pipe. They
  also follow the base station's knob. When Nova Lite reports the headset itself too, the Output
  card shows its battery (and the spare's) and lets you choose **Noise control** (Off, Transparency,
  ANC) and **Sidetone** (Off to High). The audio icon's tooltip then shows the battery as well.
- **Screen colors.** With this seventh lighting effect, the lights follow the colors of the main
  display, left to right along each zone, as the picture changes (HDR included). The picture is read
  on this PC only, about 30 times a second, and only while a look uses the effect.
- **Microphone mute hotkey.** **Hotkeys…** has **Microphone mute on / off**. It mutes or unmutes
  every microphone, shows a short notice by the audio icon, and keeps a red dot on the icon and the
  keyboard lit red while muted. **Light up when microphone is muted** in the Settings menu chooses
  what lights up: the keyboard, the mouse, the mouse mat, the headset, the fans and strips, all the
  lighting, or none.
- **Scenes on events.** **Scenes by time and event** (previously Scenes by time) can also apply a
  scene, a sound device and a microphone when a program starts or closes, when the PC locks or
  unlocks, or when an audio device connects.
- **Each app's devices.** Right-click an app in the volume mixer to choose what it uses under **Play
  through** and **Record from**: a specific device, or the default. Windows keeps the choice for the
  program, as its own "App volume and device preferences" page does.

### Changed

- **A new layout for the Audio page.** Output, Input and the volume mixer each have a card with a
  larger heading, and **Enhancements** and **Spatial** are in the heading. The name of the device in
  use comes after the volume, in the accent color with its icon. If Windows' own name only gives the
  kind of device ("Headphones"), you see the hardware's name, without the number Windows adds to
  tell two identical ones apart ("4- "). The level shows along the bottom of a device's row.
- **Default and calls buttons.** Each device has a star (the default device) and a phone (the
  default communications device), filled green when it has that role. The headset button is gone.
- **A sharper flyout.** It's a little wider, for longer sliders. Cards have a fine edge, slider
  thumbs have a ring and a soft shadow, segmented choices have a recessed track, and switches are
  green when on.
- **One brightness for Razer keyboards and other Razer devices with a brightness of their own.**
  Lightswitch's level is now the device's own brightness, instead of a second dimming on top of it.
  When you use the device's brightness keys, Lightswitch's level follows immediately (the device's
  group gets a look of its own, so other lights stay as they are). When you move the slider, the
  device follows. The level isn't stored on the device, so its own setting returns when Lightswitch
  releases it and at its next power-up. Devices that can't report their brightness are dimmed
  through their colors, as before.

### Fixed

- **The mouse wheel over a tray icon.** While you turn it, the value shows in Lightswitch's own
  tooltip, which updates in place by the icon. Windows' tooltip flashed and jumped with every notch
  of volume or brightness. On a second display's taskbar, it kept showing the old value (the
  lighting's seemed stuck at 100% while it changed). If you turn the wheel faster than Lightswitch
  can keep up, the notches are added up instead of queued.
- **Enabling one zone of a multi-zone device** no longer switches its other zones on.
- **HID LampArray devices with ranged usage descriptors, and OpenRGB protocol 6 controllers with no
  zones,** are now read correctly.
- **Per-display brightness changes** made right after a linked change are no longer overwritten by
  the linked value, and HDR switching recognizes displays that disconnected during a switch.
- **Very large pictures** chosen for the Universal Screen background are scaled down for the preview instead of failing to load or cropping blindly.

### Security

- **The sensor helper's shared bus mutex is restricted to SYSTEM and administrators.** Before, when `lsw-sensors.exe` created the mutex shared with other monitoring programs, any signed-in user could hold or change it.

## 0.10.0 (beta) - 2026-12-13

### Added

- **Audio tab.** Your sound settings are one click from the tray: the volume, mute, level,
  enhancements and spatial sound of the default output and the default microphone. In the list of
  devices, click one to make it the default, or its headset button to make it the default
  communications device. You can also disable and enable devices, and a volume mixer shows each app
  playing sound. Output and Input can show only the device in use, with a line under it for the
  others ("2 more devices"), and the mixer collapses to its heading. Lightswitch stores nothing
  about the devices. It reads everything from Windows and writes changes back to it.
- **Audio in its own notification icon.** The pop-out button at the end of the Audio tab, or **Audio
  in its own notification icon** in the Settings menu, moves the page to a separate tray icon with
  its own menu (**Sound settings…**, **Volume mixer…**). **Back into Lightswitch** moves it back. A
  bar at the icon's right edge shows the volume. Turn the mouse wheel over the icon to change it, or
  middle-click to mute.
- **Lighting in its own notification icon.** You can do the same with the Lighting page, using the
  pop-out button on the Lighting tab or **Lighting in its own notification icon** in the Settings
  menu. The bulb gets brighter and dimmer with the lighting, and is fainter still while it's off.
  Middle-click it to switch the lighting on or off, or turn the mouse wheel over it to set the
  brightness. Display and Screen stay with the sun icon.
- **The mouse wheel over the sun icon sets the displays' brightness**, all of them together as Link
  displays does: SDR content where HDR is on, the monitor backlight where it's off. The sun gets
  brighter or dimmer to match.

### Changed

- **The Screen tab shows only while the Universal Screen is connected by USB.** It also stays during
  a short drop while Lightswitch is bringing the screen back (Reconnect, or the sensor helper's port
  reset). **Stats page…** in the menu follows the same rule. Before, both stayed once the screen had
  been seen on this PC.
- **The display settings button shows a Windows logo** on its monitor.

### Fixed

- **Brightness no longer flicks back while several displays are being set.** When Link displays (or
  the wheel over the sun) set every display, one that hadn't been reached yet showed its old level
  for a moment, then the new one. A monitor set over DDC/CI can take a second or more, so the slider
  and the sun could jump back and forth. Each display now shows its new value while that is being
  written.

## 0.9.2 (beta) - 2026-12-05

If you use 0.9.1 or 0.9.0, please update. The reasons are under Security below.

### Fixed

- **A device that hangs no longer holds up signing out or shutting down.** With "Lights out when
  locked or asleep" off, Lightswitch hands the devices back as the session ends. It now closes after
  4 seconds if that isn't done, as Quit does after 6. In 0.9.1, a monitor or vendor SDK that hung at
  that moment kept it waiting, and Windows reported that Lightswitch was preventing the sign-out or
  shutdown.
- **HDR for programs counts only programs in your own Windows session.** On a PC where two accounts
  are signed in at the same time, a listed program that another user left running switched HDR on
  for you when you signed in or started Lightswitch, and off again when it ended. A listed program
  you run as administrator still counts.
- **Lightswitch names a lighting program that gets in the way even if it can't open the program's
  process.** It now gets the session of each process from Windows' process list. Before, if
  Lightswitch wasn't allowed to open a lighting program's process in your session (one run by the
  system, for example), it assumed the process was in another session. The Lighting page then didn't
  name that program, or said it ran as background services only.
- **`lsw hdr on`, `off` and `toggle` exit with 1 when they can't confirm that every display with HDR
  is in the requested state.** Before, if Windows didn't list or read a display again right after the
  switch (because one was plugged in or unplugged at that moment), `on` and `off` checked only the
  displays still listed, and `toggle` counted an unreadable state as a change. They could then exit
  with 0 although a display had refused. Now the reading taken during the switch
  counts for a display that isn't listed again, and `toggle` exits with 1 when Windows can't report
  every display afterwards. As before, a display that reports no HDR after the switch (one in Auto
  Color Management once HDR is off) doesn't make the command fail.
- **A long animated GIF on the Universal Screen keeps its timing.** If an animation has more frames
  than Lightswitch prepares (over 400, or fewer for a very large picture), it shows about every
  second or third frame. The time of each skipped frame is now added to the frame shown before it.
  Before, a shown frame's own time was multiplied by the number of frames it stood for. An animation
  whose frames have different times ran too fast or too slow in places, and its total length was
  wrong.
- **A failed settings export no longer damages the file it was meant to replace.** Export settings
  now writes to a new file in the folder you chose, and replaces the old one only when everything is
  written. If writing fails (a full drive, a removed USB stick), the new file is deleted. Before,
  the old file was emptied first, so a failed export over an earlier backup lost that backup. (The
  file is still written in place only in a folder where no new file can be created, such as one with
  a very long path.)
- **Import settings keeps the settings it replaces.** It first writes them to
  `%LOCALAPPDATA%\Lightswitch\Settings before import.txt`, which Import settings… can read back. A
  message tells you if that file can't be written. If not all of the imported settings can be
  stored, the earlier ones are restored, and a message tells you whether that worked. Before, such a
  failure left some settings at their defaults, and the earlier settings were gone.
- **Razer devices you switch off are left to Synapse when the others are driven directly.** While
  Lightswitch drives Razer devices itself, it keeps a Chroma SDK session open in Synapse with a
  black effect. That effect now goes only to the kinds of device it drives (keyboards and keypads,
  mice, mouse mats). It goes to every kind when Lightswitch drives a dock, a stand, a speaker,
  another accessory or a Razer LampArray device, or when none of those kinds accepts it. Before, it
  always went to every kind, including Razer devices you had switched off. Chroma SDK mode is
  unchanged.
- **The uninstaller removes only the installation it belongs to.** If you run a copy of
  `Uninstall.exe` from another folder (a backup of the program folder, for example), it now tells
  you so and stops before it closes, runs or deletes anything. If you run it as
  `Uninstall.exe /S _?=<its folder>`, which waits until it has finished, the exit code is 2. In
  0.9.1, it deleted the program's files in that folder and removed the real installation's entry in
  Settings > Apps, its sensor helper task and its settings in HKLM. The real installation could then
  be neither upgraded nor uninstalled from Settings > Apps.
- **Choosing Cancel at the installer's or uninstaller's "Lightswitch is running" message ends it
  with exit code 1** (canceled). In 0.9.1, it ended with 2, the code for a refused folder.
- **The sensor helper no longer resets a port that another device now uses instead of the Universal
  Screen.** Windows keeps listing the screen's hub after it's gone. The helper reset the port where
  it had been whenever there was a device Windows couldn't set up, even if another device had been
  plugged into that port since. Now it skips that port if a device other than the screen's, one that
  Windows could identify, arrived there after the screen's hub last did. If the screen's hub fails
  on its port and nothing else has been plugged in there since, the port is reset as before.
- **Building from source: the release script deletes only a build folder.** Before it deletes
  anything, `tools\Build-Release.ps1` now refuses a `-BuildDir` that is the repository, a folder
  above it, a drive root or a folder that holds the release folder. Unless it only packages
  (`-PackageOnly`), it also refuses one that isn't empty and has no CMake build of Lightswitch.
  Before, running `-Clean -BuildDir .` from the repository deleted the whole checkout, and every
  build deleted a `stage` folder in whatever folder it was given.

### Security

- **Restart OpenRGB ends only the OpenRGB service's own process.** If OpenRGB runs as a service and
  is still running 3 seconds after it was asked to stop, Lightswitch ends the service's process and
  the processes it started (OpenRGB.exe, when the service runs it through a wrapper program). In
  0.9.1, every OpenRGB.exe on the PC was ended by its file name, so an OpenRGB window that you or
  another signed-in user had open closed without warning.
- **Lightswitch reports Memory temperatures and CPU fan as switched off only when its task is
  gone.** The sensor helper now deletes its setting only after the Task Scheduler no longer finds
  the task, and the tray program confirms the change only if the helper succeeded. In 0.9.1, when
  the task couldn't be removed, the setting was deleted anyway. The tray program said the helper and
  its task were removed, while the task kept starting the helper at every sign-in. If switching it
  on registers the task but its setting can't be stored, the task is removed again (or the tray
  program tells you it's still registered). Before, the tray program said the setting stayed off
  while the helper ran.
- **The uninstaller removes the sensor helper's task even if the helper's file is missing, and
  checks that the task is gone.** In 0.9.1, when `lsw-sensors.exe` was missing (removed by
  antivirus, for example), the task stayed registered and tried to start a missing file as SYSTEM at
  every sign-in. After a reinstall into the same folder, it started the new helper although Memory
  temperatures and CPU fan wasn't switched on, and a later upgrade could stop because the helper's
  file was in use. Now Windows' own `schtasks` looks for the task and removes it in every case. If
  it can't, the uninstaller tells you, removes nothing else and stays in Settings > Apps so you can
  run it again. A silent uninstall run as `Uninstall.exe /S _?=<install folder>` then ends with exit
  code 7.

## 0.9.1 (beta) - 2026-12-05

If you use 0.9.0, please update. The reasons are under Security below.

### Changed

- **The log shows when an Alienware monitor disconnects from USB.** A monitor you switch off with
  its own button disconnects from USB, usually within seconds, sometimes minutes later. Until it's
  back, its lights can't be changed (lights out included), and the monitor itself decides what they
  show. The log now records when a monitor disconnects and when it's back (the first three times in
  a run, then every hundredth). Lightswitch no longer tries to send the release report to a monitor
  that is gone, which used to be logged as refused (error 1167).
- **Lightswitch looks for the Universal Screen's hub only on a PC where the screen is or was seen.**
  Before, it went through every USB device Windows remembers, every 5 seconds, on every PC.

### Fixed

- **Lights out after the monitors are switched off** now happens about 3 seconds after Windows
  notices the change (up to about 8 seconds for a monitor that Windows keeps listing and that only
  stops responding). It took 4 to 8 seconds, because each of the several detections after a
  switch-off delayed the confirming check by another 5 seconds. The rule is unchanged: two checks in
  a row, at least 3 seconds apart, have to find no display on.
- **A silent upgrade (`/S`, as winget runs it) starts Lightswitch again** if it closed a running
  copy. It does this through Explorer as the signed-in user, as the finish page does. In 0.9.0, the
  tray icon was gone after such an upgrade until you signed in again or started Lightswitch
  yourself. An install as SYSTEM or in session 0 (by a management tool) still starts nothing.
- **The settings windows adapt to the scale of the monitor you move them to** (Lighting setup and
  its Split window, Hotkeys, HDR for programs, Scenes by time, Stats page, Screen background). When
  you drag one to a monitor with a different scale, its text and controls are resized for it. In
  0.9.0, they kept the size of the monitor they opened on.

### Security

- **Lightswitch never starts OpenRGB listening on all networks.** It starts OpenRGB with
  `--server-host 127.0.0.1`. In 0.9.0, if the OpenRGB it started that way ended within 1.5 seconds,
  for any reason and not only because it was too old for that option, Lightswitch started it again
  with `--server` alone. Its server then listened on every network, and anyone who could reach its
  port could control the lighting. Now Lightswitch doesn't start such an OpenRGB again until its
  OpenRGB.exe changes (because it was updated or another copy was found). After that, **Start
  OpenRGB** on the Lighting page starts it. The log and the Lighting page tell you to update it or
  start its server yourself (Lightswitch still uses a server you start).
- **Lightswitch points out an OpenRGB server that listens on all networks.** If Lightswitch connects
  to an OpenRGB server it didn't start, and that server listens on all networks (port 6742 on
  0.0.0.0 or ::), the log and the Lighting page tell you. Other devices may be able to reach it
  unless a firewall blocks the port. OpenRGB's SDK server host setting decides where it listens.
  Lightswitch still uses the server and doesn't change its settings.
- **Lightswitch.exe and lsw.exe load the Windows libraries they import from System32 only**, as
  lsw-sensors.exe already did. In 0.9.0, Windows looked for some of them (VERSION.dll, dxgi.dll,
  HID.DLL and UxTheme.dll among them) in the program's own folder first. A DLL with one of those
  names next to a portable copy was loaded instead, even when that copy was started as
  administrator.

## 0.9.0 (beta) - 2026-12-05

The first public release of Lightswitch: a small Windows tray program for HDR, display
brightness and PC lighting, with a stats page for the Lian Li Universal Screen. It is free and open
source (GPL-3.0-or-later) and needs 64-bit Windows 10 (version 1803 or newer) or Windows 11.

### What it does

- **HDR switch** in the tray: click the icon and use the switch, or middle-click the icon. The log
  records each switch the tray program makes: what triggered it (the flyout, the menu, a middle
  click, a hotkey or HDR for programs), what each display did, and Windows' error if it refused.
- **HDR for programs**: a list of programs by file name. HDR is on while one of them runs. When the
  last one has ended, HDR goes back off, unless you switched it yourself in between or it was
  already on.
- **`lsw`, a command-line tool**: `lsw hdr on`, `off`, `toggle` and
  `status [-m short|long|exitcode]` (`hdr` may be left out). `on` and `off` exit with 1 when a
  display that can do HDR didn't end up in the requested state. If a switch fails, `lsw` gives the
  reason on stderr, display by display. For error 5 (access denied), it explains the usual cause:
  Windows refuses an HDR switch while the lock screen or a screen saver is showing.
- **Brightness slider for every display**: built-in screens through Windows, external monitors
  through DDC/CI (with NVIDIA's I2C route as a fallback). Each display shows only the slider that
  changes its brightness now (**SDR content** while HDR is on, **Monitor backlight** while it's
  off), its HDR state and whether it's the primary display. **Link displays** moves all displays
  with one slider of each kind, and **Redetect** looks for displays again. The tray icon is a yellow
  sun while HDR is on and a gray one while it's off. Windows doesn't tell Chromium-based programs
  (Chrome, Edge, Electron and CEF programs) when the SDR content brightness changes, not even for
  its own slider. Lightswitch does, so their windows follow without a click. A window that is on
  screen follows the slider while it moves, about four times a second, and all of them are up to
  date a moment after it stops. A program that shows Chromium content inside its own window
  (WebView2) follows once the slider stops. No other program is disturbed, so the slider stays
  quick.
- **The gear in the flyout** opens the settings menu, with every settings window and switch, export
  and import, help and Quit one click away. The tray icon's right-click menu has the same items.
- **The Universal Screen comes back by itself** when it drops off USB. The sensor helper (**Memory
  temperatures and CPU fan**) resets only the one USB port the screen is on, on a limited schedule
  (at most 27 times in a day). The log and the Screen tab show what it did. `lsw-sensors.exe look`
  shows, without administrator rights, which port it would reset now and why. The helper remembers
  where the screen's hub was last seen, so this keeps working after you uninstall the screen's
  entries in Device Manager.
- **Night light switch** in the flyout's bottom bar, beside the HDR and Lighting switches, for
  Windows' own Night light. It relies on an undocumented Windows registry format and hides itself
  when it doesn't recognize the format.
- **RGB lighting in one place**, through Windows Dynamic Lighting, OpenRGB, and Lightswitch's
  own drivers for Razer devices, Lian Li Strimer Wireless and Universal Screen, and Alienware
  monitors.
  - Devices are grouped by type, based on what is found on your PC. Anything that can't be
    classified is listed under Other, never left out.
  - Every device and zone has its own switch. Lightswitch controls nothing until you switch it on. A
    device keeps its switches when Windows gives it a new number.
  - Six effects that look the same on every device: Static, Breathe, Cycle, Rainbow, Gradient and
    Heat (which follows the graphics card's temperature). Devices that can't be set LED by LED offer
    their own built-in modes instead.
  - Choose a color for everything, for a group or for one zone. There are ten base colors, ten slots
    for your own colors, eight ready-made palettes, a color bar and a saturation slider.
  - A device or zone goes dark when you switch it off or set its brightness to 0. When you quit from
    the menu, every device goes back to its own software. OpenRGB gets up to 1.5 seconds to apply
    that before the connection closes and an OpenRGB that Lightswitch started is stopped.
  - **Lights out when nobody is looking.** Everything that is switched on goes dark when you lock
    the PC, the displays switch off, the PC sleeps or no display is on any more (because the
    monitors are switched off, or only a streaming program's virtual display is left). It comes back
    when you return. Signing out and shutting down leave the lights dark too. This is on by default.
    You can switch it off in the Settings menu.
  - **Scenes**: save the lighting (colors, effects, which devices are on) under a name. Bring it
    back from the Lighting page, the tray menu or a hotkey, or at a time of day with **Scenes by
    time**.
  - Use a zone's **…** button to identify it, set its number of LEDs, or split a header that chains
    several fans into a row per fan.
  - **Lighting setup** lists every device and zone with its switch, LED count, connection and notes,
    and has Rescan, the log and the self-test. Its status lines, the Razer option and the OpenRGB
    button appear only on a PC that has those devices or OpenRGB. The guide at first start doesn't
    name any manufacturer.
  - Tooltips explain the flyout's icon-only controls.
- **Help when something is in the way**: the Lighting page names a vendor lighting program that may
  be holding a device (iCUE, Armoury Crate, MSI Center, Synapse, G HUB and others). It shows whether
  the program has a window open or only its background services are running, and tells you what to
  do. For Lian Li L-Connect and SignalRGB, **Close them** shows what it will close and what else
  stops with it, then closes the program. It closes the program's windows as you, and its Windows
  services with one UAC prompt for Windows' own tools. They stay closed until Windows restarts
  (nothing is disabled). Only the program's own processes, from its install folder and in your
  session, are closed, each by its process ID. The Lighting page also shows when Windows Dynamic
  Lighting is driving a device.
- **OpenRGB without its window**: Lightswitch connects to a running OpenRGB server, or starts an
  installed OpenRGB in the background. That copy listens on this PC only, unless it's too old to
  have that option. If your hardware needs OpenRGB and it's missing, the Lighting page offers to
  install it with winget. When OpenRGB stops responding, a Restart OpenRGB button appears in the
  flyout, and you can see how far the restart has got.
- **Lian Li Universal Screen**, on its own Screen tab: show a picture, a GIF or a live stats page
  (clock, CPU, graphics card, memory, network, in your order, °C or °F, 12 or 24 hours, optional
  accent color), and set its rotation and backlight. The tab stays once the screen has been seen on
  the PC, even if it's switched off or not on USB. If the picture freezes, **Reconnect** restarts
  the screen's USB connection, as unplugging its cable does (Windows asks for administrator rights).
  When the whole screen is off USB, the log records once what Windows shows in its place.
- **Hotkeys** for lighting on or off, HDR on or off, next and previous scene, and lighting brighter
  or dimmer. None are set by default.
- **Export and import of the settings** as one text file, with the HDR for programs list and the
  scenes by time. An import checks the whole file before anything changes, and refuses a file that
  was cut short (its last line counts what it holds). It leaves out a Universal Screen picture on a
  network share, a network drive or a device, and tells you so before it starts.
- **Alienware AW2725QF**: supported when Alienware Command Center is installed, or when you copy its
  key file into the settings folder. Lightswitch doesn't include a key.
- **Never runs with administrator rights.** If you start the tray program elevated, it restarts
  itself as you. The optional Memory temperatures and CPU fan come from a small separate helper,
  `lsw-sensors.exe`. It reads the memory modules' sensors and the fan counters, fan control values
  and temperature inputs of the motherboard's ITE sensor chip (it never sets a fan's speed). It also
  resets the Universal Screen's one USB port when the screen drops off USB (see above). Only the
  installer installs it. You switch it on and off with one UAC prompt, and a scheduled task starts
  it. Before anything gets administrator rights, Lightswitch checks the real permissions of its file
  and folders to make sure that only administrators can change them.
- **Read-only self-test** (Help and troubleshooting > Run the self-test) that writes a report you
  can attach to a device report. A filter removes personal details, serial numbers and device paths
  from every line.
- **Installer and portable zip.** The installer upgrades in place. Its uninstaller removes the
  helper's task, the program and its shortcuts. It leaves your settings and log in place and tells
  you where they are. The portable zip has no helper.
- **Careful with what it receives.** Lightswitch treats everything from OpenRGB's server,
  Afterburner's shared memory, pictures, registry values and names that devices report as untrusted
  and checks it against limits.
- Keyboard control in the flyout: Tab, the arrow keys, Page Up and Down, Home and End, Space and
  Enter. Esc closes it.

### Good to know

- **Which file:** `Lightswitch-0.9.0-Setup.exe` installs for all users (one UAC prompt);
  `Lightswitch-0.9.0-portable.zip` runs from any folder, without the sensor helper. Extract all its
  files first. If you run the program from inside the zip or copy it out on its own, it starts
  without the Lian Li devices.
- **This build is not code-signed yet.** Windows SmartScreen will show "Windows protected your PC"
  when you first run the installer or the program: choose **More info**, then **Run anyway**.
  [Unsigned builds](https://github.com/OverbuiltWorks/lightswitch/blob/main/docs/UNSIGNED-BUILDS.md)
  explains what that means, and the
  [Code signing policy](https://github.com/OverbuiltWorks/lightswitch/blob/main/docs/CODE-SIGNING-POLICY.md)
  has the plan for signing.
- **Check your download** against `SHA256SUMS.txt`, one of this release's files. In PowerShell:
  `Get-FileHash .\Lightswitch-0.9.0-Setup.exe`.
- **One program per device.** Don't run Lian Li L-Connect, SignalRGB and similar programs, or
  anything else that drives the same devices, at the same time as Lightswitch. **Close them** closes
  L-Connect and SignalRGB for you.
