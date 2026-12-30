# Lightswitch

Lightswitch puts an HDR switch, a brightness slider for every display, a Night light switch,
audio controls and your PC's RGB lighting behind one tray icon. It can also control the smart
lights in your room and show a live stats page on a small USB display.

It's free and open source. You don't need an account, and there are no ads or tracking. It only
connects to the internet to look for a new version, either when you ask it to or once a week if you
turn that on ([details](#what-it-connects-to)).
Version 0.13 is a beta, tested on one PC. [Download it](#download-and-install).

<p>
  <a href="docs/images/display-page-dark.png"><img src="docs/images/display-page-dark.png" height="220" align="top" alt="The Display page: each monitor with its brightness slider, and the HDR, Night light and Lighting switches"></a>
  <a href="docs/images/lighting-page-dark.png"><img src="docs/images/lighting-page-top-dark.png" height="220" align="top" alt="The Lighting page: colors, effects and the first group of devices"></a>
  <a href="docs/images/lighting-setup.png"><img src="docs/images/lighting-setup.png" height="220" align="top" alt="The Lighting setup window: every device and zone with its switch and LED count"></a>
</p>

The Lighting page and Lighting setup pictures were taken on the developer's own PC.

## What it does

- **HDR switch.** Turn HDR on or off in the flyout (the panel that opens when you click the tray
  icon) or by middle-clicking the icon. **HDR for programs** turns HDR on while a program you list
  is running.
- **Brightness for every display.** Works with laptop screens and most monitors. Monitors need
  DDC/CI, a setting in the monitor's own menu that is usually on. Use one slider per display or one
  for all of them.
- **Night light switch** for the Night light built into Windows.
- **Audio in the tray.** Volume, mute, default devices (remembered when they reconnect), per-app
  device routing, enhancements, spatial sound and each app's volume. Use it in the flyout or give it
  its own tray icon.
- **RGB lighting in one place.** All your devices are grouped by type, each with its own switch and
  color. There are nine effects, including **Screen** (follows the display) and **Heat** (follows
  the GPU or CPU temperature).
- **Music effects.** **Beat** and **Spectrum** follow whatever is playing on the PC, from any app.
- **Key colors.** Give individual keys or LEDs their own color.
- **Smart lights.** Control WLED, Philips Hue, Nanoleaf and Govee lights on your home network
  without a cloud service. So far this has only been tried with simulated lights.
- **Scenes.** Use the nine ready-made scenes or create your own. A scene can change your lighting,
  your displays (brightness and HDR) and your sound (playback device and volume), or just one of
  them. Start them from the menu, at a set
  time or on an event (a program starting or closing, the PC locking or unlocking, or an audio
  device connecting).
- **Lights out.** The lights turn off when the PC is locked or asleep or the displays turn off, and
  come back on when you return. They also stay off after you sign out or shut down.
- **Hotkeys** for lighting, HDR, scenes and microphone mute that work in every program.
- **Small USB display.** Show a picture, a GIF or a live stats page.
- **Export and import** all your settings as one text file.
- **Clean exit.** When you quit, each device goes back to its own software.
- **`lsw` command** for scripts: `lsw hdr on`, `lsw scene "Warm white"`, `lsw lights off`,
  `lsw display brightness 60`, `lsw audio volume 30`, `lsw status all`.
- **Fan control (Beta)**, off by default, sets the CPU and case fans by temperature on some
  motherboards. So far this has only been tried on simulated hardware.
- **Screen readers** such as Narrator and NVDA can read and use the flyout.

<p>
  <a href="docs/images/audio-page-dark.png"><img src="docs/images/audio-page-top-dark.png" height="260" align="top" alt="The Audio page: the output volume, Enhancements, Spatial sound and the output devices, with the default one marked"></a>
  <a href="docs/images/audio-page-dark.png"><img src="docs/images/audio-mixer-dark.png" height="260" align="top" alt="The volume mixer on the Audio page: a slider for each app playing sound, and System sounds"></a>
  <a href="docs/images/lighting-own-icon-dark.png"><img src="docs/images/lighting-own-icon-dark.png" height="260" align="top" alt="The Lighting page opened from its own tray icon, with Back into Lightswitch at the bottom"></a>
  <a href="docs/images/key-colors-dark.png"><img src="docs/images/key-colors-dark.png" height="260" align="top" alt="The Key colors window: a keyboard with individual keys in their own colors"></a>
</p>

The Audio page with its volume mixer, the Lighting page and the Key colors window. Audio and Lighting
can each have their own tray icon. Turn the mouse wheel over an icon to change the volume, the
lighting or the brightness of the displays.

<img src="docs/images/stats-page.jpg" width="700" alt="The stats page on a small USB display, with sample readings: clock, CPU, graphics card, memory and network">

The stats page, with sample readings.

## Download and install

Get it from the [Releases page](../../releases/latest). You need 64-bit Windows 10 (version 1803 or
newer) or Windows 11.

- **`Lightswitch-<version>-Setup.exe`** is the one to get if you're not sure. It installs for all
  users and asks for administrator rights once. It upgrades an earlier version in place.
- **`Lightswitch-<version>-portable.zip`** doesn't need installing. Extract all its files to a folder
  and run `Lightswitch.exe`. The only thing it lacks is the sensor helper, which reads the memory and
  motherboard sensors for the stats page and resets the display's USB port when the screen loses its
  USB connection.

**Windows may warn you.** The files are signed from 0.12.1 on, but SmartScreen can still show
"Windows protected your PC" until enough people have used a new version. Click **More info**, then
**Run anyway**. Windows shows the person behind Overbuilt Works as the publisher
([why](docs/CODE-SIGNING-POLICY.md#who-the-signature-names-and-what-updates-check)). Your browser may
hold back the download for the same reason. In Edge, choose **Keep** in the download's **…** menu.

To check a file, run `Get-FileHash .\Lightswitch-<version>-Setup.exe` in PowerShell and compare the
result with `SHA256SUMS.txt` on the release page. You can also [build it yourself](docs/BUILDING.md).

To update, choose **Check for updates** in the menu, under **Help and troubleshooting**. It shows
what's new and can install it. Lightswitch only checks automatically if you turn on **Tell me about
new versions**. [How to update](docs/GUIDE.md#install-and-update).

## First start

Lightswitch sits in the notification area next to the clock. Its icon is a yellow sun while HDR is on
and gray otherwise. Windows 11 puts it behind the **^** arrow at first; drag it onto the taskbar to
keep it visible.

- **Click** it for the brightness sliders, sound and lighting.
- **Turn the mouse wheel** over it to change the brightness of all displays together.
- **Right-click** it for the menu.
- **Middle-click** it to turn HDR on or off, if your PC has an HDR display.

**Nothing changes until you turn it on.** At first every lighting switch is off and each device keeps
its own lighting. Turn on the ones you want Lightswitch to control.

The [guide](docs/GUIDE.md) explains every page and setting.

## What it works with

The HDR switch works with any HDR display, and the brightness sliders work with laptop screens and
with monitors that have DDC/CI turned on. Lighting works through Windows Dynamic Lighting, through
[OpenRGB](https://openrgb.org), and through Lightswitch's own drivers for some Razer, Lian Li and
Alienware devices and for WLED, Philips Hue, Nanoleaf and Govee lights. That covers most brands.
Check yours in [docs/DEVICES.md](docs/DEVICES.md).

**Tested during development:**

- **Razer:** BlackWidow V4 Pro, Mouse Dock Pro, Strider Chroma, Pro Type Ergo, Viper V3 Pro
  (through its wireless dongle), Basilisk V3 Pro
- **Alienware:** AW3225QF and AW2725QF monitors (lighting and brightness; the AW2725QF needs a
  key file from Alienware Command Center)
- **Lian Li:** Strimer Wireless with the SL V3 wireless receiver, and the 8.8 inch Universal
  Screen (its LED ring and its LCD)
- **Through OpenRGB:** a Gigabyte X870E Aorus Pro Ice motherboard, G.SKILL DDR5 memory and a
  Gigabyte GeForce RTX 5080 graphics card

**Tried with simulated devices only:** the smart lights, several Lian Li receivers or Universal
Screens on one PC, and the sensor helper on motherboards with a Nuvoton chip, on Intel PCs' memory and
on DDR4. **Key colors** has only been used on one keyboard, and **Beat** and **Spectrum** have only
been tried with a test beat. If you have any of these, please report how it goes. Hearing that
something works helps as much as hearing that it doesn't.

OpenRGB is a separate project and is not included. The Lighting page offers to install it when it's
needed. Lightswitch is not affiliated with or endorsed by OpenRGB. If you find Lightswitch useful,
please consider supporting OpenRGB, whose developers do the device work.

## If a device does not work

1. **Close other lighting programs** (iCUE, Armoury Crate, Synapse, L-Connect, SignalRGB). This is the
   most common cause, because they compete with Lightswitch for the device. The Lighting page shows
   which ones are running.
2. **Try it in OpenRGB.** Quit Lightswitch and open OpenRGB. If the device doesn't work there either,
   report it to [OpenRGB](https://gitlab.com/CalcProgrammer1/OpenRGB/-/work_items).
3. **Send a self-test report.** Click the gear, then **Run the self-test**. The test only reads, so
   it changes nothing on your devices. Look through `selftest.txt`, then attach it to a
   [device report](../../issues/new/choose).
   [More on the self-test](docs/GUIDE.md#sending-a-self-test-report).

## What it connects to

- **Nothing outside your PC by default.** If you use OpenRGB, Lightswitch talks to it on this PC.
- **GitHub**, when you choose **Check for updates** or **Update now**. A signed copy then also has
  Windows check that the signing certificate wasn't revoked. If you turn on **Tell me about new
  versions**, Lightswitch also checks GitHub once a week. That setting is off at first.
- **Your smart lights**, on your home network only, after you press **Find smart lights** or enter
  an address. From then on it talks to the lights you added, as long as they're turned on in
  Lightswitch.

It sends nothing about you or your PC, and there are no usage statistics or crash reports. Lightswitch
only opens web pages in your browser or downloads OpenRGB (with Windows' winget) when you click to do
so. The full list is in [HOW-IT-USES-RIGHTS.md](docs/HOW-IT-USES-RIGHTS.md#what-it-connects-to).

When you change a microphone's volume on the Audio page, Lightswitch listens to it for 30 seconds to
show you its level. Windows shows that Lightswitch is using your microphone during that time. It
records nothing, and it stops when you close the page.

## Administrator rights

Lightswitch itself never runs with administrator rights. The following do ask for them:

- the installer (also when **Update now** starts it) and the uninstaller;
- **Memory temperatures and CPU fan**, an optional sensor helper (installed copy only), when you
  turn it on or off, and **Fan control (Beta)** when you turn it on or off or choose a fan mode;
- **Reconnect** for the USB display, **Restart OpenRGB** when OpenRGB runs as a service, and
  **Close them** when a lighting program runs as services or with administrator rights, every time you
  use them;
- **Install OpenRGB**, through winget, which asks for its own rights.

For details, see [docs/HOW-IT-USES-RIGHTS.md](docs/HOW-IT-USES-RIGHTS.md). To report a security
problem, see [SECURITY.md](SECURITY.md).

## Remove it

- **Installed:** Settings > Apps > Installed apps > Lightswitch > Uninstall.
- **Portable:** uncheck **Start when signing in** if you checked it, quit, and delete the folder.

Your settings and the log stay on the PC either way.
[How to remove those too](docs/GUIDE.md#removing-it).

## Credits

Lightswitch builds on other people's work, mainly:

- [OpenRGB](https://openrgb.org): device support for most hardware, the Alienware AW3423DWF
  login, and the protocol Lightswitch uses to talk to it.
- [openrgb-wireless-strimer-plugin](https://github.com/dejaeghered/openrgb-wireless-strimer-plugin)
  by dejaeghered: the Lian Li wireless receiver code.
- [lian-li-linux](https://github.com/sgtaziz/lian-li-linux) by sgtaziz: the Universal Screen
  protocol.
- [OpenRazer](https://github.com/openrazer/openrazer): the Razer protocol.
- [libusb](https://libusb.info) and [tinyuz](https://github.com/sisong/tinyuz).

The full list is in [CREDITS.md](CREDITS.md). License texts of the parts shipped with the program
are in [THIRD-PARTY-NOTICES.txt](THIRD-PARTY-NOTICES.txt).

## Code signing policy

Releases from 0.12.1 on are signed with Microsoft's Azure Artifact Signing. The programs are built by
this repository's GitHub Actions workflow, from the public source, on GitHub-hosted runners.
Overbuilt Works is the author, reviewer and approver. This program will not transfer any information
to other networked systems unless specifically requested by the user or the person installing or
operating it. The full policy, including what was checked, is in
[docs/CODE-SIGNING-POLICY.md](docs/CODE-SIGNING-POLICY.md). For earlier, unsigned versions, see
[docs/UNSIGNED-BUILDS.md](docs/UNSIGNED-BUILDS.md).

## License

Lightswitch is free software under the GNU General Public License, version 3 or (at your option)
any later version. See [LICENSE](LICENSE).

Contributions are welcome. See [CONTRIBUTING.md](CONTRIBUTING.md) for how to help and
[CHANGELOG.md](CHANGELOG.md) for what changed in each version.

## Support and contact

Lightswitch is free and made by [Overbuilt Works](https://overbuiltworks.com). If you have a question
or a problem, [open an issue](https://github.com/OverbuiltWorks/lightswitch/issues) or write to
support@overbuiltworks.com.
