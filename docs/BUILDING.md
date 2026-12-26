# Building Lightswitch

Lightswitch is built on Windows with CMake, Ninja and the llvm-mingw toolchain (Clang for Windows,
with its own Windows headers). You don't need Visual Studio, a Windows SDK or a package manager. The
C++ runtime is linked in, so the result is three stand-alone programs and one DLL (libusb).

## 1. Get the tools

| Tool | Version used for 0.9.0 | Download |
|---|---|---|
| llvm-mingw, the `ucrt-x86_64` zip | 20261020 | https://github.com/mstorsjo/llvm-mingw/releases |
| CMake | 3.21 or newer (4.4.5 was used) | https://cmake.org/download/ |
| Ninja | 1.13.2 | https://github.com/ninja-build/ninja/releases |
| NSIS 3, only for the installer | 3.13 | https://nsis.sourceforge.io/Download |
| Git, optional (for the version number) | any | https://git-scm.com/ |

Unpack them into one folder, for example `D:\buildtools`, so it looks like this:

```
D:\buildtools\llvm-mingw-20261020-ucrt-x86_64\bin\x86_64-w64-mingw32-clang++.exe
D:\buildtools\cmake-4.4.5-windows-x86_64\bin\cmake.exe
D:\buildtools\ninja\ninja.exe
D:\buildtools\nsis\makensis.exe
```

The llvm-mingw zip for 20261020 has this SHA-256, as shown on its release page. Check it in
PowerShell before unpacking:

```powershell
(Get-FileHash .\llvm-mingw-20261020-ucrt-x86_64.zip -Algorithm SHA256).Hash
# FD5462B7F5D93B2FF981FCD3F9C7E427E47F3203C64EA91C27BCC444EEBD74CD
```

**The source folder and the build folder must not contain a `$` anywhere in their path.**
Ninja mangles the `$` in the path of one of libusb's files and the link fails.

## 2. Put the tools on PATH

In the PowerShell window you build in:

```powershell
$t = 'D:\buildtools'
$env:PATH = "$t\llvm-mingw-20261020-ucrt-x86_64\bin;$t\cmake-4.4.5-windows-x86_64\bin;$t\ninja;$t\nsis;$env:PATH"
```

Check that each one runs:

```powershell
x86_64-w64-mingw32-clang++ --version
cmake --version
ninja --version
makensis /VERSION
```

This only lasts for that window. The script in step 4 can also find the tools by itself.

## 3. Configure and build

From the repository root:

```powershell
cmake -S . -B out -G Ninja "-DCMAKE_TOOLCHAIN_FILE=build/mingw-toolchain.cmake" "-DCMAKE_BUILD_TYPE=Release"
cmake --build out
```

The result is in `out`:

