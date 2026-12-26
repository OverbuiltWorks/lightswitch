Lightswitch
===========

Lightswitch is a small Windows tray program. It puts an HDR switch, a brightness slider for
every display, a Night light switch and your PC's RGB lighting in one flyout. It can also show
a stats page on the Lian Li Universal Screen. It's free and open source (GPL, version 3 or
later), made by Overbuilt Works.

The documents, releases and issues are on the project page:

    https://github.com/OverbuiltWorks/lightswitch

There you'll find an overview with the supported hardware (README.md), the user guide
(docs/GUIDE.md), which parts run with which rights and what they write where
(docs/HOW-IT-USES-RIGHTS.md), the devices and the self-test report (docs/DEVICES.md) and the
list of changes (CHANGELOG.md). If you have a question or a problem, open an issue there or
write to support@overbuiltworks.com.

The files
---------

Lightswitch.exe          the tray program
lsw.exe                  the command-line tool: HDR, scenes, lights and brightness (lsw --help)
lsw-sensors.exe          the sensor helper, only in the installed copy
libusb-1.0.dll           a USB library Lightswitch.exe needs for the Lian Li devices
LICENSE.txt              the license: GNU General Public License, version 3
THIRD-PARTY-NOTICES.txt  the licenses of the parts that come from other projects
CREDITS.md               the projects Lightswitch builds on

Portable copy: extract all the files to one folder first. If you run Lightswitch.exe from inside
the zip, or copy it out on its own, it starts without the Lian Li devices.

Removing it
-----------

Installed copy: Settings > Apps > Installed apps > Lightswitch > Uninstall.

Portable copy: if you checked "Start when signing in" in its Settings menu, uncheck it. Then quit
Lightswitch from its menu and delete this folder.

Your settings and the log stay on the PC either way. To remove them too, delete the registry key
HKEY_CURRENT_USER\Software\Lightswitch and the folder %LOCALAPPDATA%\Lightswitch. You may also
have two more folders: %APPDATA%\Lightswitch, if you put the Alienware AW2725QF key file or a
translation there, and %TEMP%\Lightswitch, if the self-test ever wrote its report there.
