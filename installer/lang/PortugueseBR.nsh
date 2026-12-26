; The installer's own texts for PortugueseBR (the rest of its windows is NSIS' own and translated there).
; To translate one, change what is in quotes and take away "; not translated yet" behind it.
; What starts with $ or ${ stands for a name or a number and stays; $\r$\n is a new line, $\" a quotation mark.
; Lines with ; are written anew by tools/lang.py.

; ---- The pages ----

; the title of the first page
${Text} WelcomeTitle "Welcome to ${NAME} ${VERSION}" ; not translated yet

; the first page; at most 500 characters
${Text} WelcomeNew "${NAME} puts brightness, HDR, sound devices and your PC's lighting in the notification area, next to the clock.$\r$\n$\r$\nIt doesn't change your lighting until you turn a device on. This installer needs administrator rights, but ${NAME} itself runs without them." ; not translated yet

${Text} WelcomeSame "${NAME} ${VERSION} is already installed. This will reinstall it in the same folder.$\r$\n$\r$\nYou'll keep your settings and scenes." ; not translated yet

; $0: the version that is installed
${Text} WelcomeUpdate "${NAME} version $0 is installed. This will update it to version ${VERSION} in the same folder.$\r$\n$\r$\nYou'll keep your settings and scenes." ; not translated yet

; below one of the three above; at most 350 characters
${Text} WelcomeUnsigned "This file is not code-signed yet, so Windows shows its publisher as unknown. To check it, compare its SHA-256 with the one on the release page: github.com/OverbuiltWorks/lightswitch/releases" ; not translated yet

${Text} ComponentsTop "Select the shortcuts you want. ${NAME} itself is always installed." ; not translated yet

; instead of the one above when a version is installed; "Install" is the button below, as NSIS names it in your language (InstallBtn in its .nlf file)
${Text} ComponentsTopUpdate "Select the shortcuts you want. If ${NAME} is running, it will close when you click Install." ; not translated yet

; the three boxes on that page
${Text} SectionMain "${NAME} (required)" ; not translated yet

${Text} SectionStartMenu "Start menu shortcut" ; not translated yet

${Text} SectionDesktop "Desktop shortcut" ; not translated yet

${Text} DirectoryTop "${NAME} will be installed for everyone who uses this PC, in its own folder directly inside Program Files.$\r$\n$\r$\nTo continue, enter a folder that doesn't exist yet." ; not translated yet

; the title of the page when the installation has stopped
${Text} StoppedTitle "Nothing was installed" ; not translated yet

${Text} StoppedText "Nothing on your PC was changed. You can run this installer again." ; not translated yet

; the last page; the sun is the program's icon
${Text} FinishText "${NAME} ${VERSION} is installed. Look for its sun icon next to the clock. If you don't see it, click the small arrow beside the clock.$\r$\n$\r$\nClick the sun for brightness, HDR, sound and lighting. Right-click it for the menu." ; not translated yet

; a check box on the last page
${Text} FinishStart "Start ${NAME} now" ; not translated yet

; the uninstaller's first page
${Text} UninstallTop "${NAME} will be removed from the folder below. Your settings and the log will be kept. The last page shows where to find them." ; not translated yet

; ---- Questions and notes ----

${Text} OnlyOneOpen "Another ${NAME} installer or uninstaller is already open. Finish or close it first." ; not translated yet

${Text} WindowsTooOld "${NAME} needs 64-bit Windows 10, version 1803 or newer, or Windows 11." ; not translated yet

${Text} CloseIt "${NAME} is running. Click OK to close it and continue." ; not translated yet

${Text} StillRunning "${NAME} is still running, possibly for another user of this PC.$\r$\n$\r$\nQuit it from its icon's menu, then click Retry." ; not translated yet

${Text} FolderNotAllowed "${NAME} can only be installed in its own folder directly inside Program Files.$\r$\n$\r$\nIf an earlier version is installed somewhere else, uninstall it first." ; not translated yet

; $INSTDIR: the folder
${Text} FolderExists "$INSTDIR already exists. Choose a new folder for ${NAME}." ; not translated yet

; $1: the drive ("C:"), $2: a number
${Text} NoRoom "There isn't enough free space on $1. ${NAME} needs $2 MB.$\r$\n$\r$\nNothing was changed. Free up some space, then run this installer again." ; not translated yet

; $R1: a file's name
${Text} FileInUse "Another program is using $R1, so it can't be replaced.$\r$\n$\r$\nClose that program and click Retry, or click Cancel to leave everything unchanged." ; not translated yet

; ---- What the list of steps says ("Show details") ----

; $R1: a file's name
${Text} FileNotReplaced "$R1 could not be replaced. Nothing was changed." ; not translated yet

; ${UPDATE}: a folder
${Text} UpdateInUse "Another program is using a file in ${UPDATE}. Close it, then run this installer again." ; not translated yet

; $0, $1: numbers; "Memory temperatures and CPU fan" as in the program's menu
${Text} AccessListNotSet "The install folder's permissions could not be set ($0, $1), so Memory temperatures and CPU fan won't be available" ; not translated yet

; $0: a number
${Text} HelperNotBack "Sensor helper (Memory temperatures and CPU fan) could not be reinstalled ($0)" ; not translated yet

${Text} HelperBack "Sensor helper (Memory temperatures and CPU fan) reinstalled" ; not translated yet

; ---- The shortcuts ----

; what a shortcut says when the mouse is over it
${Text} ShortcutComment "HDR, brightness and lighting control" ; not translated yet

; ---- Uninstalling ----

; $R0: a folder; "Settings > Apps" as Windows calls them
${Text} WrongUninstaller "This uninstaller belongs to a different copy of ${NAME} than the one in $R0, so nothing was removed.$\r$\n$\r$\nTo uninstall ${NAME}, use Settings > Apps." ; not translated yet

${Text} NotRegistered "Windows has no record of ${NAME} being installed, and this uninstaller isn't in its own folder inside Program Files, so nothing was removed." ; not translated yet

; the name in brackets and the command stay as they are; at most 1000 characters
${Text} TaskNotRemoved "The sensor helper's scheduled task (Lightswitch memory sensors) could not be removed, so ${NAME} was not uninstalled. Its files and its entry in Settings > Apps are still there.$\r$\n$\r$\nTry uninstalling again. If that fails, open a command prompt as administrator and remove the task with$\r$\n  schtasks /Delete /TN $\"Lightswitch memory sensors$\" /F$\r$\nThen uninstall ${NAME}." ; not translated yet

${Text} FansMayStay "The motherboard's fan chip didn't respond, so some fans may still run at the speed ${NAME} set.$\r$\n$\r$\nRestart the PC to return control to the motherboard." ; not translated yet

; at most 1000 characters
${Text} Removed "${NAME} has been removed.$\r$\n$\r$\nYour settings and the log are still on this PC. To remove them too, delete:$\r$\n  - the registry key HKEY_CURRENT_USER\Software\Lightswitch$\r$\n  - the folder %LOCALAPPDATA%\Lightswitch$\r$\n  - if they exist, the folders %APPDATA%\Lightswitch (an Alienware key file you copied) and %TEMP%\Lightswitch (a self-test report)$\r$\n(for each account that used ${NAME})." ; not translated yet
