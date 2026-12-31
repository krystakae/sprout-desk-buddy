; NSIS Installer Script for Sprout Desk Buddy (per-user, no UAC, silent auto-update ready)
; Built with NSIS v3.11 built-in includes only.

!ifndef APP_VERSION
  !define APP_VERSION "1.4.1"
!endif
!ifndef SOURCE_DIR
  !define SOURCE_DIR "..\dist\Sprout"
!endif
!ifndef ICON_FILE
  !define ICON_FILE "..\app\sprout.ico"
!endif
!ifndef OUT_FILE
  !define OUT_FILE "..\dist\SproutSetup.exe"
!endif

!define APP_NAME "Sprout Desk Buddy"
!define APP_PUBLISHER "krystakae"
!define APP_EXE "Sprout.exe"
!define UNINSTALL_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\SproutDeskBuddy"
!define RUN_KEY "Software\Microsoft\Windows\CurrentVersion\Run"
!define RUN_VALUE "SproutDeskBuddy"
!define APP_URL "https://github.com/krystakae/sprout-desk-buddy"

Unicode True
SetCompressor /SOLID lzma
RequestExecutionLevel user

Name "${APP_NAME} v${APP_VERSION}"
OutFile "${OUT_FILE}"
InstallDir "$LOCALAPPDATA\Programs\SproutDeskBuddy"
InstallDirRegKey HKCU "${UNINSTALL_KEY}" "InstallLocation"
BrandingText "Sprout Desk Buddy v${APP_VERSION}"

VIProductVersion "${APP_VERSION}.0"
VIAddVersionKey /LANG=1033 "ProductName" "${APP_NAME}"
VIAddVersionKey /LANG=1033 "CompanyName" "${APP_PUBLISHER}"
VIAddVersionKey /LANG=1033 "FileDescription" "${APP_NAME} Windows Installer"
VIAddVersionKey /LANG=1033 "FileVersion" "${APP_VERSION}"
VIAddVersionKey /LANG=1033 "ProductVersion" "${APP_VERSION}"
VIAddVersionKey /LANG=1033 "LegalCopyright" "Copyright (c) 2026 ${APP_PUBLISHER} (GPLv3)"

!include "MUI2.nsh"
!include "FileFunc.nsh"
!include "LogicLib.nsh"

Var IsUpdate
Var LaunchMinimized
Var WaitPid
Var HadStartup
Var HadDesktop
Var InstallSizeKB

!define MUI_ICON "${ICON_FILE}"
!define MUI_UNICON "${ICON_FILE}"
!define MUI_ABORTWARNING

!define MUI_WELCOMEPAGE_TITLE "Welcome to ${APP_NAME}"
!define MUI_WELCOMEPAGE_TEXT "This wizard installs ${APP_NAME} v${APP_VERSION} for your Windows account (no admin prompt needed!).$\r$\n$\r$\nIt includes the desktop companion app, offline ESP32 firmware images, shortcuts, and silent GitHub auto-updates."

!define MUI_FINISHPAGE_RUN "$INSTDIR\${APP_EXE}"
!define MUI_FINISHPAGE_RUN_TEXT "Launch ${APP_NAME}"

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "English"

Function LogUpdateStep
  Exch $0
  Push $1
  ${If} $IsUpdate == 1
    CreateDirectory "$APPDATA\SproutDeskBuddy"
    FileOpen $1 "$APPDATA\SproutDeskBuddy\updater.log" a
    ${If} $1 != ""
      FileSeek $1 0 END
      FileWrite $1 "[SproutSetup v${APP_VERSION}] $0$\r$\n"
      FileClose $1
    ${EndIf}
  ${EndIf}
  Pop $1
  Pop $0
FunctionEnd