- `Lightswitch.exe`, the tray program
- `lsw.exe`, the command-line tool
- `lsw-sensors.exe`, the sensor helper. It reads memory temperatures and the CPU fan, and resets the
  Universal Screen's USB port. It is the only part that runs with administrator rights (see
  [HOW-IT-USES-RIGHTS.md](HOW-IT-USES-RIGHTS.md)), and only the installer ships it. It's a separate
  target (`lsw-sensors/`) and shares only these files with the tray program: `common/PathTrust.cpp`
  (the permission check), `common/MemorySensors.h` (the layout of the data it publishes),
  `common/ScreenPortMemory.h` (its note of where the screen's port is) and `common/FanSettings.h`
  (where fan control keeps its settings). The code that resets the port is in
  `lsw-sensors/screen-port.cpp`.
- `libusb-1.0.dll`, needed by `Lightswitch.exe` (keep it in the same folder)

The build has no warnings. Please keep it that way.

`out\lightswitch-tests.exe` runs the unit tests. It prints any failure and exits with the number of
failures. It simulates devices, smart lights, GitHub and the sensor chips in memory or on 127.0.0.1,
so it never reaches a real one. Tests that have to wait run in separate processes.
`lightswitch-tests.exe --only <suite>` runs one suite.

After a change to `lsw-sensors/fan-*.cpp` or `superio.cpp`, also run
`lightswitch-fan-proof.exe 6000 8 30` from the build folder (up to 30 minutes). It ends the fan
processes thousands of times against a simulated chip. The last line must read
`always given back (0 failed)`. It can't reach a real chip.

To check the whole program without touching any device, run
`out\Lightswitch.exe --selftest <folder>`. It only reads, and writes its report to that folder.

### The version number

CMake prints it (`-- Lightswitch version 0.9.0`) and writes it to `out\version.txt`. It comes from
the nearest git tag of the form `vMAJOR.MINOR.PATCH`, if the tagged commit has a `VERSION` file. On
commits after a tag, the number gains the commit count and hash (for example `0.9.0-3-g1a2b3c4`),
and `-dirty` when there are uncommitted changes. Without git, or without such a tag, CMake uses the
number in the `VERSION` file.

To make a release: set `VERSION`, commit, and tag the commit `v<version>`.

## 4. Installer and portable zip

`tools\Build-Release.ps1` does everything: a fresh configure and build, then the installer and the
portable zip.

```powershell
powershell -ExecutionPolicy Bypass -File tools\Build-Release.ps1 -Toolchain D:\buildtools -Clean
```

- `-Toolchain` is the folder from step 1. The script looks in its subfolders for llvm-mingw, CMake,
  Ninja and NSIS. Leave it out if the tools are already on PATH.
- `-Clean` deletes the build folder first.
- `-BuildDir` (default `out\release`) and `-OutDir` (default `out\dist`) set the folders it uses.
  Each build deletes `<BuildDir>\stage`, so the script refuses a build folder that is the
  repository, a folder above it, a drive root or a folder that holds the `-OutDir` folder. Except
  with `-PackageOnly`, it also refuses a folder that exists, isn't empty and holds no CMake build of
  Lightswitch. It makes these checks before it deletes anything.
- `-StageOnly` stops after copying the files that ship to `<BuildDir>\stage`. `-PackageOnly` makes
  the installer and the zip from the files already in that folder, without a build.
- `-SignDryRun` shows the commands that would sign the files, and signs nothing. Signing itself is
  off unless three environment variables are set. See
  [CODE-SIGNING-POLICY.md](CODE-SIGNING-POLICY.md#for-maintainers-signing-a-release).

The installer gets its version information (product version and file version) from
`<BuildDir>\version-info.txt`, which CMake writes. Every executable carries the same values.

The file names use the number in the `VERSION` file. On the commit tagged `v<that number>`, with
nothing uncommitted, they are the plain release names. On any other commit, or with uncommitted
changes, `-dev` is added (`Lightswitch-0.9.0-dev-Setup.exe`). The script works in both cases. It
also stops if `makensis` is older than 3.09 (CVE-2023-37378).

The results, in `out\dist`:

- `Lightswitch-<version>-Setup.exe`: the installer. It installs for all users under Program Files
  (one UAC prompt), upgrades in place, and has an uninstaller.
- `Lightswitch-<version>-portable.zip`: `Lightswitch.exe`, `lsw.exe`, `libusb-1.0.dll`,
  `LICENSE.txt`, `THIRD-PARTY-NOTICES.txt`, `CREDITS.md` and `README.txt`, all at the top of the
  zip. It leaves out `lsw-sensors.exe`. The helper runs with administrator rights, so it ships only
  in the installer, whose folder only administrators can change.
- `SHA256SUMS.txt`: the checksums of both.

`README.txt` (from `installer/README.txt`) explains in plain text what Lightswitch is, where to find
the project and its documents, and how to remove it. The installer puts it in the install folder
too. Include `LICENSE.txt`, `THIRD-PARTY-NOTICES.txt` and `CREDITS.md` with every copy you pass on.

To make only the installer by hand, put `Lightswitch.exe`, `lsw.exe`, `lsw-sensors.exe`,
`libusb-1.0.dll`, `LICENSE.txt` (a copy of `LICENSE`), `THIRD-PARTY-NOTICES.txt`, `CREDITS.md`
and `README.txt` (a copy of `installer/README.txt`) in `out\stage`, then run from the
repository root (with full paths: `makensis` resolves them from the script's folder):

```powershell
makensis /DVERSION=0.9.0 /DVERSION4=0.9.0.0 "/DSTAGE=$PWD\out\stage" "/DSRC=$PWD" "/DOUTFILE=$PWD\out\Lightswitch-0.9.0-Setup.exe" installer\Lightswitch.nsi
```

`installer\make-side.py` draws `installer\side.bmp` (needs Pillow). If the staged `Lightswitch.exe`
is signed, `Build-Release.ps1` passes `/DSIGNED=1` to `makensis`, and the installer leaves out the
note that it isn't signed.

**What the built-in updater relies on.** The names `Lightswitch-<version>-Setup.exe`,
`Lightswitch-<version>-portable.zip` and `SHA256SUMS.txt` are fixed, because versions from 0.12.0 on
look for them. The portable zip has to stay flat, with plain names, because an updater refuses a zip
with a folder in it. Upload all files before you make the release public. The updater doesn't offer
a release marked as pre-release.

What you build yourself is not signed; see [UNSIGNED-BUILDS.md](UNSIGNED-BUILDS.md).

## Testing the installer

`tools\Test-Installer.ps1 -Toolchain D:\buildtools` tests the installer without installing anything:
first installs, updates from 0.9.2 and 0.11.1, going back, files in use, a full disk, a PC that
loses power halfway, uninstalls. It makes a variant of the script that uses private folders and
registry keys and stand-ins for the programs. It needs no administrator rights and refuses to run
with them. It takes about fifteen minutes. `-Only 'uninstall*'` runs only the matching tests.

`tests/settings-history/run.sh <work folder>` (Git Bash, with the tools from step 1 and Python on
PATH) builds 0.9.2, 0.11.1 and the working tree and lets each read the settings the others wrote,
using private registry files.

## Continuous integration

`.github/workflows/build.yml` builds on GitHub's `windows-latest` runner with the same tools,
downloaded by pinned version and checked against their SHA-256. It first checks the texts and
translations (`python tools/lang.py check`, which needs Python 3.8 or later). Pull requests get the
plain build (`Lightswitch.exe`, `lsw.exe`, `lsw-sensors.exe`, `libusb-1.0.dll`) as an artifact. Tags
`v*` also run the unit tests and make the installer and the portable zip. A second job then attaches
them and `SHA256SUMS.txt` to a draft GitHub release, created by the Actions bot, with the version's
section of `CHANGELOG.md` as its notes. The programs alone are kept as the artifact
`lightswitch-stage-v<version>`, for signing. The maintainer publishes the draft.

## Building on Linux

The same commands work with llvm-mingw for Linux. `build/mingw-toolchain.cmake` uses the standard
`x86_64-w64-mingw32-*` tool names and adds a small header shim (`build/mingw-compat`) for
case-sensitive file systems. The installer needs NSIS's `makensis`, which is also available for
Linux. `Build-Release.ps1` itself is written for Windows PowerShell.

## The icons

`make-icons.py` generates the icons in `Lightswitch/icons` (Python 3 with Pillow: run
`python make-icons.py` in that folder). The `.ico` files are committed, so you only need this to
change them.

## Layout of the source

| Folder | What |
|---|---|
| `Lightswitch/` | The tray program: tray icon, flyout, brightness, settings, autostart, presets, self-test |
| `Lightswitch/lighting/` | The lighting engine and its drivers (OpenRGB client, Razer, Lian Li, Alienware, Windows Dynamic Lighting) and the Universal Screen's stats page |
| `Lightswitch/lighting/net/` | Smart lights: finding, pairing and driving WLED, Philips Hue, Nanoleaf and Govee lights |
| `Lightswitch/lang/` | The translations, one text file for each language. `tools/lang-pack.cpp` packs them into the program during the build |
| `lsw/` | The command-line tool |
| `lsw-sensors/` | The sensor helper (administrator rights; reads the memory modules' temperatures and the ITE or Nuvoton sensor chip's fans and temperatures, resets the one USB port the Universal Screen sits on when the screen drops off USB, on a capped schedule, and holds fan control, which is locked) |
| `common/` | HDR switching and shared Windows setup, used by the programs. `AppIds.h` holds every name the program leaves on a PC; `PathTrust.*` is the permission check; `MemorySensors.h` the helper's output; `ScreenPortMemory.h` the helper's note of the screen's port; `RemoteControl.h` the requests `lsw` can send to the tray program |
| `tests/` | The unit tests, their simulated devices, the fan control proof and the tests of the installer and the settings |
| `ext/` | Third-party code, each with its own license: libusb, tinyuz, HDiffPatch's libdivsufsort |
| `installer/` | The NSIS script, and the `README.txt` that ships with every copy |
| `build/` | The CMake toolchain file and version logic |
| `tools/` | The release script, the installer's test, and the translations' tools. `tools/diagnostics/` has read-only helpers for bug reports |

## Diagnostic helpers

`tools\diagnostics\` has small read-only tools: a DDC/CI probe (`ddc-probe.cpp`; the command to
build it is in its first lines), an RGB software audit (`rgb-audit.ps1`), a CPU sampler
(`cpu-sample.ps1`) and a lister of Razer kernel objects (`razer-objects.ps1`). None of them
changes anything. `smart-lights-sim.py` is a simulated WLED, Hue, Nanoleaf and Govee light, for
working on smart lights without the real ones.
