# Code signing policy

## Status

Lightswitch releases are signed **from version 0.12.1 on**, with Azure Artifact Signing, Microsoft's
signing service. Earlier versions are not signed. [UNSIGNED-BUILDS.md](UNSIGNED-BUILDS.md) explains
what that means and how to check any version.

All releases follow the policy on this page. The project's README and every release's notes link to
it.

## Team roles

| Role | Who | What the role does |
|---|---|---|
| Authors | The owner of the GitHub organization [`OverbuiltWorks`](https://github.com/OverbuiltWorks), [Overbuilt Works](https://overbuiltworks.com) | may change the source in this repository directly |
| Reviewers | The owner of the GitHub organization [`OverbuiltWorks`](https://github.com/OverbuiltWorks), [Overbuilt Works](https://overbuiltworks.com) | review every change from anyone else (pull requests) before it is merged |
| Approvers | The owner of the GitHub organization [`OverbuiltWorks`](https://github.com/OverbuiltWorks), [Overbuilt Works](https://overbuiltworks.com) | sign each release by hand, after its tests have passed |

Every team member signs in to GitHub and to Azure with multi-factor authentication.

## How releases are built

- The programs are built only by the GitHub Actions workflow in this repository,
  [`.github/workflows/build.yml`](../.github/workflows/build.yml), from the public source, on
  GitHub-hosted runners. No program built on a personal computer is released or signed.
- A release starts with a `v<version>` tag on a commit whose `VERSION` file holds that number. The
  workflow refuses a tag that doesn't match. Every build tool it downloads is pinned to a version
  and checked against its SHA-256, and every action it uses is pinned to a commit.
- The workflow has no access to the signing account. It keeps the tag's programs as an artifact,
  which the approver downloads. `tools/Build-Release.ps1 -PackageOnly` then signs `Lightswitch.exe`,
  `lsw.exe`, `lsw-sensors.exe` and `libusb-1.0.dll`, makes the installer and the portable zip from
  the signed files, signs the uninstaller and the installer, and writes `SHA256SUMS.txt`. The script
  stops if a signature isn't valid, has no time stamp or has a different signer than the other
  files. The signed files then replace the unsigned ones in the draft release.
- Every executable and the installer carry the same product name ("Lightswitch") and the same
  product and file version, set in one place (`build/Version.cmake` and `build/VersionInfo.rc.in`).

`libusb-1.0.dll` is another project's library ([libusb](https://libusb.info)). It is signed here
because the same workflow builds it from its source in `ext/libusb`. The signature shows who built
this file, not who wrote libusb. A signed Lightswitch loads only the build of the library it was
made with. To use a build of your own, as the library's license allows, use a Lightswitch without a
signature: one you built, or the released one with its signature removed
(`signtool remove /s Lightswitch.exe`). An unsigned Lightswitch loads any build that has the same
functions. The portable zip file itself isn't signed, but the programs and the library inside it
are.

## Who the signature names, and what updates check

The certificate is issued to the person behind Overbuilt Works, after Microsoft has checked their
identity. Windows therefore names that person as the publisher, with their city and country, not
Overbuilt Works.

A signed copy of Lightswitch updates itself only to files with the same signer as its own. It reads
the signer from its own file when you choose **Update now**, so no name is written into the program:

| The copy you run | What it accepts, besides matching checksums and version |
|---|---|
| has a valid signature | programs with a valid signature by the same signer (below) |
| has a signature that Windows can't confirm | nothing: get the new version from the release page |
| has no signature (before 0.12.1, or built by yourself) | the checksums alone decide |

**The same signer** means all of this: exactly the same subject, a certificate for signing code, the
same public key of the authority at the top of the chain, and the same certificate profile. The
certificate itself and its key can't be compared, because Azure Artifact Signing makes new ones
every day, from several issuing authorities. Instead, each certificate of a profile holds a number
that Azure gives to that profile alone. (A certificate without such a number must have the very same
key.) If the subject or the profile ever has to change, the release notes will tell you to install
that one update by hand.

Windows also checks that no certificate in the chain was revoked. If it doesn't know yet, it asks
the authority, for 10 seconds at most. If there is no answer, the update continues and the log notes
it.

In the portable zip, `Lightswitch.exe`, `lsw.exe` and `libusb-1.0.dll` are each checked like this.
The program also holds the digest of the library that belongs to it, and the program's signature
covers that digest. An older `libusb-1.0.dll` is therefore refused even though its signature is
right, both during the update and each time it is loaded.

## Privacy

This program will not transfer any information to other networked systems unless specifically
requested by the user or the person installing or operating it.

The following was checked in the source (version 0.12.1):

- **Looking for a new version** happens only when the user chooses it in the menu, or once a week
  after the user has checked **Tell me about new versions** (off at first). It is one HTTPS request
  to api.github.com for the latest release, with the fixed name "Lightswitch" and no information
  about the user or the PC (`Lightswitch/UpdateNet.cpp`, `UpdateWatch.cpp`). **Update now**
  downloads the release's files from GitHub. A signed copy then has Windows look up whether the
  signing certificates were revoked, at the authority's own addresses (Microsoft's), unless this PC
  already knows.
- **Smart lights** are looked for only when the user presses **Find smart lights** or **Check**, and
  when a light the user added and turned on no longer responds at its address. After that the
  program talks only to the lights the user added or is pairing, only on the home network. Any
  address that is not private or link-local is refused. The program sends only questions about the
  light and its state, plus colors, brightness, on and off, and what pairing needs
  (`Lightswitch/lighting/net/`).
- **OpenRGB.** The program connects to an OpenRGB server on this PC, `127.0.0.1` port 6742
  (`Lightswitch/lighting/Lighting.cpp`, `OpenRGBClient.cpp`), to drive the lighting through OpenRGB.
  That connection never leaves the computer.
- **No telemetry and no crash reporting.** There is no other network connection in the program.
- **Installing OpenRGB** happens only when the user clicks the button for it and confirms a dialog
  that shows what will run: Windows' package manager,
  `winget install --id OpenRGB.OpenRGB -e --source winget`, which then downloads OpenRGB itself. If
  winget is missing, the same confirmed action opens `https://openrgb.org` in the user's browser.
- **The self-test report** is written to a local file only. Sharing it is up to the user, who
  attaches it to an issue by hand. Identifying details are removed from it first.
- **Sound and picture.** The effects that follow the sound or the main display work on the PC only.
  No part of the sound or the picture is kept or sent.
- The command-line tool (`lsw.exe`) and the sensor helper (`lsw-sensors.exe`) open no network
  connections at all.

OpenRGB (which Lightswitch can install with winget and talks to on this PC), PawnIO (a driver the
user installs for the sensor helper) and Windows' package manager (winget) are separate programs
with their own privacy policies.

## For maintainers: signing a release

Signing is off until three environment variables are set, all with full paths. If only some of them
are set, or a file is missing, `tools/Build-Release.ps1` stops before it does anything.

| Variable | Value |
|---|---|
| `LIGHTSWITCH_SIGN_METADATA` | the metadata file: JSON with `Endpoint`, `CodeSigningAccountName` and `CertificateProfileName`. It stays outside the repository |
| `LIGHTSWITCH_SIGN_DLIB` | `Azure.CodeSigning.Dlib.dll` from the Artifact Signing Client Tools (needs the .NET 8 runtime) |
| `LIGHTSWITCH_SIGNTOOL` | `signtool.exe` of the Windows SDK, for the same processor as the dlib |

The person who signs needs the role Artifact Signing Certificate Profile Signer and must be signed
in to Azure before the script starts (`az login`). The script never asks for a sign-in and shows
nothing from the metadata file.

1. Tag the commit. When the workflow has finished, download its artifact
   `lightswitch-stage-v<version>` into an empty folder. It holds `stage` and `version-info.txt`.
2. Check the setup. This signs nothing and sends nothing:
   `tools\Build-Release.ps1 -PackageOnly -SignDryRun -BuildDir <that folder> -OutDir <another>`
3. Run it again without `-SignDryRun`, on the tagged commit with nothing uncommitted.
4. Replace the draft's three files with the installer, the zip and `SHA256SUMS.txt`, then publish.

The script also stops if the certificate has no certificate profile number, if `libusb-1.0.dll`
isn't the one `Lightswitch.exe` was built with, or if the certificate holds a street address, a
postal code or an e-mail address, because anyone can read those in a signed file.

`tools\Test-Signing.ps1 -BuildDir <a finished build>` tests all this with a stand-in for
`signtool.exe`, without an account.
