; Independent native XMP candidate. Per-user, no Electron, GTA or MTA registry edits.
Unicode True
RequestExecutionLevel user
SetCompressor /SOLID lzma
!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "x64.nsh"
!define KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\XMP-Native-${BUILD}"
Name "XMP Native Beta candidate ${BUILD} (gameplay unverified)"
OutFile "${OUTFILE}"
InstallDir "$LOCALAPPDATA\XMP Native"
!define MUI_ABORTWARNING
!define MUI_ICON "..\branding\assets\xmp.ico"
!define MUI_WELCOMEPAGE_TEXT "Install the independent native XMP client. Electron is not required.$\r$\n$\r$\nRequires Windows 10/11 x64, legacy DirectX runtime, and your own legitimate supported GTA: San Andreas installation. GTA is NOT included. The normal engine checks remain in force.$\r$\n$\r$\nRe-run this installer to repair this build. Updates install side-by-side and migrate native settings without deleting older user data.$\r$\n$\r$\nThis is an unsigned private Beta candidate: gameplay acceptance is not yet certified."
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "..\LICENSE"
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
Function .onInit
 ${IfNot} ${RunningX64}
  MessageBox MB_ICONSTOP "This candidate requires Windows x64 (native engine is x86)." /SD IDOK
  Abort
 ${EndIf}
FunctionEnd
Section "Native client"
 InitPluginsDir
 SetOutPath "$PLUGINSDIR\runtime"
 File /r "${RUNTIME}\*"
 SetOutPath "$PLUGINSDIR\tools"
 File "..\scripts\Deploy-XmpCandidate.ps1"
 File "..\scripts\Manage-XmpRuntime.ps1"
 nsExec::ExecToLog '"$WINDIR\Sysnative\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File "$PLUGINSDIR\tools\Deploy-XmpCandidate.ps1" -Action Install -Root "$INSTDIR" -Build "${BUILD}" -Payload "$PLUGINSDIR\runtime" -LogPath "$TEMP\XMP-install-${BUILD}.log"'
 Pop $0
 ${If} $0 == 20
  MessageBox MB_ICONEXCLAMATION "XMP files installed and verified, but legacy DirectX prerequisites are missing or invalid. This is NOT an XMP install failure. See $INSTDIR\prerequisites.json for exact DLL names and official Microsoft links. Run Real-game diagnostics after installing Microsoft DirectX June 2010. Game launch is blocked until recheck passes." /SD IDOK
 ${ElseIf} $0 != 0
  MessageBox MB_ICONSTOP "Installation/repair failed; no success was declared. Close XMP/GTA, check free space and retry. Modified settings are retained. See Details." /SD IDOK
  SetErrorLevel 1
  Abort
 ${EndIf}
 SetOutPath "$INSTDIR"
 WriteUninstaller "$INSTDIR\Uninstall-${BUILD}.exe"
 CreateDirectory "$SMPROGRAMS\XMP Native"
 CreateShortcut "$SMPROGRAMS\XMP Native\XMP.lnk" "$INSTDIR\versions\${BUILD}\XMP.exe" "" "$INSTDIR\versions\${BUILD}\XMP.exe"
 CreateShortcut "$SMPROGRAMS\XMP Native\Real-game diagnostics.lnk" "$SYSDIR\WindowsPowerShell\v1.0\powershell.exe" '-NoProfile -STA -ExecutionPolicy Bypass -File "$INSTDIR\versions\${BUILD}\Invoke-XmpGameDiagnostic.ps1" -RuntimeRoot "$INSTDIR\versions\${BUILD}"' "$INSTDIR\versions\${BUILD}\XMP.exe"
 WriteRegStr HKCU "${KEY}" "DisplayName" "XMP Native candidate ${BUILD}"
 WriteRegStr HKCU "${KEY}" "DisplayVersion" "${BUILD}"
 WriteRegStr HKCU "${KEY}" "InstallLocation" "$INSTDIR\versions\${BUILD}"
 WriteRegStr HKCU "${KEY}" "UninstallString" '$\"$INSTDIR\Uninstall-${BUILD}.exe$\"'
 WriteRegStr HKCU "${KEY}" "Publisher" "XMP community (modified Multi Theft Auto)"
 WriteRegDWORD HKCU "${KEY}" "NoModify" 1
 WriteRegDWORD HKCU "${KEY}" "NoRepair" 1
SectionEnd
Section "Uninstall"
 InitPluginsDir
 SetOutPath "$PLUGINSDIR\tools"
 File "..\scripts\Deploy-XmpCandidate.ps1"
 File "..\scripts\Manage-XmpRuntime.ps1"
 ; Remove shared shortcuts only if this is still the selected build.
 FileOpen $1 "$INSTDIR\current-version.txt" r
 FileRead $1 $2
 FileClose $1
 nsExec::ExecToLog '"$WINDIR\Sysnative\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File "$PLUGINSDIR\tools\Deploy-XmpCandidate.ps1" -Action Uninstall -Root "$INSTDIR" -Build "${BUILD}"'
 Pop $0
 ${If} $0 != 0
  MessageBox MB_ICONSTOP "Safe uninstall stopped. Modified/unrelated files were not recursively removed. See Details." /SD IDOK
  SetErrorLevel 1
  Abort
 ${EndIf}
 ; Pointer includes a line ending; compare its fixed-length source prefix.
 StrCpy $2 $2 12
 ${If} $2 == "${BUILD}"
  Delete "$SMPROGRAMS\XMP Native\XMP.lnk"
  Delete "$SMPROGRAMS\XMP Native\Real-game diagnostics.lnk"
  RMDir "$SMPROGRAMS\XMP Native"
 ${EndIf}
 DeleteRegKey HKCU "${KEY}"
 Delete "$INSTDIR\Uninstall-${BUILD}.exe"
 RMDir "$INSTDIR\versions"
 ; Keep root ownership receipt and any preserved user data; never recursive delete.
SectionEnd
