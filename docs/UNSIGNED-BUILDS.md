# Unsigned builds

Lightswitch's releases are signed from version 0.12.1 on. This page is about the versions before it
and about copies you build yourself. Their files (`Lightswitch.exe`, `lsw.exe`, `lsw-sensors.exe`,
`libusb-1.0.dll`, the installer and its uninstaller) have no signature.

**To check a signed version,** right-click the installer or `Lightswitch.exe`, choose **Properties**,
then **Digital Signatures** and **Details**. Make sure Windows reports that the signature is OK. The
name it shows is the person behind Overbuilt Works, not Overbuilt Works itself. The checksums below
work for every version.

## What that means for you

- **Windows SmartScreen warns you** ("Windows protected your PC", publisher unknown) the first time
  you start the installer, or `Lightswitch.exe` from the portable zip. To start it, choose
  "More info" and then "Run anyway".
- **Some UAC prompts show "Unknown publisher".** UAC prompts are the ones Windows shows when a
  program needs administrator rights. Lightswitch causes one in five places only:
  - the installer (also when **Update now** starts it) and the uninstaller
  - turning **Memory temperatures and CPU fan** on or off (the prompt is for `lsw-sensors.exe`)
  - **Restart OpenRGB**, when OpenRGB runs as a service (the prompt is for Windows' own `cmd.exe`)
  - **Reconnect** or **Reconnect the screen** for the Lian Li Universal Screen (the prompt is for
    Windows' own `pnputil.exe`)
  - **Close them**, when a lighting program it closes runs as Windows services or has a window that
    runs with administrator rights (the prompt is for Windows' own `cmd.exe`)

  The prompts for the installer, the uninstaller and `lsw-sensors.exe` show "Unknown publisher". The
  prompts for `cmd.exe` and `pnputil.exe` name Microsoft's own program. **Install OpenRGB** starts
  winget, which asks for its own rights.

  Lightswitch never asks when it starts or when you sign in, and the tray program never asks for
  administrator rights at all. If you see a prompt for `Lightswitch.exe` itself, it isn't from
  Lightswitch, so decline it.
- **Update now** checks a new version's file against the checksums on the release page and GitHub's
  own record of it before using it. That catches a damaged or swapped download. It can't show that
  the release itself is genuine; only a signature could.
- **Windows can't tell you whether this project built a file.** Download only from the project's
  Releases page, and compare the file's SHA-256 with `SHA256SUMS.txt` there. To get the SHA-256, run
  `Get-FileHash .\Lightswitch-<version>-Setup.exe` in PowerShell, with the version of the file you
  downloaded. The project's public GitHub Actions workflow builds the release files from the tagged
  source, with a public log.
- Some antivirus programs are more suspicious of unsigned programs that talk to hardware. If one
  blocks the installer, check its SHA-256 as described above. If it matches, restore the file or
  report a false positive to the vendor.

## The policy

[CODE-SIGNING-POLICY.md](CODE-SIGNING-POLICY.md) covers who builds, reviews and approves the signed
releases, whom the signature names, and the privacy statement.