Function .onInit
  StrCpy $IsUpdate 0
  StrCpy $LaunchMinimized 0
  StrCpy $WaitPid ""
  StrCpy $HadStartup 0
  StrCpy $HadDesktop 0

  ${GetParameters} $R0
  ClearErrors
  ${GetOptions} $R0 "/UPDATE" $R1
  ${IfNot} ${Errors}
    StrCpy $IsUpdate 1
  ${EndIf}

  ClearErrors
  ${GetOptions} $R0 "/MINIMIZED" $R1
  ${IfNot} ${Errors}
    StrCpy $LaunchMinimized 1
  ${EndIf}

  ClearErrors
  ${GetOptions} $R0 "/WAITPID=" $R1
  ${IfNot} ${Errors}
    StrCpy $WaitPid $R1
  ${EndIf}

  ; Record existing user preferences so silent updates preserve them cleanly
  ClearErrors
  ReadRegStr $R2 HKCU "${RUN_KEY}" "${RUN_VALUE}"
  ${IfNot} ${Errors}
    ${If} $R2 != ""
      StrCpy $HadStartup 1
    ${EndIf}
  ${EndIf}

  ${If} ${FileExists} "$DESKTOP\${APP_NAME}.lnk"
    StrCpy $HadDesktop 1
  ${EndIf}
FunctionEnd

Function StopRunningSprout
  Push $0
  Push $1
  Push $2

  ${If} $WaitPid != ""
    Push "Waiting for PID $WaitPid to exit"
    Call LogUpdateStep
    ; SYNCHRONIZE = 0x00100000
    System::Call 'kernel32::OpenProcess(i 0x00100000, i 0, i $WaitPid) p .r1'
    ${If} $1 P<> 0
      System::Call 'kernel32::WaitForSingleObject(p r1, i 8000) i .r2'
      System::Call 'kernel32::CloseHandle(p r1)'
    ${EndIf}
  ${EndIf}

  nsExec::ExecToStack 'taskkill /F /T /IM ${APP_EXE}'
  Pop $0
  Pop $1
  Sleep 500

  ; Retry removing Sprout.exe in case AV or a handle briefly holds it open
  StrCpy $2 0
  ${DoWhile} $2 < 6
    ${IfNot} ${FileExists} "$INSTDIR\${APP_EXE}"
      ${ExitDo}
    ${EndIf}
    ClearErrors
    Delete "$INSTDIR\${APP_EXE}"
    ${IfNot} ${Errors}
      ${ExitDo}
    ${EndIf}
    Sleep 400
    IntOp $2 $2 + 1
  ${Loop}

  Pop $2
  Pop $1
  Pop $0
FunctionEnd

