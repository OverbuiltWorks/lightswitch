# Supported devices and how Lightswitch controls them

This page lists the hardware Lightswitch can control, explains how it reaches each kind, names the
programs that get in the way and shows how to read a self-test report. The short version is in the
[README](../README.md#what-it-works-with).

All versions so far are betas. Only the devices listed in the README under "Tested during
development" have been used with it. Smart lights, several Lian Li receivers or Universal Screens on
one PC, and the devices marked Untested were tried against simulated ones only. Everything else on
this page should work because it uses the same code, but it hasn't been tried.

## Coverage by brand

Lightswitch reaches most devices through [OpenRGB](https://openrgb.org), a separate project.
Lightswitch is not affiliated with or endorsed by OpenRGB. The table shows the number of entries in
OpenRGB's own published device list
([supported_devices_1.0rc3.csv](https://openrgb.org/data/supported_devices_1.0rc3.csv), 2,525
entries under 98 brand names), counted on 2026-11-26. One entry is one model or one controller
variant, so the numbers show how deep the coverage is, not how many products you can buy. The list
changes with each OpenRGB release. Check your own device in
[OpenRGB's supported device list](https://openrgb.org/devices.html).

| Ecosystem | Entries in OpenRGB's list | How Lightswitch reaches it |
|---|---|---|
| MSI (boards, cards, Mystic Light) | 472 | OpenRGB |
| ASUS (boards, cards, ROG, Aura) | 344 | OpenRGB; newer peripherals also through Windows Dynamic Lighting |
| QMK keyboards (Keychron and others) | 244 | OpenRGB |
| Gigabyte / Aorus (RGB Fusion) | 209 | OpenRGB |
| Razer | 188 | Lightswitch's own driver, Razer Synapse's Chroma SDK, or OpenRGB |
| Corsair (including the iCUE Link hub) | 101 | OpenRGB |
| EVGA | 92 | OpenRGB |
| SteelSeries | 71 | OpenRGB |
| Logitech | 69 | OpenRGB; newer devices through Windows Dynamic Lighting |
| Cooler Master | 58 | OpenRGB |
| Thermaltake | 52 | OpenRGB |
| HyperX | 34 | OpenRGB |
| NZXT | 34 | OpenRGB |
| Lian Li (hubs, Strimer L-Connect) | 28 | OpenRGB; the Strimer Wireless and the Universal Screen through Lightswitch's own driver only |
| Graphics cards from Palit, Sapphire, Zotac, PNY, Gainward, Colorful | 19 to 39 each | OpenRGB |
| Alienware and Dell | 6 | Monitors through Lightswitch's own driver (AW3225QF, AW3423DWF; AW2725QF with a key file, see below); OpenRGB also has the AW3423DWF and AW3225QF |
| WLED | not counted | Lightswitch's own driver, over the home network: one color per LED, or per column on a matrix |
| Philips Hue | not counted | Lightswitch's own driver, over the home network through the Hue Bridge: one color per lamp, several points on gradient lights |
| Nanoleaf (panels with extControl v2: Light Panels with current firmware, Canvas, Shapes, Elements, Lines) | not counted | Lightswitch's own driver, over the home network: one color per panel, left to right |
| Govee with LAN Control | not counted | Lightswitch's own driver, over the home network: one color for the whole light |
| Memory (most DDR4 and DDR5 RGB kits) | 172 generic controller entries | OpenRGB, through its memory-bus driver |
| ASRock | 5 | OpenRGB; thin coverage |

By kind of device, OpenRGB's list has 667 graphics card entries, 525 keyboards,
363 motherboards, 199 mice, 109 LED strips and controllers and 98 coolers.

### Known gaps

- **No direct control.** 218 of the 2,525 entries can't be set LED by LED. Those devices can only
  run their own built-in effects. Lightswitch lists them with "Built-in modes only" and lets you
  pick one of their modes, and its color, brightness and speed if the mode has them.
- **ASRock** boards are thinly covered.
- **Smart lights** other than WLED, Philips Hue, Nanoleaf and Govee are not supported. OpenRGB can
  reach some network lights with manual setup, but this hasn't been tried.
- **New devices** appear only after OpenRGB adds them.
- **Memory and motherboard lighting** needs OpenRGB's low-level driver, and OpenRGB needs
  administrator rights for that. OpenRGB's own documentation explains how to set it up. Lightswitch
  connects to an OpenRGB server that is already running, no matter how it was started.
- **Vendor programs** that run at the same time compete for the device. See
  [Programs that get in the way](#programs-that-get-in-the-way).

## How each route works

### Displays

Lightswitch switches HDR through Windows' own display settings, for every display that supports it.
It's the same switch as "Use HDR" in Settings > System > Display.

Brightness has a slider per display:

- Built-in screens (laptops) use the same control as the Windows brightness slider. If a display has
  only a few brightness steps, each notch of the wheel moves it by one of its own steps.
- External monitors use DDC/CI, the standard way to set a monitor's own backlight over the video
  cable. DDC/CI must be turned on in the monitor's own menu. If Windows' DDC/CI route fails on an
  NVIDIA card, Lightswitch tries NVIDIA's own I2C route instead.
- A display shows only the slider that changes its brightness in its current HDR state. "SDR
  content" sets Windows' brightness for SDR content (80 to 480 nits) and is shown while HDR is on.
  "Monitor backlight" is the monitor's own setting and is shown while HDR is off. Most monitors
  ignore it in HDR mode, so it's hidden while HDR is on. If you check "Monitor backlight while HDR
  is on" in Settings, it appears under SDR content until Lightswitch sees the monitor ignore it.
- A display with no working slider shows the reason: "Not adjustable: turn on DDC/CI in the
  monitor's menu", "Not adjustable while displays are duplicated" (Lightswitch can't tell which of
  the two it would set), or "Not adjustable: a virtual display" for a streaming program's display.
- With HDR off, only the backlight slider works, and 100 is the most the monitor gives in its SDR
  mode. That is often dimmer than SDR content at 100 with HDR on (480 nits), so the same picture can
  look darker with HDR off.

**SDR content brightness and Chromium-based programs.** Windows doesn't notify other programs when
the SDR content brightness changes. A Chromium-based program reads it again only when you click the
program, or when the hidden window it uses to watch displays gets a message that the screen's work
area changed. So Lightswitch sends that message to those hidden windows only, without changing the
work area. While the SDR content slider moves, it goes up to four times a second to the programs
with a Chromium window on screen. Once the slider has rested for a fifth of a second, it goes to all
of them. Chromium-based windows on screen therefore follow the slider as it moves, and all the
others catch up a moment after it stops. A program that shows Chromium content inside its own window
(WebView2) also follows once the slider rests. No other program gets the message. When it was sent
to every program, it cost Explorer alone a noticeable moment of work each time and slowed the slider
down.

### Windows Dynamic Lighting

Windows 11 can control lighting devices of any brand that follow Microsoft's standard (HID
LampArray). Lightswitch lists every such device. To list a device, it only reads the device's
description. It requests the lamp positions and sends colors only after you switch the device on. If
a keyboard reports which key each lamp belongs to, **Key colors** uses that.

If Dynamic Lighting is turned on in Windows (Settings > Personalization > Dynamic Lighting), Windows
drives these devices in the background. Lightswitch then leaves them to Windows, says so on the
Lighting page and offers a button to open those settings. Turn Dynamic Lighting off there if you
want Lightswitch to drive them. If the setting was never touched on your PC, Lightswitch can drive
the devices and notes that colors may flicker if Windows takes over.

A Dynamic Lighting device of the "chassis" kind is often the same motherboard lighting that OpenRGB
also lists: one controller chip, reached through two of its USB interfaces. Driving it both ways
leaves the board's addressable headers dark, so Lightswitch uses only one of them. When a Dynamic
Lighting device has the same USB vendor and product ID as a controller OpenRGB lists, Lightswitch
leaves it to OpenRGB, doesn't list it a second time and notes this in the log. If Lightswitch was
already driving the device when OpenRGB's copy appeared, it releases the device and sends OpenRGB's
colors again. If OpenRGB reaches the board another way (over SMBus), both are listed with a note.
Turn on only one of the two.

### OpenRGB

Lightswitch talks to OpenRGB's server on this PC (127.0.0.1, port 6742) using OpenRGB's network
protocol. It supports the protocol up to version 6 (OpenRGB 1.0 and 1.1). The parts it uses were
checked against OpenRGB 0.9 to 1.1.

- If an OpenRGB server is already running (for example as a Windows service), Lightswitch connects
  to it.
- If OpenRGB is installed under Program Files and not running, Lightswitch starts it once you switch
  lighting on. It runs with `--server` (no window, no tray icon) as the signed-in user, and
  Lightswitch stops that copy when it quits. Lightswitch does this only once per run. If that copy
  ends, the Lighting page offers **Start OpenRGB**. OpenRGB installed anywhere else is never
  started.

  That copy also gets `--server-host 127.0.0.1`, so it listens on this PC only. An OpenRGB too old
  for that option exits immediately. Without the option its server would listen on all networks, so
  if a copy ends within 1.5 seconds, Lightswitch doesn't start it again until its OpenRGB.exe
  changes (it was updated, or another copy was found). After that, **Start OpenRGB** on the Lighting
  page starts it. The log and the Lighting page explain this. Update OpenRGB, or start its server
  yourself. Lightswitch then connects to it.
- If Lightswitch finds hardware that only OpenRGB can reach and OpenRGB isn't installed, the
  Lighting page offers **Install OpenRGB**. It asks you first, then runs
  `winget install OpenRGB.OpenRGB`. Without winget it opens openrgb.org.

  <img src="images/lighting-nothing-found-dark.png" width="300" alt="The Lighting page with no devices found and an Install OpenRGB button">

- If OpenRGB stops responding, a **Restart OpenRGB** button appears at the bottom of the Lighting
  page and stays there during the restart. Lighting setup always has the button. It reads **Start
  OpenRGB** when there is no OpenRGB service and no copy that Lightswitch started. During a restart
  you see its progress: closing OpenRGB, closed and starting again, starting, back and looking for
  its devices, then "Initializing" with the number found so far. "Restart complete" appears for ten
  seconds once OpenRGB has as many devices as before and that number hasn't changed for three
  seconds (twenty if there are fewer devices). If OpenRGB isn't back after two minutes, Lightswitch
  tells you that instead. Restarting the OpenRGB service asks for administrator rights each time.

Lightswitch groups each OpenRGB device by the type OpenRGB reports: motherboard, memory, graphics
card, cooler, LED strip, keyboard, mouse, mouse mat, headset, case, monitor. Addressable headers on
a motherboard go under "Fans and strips". Anything else goes under "Other", so no device is left
out. LED counts and layouts come from OpenRGB. So do the matrix and the LED names, which **Key
colors** uses to show a keyboard's keys. Reading them writes nothing to the device.

**Splitting a header.** If you chain several fans or strips on one header, the controller sees them
as one zone. To divide its LEDs into parts, choose **Split into parts…** from its **…** button on
the Lighting page, or select it in Lighting setup and choose **Split…**. The parts follow the chain,
starting at the header. Type the LEDs per fan and choose **Split evenly**, or add parts one by one
(**Add part**) with a name, an LED count and a group. Then choose **Apply**. Each part gets its own
row, switch and color under the group you chose for it. LEDs left over after the last part form a
part named Rest. **Identify** lights every part in a different color to show the order along the
chain. **Don't split** makes it one row again. You can turn off one part while the rest of the
header stays lit.

If you turn off a zone or part while other zones of the same controller stay on, Lightswitch sends
it black once. If you turn off the whole controller, it gets back the mode it had. If that was the
direct mode, which shows whatever was sent last, the zones Lightswitch lit are darkened first. When
you quit, the last colors stay. A controller without direct control is set to its own mode at
brightness 0 if that mode has a brightness. If it doesn't, its colors are set to black, which
darkens a mode that shows its color. An effect with its own colors stays lit.

Lightswitch drives a device with a mode called "Direct" or "Custom" LED by LED, with its own
effects. Other devices use their built-in modes. When you switch a device off, or quit, Lightswitch
restores the mode the device had before Lightswitch first touched it (if a scene does that while the
lights are out because nobody is looking, once you're back). It never asks OpenRGB to save a mode to
the device. Some devices save every mode they're given by themselves. Lightswitch sends those a mode
or color only when it changes.

### Lightswitch's own drivers

Lightswitch drives a few devices directly, either because OpenRGB doesn't support them or because a
direct driver works better.

- **Razer** keyboards, mice, mouse mats and docks that respond to Razer's USB control protocol, plus
  a few known devices that don't (they are in a built-in list). Lightswitch doesn't touch a device
  that doesn't respond and isn't in that list.

  *Synapse 3 and 4.* Synapse 3 creates a device lock and takes it around every command it sends.
  Lightswitch holds that lock while it drives the devices, so Synapse doesn't send at the same time.
  Synapse 4 has no such lock, so a device can briefly show Synapse's own effect (after a profile
  switch, say, or when it wakes up) until Lightswitch's next frame, within a second.

  *Wireless mice.* Lightswitch reaches a wireless mouse through its dock or receiver, so if you
  switch on one of them, Lightswitch can ask the other for its firmware and serial number. Lighting
  commands, including the first check of how many LEDs a device has, go only to the device you
  turned on. While the mouse is plugged in by its cable, it gets its colors over the cable only, not
  through the dock. If a mouse of the same model moves through the dock meanwhile, it's a different
  one and is still driven through the dock. Lightswitch tries a sleeping wireless mouse again every
  half hour, as soon as it moves after a pause, and every two minutes while it keeps moving. The log
  notes when it stops responding and when it's back.

  *Mouse Dock Pro.* The dock sometimes never finishes a read of its answer, from Lightswitch or any
  other program. Windows would wait five seconds for it, holding up every other command to the dock,
  Synapse's too. Lightswitch cancels such a read after a quarter of a second, reads the dock's
  answers less often and doesn't read its brightness (it always reads 0). It can't cancel Synapse's
  own reads. While the dock's mouse is on its cable or away, Synapse keeps asking for it, and the
  dock then takes a new color a few seconds late.

  *Brightness.* Lightswitch sets brightness without saving it to the device. A device that can
  report its own brightness gets its old level back when Lightswitch quits or when you switch Razer
  to Synapse's Chroma SDK. A wireless mouse that is asleep at that moment gets its level back at the
  end of the next run. Quitting waits at most 1.5 seconds for the dock. Synapse switches some
  devices off after a while without input ("Switch off lighting", in Synapse). If Lightswitch is
  driving the device, it restores the brightness immediately, or within about half a minute on the
  Mouse Dock Pro, which doesn't report its brightness. Only a dim keyboard, a press or two from 0,
  may stay dark until someone is back, because its own keys could have done that. To have the lights
  go out while you're away, use **Turn off lighting when the monitors are off**.

  *Turning a device off.* Lightswitch stops sending and Synapse takes over again, with one
  exception. Lightswitch keeps a Chroma SDK session open in Synapse to keep Synapse from driving the
  devices. That session covers every kind of Razer device while Lightswitch drives a dock, a stand,
  another accessory, a Razer LampArray device or a Razer device it hasn't identified yet, or when
  Synapse accepts the session's effect for none of the kinds of device being driven. A device you
  turned off can then stay dark.

  *Chroma SDK instead.* With Synapse 3, Lighting setup can switch Razer to Synapse's Chroma SDK,
  where Synapse decides which devices show the colors. Synapse 4 accepts such colors but shows none
  of them, so the option isn't available with it. Lightswitch never closes Synapse, because Synapse
  also keeps the button assignments, DPI and macros, and the Chroma SDK route needs its services.
- **Lian Li SL V3 wireless receiver** and the Strimer Wireless cables and other wireless devices
  paired to it. You can use up to four receivers per PC (tried with simulated ones only), and each
  drives only what is paired to it. A receiver that hears only a neighbor's cables, and none of its
  own, treats them as its own.

  L-Connect's window must not be open when you use the receiver or the Universal Screen. Its two
  background services (L-Connect Service and L-Connect Service Watcher) keep running after you close
  the window. In a test the receiver opened with them running. If Lightswitch names them, **Close
  them** stops them until Windows restarts.
- **Lian Li Universal Screen** 8.8 inch, its LED ring and its LCD, over USB. You can use up to two
  (the second was tried with a simulated one only).

  *If the LCD drops off USB.* The LCD can drop off USB while the ring stays connected. It then keeps
  showing its last picture, and the Screen tab shows "Not on USB: try Reconnect". **Reconnect**, on
  the Screen tab (and **Reconnect the screen** in Lighting setup), restarts the USB hub inside the
  screen. Its LCD and ring disconnect and come back, as if you had unplugged the cable and plugged
  it in again. Windows asks for administrator rights for it. Whether the screen also loses power for
  a moment depends on its hub. If Reconnect doesn't bring the picture back, unplug the screen's USB
  cable, or the PC's power, and plug it in again. With two screens, Reconnect restarts the hub of
  the one with a part missing.

  *If the whole screen is missing.* The screen's own hub can also fail to start after a restart.
  Windows then lists an "Unknown USB Device (Device Descriptor Request Failed)" in its place,
  neither the LCD nor the ring is on USB, and the screen isn't listed. Reconnect can't reach it
  then. If the screen is turned on in Lightswitch, the log notes once what Windows shows where the
  screen was ("the Universal Screen is switched on but not on USB: ...").
- **Untested: Lian Li wireless fans, coolers and case lighting** paired to an SL V3 receiver (UNI
  FAN SL V3, TL, TL V3, SL-INF, SL-INF V3, SL V4, CL, CL V2 and P28 V2 Wireless; HydroShift II LCD-C
  and LCD-S Wireless; Lancool 217 and V150), and the **Vision 9.2** screen (`1CBE:A092`). Support
  for them was written from public documentation. The Vision 9.2 shows the stats page. On the others
  Lightswitch sets only the colors and never sends a fan or pump speed. Fans of an unknown type, or
  of different types on one chain, aren't listed. Lightswitch sends nothing to fans set in L-Connect
  to follow the motherboard's lighting. They stay off until you turn them on.
- **Alienware monitors**, by known product only: the AW3225QF and the AW3423DWF. The AW2725QF needs
  a key that ships with Alienware Command Center. Lightswitch doesn't include it. It reads
  `AW2725QF_ODMKey.bin` from an installed Alienware Command Center, or
  `%APPDATA%\Lightswitch\keys\AW2725QF.bin` if you copy the file there and then choose Rescan.
  Without the key the monitor is listed without a switch.

  If you turn a monitor off with its own button, it leaves USB, usually within seconds, sometimes
  only minutes later (an AW3225QF once stayed about five minutes). Until then its lighting interface
  is still listed. Once it has left, Lightswitch can't change its lights until it's back, and that
  includes turning them off. The monitor's own menu (AlienFX Lighting) sets what they show while
  it's off. On the AW3225QF, Dell's firmware M2B105 or later fixes a power-button LED that comes
  back on after a lighting change from the PC. The log notes when a monitor leaves USB and when it's
  back.

### Smart lights on the home network

Lightswitch supports WLED, Philips Hue, Nanoleaf and Govee lights. All four were tried on simulated
lights only. The [guide](GUIDE.md#smart-lights) explains how to add one.

- **Finding them:** WLED, Hue and Nanoleaf lights are found with mDNS through Windows' own DNS
  service (`_wled._tcp`, `_hue._tcp`, `_nanoleafapi._tcp`), Govee lights with Govee's multicast
  query to 239.255.255.250, port 4001. Neither leaves the home network. Lightswitch accepts only
  private and link-local IPv4 addresses (10.x, 172.16 to 172.31, 192.168.x and 169.254.x), wherever
  an address comes from.
- **WLED:** state by HTTP (port 80), colors by UDP "DNRGB" (port 21324, or the one set in WLED) with
  a time limit of 5 seconds. When Lightswitch stops, even in a crash, WLED returns to its own effect
  by itself. The brightness limit set in WLED may still apply on top.
- **Philips Hue:** its local interface (CLIP v2) by HTTPS (port 443), about ten commands a second
  for the whole bridge, each with a fade. The fast entertainment stream isn't used. The bridge's
  certificate is self-signed, so Lightswitch remembers its public key when pairing. If a bridge with
  another key answers later, Lightswitch sends it nothing.
- **Nanoleaf:** HTTP (port 16021), and extControl v2 by UDP (port 60222).
- **Govee:** UDP 4003, with answers on UDP 4002. That port is open only while Lightswitch waits for
  an answer. At most four changes a second, one color for the whole light. Govee's local control
  can't report or set scenes, so a scene that was running can't be started again.
- **Restoring them:** Lightswitch stores each light's state before changing it. It restores that
  state when you switch the light or Lighting off, when the PC sleeps or shuts down and when
  Lightswitch quits. If a light doesn't respond, Lightswitch retries less and less often, at most
  five minutes apart. **Rescan** tries immediately.

**What turning lights off does.** Anything you turn off goes dark. Smart lights return to their
earlier state instead, unless **Off with the PC** is checked for them.

- The master Lighting switch turns everything that is turned on dark, and keeps it dark (also after
  a restart) until you turn it on again. Lightswitch doesn't release those devices. It keeps driving
  them, with black.
- A device, zone or group that you turn off by itself goes dark too. A Lian Li Strimer, the
  Universal Screen's ring and its LCD get a black frame (the LCD's backlight is turned off) and are
  then released, as is an OpenRGB device. A Razer device, a Windows Dynamic Lighting device and an
  Alienware monitor would be lit again by their own software the moment they were released, so
  Lightswitch holds them dark for as long as it runs. After a restart it doesn't touch a device that
  is turned off.
- When you lock the session, the displays turn off or the PC goes to sleep, everything that is
  turned on goes dark, as with the master switch. It comes back when you unlock, the displays come
  on or the PC wakes. The master switch and the stored settings don't change. To stop this, turn off
  "Turn off lighting when locked or asleep" or "Turn off lighting when the monitors are off" in the
  settings menu. Each controls its own part.
- The same happens when no display is on any more. Lightswitch checks twice, at least 3 seconds
  apart, so it takes about 3 seconds after Windows notices the change, or up to about 8 seconds for
  a monitor that Windows keeps listing and that only stops responding. A display counts as off in
  any of these cases:
  - It's virtual: the display a game streaming or remote desktop program adds, even if it reports
    HDMI. A tablet used as a screen through such a program counts too.
  - Windows still lists it with no monitor behind it. A monitor turned off with its own button often
    looks like that.
  - It's a monitor that has answered DDC/CI before, in this run or an earlier one (Lightswitch
    remembers which do), and has stopped answering.
- If Windows lists only virtual displays or displays with no monitor behind them when Lightswitch
  starts, or when the PC is unlocked or wakes, the lights stay dark from the start, without the two
  checks.
- In either case, the lights come back as soon as a monitor answers again or a new display appears.
- Lightswitch can't tell whether a monitor that has never answered DDC/CI is on, so the lights stay
  on while one is connected.
- A monitor that answered DDC/CI before and stops answering while you use the keyboard or mouse
  counts as on. This can happen when DDC/CI is turned off in its menu, or when a KVM switch, dock or
  adapter doesn't pass it on. After a few touches over several seconds Lightswitch no longer assumes
  the monitor is off, and the lights stay on or come back. The monitor is counted again once it
  answers DDC/CI.
- When you sign out or shut down, the lights go dark when Windows tells Lightswitch to close, before
  the other programs. They are left dark instead of being handed back to their own software, and
  stay that way for as long as each device and its software keep them (OpenRGB's devices, the Lian
  Li devices and the Universal Screen's LCD, a LampArray device, an Alienware monitor). Razer
  devices go back to Synapse once Lightswitch has ended. If another program then cancels the
  sign-out or shutdown, the lights stay dark until you start Lightswitch again. At the next start
  Lightswitch takes over the devices as usual.
- To make something dark, use a switch or brightness 0. There is no "off" effect.
- Lightswitch never writes to a device that was never turned on.
- Quitting Lightswitch from its menu hands every device back to its own software. Devices without
  any (Lian Li, an OpenRGB device in its direct mode) keep showing their last colors. The exception
  is signing out or shutting down with "Turn off lighting when locked or asleep" on, as described
  above.

If a device is reachable both through OpenRGB and through Lightswitch's own driver, both are listed,
with a note. Turn on only one of the two.

## Programs that get in the way

Only one program can drive a lighting device at a time. If one of these programs is running and
Lightswitch has found a device it may hold, the Lighting page and Lighting setup name the program
and tell you what to do. They also show whether one of its windows is open or only its background
services are running (Windows services, which have no window to quit).

For a program that keeps the devices to itself and has no setting to release them, the notice and
Lighting setup have a **Close them** button. On the Lighting page, each notice's button closes that
notice's program only. The button first shows exactly what it will close (it checks again at that
moment), what else stops while it's closed, and whether it needs administrator rights. Only the
program's own files count: a process in your session whose file is in the program's install folder,
and a service that Windows starts from that folder. Then:

- Lightswitch asks the program's windows in your session to close and ends any that haven't closed
  within 5 seconds, as Task Manager's End task does. Anything not saved in them by then is lost. If
  Lightswitch quits meanwhile, it doesn't end a window it has asked to close.
- Windows' own `sc.exe` and `taskkill.exe`, run in `cmd.exe`, stop its Windows services and any of
  its windows that run with administrator rights. There is one UAC prompt for all of them (on an
  account that is not an administrator, it asks for an administrator's password). A service that
  restarts the others when they stop (a watcher) is stopped first. If a service's process is still
  running 3 seconds after the last stop, it is ended. Each process is named by its ID, and only
  while that ID still belongs to the program's file. The command line holds only names built into
  Lightswitch and those IDs (see
  [How Lightswitch uses administrator rights](HOW-IT-USES-RIGHTS.md#what-it-starts)).
- Nothing is uninstalled, disabled or reconfigured. The services start again when Windows restarts,
  and a program when you start it again. To keep a service from starting, set its Startup type to
  Manual in Windows' Services.
- Afterwards Lightswitch looks for every device again. The status shows what was closed, whether the
  UAC prompt was refused, and whether something didn't stop or started again by itself within 10
  seconds. Lightswitch doesn't try again.

| Program | May hold | **Close them** | What to do otherwise |
|---|---|---|---|
| Corsair iCUE | Corsair devices, memory and coolers | No: it also runs fan curves, pump settings and macros | Quit iCUE from its tray icon, or turn off its control of those devices, then Rescan |
| ASUS Armoury Crate | ASUS motherboard, graphics card and memory lighting, ROG devices | No: it also keeps fan profiles and performance modes | Turn off its lighting (Aura Sync), or quit Armoury Crate and its LightingService, then Rescan |
| MSI Center / Mystic Light | MSI motherboard, graphics card and memory lighting | No: it also keeps fan and performance settings | Remove or turn off Mystic Light in MSI Center, or quit it, then Rescan |
| GIGABYTE Control Center / RGB Fusion | Gigabyte and Aorus motherboard, graphics card and memory lighting | No: it also keeps fan settings | Turn off RGB Fusion, or quit Control Center, then Rescan |
| ASRock Polychrome RGB | ASRock motherboard lighting | No: it is found only by a part of its file name | Quit it, then Rescan |
| Razer Synapse | Razer keyboards, mice, mats and headsets | No: it also keeps button assignments, DPI and macros, and the Chroma SDK route needs its services | Lightswitch's own Razer driver works alongside it, so it is named only in Chroma SDK mode, when the devices' lock has been held for 10 s or more: quit Synapse and start it again, or check **Drive Razer devices directly** in Lighting setup |
| Logitech G HUB | Logitech keyboards, mice and headsets | No: it also keeps profiles, DPI and macros | Quit G HUB, or turn its lighting off for those devices, then Rescan |
| SteelSeries GG | SteelSeries keyboards, mice and headsets | No: it also keeps profiles and macros | Quit SteelSeries GG (or its Engine/Prism lighting), then Rescan |
| NZXT CAM | NZXT coolers, fans, hubs and cases | No: it also runs fan and pump curves | Quit NZXT CAM, then Rescan |
| Lian Li L-Connect | Lian Li fans, Strimers and the Universal Screen | Yes, because it keeps the wireless receiver and the screen to itself: its windows (`L-Connect 3.exe` and its editors) and its two services, L-Connect Service Watcher first, then L-Connect Service. L-Connect's fan and pump curves stop with it, and the fans don't follow them until it runs again | **Close them** |
| Alienware Command Center | Alienware monitor and PC lighting | No: it also keeps thermal and power profiles, and its key file is what the AW2725QF needs | Turn its lighting (AlienFX) off for those devices, or quit it, then Rescan |
| SignalRGB | Any device it supports | Yes: `SignalRgb.exe`, `SignalRgbLauncher.exe` and, while one of them runs, its background service (`SignalRgbService.exe`) | **Close them** |

**Close them** was tried with stand-ins, not with the real L-Connect or SignalRGB.

If only a program's background services are running and it has no **Close them** button, open the
program, turn off its control of those devices, then Rescan.

Lightswitch recognizes these programs by their full file names and the names of their Windows
services, ignoring case (ASRock Polychrome only by a part of its file name). A program file counts
as a window only in your own Windows session. A program that runs under another name isn't detected,
so the Lighting page can't warn about it.

## Reading a self-test report

Run the self-test from the menu (Help and troubleshooting > Run the self-test) or from a Command
Prompt, as described in the [guide](GUIDE.md#sending-a-self-test-report). The report is a plain text
file, `selftest.txt`. The self-test only reads. It sends nothing to any device, and it doesn't
change brightness or settings. (`--selftest-full` adds a brightness write test, which isn't needed
for a device report.)

The report has these parts, top to bottom:

1. **Windows and theme:** the Windows build, dark or light mode, HDR status.
2. **Displays:** each display, whether it supports HDR, and its SDR brightness level.
3. **DDC/CI and brightness:** each monitor's answers over DDC/CI, and the brightness method chosen
   for it.
4. **Lighting drivers:** whether Razer's device lock was busy, and the monitors as NVIDIA's driver
   sees them.
5. **Lighting**, written twice: right away, and again 15 seconds later, when OpenRGB has had time to
   answer. This is the part that matters for a device report. It looks like this:

   ```
   Lighting (read only: nothing was sent to any device):
     Master switch: off
     OpenRGB: 4 devices (installed=1 service=1 connected=1)
     Razer: driven by Lightswitch's own driver
     Lian Li: Released
     Windows Dynamic Lighting: off
     Vendor lighting programs running:
       - Razer Synapse (found as RazerAppEngine.exe; a window; advice only): may hold Razer keyboards, mice, mats and headsets
     Devices found: 14
     - ENE DRAM
         backend: OpenRGB | type: DRAM | group: Memory | id: ffd54f87
         LEDs: 8 | direct control: yes | switch: off
         vendor program that may hold it: none running
         zone 'DRAM': group Memory, 8 LEDs, linear, turn off
   ```

   - `OpenRGB:` how many devices OpenRGB reported, and whether OpenRGB is installed, running as a
     service, and connected. If your device should come through OpenRGB and this line shows 0
     devices or `connected=0`, look at OpenRGB first.
   - `Vendor lighting programs running:` programs that may hold your device.
   - For each device: the route (`backend`), the type the device or OpenRGB reported, its group, a
     short code instead of its serial number or USB path (`id`), its LED count, whether it can be
     set LED by LED (`direct control`; if not, its built-in modes are listed), its switch, and any
     `state` or `note` line explaining a problem.
   - For each zone: its group, LED count, layout and switch.
6. **Sensor helper (Memory temperatures and CPU fan):** whether `lsw-sensors.exe` is present
   (installed version only), whether Memory temperatures and CPU fan is on, and the helper's last
   memory reading and motherboard reading. The motherboard reading has the sensor chip ID and port,
   each fan header's speed and control value (percent), which one is the CPU fan and which the pump
   header, each temperature input and which is the CPU's, or the reason there is none. This part
   also shows whether fan control is locked, and if not, what it's doing and its last events.

   The helper reads the motherboard on boards with an ITE Super I/O chip (IT8613E, IT8620E, IT8625E,
   IT8628E, IT8631E, IT8638E, IT8686E, IT8688E, IT8689E, IT8696E, IT8721F, IT8728F, IT8771E,
   IT8772E) or a Nuvoton one (NCT6776, NCT6779, NCT6791 to NCT6793, NCT6795 to NCT6799, NCT6683,
   NCT6686, NCT6687; tried with simulated chips only), with PawnIO and OpenRGB's `LpcIO.bin`
   installed (the IT8771E without control values). On ITE boards the CPU input is known for the 138
   board names in LibreHardwareMonitor's table of those chips (128 Gigabyte boards up to Z790, B650,
   X870 and X870E, and a few ASUS, Biostar, ECS and Shuttle ones), and the pump header for the 69 of
   them that have one. For other ITE boards the helper gives the fan speeds and percentages but no
   CPU temperature or pump. On other boards the CPU fan needs LibreHardwareMonitor or Open Hardware
   Monitor running, and the CPU temperature needs one of those or MSI Afterburner.
7. **The end of Lightswitch's log.**

Every line of the report, including the log's lines, goes through one filter before it is written.
The filter replaces:

- user names, the account name, the PC name and the domain (of any length, wherever they stand as a
  word)
- home network addresses and `.local` names
- paths in your user folders, in their long and short (`JOHNSM~1`) forms, and any other
  `\Users\<name>`
- account SIDs (`S-1-5-...`)
- network (MAC) addresses
- serial numbers
- USB instance IDs (`USB\VID_1532&PID_0083\<id>`: only the vendor and product ID stay) and USB port
  locations
- HID and other device paths (only `VID_xxxx&PID_xxxx` stays)
- display device paths (only the monitor's model code stays, such as `<display DELA1CE>`)

The `id` of each device is a short code made from its serial number, and it can't be turned back
into the serial number. Smart lights are listed by kind, never by name. Display names and monitor
models stay in because they are needed. Read the file before you share it.

The preview pictures (`selftest-*.png`) are drawn off screen. They show Lightswitch's flyout and
nothing else that was on your screen.

If a device is missing from the report altogether, mention that in the issue, with its exact model
name and how it's connected (USB, wireless receiver, motherboard header).
