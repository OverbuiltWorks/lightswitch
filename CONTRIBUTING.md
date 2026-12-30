# Contributing to Lightswitch

Thank you for helping. For most people, the most useful thing to do is tell us how Lightswitch works
with their hardware.

## Reporting a device

Use the **Device report** form under [Issues](../../issues/new/choose). It asks for:

1. **The self-test report.** Right-click the tray icon and choose **Help and
   troubleshooting** > **Run the self-test**. After about half a minute, `selftest.txt` opens. It's
   saved in `%LOCALAPPDATA%\Lightswitch`, next to the log (or in `%TEMP%\Lightswitch` if that folder
   can't be written).

   You can also put `selftest.txt` on your desktop from a Command Prompt. Run
   `"C:\Program Files\Lightswitch\Lightswitch.exe" --selftest "%USERPROFILE%\Desktop"`, or for the
   portable copy, `Lightswitch.exe --selftest "%USERPROFILE%\Desktop"` in its folder.

   The self-test only reads and sends nothing to any device. Read the file before you attach it.
   [docs/DEVICES.md](docs/DEVICES.md#reading-a-self-test-report) explains what's in it.
2. **The exact device model** and how it is connected (USB, a wireless receiver, a motherboard
   header, through OpenRGB).
3. **What you expected, and what happened.** For example: "the keyboard is listed but stays
   on Synapse's effect when I turn it on".
4. **Other lighting programs** running at the same time (iCUE, Armoury Crate, Synapse, G HUB,
   SignalRGB and so on), and the OpenRGB version if you use it.

If a device that goes through OpenRGB doesn't work, quit Lightswitch and check the device in OpenRGB's
own window first. If it fails there too, the problem is in OpenRGB, so please report it to
[OpenRGB](https://gitlab.com/CalcProgrammer1/OpenRGB/-/work_items) instead.

Reports that a device **works** are welcome too. They're how the "tested" list in the README grows.

## Reporting a bug or asking for a feature

Use the **Bug report** or **Feature request** form. For a bug, describe what you did, what you
expected and what happened. Attach the self-test report or the end of the log
(`%LOCALAPPDATA%\Lightswitch\Lightswitch.log`, or Help and troubleshooting > "Open diagnostics
log" in the menu).

Please report security problems privately instead. See [SECURITY.md](SECURITY.md).

## Proposing a change

1. For anything larger than a small fix, open an issue first, so we can agree on the approach.
2. Build it as described in [docs/BUILDING.md](docs/BUILDING.md). The build must have no
   warnings.
3. Keep the change focused: one fix or feature per pull request.
4. Test it on your own hardware, and say in the pull request what you tested and on what. Run
   the self-test and check that nothing in it got worse.
5. Fill in the pull request template.

New source files start with `// SPDX-License-Identifier: GPL-3.0-or-later` and
`// Copyright (C) 2026 Lightswitch contributors`. Files adapted from another project keep that
project's notices (see CREDITS.md). By sending a pull request you agree that your contribution
is published under the GPL, version 3 or later.

## Rules for device code

These rules protect people's hardware. We can't merge a pull request that breaks one of them.

- **Never write to a device that has not been identified.** A device is identified in one of two
  ways: by its vendor and product ID together with a response that device is known to give, or by
  being in an explicit list of known devices. Listing devices only reads. Nothing is sent to a device
  until the user has turned it on.
- **Don't write to a device's stored settings** (its flash or saved profiles) unless the device works
  no other way. If that's the case, explain it in the pull request.
- **Return the device to its own lighting** when it is turned off and when the program quits.
- **Read-only modes stay read-only.** `--selftest`, `--render-flyout` and `--render-stats` must
  never send anything to a device or change a setting.
- **The tray program never gets administrator rights.** Don't add a way for it to ask for them.
  Anything that really needs them belongs in `lsw-sensors.exe`, which takes no input and has only
  these fixed jobs:
  - It reads the memory, motherboard and CPU sensors.
  - It resets the one USB port the Universal Screen is connected to when the screen drops off USB, at
    most 27 times in a day.
  - It contains fan control, which is [off until the user turns it
    on](docs/HOW-IT-USES-RIGHTS.md#fan-control-beta-off-by-default). Unlocking it sets no fan.

  Discuss any change to the helper first.

## Where protocol knowledge comes from

For every device-protocol contribution, state **where the protocol knowledge came from and under what
license**, both in the pull request and in a comment at the top of the file. For example:
"packet layout from OpenRGB's FooController (GPL-2.0-or-later)", or "captured from my own
device with USBPcap while the vendor app changed colors".

- Code adapted from another project must have a license compatible with GPL-3.0-or-later, and
  its copyright notice must be kept. Add it to `CREDITS.md`, and to `THIRD-PARTY-NOTICES.txt`
  if it is not under the GPL.
- Don't submit code, keys, tables or firmware taken from a vendor's proprietary software or
  SDK unless its license allows it. Lightswitch doesn't ship the Alienware AW2725QF key for this
  reason.
- Protocol facts from your own captures of your own device are fine. Just mention that.

## Translations

Lightswitch is only in English for now, but it's ready for other languages. We'll add one as soon as
its texts are complete and a native speaker has read them. Help with that is very welcome.

Each language is one text file, `Lightswitch/lang/<code>.txt`. Each English text (`en:`) is followed
by its translation. If a translation is empty, Lightswitch shows the English text.

```
# a button
en: Look for displays again
de: Erneut nach Bildschirmen suchen
```

- `%1`, `%2` stand for values (a name, a number). Keep them all, in any order.
- `&` goes before the letter that opens a menu item with the keyboard. Choose a different letter for
  each item of a menu.
- `one|many` has the forms for a number. The top of your file says how many forms you need.
- Short is better than literal. Notes with `max 14` give the number of letters that fit.

**To try yours without building anything**, put the file in `%APPDATA%\Lightswitch\lang` and choose it
under **Language**, which then appears in the settings menu. If you change the file, choose it again.
**Help and troubleshooting** > **Open diagnostics log** lists the lines that have a mistake.

**To start a new language,** run `python tools/lang.py new sv Svenska`. When a language is finished,
add it to `LANGUAGES_FINISHED` in `Lightswitch/CMakeLists.txt` and to `installer/Lightswitch.nsi`.
`python tools/lang.py check` finds mistakes, missing texts and texts that are probably too long.

In the source, every text people see is written as `T(L"...")`, and values are filled in with
`lang::Fill`. See the top of `Lang.hpp`, and run `python tools/lang.py update` after you add or change
a text. The log, the self-test report and `lsw` stay in English.