Section "Sprout Desk Buddy (required)" SecCore
  SectionIn RO

  Push "Starting install into $INSTDIR (update=$IsUpdate, minimized=$LaunchMinimized)"
  Call LogUpdateStep

  Call StopRunningSprout

  ; Clear old PyInstaller _internal tree so stale libraries never linger across upgrades
  ${If} ${FileExists} "$INSTDIR\_internal\*.*"
    RMDir /r "$INSTDIR\_internal"
  ${EndIf}

  SetOutPath "$INSTDIR"
  File /r "${SOURCE_DIR}\*.*"

  WriteUninstaller "$INSTDIR\Uninstall.exe"

  ; Start Menu shortcuts
  CreateDirectory "$SMPROGRAMS\${APP_NAME}"
  CreateShortCut "$SMPROGRAMS\${APP_NAME}\${APP_NAME}.lnk" "$INSTDIR\${APP_EXE}" "" "$INSTDIR\${APP_EXE}" 0 SW_SHOWNORMAL "" "Sprout: Cozy Cottagecore Desk Buddy"
  CreateShortCut "$SMPROGRAMS\${APP_NAME}\Uninstall Sprout.lnk" "$INSTDIR\Uninstall.exe" "" "$INSTDIR\Uninstall.exe" 0

  ; Preserve user choices on silent update and refresh their shortcut/startup target paths
  ${If} $IsUpdate == 1
    ${If} $HadDesktop == 1
      CreateShortCut "$DESKTOP\${APP_NAME}.lnk" "$INSTDIR\${APP_EXE}" "" "$INSTDIR\${APP_EXE}" 0 SW_SHOWNORMAL "" "Sprout: Cozy Cottagecore Desk Buddy"
    ${EndIf}
    ${If} $HadStartup == 1
      WriteRegStr HKCU "${RUN_KEY}" "${RUN_VALUE}" '"$INSTDIR\${APP_EXE}" --minimized'
    ${EndIf}
  ${EndIf}

  ; Add/Remove Programs metadata (per-user HKCU)
  ${GetSize} "$INSTDIR" "/S=0K" $0 $1 $2
  IntFmt $InstallSizeKB "0x%08X" $0

  WriteRegStr HKCU "${UNINSTALL_KEY}" "DisplayName" "${APP_NAME}"
  WriteRegStr HKCU "${UNINSTALL_KEY}" "DisplayVersion" "${APP_VERSION}"
  WriteRegStr HKCU "${UNINSTALL_KEY}" "Publisher" "${APP_PUBLISHER}"
  WriteRegStr HKCU "${UNINSTALL_KEY}" "DisplayIcon" "$INSTDIR\${APP_EXE},0"
  WriteRegStr HKCU "${UNINSTALL_KEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKCU "${UNINSTALL_KEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegStr HKCU "${UNINSTALL_KEY}" "QuietUninstallString" '"$INSTDIR\Uninstall.exe" /S'
  WriteRegStr HKCU "${UNINSTALL_KEY}" "URLInfoAbout" "${APP_URL}"
  WriteRegDWORD HKCU "${UNINSTALL_KEY}" "NoModify" 1
  WriteRegDWORD HKCU "${UNINSTALL_KEY}" "NoRepair" 1
  WriteRegDWORD HKCU "${UNINSTALL_KEY}" "EstimatedSize" $InstallSizeKB

  Push "Install completed successfully"
  Call LogUpdateStep
SectionEnd

Section "Desktop Shortcut" SecDesktop
  ${If} $IsUpdate == 0
    SetOutPath "$INSTDIR"
    CreateShortCut "$DESKTOP\${APP_NAME}.lnk" "$INSTDIR\${APP_EXE}" "" "$INSTDIR\${APP_EXE}" 0 SW_SHOWNORMAL "" "Sprout: Cozy Cottagecore Desk Buddy"
  ${EndIf}
SectionEnd

Section "Start Sprout with Windows" SecStartup
  ${If} $IsUpdate == 0
    WriteRegStr HKCU "${RUN_KEY}" "${RUN_VALUE}" '"$INSTDIR\${APP_EXE}" --minimized'
  ${EndIf}
SectionEnd

!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
  !insertmacro MUI_DESCRIPTION_TEXT ${SecCore} "Core Sprout Desk Buddy app, bundled ESP32 firmware images, and Start Menu shortcuts."
  !insertmacro MUI_DESCRIPTION_TEXT ${SecDesktop} "Place a cozy Sprout shortcut on your Desktop."
  !insertmacro MUI_DESCRIPTION_TEXT ${SecStartup} "Launch Sprout quietly in your system tray when you sign into Windows."
!insertmacro MUI_FUNCTION_DESCRIPTION_END

Function .onInstSuccess
  ${If} $IsUpdate == 1
    SetOutPath "$INSTDIR"
    ${If} $LaunchMinimized == 1
      Push "Relaunching $INSTDIR\${APP_EXE} --minimized"
      Call LogUpdateStep
      Exec '"$INSTDIR\${APP_EXE}" --minimized'
    ${Else}
      Push "Relaunching $INSTDIR\${APP_EXE}"
      Call LogUpdateStep
      Exec '"$INSTDIR\${APP_EXE}"'
    ${EndIf}
  ${EndIf}
FunctionEnd

Section "Uninstall"
  nsExec::ExecToStack 'taskkill /F /T /IM ${APP_EXE}'
  Pop $0
  Pop $1
  Sleep 500

  DeleteRegValue HKCU "${RUN_KEY}" "${RUN_VALUE}"
  DeleteRegKey HKCU "${UNINSTALL_KEY}"

  Delete "$DESKTOP\${APP_NAME}.lnk"
  RMDir /r "$SMPROGRAMS\${APP_NAME}"

  RMDir /r "$INSTDIR\_internal"
  Delete "$INSTDIR\${APP_EXE}"
  Delete "$INSTDIR\sprout-firmware.bin"
  Delete "$INSTDIR\sprout-firmware-merged.bin"
  Delete "$INSTDIR\sprout-firmware-sensors.bin"
  Delete "$INSTDIR\sprout-firmware-sensors-merged.bin"
  Delete "$INSTDIR\sprout.ico"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
SectionEnd
