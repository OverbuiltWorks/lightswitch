# Security

## How Lightswitch uses rights

The tray program (`Lightswitch.exe`) and the command-line tool (`lsw.exe`) never run with
administrator rights. If you start the tray program elevated, it restarts itself without them.

One feature, Memory temperatures and CPU fan, needs those rights. A separate helper,
`lsw-sensors.exe`, does that work. It comes only with the installer, not with the portable copy, and
it's off by default. Once the user turns it on (one UAC prompt), a machine-wide scheduled task starts
it as SYSTEM.

**Sensors.** The helper uses PawnIO to read the memory modules' temperature sensors on the SMBus and,
from an ITE or Nuvoton sensor chip, the fan tachometers, the fan controls' current values and the
temperature inputs. It also reads the CPU's own sensor if an administrator has added PawnIO's module
for it. The helper writes only what it needs for these readings: the configuration key and exit, the
logical-device select, register and bank numbers, and on some Nuvoton boards the bit that opens the
chip's ports, which it then restores.

**Fan control (Beta).** The helper also contains fan control, which is off and locked in HKLM. Until
the user turns it on (one UAC prompt) and then chooses Quieter or Cooler (another), the helper writes
no value that sets a fan (see
[Fan control](docs/HOW-IT-USES-RIGHTS.md#fan-control-beta-off-by-default)).

**USB port reset.** When the PC's Lian Li Universal Screen drops off USB, the helper resets the one
USB port the screen is connected to (`IOCTL_USB_HUB_CYCLE_PORT`), at most 27 times in any 24 hours. It
finds that port itself in Windows' device tree, which only Windows writes. It looks for one of these:

- a device Windows could not set up, on the port where the screen's own USB hub was;
- that hub itself, when it failed;
- the screen's LCD port on that hub, when nothing else is on it.

The hub counts as the screen's only when the screen's LCD or LED ring is or was on it and nothing
else is on it now. Only problem codes 10 and 43 count as failed. The helper ignores a device that is
disabled or has no driver. No user can tell it which device to reset, and it never restarts a hub, a
root hub or a controller. The worst it can do is reset the port where the screen's hub or LCD was
while nothing working is on it (`lsw-sensors/screen-port.cpp`).

**Input and output.** The helper takes no input. Its command line is one of a few fixed words, and it
reads no user registry, environment or user-writable file. It writes no files, opens no window and
makes no network connection. It publishes the readings and the results of the port reset in a
192-byte block, in a private namespace that only SYSTEM can create. The tray program validates that
block as untrusted input.

Before anything runs with administrator rights, Lightswitch checks the actual permissions of the
program's file and of every folder above it, to make sure that only administrators can change them.
It then starts the program by the same path it checked.

By default, Lightswitch connects only to OpenRGB on this PC (127.0.0.1). It makes two more
connections only when the user asks for them, and it treats data from all three as untrusted:

- **GitHub**, to look for a new version (when chosen in the menu, or weekly with a setting that is off
  at first) and to download it, over HTTPS only. Lightswitch checks an update's file by size, by
  SHA-256 against the release's list and GitHub's own record, and by the version number the file
  gives. It holds the file open so that it can't be swapped before it starts, and it never installs an
  older version. From 0.12.1 on the programs are signed. A signed copy accepts only programs and
  libraries with the same signer as its own, whose certificate wasn't revoked, no matter who published
  the release.
- **Smart lights the user added**, on the home network only. Lightswitch refuses any address that is
  not private or link-local IPv4. Windows encrypts the keys of Hue and Nanoleaf lights for the user's
  account, and they never appear in the log, a settings export or a self-test report. The connection
  to WLED, Nanoleaf and Govee lights is not encrypted, because their makers' local interfaces don't
  offer it. Someone on the same network could read or imitate that traffic.

Lightswitch doesn't write to a lighting device until you turn that device on.

[docs/HOW-IT-USES-RIGHTS.md](docs/HOW-IT-USES-RIGHTS.md) has the full details, including every file,
registry value and scheduled task the program writes.
[docs/CODE-SIGNING-POLICY.md](docs/CODE-SIGNING-POLICY.md) explains how the release files are signed.

## Supported versions

Only the latest release gets security fixes. All versions so far are betas.

## Reporting a vulnerability

Please report security problems privately, not in a public issue.

Use GitHub's private vulnerability reporting: open the **Security** tab of this repository and
choose **Report a vulnerability**. Only the maintainers can see the report. If you can't use
that, write to support@overbuiltworks.com with "Lightswitch security" in the subject.

Please include:

- the Lightswitch version, and whether it is the installed or the portable copy;
- what an attacker can do, and what they need first (for example a standard user account on
  the same PC, a program listening on OpenRGB's port, or a device on the home network);
- steps to reproduce, or a proof of concept.

We will acknowledge the report, keep you informed, and credit you in the release notes if you
wish. Lightswitch is maintained by one person at Overbuilt Works, so please allow reasonable
time for a fix before you publish details.

Please report problems in OpenRGB, PawnIO, libusb or a vendor's software to those projects.
