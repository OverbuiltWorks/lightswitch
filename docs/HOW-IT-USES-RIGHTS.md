# How Lightswitch uses administrator rights

Lightswitch talks to hardware, so it's fair to ask what it can do on your PC. This page explains
which parts run with which rights and why, what the program writes and where, and what it connects
to. To report a security problem, see [SECURITY.md](../SECURITY.md).

## The short version

- `Lightswitch.exe` (the tray program) and `lsw.exe` (the command-line tool) **never run with
  administrator rights**. Their manifests don't request any (`asInvoker`), and if you start
  `Lightswitch.exe` with "Run as administrator", it starts itself again without them and exits.
- The only feature that needs administrator rights is **Memory temperatures and CPU fan**. The tray
  program doesn't do this itself. A small separate helper, `lsw-sensors.exe`, reads the memory
  modules' temperature sensors and, from the motherboard's ITE or Nuvoton sensor chip, the fan
  speeds, the fans' control values and the temperature inputs (including the CPU's), and publishes
  the numbers. It never sets a fan's speed unless you turned on **Fan control (Beta)** and chose
  Quieter or Cooler (see [Fan control](#fan-control-beta-off-by-default)). It has one other job. When a Lian Li
  Universal Screen drops off USB, it resets the one USB port the screen is connected to. It finds
  that port itself, and nobody can specify one for it (see below). The helper is off by default,
  comes only with the installed version, and asks for rights once (one UAC prompt) when you turn it
  on or off.
- Three buttons ask for administrator rights each time you press them. They run Windows' own tools
  in System32 with arguments that only Lightswitch sets: **Restart OpenRGB** when OpenRGB runs as a
  service, **Reconnect** for the Universal Screen, and **Close them** when a lighting program it
  closes runs as Windows services (see [What it starts](#what-it-starts)).
- **Update now**, in an installed copy, asks for administrator rights to run the new version's
  installer, after its checks.
- By itself, Lightswitch connects to nothing outside your PC. On the PC it connects only to OpenRGB
  (127.0.0.1) and Nova Lite's volume pipe. It asks GitHub for the latest release when you choose
  **Check for updates**, or once a week while **Tell me about new versions** is checked (off at
  first), and **Update now** downloads from there. If you add smart lights, it talks to those on
  your home network. The details are under [What it connects to](#what-it-connects-to).
- If you confirm the OpenRGB install, Windows' package manager (winget) downloads it. **Full guide**
  in the menu opens a page on github.com in your browser, only when you click it.
- Lightswitch sends nothing to a lighting device until you switch that device on.

## Why the tray program never has the rights

A tray program reads a lot that any program you run can change: your settings in the registry, your
environment, the pictures you choose for the Universal Screen, a settings file you import, and
whatever answers on OpenRGB's local port, from GitHub or on your home network. If the tray program
ran as administrator, a bug in reading any of that could give administrator rights to whatever wrote
it, at every sign-in. So the tray program does everything with your rights, and a helper that reads
none of those things does the one job that needs more.

## What runs with which rights

| What | Rights | Why |
|---|---|---|
| `Lightswitch.exe` | Yours, always | HDR, brightness, lighting, the stats page, hotkeys, HDR for programs, lights out and the settings file need no more |
| `lsw.exe` | Yours | Switching HDR needs no more, and the running tray program does the lighting |
| `lsw-sensors.exe run` | SYSTEM, started by the scheduled task "Lightswitch memory sensors" | Reading the memory modules' sensors and the motherboard's sensor chip goes through PawnIO, which accepts only administrators; resetting a USB port needs administrator rights |
| `lsw-sensors.exe look` | Yours | Prints which port of the Universal Screen the helper would reset now, and why; reads only Windows' device list and the helper's note of the screen's port in HKLM (`HKLM\SOFTWARE\Lightswitch\ScreenPort`) |
| `lsw-sensors.exe install` / `uninstall` | Administrator, one UAC prompt, when you check or uncheck **Memory temperatures and CPU fan** | Creating or deleting a machine-wide scheduled task needs it |
| `lsw-sensors.exe fans-status` | Yours | Prints the state of fan control; reads only HKLM |
| `lsw-sensors.exe fans-unlock` / `fans-lock` | Administrator, one UAC prompt when you turn **Fan control (Beta)** on or off | Allows fan control on this PC, or locks it again; the lock is in HKLM |
| `lsw-sensors.exe fans-board` / `fans-quieter` / `fans-cooler` | Administrator, one UAC prompt when you choose it in the menu (shown only when unlocked) | Creating and removing a Windows service needs it |
| `lsw-sensors.exe fans-service`, `fans-worker` | SYSTEM, the service "Lightswitch fans"; exists only while Quieter or Cooler is chosen | Setting a fan goes through PawnIO |
| The installer (also when **Update now** starts it) and the uninstaller | Administrator (one UAC prompt) | They write to Program Files and to the machine's list of installed programs |
| "Restart OpenRGB", when OpenRGB runs as a Windows service | Administrator, one UAC prompt each time you press it | Stopping and starting a service needs it |
| "Reconnect" for the Universal Screen | Administrator, one UAC prompt each time you press it | Restarting a USB hub needs it |
| "Close them", when what it closes includes a Windows service or a window running with administrator rights | Administrator, one UAC prompt each time you confirm it | Stopping another program's service, or ending a program that has administrator rights, needs it. Windows of programs you run are closed with your rights, without a prompt |

**Commands `lsw` can send to the tray program.** For everything but HDR, `lsw` sends the running
Lightswitch one Windows message (`WM_COPYDATA`) in a fixed form: which command, a number from 0 to
100, and the name of a scene, a display or a playback device. The commands are a scene, the lights,
their brightness, the displays' brightness, the playback device, its volume and mute, the monitors,
and lists and states of these. Fan control isn't among them. Lightswitch refuses
anything else. The message never contains a path, a program or a setting. Windows accepts it only
from programs that run on the same desktop with at least the same rights, so a web page or a
sandboxed app can't send it. Another program of yours could change these things this way, and nothing
more. No network port is opened.

### Memory temperatures and CPU fan: the helper

The stats page of the Lian Li Universal Screen shows these values, and the **Heat** effect uses
them. The helper reads them through [PawnIO](https://pawnio.eu), a separately installed driver, with
PawnIO modules that OpenRGB ships. Intel chipsets, DDR4 modules, Nuvoton chips and the CPU's own
sensor were tried with simulated hardware only.

- **Memory modules:** DDR5's sensor hub (SPD5118), and DDR4 modules whose SPD lists a sensor (JEDEC
  JC-42.4) and whose sensor answers with a known maker's ID. The helper reads the bus (the SMBus)
  with `SmbusPIIX4.bin` (AMD) or `SmbusI801.bin` (Intel). Each of the two refuses to load on the
  other's chipset. The helper only reads.
- **ITE chips:** The CPU fan, the pump and the CPU's temperature sensor are wired to the
  motherboard. Its sensor chip (the "Super I/O") measures the speed on every fan header, drives each
  header's fan control (its PWM duty) and reads several temperature inputs. On boards with an ITE
  chip the helper reads all three with the LPC module (`LpcIO.bin`), the same file
  LibreHardwareMonitor ships. The ITE chips it reads are IT8613E, IT8620E, IT8625E, IT8628E,
  IT8631E, IT8638E, IT8686E, IT8688E, IT8689E, IT8696E, IT8721F, IT8728F, IT8771E and IT8772E, as
  the motherboard's first chip at port 0x2E. The helper doesn't publish the IT8771E's control
  values, because LibreHardwareMonitor and Linux's driver disagree about where that chip keeps them.
- **Nuvoton chips** (NCT6776, NCT6779, NCT6791 to NCT6793, NCT6795 to NCT6799, NCT6683, NCT6686 and
  NCT6687) are looked for only if no ITE chip answered, at port 0x2E and then 0x4E. A chip counts
  when its ID is one of those listed, its monitoring part is turned on, its address reads the same
  twice, and its vendor's mark is right. Its registers are in banks, so to read one the helper
  writes the bank register (NCT6775 family) or the page and index (NCT668x). It restores the bank
  before it releases the lock. Some firmware shuts the chip's ports. The helper opens them for each
  reading and shuts them again. It writes nothing else. A table from LibreHardwareMonitor names the
  CPU fan for 83 boards (`lsw-sensors/nuvoton-boards.inc`, MPL-2.0). On others the helper uses the
  chip's usual input.
- **The CPU's own sensor** is read only if the motherboard's chip gives no CPU temperature, and only
  if `AMDFamily17.bin` or `IntelMSR.bin` is beside the helper or in OpenRGB's folder. The reading is
  AMD's control temperature or Intel's package temperature. The helper only reads.
- **Finding the CPU's headers and sensor:** On ITE boards, LibreHardwareMonitor's table of boards
  with these chips identifies the CPU fan's header, the CPU's second header (CPU_OPT, where an AIO
  pump usually sits) and the CPU's temperature input. The helper matches it by the maker and board
  name the BIOS reports. The table holds 138 board names: 128 Gigabyte boards from the P67/H67
  generation to Z790, B650, X870 and X870E (no B760, B850 or Z890), 6 ASUS, 2 Biostar, 1 ECS and 1
  Shuttle. For each of them the CPU's temperature input is known, and the second CPU header for the
  69 that have one (the X870E AORUS PRO ICE: CPU fan on the first header, the second CPU header on
  the fifth, the CPU on the third input). On a board that isn't in the table, the helper takes the
  first header as the CPU fan and gives no pump header and no CPU temperature. The table is
  LibreHardwareMonitor's, reduced to indexes, and stays under its license, the MPL-2.0
  (`lsw-sensors/boards.inc`).
- **Control values:** A fan's control value is shown only while software (FanControl, say) or a
  fixed setting runs that fan. While the board's own automatic curve runs it, the helper, like
  LibreHardwareMonitor, reports no value. It also reports none for fan outputs 1 to 3 of the chips
  with an ON/OFF mode (IT8620E, IT8628E, IT8689E, IT8721F, IT8728F, IT8772E) while that mode runs
  them at full speed (register 0x13, as Linux's driver reads it).
- **Other chips:** Boards with a Fintek or other chip still need LibreHardwareMonitor or Open
  Hardware Monitor running for the CPU fan and the CPU temperature (MSI Afterburner also gives the
  CPU temperature).

**Turning it on.** Check **Memory temperatures and CPU fan** in the menu. Lightswitch first checks
that only administrators can change `lsw-sensors.exe` and every folder above it (see "The permission
check" below). It then starts `lsw-sensors.exe install` through one UAC prompt, with nothing else on
the command line. It uses the final path that the check resolved and approved, never a path built
again afterwards, so a link the tray program was started through can't be pointed elsewhere before
the prompt. The helper repeats the same check and then:

- registers the scheduled task **Lightswitch memory sensors** (root folder of the Task Scheduler):
  run as SYSTEM, highest run level, started at any user's sign-in, no time limit, not stopped on
  battery, one copy at a time, running `"<install folder>\lsw-sensors.exe" run` with the System32
  folder as its working folder.
- writes `HKLM\SOFTWARE\Lightswitch`, `MemorySensors` = 1. Only administrators can write there, and
  the tray program reads it to show the check mark. If the value can't be written, the helper
  removes the task again before it has run, and the tray program tells you the setting stays off
  (or, if the task couldn't be removed either, that it is registered and to choose the setting
  again).
- starts the task immediately, so the readings appear within a few seconds.

**Turning it off.** Uncheck it. One UAC prompt starts `lsw-sensors.exe uninstall`, which stops the
task, waits up to five seconds for the helper to end, deletes the task and, once the Task Scheduler
no longer finds it, deletes the HKLM value. If the task can't be removed, the value stays, so the
menu still shows the setting checked, and the tray program tells you it's still on. It reports the
setting as changed only when the helper ended with success and the HKLM value agrees.

**Where the setting is stored.** Only in that task and that HKLM value. Nothing in your user
registry or your files can turn it on.

**Everything the helper does.** Once it runs, it loads PawnIO's library from
`%ProgramFiles%\PawnIO\PawnIOLib.dll`, and each module (those named above) from its own folder or
from `%ProgramFiles%\OpenRGB\`. It loads each file only after the permission check has passed for
it, and by the final path the check approved (`%ProgramFiles%` read from the machine's registry, not
from the environment). The two readings are independent. Each has its own PawnIO handle and its own
lock, and either works when the other can't (no memory sensors, no known chip, a module missing).
Every five seconds the helper:

- takes the SMBus lock that every sensor program on Windows shares
  (`Global\Access_SMBUS.HTP.Method`), reads each memory module's temperature and releases the lock;
- takes the ISA bus lock that LibreHardwareMonitor, FanControl and PawnIO's LPC module use for the
  sensor chip (`Global\Access_ISABUS.HTP.Method`, waiting at most 50 ms and skipping the round if
  another program holds it), reads the chip's fan counters, its fan controls' values and its
  temperature inputs, and releases the lock;
- publishes the numbers;
- looks in HKLM for a note from fan control about fans to restore (see
  [Fan control](#fan-control-beta-off-by-default)). Without fan control there is none;
- every 30 seconds, looks at Windows' device list for the Universal Screen (see "The Universal
  Screen's USB port" below) and, only when it has dropped off USB, resets its port on the schedule
  there.

If a program ended while holding a lock (an abandoned lock), the helper treats the lock as acquired.
It always releases a lock, and it never touches a bus without its lock.

The helper looks for an ITE chip once after each start and writes only what is needed to find it, as
LibreHardwareMonitor does. That is the chip's configuration key to port 0x2E, its logical-device
select (which the helper then restores), the configuration exit, and register numbers to the chip's
index port. For the readings, it writes a register number to the environment controller's index port
and reads the value from its data port, for each fan counter, each fan control and each temperature
input. For a reading, it never writes a fan control or PWM value, so it changes neither a fan's
speed nor how FanControl or the BIOS controls it. If it finds an ITE chip that isn't in the list, it
only takes it out of configuration mode again, as LibreHardwareMonitor does. If another maker's chip
answers with its ID, it gets one more byte, 0xAA, the configuration exit of SMSC/Microchip, Winbond,
Nuvoton and Fintek chips. The 0x55 bytes of ITE's key are SMSC's enter key, so such a chip may have
been put into configuration mode, and LibreHardwareMonitor's own detection ends with the same byte.
The helper doesn't query either kind of chip again until it next starts (at the next start of
Windows, or when you turn the setting off and on). To find the board in the table above, it reads
the motherboard's maker and model from `HKLM\HARDWARE\DESCRIPTION\System\BIOS` (written by Windows
at startup).

**What the helper does not do.** It reads nothing from any user's registry or environment and no
file from a folder users can write to. It takes no input. Its command line is one fixed word (`run`,
`install`, `uninstall`, `look`, or one of the words for fan control in the table above), and
anything else is refused. It writes no files (in the registry only its opt-in value, its note of the
screen's port and, once unlocked, what fan control keeps), sets no fan speed while fan control is
locked, opens no window, and makes no network connection. Apart from the screen's one USB port, it
changes no device. It never disables, restarts or re-enumerates a device, a hub, a root hub or a USB
controller. Windows' libraries come from System32 only: its imports are resolved from System32 only
(the program file tells Windows to do this), and `SetDefaultDllDirectories` limits later searches to
System32 before anything else runs. The only other library is PawnIO's, loaded by the full path the
permission check approved (above). COM is used only by `install` and `uninstall`, for the Task
Scheduler. `run` loads no COM, no shell and nothing from a user profile.

**What it publishes.** A block of 192 bytes in the memory section `Block` inside a private namespace
(`Lightswitch.MemorySensors`) whose boundary holds the SYSTEM account. Windows lets only a process
running as SYSTEM create that namespace, so no other account can take its names first and keep the
helper from starting. Only one copy runs at a time. The helper holds a mutex in the namespace for as
long as it runs, and no user may open it. If a new copy finds the namespace left by a copy that was
stopped (a reader may still hold it), it can take that mutex. It then knows the old copy is gone,
destroys the old namespace and makes a new one. Signed-in users may only look up names in the
namespace. SYSTEM and Administrators can write the section, and signed-in users can only read it.

The block holds a version, the number of modules, each module's temperature in tenths of a degree,
the time of the reading and a status; then the sensor chip's ID and port, each fan header's speed
and control value, which of them is the CPU fan and which the pump header, each temperature input
and which is the CPU's, their own time and a status. The last 64 bytes describe the screen's port
reset (waiting, resetting or given up; which case, which port, how many resets this outage, the last
one's time and result, when the screen came back). The layout is in
[`common/MemorySensors.h`](../common/MemorySensors.h).

Older and newer versions work together. The first 64 bytes keep the first helper's layout, so an
older Lightswitch reads its memory temperatures as before and sees no fan block. A newer Lightswitch
with an older helper finds no fan block and shows no fan speed from it. The control values and
temperatures came later than the speeds and are marked as present. A Lightswitch that knows only the
speeds reads those as before, and a newer one with a helper that wrote only the speeds has no
control values or temperatures from it. A Lightswitch from before the port reset maps only the first
128 bytes. A newer one with an older helper finds no such block and tells you what you can do
yourself.

The tray program treats the block as untrusted. It checks that the section belongs to SYSTEM or
Administrators and checks every field (version, size, count, value ranges, age) before it shows a
number.

**Without it.** The portable version has no helper, and **Not available on this PC** in the menu
tells you so. Without PawnIO, or on a PC whose memory has no such sensors, the stats page shows "--"
for the memory. Without `LpcIO.bin`, or on a board without one of the chips above, the CPU fan's
speed and control value come from LibreHardwareMonitor or Open Hardware Monitor if one of them is
running, and the CPU temperature from MSI Afterburner or one of those.

**The Universal Screen's USB port.** The screen sometimes drops off USB. Either the USB hub inside
it doesn't start after a power cut or a crash (Windows then lists an "Unknown USB Device" with a
problem code where the hub was), or its LCD drops off that hub. Resetting the USB port it's
connected to brings it back. The port goes down and comes back up, and Windows sets up the screen
again, as after a replug. That needs administrator rights, so the helper does it, on its own, while
Memory temperatures and CPU fan is on. The code is `lsw-sensors/screen-port.cpp`.

- *Which port.* The helper finds it itself in Windows' device tree, which only Windows' Plug and
  Play manager writes. The screen's hub is a USB hub `1A86:8091` that has or had the screen's LCD
  (`1CBE:A088`) or LED ring (`0416:8050`) on it, and nothing else on it now. Lian Li's wireless
  receiver uses a hub with the same IDs. That hub never had either part, and its own devices are on
  it, so it never counts, even when it is plugged in where the screen's hub once was and so takes
  that hub's old ID (a hub without a serial number is named by its place). The port is one of these:
  - The port where that hub was, when Windows lists a failed device there (`USB\VID_0000&PID_xxxx`,
    on the same parent hub and port number, with the same instance suffix), and no device other than
    the screen's parts and hubs and those listed as `USB\VID_0000` has arrived on that port since
    the hub last did. The helper compares their last arrival times in the device tree. If Windows
    has no arrival time for a device or for the screen's hub, that device doesn't count.
  - The hub's own port, when the hub is listed as failed.
  - The LCD's port on that hub, when the hub runs, the LCD is gone from it or failed, and nothing
    else is on that port.

  Failed means problem code 10 (could not start) or 43 (stopped answering). The hub whose port it is
  must be running. Every ID is compared whole, ignoring case, as Windows compares them. A PC on
  which no such hub was ever seen has no port to reset, and the helper does nothing.
- *When Windows forgets the screen.* Uninstalling the screen's entries in Device Manager (or
  `pnputil /remove-device`) deletes what ties the port to it. So the running helper keeps its own
  note of where the screen's hub was last seen, taken from Windows' entries only, in
  `HKLM\SOFTWARE\Lightswitch\ScreenPort` (see the table below). It uses the note only while Windows
  lists no hub of the screen at all, and then resets that port only for a failed device or a failed
  hub with the screen's hub's IDs on it, as above. If something else works on that port, the screen
  was moved or removed, and the helper deletes the note. `look` tells you when its output comes from
  the note.
- *What it never resets.* The helper does nothing about:
  - a device disabled in Device Manager, one without its driver, or one with any problem code other
    than 10 or 43
  - a port with something on it other than the screen's failed LCD (for example the screen in a
    firmware updater)
  - a port where Windows lists a screen's hub that is gone, once another device (not one listed as
    `USB\VID_0000`) has arrived there after that hub
  - a screen's ring that fails while its LCD runs (only the LCD's drop is handled)

  While a Universal Screen is on USB, the helper does nothing about the place of another one,
  because Windows goes on listing the port a screen was moved away from.
- *Two screens.* Once two Universal Screens were on USB at the same time, the helper knows both hubs
  and handles each separately, with its own port, its own schedule and its own limits. It remembers
  the two hubs in the same registry key (`Screens`). While a screen is on USB in a third place,
  which means one of them was moved, it does nothing about either.
- *What it sends.* One request, `IOCTL_USB_HUB_CYCLE_PORT`, for that port number, to that hub
  (opened by the device path Windows gives for it). It never restarts or re-enumerates a hub, a root
  hub or a controller, and in the LCD's case it never resets the hub's own port.
- *When.* It looks every 30 seconds. A failed device must have been failed for 15 seconds, so that
  Windows' own retries come first. A missing LCD must have been gone for a minute while its hub ran
  (Reconnect takes it away on purpose for a few seconds). Then the helper resets the port once. The
  next resets come 1, 5 and 15 minutes and every hour after the first, within the 24 hours from the
  start of the outage (time asleep not counted). After that there are none until the screen's hub
  runs again or the helper starts again. There are never more than 27 in any 24 hours for a screen,
  over all outages, until the helper starts again. The helper makes none if Windows has set up that
  hub or its controller again in the last two minutes (their last arrival time in the device tree),
  and after a wake from sleep it waits the 15 seconds or the minute again. The outage ends when the
  screen is back on USB. A port that stays empty after a reset doesn't end it, so if that port fails
  again later in the day, the same count continues.
- *What input it takes.* None. The tray program sends it nothing, and no file, registry value a user
  can write, environment variable or command line names a device to it. `lsw-sensors.exe look`,
  without administrator rights, prints which port it would reset right now and why, and resets
  nothing.
- *Why it is safe to offer.* The port is the screen's own, identified by its place next to the
  screen's hub, and nothing a user writes can move it. The worst the helper can do is reset the port
  where the screen's hub or LCD was while nothing working is on it, at most 27 times in any 24 hours
  (with two screens, each one's port). Each reset of a failed device can bring up Windows' "USB
  device not recognized" notice. The helper makes no resets while someone signed in has marked the
  screen as gone in Lightswitch. The tray program then holds the event
  `Global\Lightswitch.ScreenGone.{...}`, and the helper only checks whether it exists. Any program
  could make that event, but all it does is prevent the resets.

Lightswitch logs what the helper did and shows it on the Screen tab. If the helper isn't running, or
gave up, the log and the Screen tab tell you what you can do. Press **Reconnect**, which starts
Windows' own `pnputil.exe` through a UAC prompt to restart the screen's hub while it runs (see the
table below; if you say no at the prompt, nothing happens), or unplug and replug the screen's USB
cable or its power.

### Fan control (Beta, off by default)

The helper can also run the CPU fan and the case fans by the CPU's temperature. **It has run against a
simulated chip only, never on a real motherboard.** It takes two steps of yours, each behind a UAC
prompt, before any value that sets a fan is written:

1. **Fan control (Beta)…** in the settings menu, under **Experimental**, explains this and, after
   **Turn on**, starts `lsw-sensors.exe fans-unlock`. The helper looks at the chip and the board. If
   it knows them, it sets `HKLM\SOFTWARE\Lightswitch\Fans`, `Unlocked` = 1, and nothing else. If it
   doesn't, fan control stays locked. The tray program can't set that value: it has no rights to.
2. **Case and CPU fans** then appears in the same menu, with **Motherboard (BIOS)** chosen. **Quieter**
   or **Cooler** installs the service that sets the fans.

The helper checks the lock again itself each time it starts to run the fans, whoever asked. Choosing
**Fan control (Beta)…** again runs `fans-lock`: the fans go back to the board, and the service and the
settings are removed.

**What input it takes.** The choice is one of three fixed words on the helper's command line, behind
a UAC prompt. It is kept in HKLM as a number, 0 to 2. The tray program sends nothing to the service,
which reads no file and no user's registry. The curves are fixed in the program.

**Which fans.** Only on motherboards in the board table with an ITE chip, only the CPU fan and
headers the table names as plain case fans, and only while the board's own automatic control runs
them. It never controls the pump's header, or a header that isn't turning or turns as fast as a
pump.

**What is written.** For each such fan, two registers: its control (bit 7 off: manual) and its duty,
never below 30%. The previous values of both are first written to `Fans\Note` in HKLM and flushed to
the disk. To give a fan back to the board, the helper writes those two values, duty first, and reads
them back.

**Who gives them back.**

1. The worker, the process that sets the fans, gives them back when it is told to stop, before the
   PC sleeps or shuts down, at 90 °C, when the temperature can't be read for 6 seconds (no fan
   is set meanwhile) or hasn't changed for 5 minutes, when a fan stops, when any register isn't as it left it (another program,
   or the board), and when its guard has gone or shows no sign of life for 8 seconds.
2. The guard, the service's process, does it as soon as the worker has ended for any reason, or when
   the worker shows no sign of life for 8 seconds. In that case the guard ends it.
3. Windows' service manager starts the guard again if it was ended or crashed, and the first thing a
   guard does is restore the values in the note.
4. The sensor helper's reader looks at the note every 5 seconds and gives the fans back if nobody
   has looked after them for 20 seconds. It also undoes Lightswitch's values if another fan program,
   which found them when it started, restores them when it ends.

After overheating, the helper takes the fans again when the CPU is below 80 °C, checked after 1 to
10 minutes. After a temperature that didn't change for 5 minutes, it takes them again once the
temperature changes. After any other trouble it tries five times, and ten minutes of running well
reset that count. After three lost workers or five lost guards within ten minutes the board keeps
its fans until Windows starts again.

**What no software can do.** If Windows itself freezes, or if PawnIO's driver stops working while
the PC keeps running, the fans stay at the last speed they were given, at least 30%, until the PC is
restarted. The firmware then sets up the chip again. The CPU's own protection against heat is not
affected. If you start a fan program while Lightswitch runs the fans and close it only after
Lightswitch was uninstalled, it may leave a fan at such a speed. A restart fixes that too.

### The permission check

When Lightswitch decides that "only administrators can change" a file, it goes by the permissions
Windows enforces, not by the path. It opens the file and asks Windows for its final path (which
resolves junctions, links, short names and `..`). It then opens the file and every folder above it
up to the drive root by that final path, without following links, and reads their owners and access
lists. The file passes only if:

- it is on a local fixed drive, has a single name (no hard links), and no folder on the way is a
  link or mount point;
- every owner is SYSTEM, Administrators or TrustedInstaller;
- no other account may change the file, add or delete anything in the folder that holds it, or
  delete, rename or change the permissions of any folder above it.

(Permission to create a new folder in a folder above, which every signed-in user has in `C:\`,
doesn't count, because it can't replace anything on the path.) The tray program runs this check on
`lsw-sensors.exe` before it shows the UAC prompt. The helper runs it on itself before `install` and
before `run`, and on PawnIO's files before it loads them. The code is in
[`common/PathTrust.cpp`](../common/PathTrust.cpp).

The installer sets the install folder's access list explicitly (owner Administrators; SYSTEM and
Administrators full control; Users and app packages read and run), so the check passes there even if
the folder above had looser permissions.

### Started with "Run as administrator"

`Lightswitch.exe` checks its rights before anything else: the Administrators group in its token, and
the integrity level. If it was started with administrator rights, it asks Explorer (which runs as
you) to start it again, passing on at most `--autostart`, and exits.

If Explorer itself has administrator rights (User Account Control turned off, or the built-in
Administrator account), Lightswitch makes a token of its own without them: `CreateRestrictedToken`
with `LUA_TOKEN`, as User Account Control makes them, at medium integrity. It creates the new
process suspended, reads back its token, and lets it run only if the rights are gone. The new
process then checks itself once more. If any of that fails, it shows one message and exits. It never
tries a second time (the switch `--limited` marks the second process). If SYSTEM or a service
account starts Lightswitch with no ordinary desktop to hand over to, it only shows the message,
because such an account keeps its rights no matter what is removed. The diagnostics modes
(`--selftest`, `--render-*`) are started again the same way there. With User Account Control on,
they show the message.

A portable copy runs with the rights of whoever can write to its folder. If someone puts a library
next to `Lightswitch.exe` under the name of one it uses, Windows loads that library with the
program, before Lightswitch can check its rights. Don't start it with "Run as administrator" from a
folder that other accounts or programs can write to, such as Downloads.

## What it starts

| Program | When | How |
|---|---|---|
| `OpenRGB.exe --server --server-host 127.0.0.1` | Lighting is on, OpenRGB is installed under Program Files and no OpenRGB server is running | As you, with no window, listening on this PC only. Never started without `--server-host 127.0.0.1`. An OpenRGB too old for that option exits immediately, and Lightswitch may start it again only once its OpenRGB.exe changes (its server would otherwise listen on all networks). The log and the Lighting page tell you this. A server you start yourself is still used. Stopped when Lightswitch quits (at sign-out or shutdown Windows ends it). An OpenRGB found anywhere else is never started |
| `winget install --id OpenRGB.OpenRGB -e --source winget` | You press **Install OpenRGB** and confirm | As you, in its own console window, by its full path. winget asks for its own rights and terms |
| Your web browser, at Lightswitch's guide or its releases page on github.com, or at overbuiltworks.com | You click **Full guide** in the menu, **Release page** in the window of **Check for updates**, or the link in **About Lightswitch** | Through Windows' default browser, as you |
| `Lightswitch-<version>-Setup.exe /S`, the new version's installer | You press **Update now** in an installed copy | By the final path of the downloaded file, through one UAC prompt, after Lightswitch has checked its size, its SHA-256 (in `SHA256SUMS.txt` and in GitHub's own record) and the version it reports. The file is held open from before the checks until the installer has ended or Lightswitch has quit, so nobody can change, delete or replace it, or rename a folder above it, meanwhile. `/NOSTARTMENU` is added if there is no Start menu shortcut now. The installer runs from the System32 folder, closes this copy, upgrades in place and starts the new one as you |
| `Lightswitch.exe --updated <process id>`, the new version | A portable copy has replaced its files after **Update now** | As you. It waits (15 seconds at most) for the old copy to end, then starts as usual. If it can't start, or ends within a second and a half, the old files are restored |
| `Lightswitch.exe --limited` (itself again) | Every program has administrator rights here (User Account Control turned off, or the built-in Administrator account) | With those rights removed, see above |
| Your web browser, at https://openrgb.org | Instead of winget, when winget is not installed | Through Windows' default browser, as you |
| `sc.exe`, `taskkill.exe` and `timeout.exe` in `cmd.exe` | You press **Restart OpenRGB** and OpenRGB runs as a service | Each by its full path in the Windows System32 folder, with fixed arguments, after a UAC prompt. The service `OpenRGB` is stopped with `sc stop`; 3 seconds later, if its process still runs (a hung service ignores the stop), that process is ended with `taskkill /F /T /FI "SERVICES eq OpenRGB"`, which matches only the process that holds the service at that moment, and `/T` ends with it the processes it started (when OpenRGB runs as a service through a wrapper program, OpenRGB.exe is the wrapper's child); 2 seconds later the service is started with `sc start`. Nothing is ended by its file name: an OpenRGB window you opened, or another user's, is not touched |
| `sc.exe stop`, `timeout.exe` and `taskkill.exe` in `cmd.exe` | You press **Close them**, confirm the list it shows, and the list has a Windows service or a window that runs with administrator rights | Each by its full path in the Windows System32 folder, after one UAC prompt for all of them, run from that folder with no window. The only names on the command line are those compiled into Lightswitch for the programs it closes, today L-Connect's services `LConnectServiceWatcher` and `LConnectService`, their files `L-Connect-Service-Watcher.exe` and `L-Connect-Service.exe`, SignalRGB's service `SignalRgbService` (its maker also writes it `SignalRgb.Service`) and its file `SignalRgbService.exe`, and the program files `L-Connect 3.exe`, `L-Connect Editor.exe`, `L-Connect ScreenAnimationEditor.exe`, `L-Connect Smart Media Search.exe`, `SignalRgb.exe` and `SignalRgbLauncher.exe`, each checked to hold only letters, digits, spaces, `-`, `.` and `_`. Besides them it holds only numbers: the IDs of the processes found and the number of your Windows session. No name read from the system, the registry, a file, the environment, OpenRGB or a device ever goes on it. Only what still runs is handed to it: a window's process only when it is still that file in the program's own install folder (`Program Files\Lian-Li\L-Connect 3` for L-Connect, `VortxEngine` in your `AppData\Local` for SignalRGB), in your session, and not run by another account as far as Windows' process list says; a service only while it runs and is started from the program's folder (its configuration is read; SignalRGB's from `WhirlwindFX\SignalRgb` in your `AppData\Local`, and only while one of its programs runs). Services are stopped with `sc stop`, a watcher first, 2 seconds apart; 3 seconds after the last stop, a service's process that still runs is ended with `taskkill /F /PID <id> /FI "IMAGENAME eq <file>" /FI "SESSION eq 0"` (one that stopped has no process left with that ID). A window is asked to close with `taskkill /PID <id> /FI "IMAGENAME eq <file>" /FI "SESSION eq <your session>"` and ended 5 seconds later with the same and `/F`. Each `taskkill` names one process by its ID and ends it only while that ID is still that file in that session: no other process with the same file name, yours or another user's, is touched. Nothing is disabled or reconfigured (no `sc config`), so the services start again when Windows restarts. For L-Connect's two services the whole line is `cmd.exe /d /c ""C:\Windows\system32\sc.exe" stop "LConnectServiceWatcher" >nul & "C:\Windows\system32\timeout.exe" /t 2 /nobreak >nul & "C:\Windows\system32\sc.exe" stop "LConnectService" >nul & "C:\Windows\system32\timeout.exe" /t 3 /nobreak >nul & "C:\Windows\system32\taskkill.exe" /F /PID 4001 /FI "IMAGENAME eq L-Connect-Service-Watcher.exe" /FI "SESSION eq 0" >nul 2>&1 & "C:\Windows\system32\taskkill.exe" /F /PID 4000 /FI "IMAGENAME eq L-Connect-Service.exe" /FI "SESSION eq 0" >nul 2>&1"` (with the PC's own System32 folder, and the services' process IDs in place of 4001 and 4000) |
| A close request (`WM_CLOSE`) to the windows of a program **Close them** closes, then `TerminateProcess` | You press **Close them** and confirm | As you, only to processes in your session whose file is one in the list above, in the program's own install folder, after checking again that the process ID still belongs to that file. A process is ended only if it hasn't closed within 5 seconds, and not ended if Lightswitch quits meanwhile |
| `pnputil.exe /restart-device` | You press **Reconnect** for the Lian Li Universal Screen | By its full path in the Windows System32 folder, after a UAC prompt, for one device: the USB hub inside the screen, taken from Windows' device list (a hub of the screen's own kind that its ring or LCD is or was on, with no other device on it now). Before the device ID goes on the command line, Lightswitch checks that it holds only the characters such an ID has |
| `lsw-sensors.exe install` or `uninstall` | You check or uncheck **Memory temperatures and CPU fan** | By the final path the permission check approved (in the install folder, links resolved), through a UAC prompt |
| `Lightswitch.exe --selftest` (a second copy of itself) | You choose **Run the self-test** (menu, or Lighting setup) | As you. Its only window is its flyout, shown for about a second to see where it opens. It only reads, writes `selftest.txt` and `selftest-*.png` beside the log (or, if that folder can't be written to, in `%TEMP%\Lightswitch`), and ends. The report then opens from where it was written, in the program Windows uses for text files |
| `Lightswitch.exe --import-settings <process id> "<file>"` (a new copy of itself) | You choose **Import settings…**, the file has passed the check and you confirm | As you. The running copy quits. The new one waits for it to end (15 seconds at most), checks the file again, writes the settings and then starts as usual. The log shows the command line without the file's path |
| Windows Settings pages (Display, Dynamic Lighting) | You click the button for them | As you |

## What it connects to

- **OpenRGB's server on this PC:** TCP to 127.0.0.1, port 6742. Lightswitch announces itself as
  "Lightswitch", reads the device list and sends modes and colors to the devices you switched on.
  Anything on that port is treated as untrusted. Packet sizes, string lengths and the numbers of
  devices, zones, modes, colors and LEDs are capped, every read has a deadline, and a server that
  sends too much is disconnected before it can exhaust memory. For a server Lightswitch did not
  start, it reads Windows' lists of TCP connections and listening ports once per connection (nothing
  is changed). If the process at the other end of that connection listens on all networks, the log
  and the Lighting page tell you.
- **Nova Lite's volume pipe on this PC:** `\\.\pipe\NovaLite.Volume`, a local named pipe, opened so
  that the program at the other end can't act as you (`SECURITY_IDENTIFICATION`). Lightswitch reads
  Nova Lite's reports of the headset volume and, if it sends them, of the headset's battery, noise
  control and sidetone (one JSON line each), and sends the volume, noise control and sidetone you
  set. It discards a line longer than 64 KB. Lightswitch waits for the pipe only on a PC with a
  SteelSeries USB output. While the pipe is missing, Windows notifies Lightswitch when it appears,
  and to be safe, Lightswitch also looks for it every five minutes.
- **GitHub, only when you ask.**
  `https://api.github.com/repos/OverbuiltWorks/lightswitch/releases/latest`, when you choose **Check
  for updates** or click the notice about one, and once a week while **Tell me about new versions**
  is checked (up to a day later, so that not every copy checks at the same time). If a check got no
  answer, Lightswitch tries again after 6 to 12 hours, then less and less often. The request holds
  the address and `User-Agent: Lightswitch`, and nothing about you, your PC or your version. GitHub
  sees your internet address, as any website does.

  **Update now** downloads `SHA256SUMS.txt` and the installer or the zip from the release.
  Lightswitch uses only HTTPS with a valid certificate (TLS 1.2 or 1.3) to github.com,
  api.github.com and *.githubusercontent.com, and checks each redirect against that list. It keeps
  no cookies and never signs in, not even to a proxy. It uses Windows' proxy settings. Answers are
  limited in size and time and treated as untrusted. A version that is not newer than yours is never
  installed. A signed copy also has Windows look up whether the certificates that signed the update
  were revoked (over HTTP, at the addresses named in them, Microsoft's for Lightswitch's own; 10
  seconds at most), unless this PC already knows.

  To keep all of it off, leave **Tell me about new versions** unchecked and don't choose **Check for
  updates**.
- **Smart lights on your home network, only if you use them.**
  - *Looking for them:* when you press **Find smart lights** (mDNS through Windows' own DNS service,
    and Govee's multicast query to 239.255.255.250) or **Check** (the address you typed). If a light
    you added and turned on doesn't answer, or another one answers in its place, Lightswitch looks
    for it the same way, because the router may have given it another address.
  - *Talking to them:* only to the lights you added (or are pairing), and only while they are turned
    on in Lightswitch, to read their state, light them and restore them. An imported settings file
    can bring lights with it. They are treated the same way.
  - *Ports:* TCP 80 (WLED), 443 (Hue Bridge) and 16021 (Nanoleaf); UDP 21324 (WLED, or the port set
    in it), 60222 (Nanoleaf), 4001 and 4003 (Govee). UDP port 4002 on this PC is open only while
    Lightswitch waits for a Govee light's answer.
  - *What is refused:* any address that is not private or link-local IPv4, wherever it comes from,
    so nothing goes to the internet. Lightswitch contacts no maker's cloud service. It recognizes a
    Hue Bridge by its public key from the pairing and sends nothing to one with another key.
  - To keep all of it off, add no smart lights. **Forget** removes one that was added.
- Nothing else. There is no telemetry and no crash upload.

If you start the OpenRGB install from the Lighting page, winget does the work and downloads from its
own sources.

## What it watches on your PC

None of this needs administrator rights.

The copy that drives the devices holds the mutex `Global\Lightswitch.Devices.{...}`, one for the
whole PC, so that with two people signed in only one copy writes to them. Signed-in users may wait
for it and nothing else. It holds no data. A program that keeps it delays the lights by ten seconds
at most.

| What | When | What is seen, and nothing more |
|---|---|---|
| **Hotkeys** | Only for the shortcuts you set in **Hotkeys…** | Each is registered with Windows' `RegisterHotKey`, so Windows notifies Lightswitch when that key combination is pressed. Lightswitch sees nothing else you type. There is no keyboard hook. A new shortcut is first tried with Windows under a spare ID, to find out whether another program holds it. While the Hotkeys window is open, all the shortcuts are unregistered |
| **The mouse wheel over an icon** | Only while the pointer rests on one of Lightswitch's notification icons (checked every 150 ms; it stops as soon as the pointer leaves) | A low-level mouse hook (`WH_MOUSE_LL`), because Windows sends a notification icon no wheel messages. Only the wheel's turns are used. Every mouse event continues to the rest of the system unchanged, and nothing is kept |
| **Audio page** | While the Audio page or the audio icon's flyout is open (levels about 30 times a second, apps about once a second); the audio icon alone checks the default output's mute every few seconds | Windows' audio devices, their defaults, volume, mute, level, enhancements and spatial sound, and the apps with an audio session: their name, process ID and file path (for the icon), volume, mute and level, from Windows' audio service (Core Audio). Each app's process is opened briefly for its file path (`PROCESS_QUERY_LIMITED_INFORMATION`). Nothing of it is stored |
| **HDR for programs** | Every three seconds, only while the list is not empty (or while HDR is still to be switched back) | The file names of the running processes in your own Windows session, with the session of each from Windows' process list (`WTSEnumerateProcessesW`; when that fails, every process's name from a Toolhelp snapshot), compared with the list. No process is opened, and nothing is read from any of them |
| **Add a running program…** (in HDR for programs) | While that window is open | The titles of the open windows and the file names of their programs, to show in the list. Only the file name of the one you pick is kept |
| **Add a file…** (in HDR for programs) | When you pick a file | Only its file name is kept. The file isn't opened |
| **Turn off lighting when locked or asleep** and **Turn off lighting when the monitors are off** | While Lightswitch runs. It checks the monitors every 5 seconds while the second setting, Lighting and the lights are on (once sooner, 3 seconds after a check first finds no display on, to confirm it), and every 2 seconds while the lights are out because no display is on. It doesn't check them while that setting or Lighting is off, while the lights are out because the PC is locked, while the PC sleeps or while Windows has the displays off | Windows' notifications for this session's lock and unlock (`WTSRegisterSessionNotification`), for the displays' power state (`GUID_CONSOLE_DISPLAY_STATE`), and for sleep and resume. Whether any display is on: Windows' list of active displays, and for each the kind of connection, whether a monitor device is behind it and the device path of its graphics adapter (`QueryDisplayConfig`, `DisplayConfigGetDeviceInfo`; a display its driver reports as indirect virtual, or one on an adapter Windows enumerates from software, `ROOT` or `SWD`, other than Windows' own fallback driver `ROOT\BasicDisplay`, counts as virtual; a display with no monitor device behind it counts as off), and one brightness read (DDC/CI, the same read as the brightness slider's, through Windows or NVIDIA's I2C route) from each monitor that has answered one before, in this run or an earlier one (`Brightness`, below). This changes nothing on a monitor. Lightswitch can't tell whether a monitor that has a device but has never answered DDC/CI is on, so it always counts as on. At sign-out and shutdown, Lightswitch also asks Windows to close it before the session's other programs (`SetProcessShutdownParameters`), whatever the setting. With the setting off, nothing else here has any effect |
| **Monitors** (experimental, on the Display page while a virtual display is used) | Never, until you check the option under **Experimental**. Then Lightswitch lists the displays when they change, when the menu opens, and every 5 seconds while the monitors are off (every minute once nothing has helped for a minute). It turns the monitors off only when you ask for it, and back on as described in the guide. If Windows refuses to turn them on, on the lock screen for example, Lightswitch tries again until a monitor is on | Windows' list of connected displays (`QueryDisplayConfig`), and for each its connection and the device path of its graphics adapter. To switch, Lightswitch calls `SetDisplayConfig` with the same desktop minus the real monitors, and later with the original desktop. Neither is ever stored in Windows' own memory of display settings (`SDC_SAVE_TO_DATABASE` is not used) |
| **Lighting programs that get in the way** | Every five minutes, every minute while a device refuses or keeps losing control, and when you press **Rescan** or **Close them** | The file names of the running processes and which Windows session each is in (Windows' process list, `WTSEnumerateProcessesW`; when that fails, a Toolhelp snapshot and `ProcessIdToSessionId` for each), and the names of the running Windows services, compared with a list built into Lightswitch. The check opens no process, except that in that fallback `ProcessIdToSessionId` opens each one briefly to learn its session; nothing is read from any of them. When you press **Close them**, and again when you confirm, each listed process is opened briefly (`PROCESS_QUERY_LIMITED_INFORMATION`, and `PROCESS_TERMINATE` to learn whether you can end it) to read its file's full path; Windows' process list (`WTSEnumerateProcesses`) shows which account runs it; and each listed service's state and configured file are read (`QueryServiceStatusEx`, `QueryServiceConfigW`) |
| **Heat** (a lighting effect) | Every two seconds, only while a look uses the effect and the lights are on | With **GPU** chosen, the graphics card's temperature, through the same vendor library calls as the stats page: NVIDIA's `nvapi64.dll` or AMD's `atiadlxx.dll`, both part of the graphics driver and loaded from System32 only. With **CPU** chosen, the CPU's temperature from the same sources as the stats page: the sensor helper's block, MSI Afterburner's shared memory, or LibreHardwareMonitor or Open Hardware Monitor (their WMI providers) |
| **Stats page** (Universal Screen) | Once a second, only while the screen shows it | Load, memory and network traffic from Windows. The CPU's average and fastest clock from Windows' performance counters (`% Processor Performance`, for all processors and for each, times the base clock), else from MSI Afterburner. The graphics card's load, temperature, clocks, fan speed and fan control value from its driver's library (`nvapi64.dll` or `atiadlxx.dll`, System32 only), else from Afterburner's shared memory, else from a monitoring program. The memory temperatures, and the CPU's temperature, the CPU fan's and the pump header's speed and control value, from the helper's block when **Memory temperatures and CPU fan** is on and the board's sensor chip is one it reads; where the helper has no value, the CPU temperature comes from Afterburner, then from LibreHardwareMonitor or Open Hardware Monitor (their WMI providers), and the fans' values from those two. All of it is read only; nothing is set, and no fan is controlled |
| **Scenes by time and event** | Once a minute, only while there are times set; every two seconds, only while a rule waits for a program to start or close | The local time; this session's lock and unlock (the notification above); the audio devices that are usable (the Audio service's own list); and for program rules the file names of the running processes in your own Windows session (as for **HDR for programs**), compared with the names in the rules. No process is opened. The window also lists the running programs' file names, to pick from, while it is open |
| **Screen** (a lighting effect) | About 30 times a second, only while a look uses the effect and the lights are on | The main display's picture, through Windows' desktop duplication (`IDXGIOutputDuplication`), shrunk on the graphics card to a few dozen pixels across and averaged into colors. Nothing of it is stored or leaves the PC. While the picture is HDR, Lightswitch reads Windows' SDR white level for that display about once a second, to scale the picture down to it. If Windows refuses desktop duplication (some laptops with two graphics cards), the picture is copied through GDI instead, five times a second |
| **Beat** and **Spectrum** (lighting effects) | While something plays, only while a look uses one of the effects and the lights are on | The sound of the default output, through Windows' loopback recording (`IAudioClient`), and which apps have a sound stream open (`IAudioSessionManager2`). No microphone is opened, and no sound is kept, written or sent |
| **Key colors** (**Press a key**) | Only while that window is in front and **Press a key** is on | The keys you press in that window, to select them. Nothing of it is kept |
| **A Razer device's brightness keys** | While Lightswitch drives a Razer device that can report its brightness | The device's brightness; how long ago the last key or mouse input was (`GetLastInputInfo`), not what it was; and, only when a brightness changed in a way that may be Synapse's doing, whether Synapse is among the running programs, at most every five seconds |
| **Who uses the PC** | While Lightswitch runs | Which Windows session is in use, so that with two people signed in only that one's copy drives the devices. Nothing of the other session is read |

## What it writes, and where

### Files

| Where | What |
|---|---|
| `%LOCALAPPDATA%\Lightswitch\Lightswitch.log` | The diagnostics log. It starts over when it passes about 2 MB. Every line passes through the same filter as the self-test report, so it holds no account SID, MAC address, serial number, user, computer or profile folder name |
| `%LOCALAPPDATA%\Lightswitch\lcd-session.txt` | A small note about the Universal Screen's LCD connection |
| `%LOCALAPPDATA%\Lightswitch\lcd-session-2.txt`, `lcd-session-3.txt` | The same for a second Universal Screen and for a Vision 9.2 screen |
| `%LOCALAPPDATA%\Lightswitch\Update` | Only during an update: the download, in a folder with a random name that only you, administrators and Windows can open. Deleted afterwards, or a few seconds after the next start |
| `Lightswitch-update`, beside a portable copy's `Lightswitch.exe` | Only during **Update now**: the new files, then the old ones until the new version has started. Only you, administrators and Windows can open the folder, and Lightswitch holds the files from their check until the new version runs. The new version deletes the folder. An update that was cut off is undone at the next start. Throughout the update there is always a `Lightswitch.exe` that starts (on a drive with NTFS) |
| `%LOCALAPPDATA%\Lightswitch\selftest.txt` and `selftest-*.png` | Only when you run the self-test, from the menu or with `--selftest` (or into the folder you name) |
| `%TEMP%\Lightswitch\selftest.txt` and `selftest-*.png` | Only when you run the self-test and neither the log's folder nor the folder you name can be written to |
| A file or folder you name | Only for `--render-stats` and `--render-flyout` |
| The settings file, where you choose to save it | Only when you choose **Export settings…** |
| `%LOCALAPPDATA%\Lightswitch\Settings before import.txt` | Only when you import a settings file: the settings it replaces, in the same form as an export. If the file already exists from an earlier import, that one gets its date and time in its name and stays |
| `%LOCALAPPDATA%\Lightswitch\Import under way` | Only while an import is being stored. If Lightswitch finds it at startup, the import was cut off. Lightswitch then restores the settings from before it and shows a message about it |

Lightswitch opens the log, the LCD note and the self-test report in a way that doesn't follow links
planted in the folder. An installed Lightswitch writes nothing to its install folder. A portable
copy replaces its own files there when you press **Update now**. The helper writes no files at all.

**The settings file.** **Export settings…** writes everything stored under
`HKCU\Software\Lightswitch` (see below) to one UTF-8 text file, at the place you pick in the Save
dialog, and nowhere else. It first writes a new file in that folder (`lsw*.tmp`), which replaces the
file you named only once all of it is written. If the write fails, the new file is deleted, so a
failed export doesn't change an older file of that name.

The settings file holds your switches, colors, scenes, hotkeys, the HDR for programs list, scenes by
time and the other options. It does not hold:

- what this PC's Razer devices answered when they were first asked (`Lighting\Razer`, a cache that
  is learned again and could be wrong for another PC's devices)
- the network tile's measurements on this PC (`Lighting\Stats`)
- which monitors answered DDC/CI (`Brightness`, a measurement of this PC's monitors)
- the keys of Hue and Nanoleaf lights (`Lighting\SmartKeys`) and the earlier state of smart lights
  (`Lighting\SmartBefore`)
- the sign-in entry, the Memory temperatures and CPU fan setting in HKLM, the AW2725QF key file or
  the log

The file names your devices by their serial numbers and holds the names and addresses of your smart
lights and the full paths of the pictures you chose, so look through it before you post it anywhere.

**Import settings…** reads only the file you pick. Lightswitch checks the whole file before anything
changes. The file must:

- be a file on disk of at most 4 MB
- start with Lightswitch's header and a format version this version knows
- hold only numbers, text, lists of text and binary values
- end with the line that counts its keys and values (a file cut short is refused)
- stay within fixed limits on the number of keys and values and their sizes
- name only keys made of letters, digits, spaces, `-`, `_` and `.`, so nothing can land outside the
  settings key

A file that contains anything an export leaves out of `Lighting` and `Brightness` is refused. If a
Universal Screen picture is not on this PC's own drives (a network share, a drive Windows reports as
a network drive, or a device path), the import leaves it out and tells you before it starts, so a
settings file can't make Lightswitch open a file on another computer. Only after these checks, and
after you confirm, does Lightswitch restart with `--import-settings` (see "What it starts"). The new
copy checks the file again before it replaces the settings.

The import doesn't change the settings on this PC that an export leaves out. Before Lightswitch
replaces the settings, it writes the current ones, in the form of an export, to
`%LOCALAPPDATA%\Lightswitch\Settings before import.txt` (an earlier file of that name is kept under
its date and time). If that file can't be written, the import continues, and a message tells you. If
the imported settings can't all be stored, Lightswitch restores the earlier ones. A message then
tells you whether that worked and names that file if it was written.

Lightswitch also reads, but never writes:

- `%APPDATA%\Lightswitch\keys\AW2725QF.bin`, a file you may place there yourself (see
  [DEVICES.md](DEVICES.md));
- `lang\*.txt` beside the program and in `%APPDATA%\Lightswitch\lang`: translations being tried.
  Lightswitch reads them when it starts in a language other than English and when the settings menu
  opens, at most 2 MB each. They are texts only. Nothing in them is run, and a text that lacks a
  value or has a wrong placeholder is left out.

### Registry

| Where | Written by | What |
|---|---|---|
| `HKCU\Software\Lightswitch` | Lightswitch, as you | All settings: brightness options, the guide, the options listed below, and under `Lighting` the switches, colors, the colors of single keys and LEDs (`KeyColors`, one text per zone, at most 256 zones and 4096 LEDs each), the smart lights you added (`SmartLights`: name, address and ID of each), their keys (`SmartKeys`: Hue and Nanoleaf, encrypted by Windows for your account) and how each was before (`SmartBefore`), your saved colors (`CustomColors`), the scenes (`Lighting\Presets`) and Universal Screen options. Only the device and zone switches you set are stored, at most 4096 of each, whatever an OpenRGB server reports. `Lighting\Razer` keeps what this PC's Razer devices answered when they were first asked and, while Lightswitch's brightness is on one, the brightness it had before (`OwnBrightness`, removed when that brightness is restored). `Lighting\Stats` keeps what the stats page's network tile measured: the fastest download and upload this PC has reached (`FastestDownKbps`, `FastestUpKbps`, written only when one rises), and today's download and upload totals with their date, the adapter they were counted from (its interface number), the adapter's counters at the last count and which Windows session that was (`Today`; written when the stats page starts counting, at most once a minute while it is drawn, when the screen switches to a picture or off, and when Lightswitch quits). The totals are what Lightswitch could count since midnight: it leaves out traffic it can't assign to today, such as what came before it started in a Windows session begun on an earlier day. These are measurements, used only to draw the tile; they are not in the settings file and never leave the PC. `Brightness` keeps which monitors have answered DDC/CI, for **Turn off lighting when the monitors are off** (`AnsweringMonitors`, one line per monitor: the route it answered on, `windows` or `nvidia`, its name and its device path), written only when a monitor answers for the first time or on another route, or is no longer counted because it doesn't answer while the PC is being used, never by the self-test or the other diagnostic modes; it is a measurement too and isn't in the settings file, and an import doesn't change it |
| `HKCU\Software\Microsoft\Windows\CurrentVersion\CloudStore\...\windows.data.bluelightreduction.bluelightreductionstate`, value `Data` (before Windows 10 version 1903: `...\CloudStore\Store\Cache\DefaultAccount\$$windows.data.bluelightreduction.bluelightreductionstate\Current`) | Lightswitch, as you, when you use the Night light switch | Windows' own Night light state (on or off, and when it changed). The format is undocumented, so Lightswitch writes it only when the value read matches the known layout |
| Windows' own per-app audio device preferences | Windows, when you pick **Play through** or **Record from** for an app | The device that app's program plays through or records from, or none for the default. Lightswitch sends the request through the undocumented interface Windows' own "App volume and device preferences" page uses (`Windows.Media.Internal.AudioPolicyConfig`). Windows stores it where it keeps its own |
| `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`, value `Lightswitch` | Lightswitch, as you | Sign-in start, when you turn it on (`"<path>\Lightswitch.exe" --autostart`). An installed copy takes over the entry from a copy in another folder when it starts. A portable copy does that only if the other is gone |
| `HKLM\SOFTWARE\Lightswitch`, value `MemorySensors` | `lsw-sensors.exe install` (removed by `uninstall`) | 1 while Memory temperatures and CPU fan are on (the name is the first version's, kept so upgrades find it) |
| `HKLM\SOFTWARE\Lightswitch\ScreenPort`, values `Hub`, `Port`, `ScreenHub`, `Seen`, `Screens` | `lsw-sensors.exe run` (the helper, as SYSTEM) | Where the Universal Screen's hub was last seen: the hub above it, the port number, the screen's hub's own ID and when, and with two screens the IDs of both hubs (written when that changes, else at most once a day; deleted when something else works on that port). Kept when Memory temperatures and CPU fan is turned off and through upgrades; removed by the uninstaller. Every user can read it; the tray program only reads it, for the log and Reconnect |
| `HKLM\SOFTWARE\Lightswitch\Fans`, values `Unlocked`, `Profile`, `OtherProgram`, `Note` | `lsw-sensors.exe` | Fan control: whether it is allowed, the choice, whether another program was found setting the fans, and the earlier values of the fans' registers. Only there after `fans-unlock`. Kept through upgrades; removed by `fans-lock` and the uninstaller |
| `HKLM\SOFTWARE\Lightswitch\Fans\Now` | The fans' service | Its current state and its last 40 events, for `fans-status` and the self-test. Gone when Windows restarts |
| Task Scheduler, `\Lightswitch memory sensors` | `lsw-sensors.exe install` (removed by `uninstall`) | Starts the helper at sign-in (see above) |
| `HKLM\Software\Microsoft\Windows\CurrentVersion\Uninstall\Lightswitch` | The installer | The entry in Settings > Apps |

Sign-in start is always the plain per-user Run entry, without administrator rights.

Some of the values directly under `HKCU\Software\Lightswitch`:

| Value | What |
|---|---|
| `AudioTray`, `LightingTray` | 1 or 0: **Audio in its own notification icon** and **Lighting in its own notification icon** on or off, written when you change them (off when the value is missing) |
| `AudioRemember` | 1 or 0: **Remember audio devices** on or off, written when you change it (on when the value is missing) |
| `AudioChosenOutput`, `AudioChosenOutputCalls`, `AudioChosenInput`, `AudioChosenInputCalls` | Lists of up to 8 audio device IDs (Windows' own names for them, such as `{0.0.0.00000000}.{…}`), in the order their role comes back in: the devices you chose as the default device and the default communications device, for output and input. Written when you choose one, in Lightswitch or in Windows' Sound settings, or move or forget one, while **Remember audio devices** is on. They stay on this PC like every other setting here |
| `AudioPicked` | Up to 4 lines, for the default output, microphone and each one for calls: the ID of the device you picked by hand and that is still in use, so starting Lightswitch again keeps it. Written when that changes, while **Remember audio devices** is on |
| `AudioVolumes` | Up to 32 lines of an audio device ID, a tab and its last volume (0 to 100), most recently changed first, to give a device that comes back its volume. Written when a device leaves or Lightswitch quits, while **Remember audio devices** is on |
| `AudioFolded` | Which sections of the Audio page are folded (1 Output, 2 Input, 4 the volume mixer, added up), written when you fold or open one |
| `AutoDark` | 1 or 0: **Turn off lighting when locked or asleep** on or off, written when you change it (on when the value is missing) |
| `AutoDarkMonitors` | 1 or 0: **Turn off lighting when the monitors are off** on or off, written when you change either (as `AutoDark` when the value is missing) |
| `BacklightInHdr` | 1 or 0: **Monitor backlight while HDR is on** on or off, written when you change it (off when the value is missing) |
| `HotkeyLightingOnOff`, `HotkeyHdrOnOff`, `HotkeyNextScene`, `HotkeyPreviousScene`, `HotkeyBrighter`, `HotkeyDimmer`, `HotkeyMicMute` | The shortcut you set for each (key and Ctrl, Alt, Shift); removed when you clear it |
| `Language` | The language chosen while trying a translation (see [CONTRIBUTING.md](../CONTRIBUTING.md#translations)); missing otherwise |
| `UpdateTell` | 1 when **Tell me about new versions** is checked |
| `UpdateSkipped` | The version you chose **Skip this version** for |
| `Brightness\MonitorsLeftOff` | 1 while Lightswitch has the monitors off, so that the next start turns them on if the program was ended by force. Not in the settings file |
| `Brightness\UpdateLooked`, `UpdateFound`, `UpdateTold`, `UpdateRunning` | When GitHub last answered, the newer version it named, the version a notice was shown for, and an update that is under way. Not in the settings file |
| `Brightness\Seen` | Whether this PC has had an HDR display, lighting, a Universal Screen, a Razer device and more than one display, so that Lightswitch hides only what was never there; and whether you marked the Universal Screen as gone. Not in the settings file |
| `Brightness\AudioThere` | The IDs of the audio devices in your orders that could be used when Lightswitch last looked, so that a device that connects while Lightswitch isn't running gets its role back at the next start. Written when that changes, while **Remember audio devices** is on. Not in the settings file |
| `Brightness\MicsMuted` | The microphones the mute hotkey has muted and nobody has turned on since, so that it can turn them on again after a restart too. Not in the settings file |
| `ExperimentalMonitors` | 1 or 0: **Turn off monitors while using a virtual display** (off when the value is missing) |
| `Brightness\MonitorsUnasked` | 1 once you checked **Don't ask again** when the monitors were turned off. Not in the settings file |
| `Brightness\HdrOwed` | 1 while HDR is on because **HDR for programs** turned it on, so that Lightswitch still turns it off after a restart; removed then. Not in the settings file |
| `HdrPrograms` | The **HDR for programs** list: file names only, no paths; removed when the list is empty |
| `SceneTimes` | The **Scenes by time** list, one time and scene name each (`07:00 Day`; only the time for a time with only audio devices); removed when the list is empty |
| `SceneTimesAudio` | The audio devices of the **Scenes by time** times that have any: the time, a tab, the sound device's ID, a tab, the microphone's ID (either may be empty); removed when there are none |
| `SceneTimesApplied` | The date, time and scene of the time that was applied last, so that each comes on only once |
| `SceneEvents` | The **Scenes by time and event** rules on events, one per line: the event, what it watches (a program's file name, or an audio device's ID), the scene, the sound device's ID and the microphone's ID, tab between them; removed when there are none |
| `MicMuteLight` | Which lights turn red while the microphone is muted (a group's number plus one, 14 for all, 0 for none); written when you change it (when the value is missing: the keyboard once that hotkey is set, none before) |

### Devices

- Lightswitch writes to a device only after it has identified it and you have switched it on.
  Listing devices only reads. Once you have switched a device on, turning it off makes it dark, and
  for some devices that means Lightswitch keeps writing to them (see below).
- Lightswitch sets Razer brightness without saving it to the device. It never asks OpenRGB to save a
  mode to a device.
- Smart lights return to their earlier state when you turn them off, when the PC sleeps or shuts
  down, and when Lightswitch quits (see [DEVICES.md](DEVICES.md#smart-lights-on-the-home-network)).
- Alienware monitors keep the last colors they were sent until their own software sets them again.
  So do Lian Li wireless devices when you quit.
- While the master Lighting switch is off, everything that is turned on is driven black until you
  switch the master on again or quit. This is kept across a restart.
- While the session is locked, the displays are off or the PC is going to sleep, everything that is
  turned on is driven black in the same way, and lit again afterwards, unless you turned off **Turn
  off lighting when locked or asleep** or **Turn off lighting when the monitors are off**. Each
  controls its own part. This doesn't change any stored setting.
- A device you turn off by itself goes dark. An OpenRGB device and the Lian Li devices get one last
  write (black) and are released. A Razer device, a Windows Dynamic Lighting device and an Alienware
  monitor are held dark, which means Lightswitch writes to them for as long as it runs, because
  their own software would light them again immediately. After a restart Lightswitch doesn't touch
  them while they stay turned off.
- Quitting hands every device back to its own software. The exception is signing out or shutting
  down with **Turn off lighting when locked or asleep** on. Everything that is turned on is then
  left dark and nothing is handed back (see [DEVICES.md](DEVICES.md#how-each-route-works)).
- On audio devices, Lightswitch can change the default device, the default communications device,
  volume and mute (of a device or an app), enabled or disabled, enhancements and spatial sound. That
  happens when you do it on the Audio page or with the audio icon, press the microphone mute hotkey,
  or have set a sound device or microphone in **Scenes by time and event**. While **Remember audio
  devices** is on, a device that reconnects also gets its role and volume again. Lightswitch sends
  these requests to Windows' audio service, as you, without administrator rights. Windows stores the
  result as it does for its own Sound settings. Default devices, enabling and enhancements go
  through IPolicyConfig, the undocumented interface Windows' Sound control panel uses. Lightswitch
  stores only the audio values in the table above.

## Install and uninstall

- The installer installs for all users, only into its own folder directly inside a Program Files
  folder. The path is expanded to its full form, must not contain `..` and must not be a link, and
  it can never be Program Files itself or a folder deeper down. The folder must be new, or the
  installed version's folder as recorded in HKLM. A folder that already exists for another reason is
  refused. The installer then sets the folder's access list explicitly, as described above, and
  records the folder in HKLM as soon as that has worked, so if an install stops halfway, you can run
  it again into the same folder.
- An upgrade stays in the installed version's folder, and the folder page isn't shown.
- The new files are written to the folder `update` inside the install folder first, under the same
  access list, and replace the old ones only when all are there. If one can't be put in its place,
  all the old ones are restored (exit code 8). Until the old ones are deleted, the file
  `all-replaced` in that folder shows that the new version is complete. If an installer was cut off
  and left the folder behind, the next one goes by that file. An old file that is still in use, such
  as `lsw.exe` running in a console, is removed at the next restart.
- Only one installer or uninstaller runs at a time (the mutex `Global\LightswitchSetup`; exit code
  4).
- The installer checks the free space on the drive first (exit code 9 if there is too little),
  before it closes or changes anything.
- On an upgrade with Memory temperatures and CPU fan on, the installer stops and removes the
  helper's task before replacing the files and installs it again afterwards, within its own UAC
  prompt (no second one). It reads from HKLM whether the setting was on. Meanwhile it keeps the
  value `SensorsWereOn` in its own registry entry (HKLM), so that an update that was cut off doesn't
  leave the setting off. The old helper is run only from the installed version's folder, never from
  any other folder. Nothing per-user affects what the installer does. If fan control is in use, an
  upgrade gives the fans back and removes the service before it replaces the files, and creates the
  service again afterwards.
- At the end, the installer's last page starts Lightswitch (**Start Lightswitch now**) through
  Explorer, so the program runs as you, not with the installer's rights. If a Lightswitch from
  another folder (a portable copy) is running in your session, the installer first asks it to quit,
  as its own **Quit** does, and gives it 10 seconds. Nothing is ended by force. A silent install
  (`/S`) shows no pages. A silent upgrade starts Lightswitch again only if it closed it (also when
  the upgrade failed and the old version was restored), the same way through Explorer, and never
  when the installer runs as SYSTEM or in session 0 (an install by a management tool starts
  nothing).
- The uninstaller works only on the installation HKLM records. It works on the folder it runs from,
  so if you run a copy of it from any other folder, it tells you and stops before it closes, runs or
  deletes anything (exit code 2). It compares the folders by their full paths, with long names,
  without a trailing `\` and ignoring case. If HKLM records no installation, it continues only from
  a folder directly inside a Program Files folder, as the installer requires.
- The uninstaller asks a running Lightswitch to quit (it hands devices back first) and runs
  `lsw-sensors.exe uninstall` if the helper is there and it runs from the installed version's folder
  as HKLM records it. Then, in every case (also when the helper's file is gone), it checks with
  Windows' own `schtasks.exe /Query` whether the helper's task still exists, and if it does, removes
  it with `schtasks.exe /Delete` and checks again. If the task still exists, it tells you (a silent
  uninstall shows nothing and ends with exit code 7) and stops before it removes anything else, so
  the installation stays registered and you can run the uninstall again.

  Otherwise it removes:
  - the HKLM value
  - the sign-in entries that start this installation, of every account that is signed in (the value
    `Lightswitch` below `HKEY_USERS\<account>\Software\Microsoft\Windows\CurrentVersion\Run`, and
    Windows' mark for it below `Explorer\StartupApproved\Run`)
  - the program files, the shortcuts and the entry in Settings > Apps
  - the helper's note of the screen's port in HKLM
  - after giving the fans back, the fans' service and the `Fans` key

  A program file still in use, and the folder with it, is removed at the next restart. The exit
  codes (1 for a cancel, 2, 4, 5 when Lightswitch could not be closed, and 7) reach only a caller
  that runs `Uninstall.exe _?=<install folder>` (with `/S` for a silent run), which waits for the
  uninstaller. Settings > Apps and `Uninstall.exe /S` start a copy of the uninstaller in the
  temporary folder and return immediately, so their caller doesn't see them.
- **The uninstaller does not delete your settings or the log.** It runs with administrator rights,
  and an administrator's program deleting files in a folder you can write to can be tricked into
  deleting something else. It tells you where they are: the registry key
  `HKEY_CURRENT_USER\Software\Lightswitch` and the folder `%LOCALAPPDATA%\Lightswitch`, and, if they
  exist, `%APPDATA%\Lightswitch` (an Alienware key file or a translation you put there) and
  `%TEMP%\Lightswitch` (a self-test report), for each account that used Lightswitch. Delete them
  yourself if you want them gone. The sign-in entry of an account that isn't signed in is also left
  (it points at a program that is no longer there and does nothing).
- The portable zip installs nothing and contains no helper. Delete the folder to remove it. The
  settings in `HKCU\Software\Lightswitch` and the log folder stay until you delete them.

## Unsigned files

See [UNSIGNED-BUILDS.md](UNSIGNED-BUILDS.md). A file that Lightswitch downloads itself doesn't carry
the mark that makes SmartScreen ask, so an update shows only the UAC prompt.
