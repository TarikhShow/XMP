; ============================================================================
;  XMP Setup - premium NSIS installer (v1, UI-only rebrand)
;
;  Installs the client files produced by upstream's `compose_files` step
;  (InstallFiles/) into a fresh "XMP" folder, with XMP shortcuts/branding.
;
;  Build (Windows, NSIS 3):
;    makensis /DINSTALLFILES_DIR=<path-to-InstallFiles> \
;             /DVERSION=1.7.0 \
;             /DOUTFILE=<path>\XMP-Setup.exe \
;             installer\xmp-installer.nsi
;
;  Notes
;  -----
;  * The game executable keeps its upstream file name internally
;    ("Multi Theft Auto.exe") in v1 so the built-in updater and the
;    mtasa:// protocol keep working exactly like upstream. Everything the
;    user sees (setup wizard, shortcuts, install folder, uninstall entry)
;    is branded "XMP".
;  * The compat registry key "Multi Theft Auto: San Andreas All" is also
;    written (same value upstream uses) so the client finds this install.
;  * XMP is a modified build of Multi Theft Auto: San Andreas
;    (GPLv3, see LICENSE). Not affiliated with the MTA team or Rockstar.
; ============================================================================

Unicode True
RequestExecutionLevel admin
SetCompressor /SOLID lzma

!ifndef VERSION
  !define VERSION "1.7.0"
!endif

!ifndef INSTALLFILES_DIR
  !define INSTALLFILES_DIR "..\upstream\InstallFiles"
!endif

!ifndef OUTFILE
  !define OUTFILE "..\dist\XMP-Setup.exe"
!endif

!define PRODUCT_NAME "XMP"
!define PRODUCT_FULLNAME "XMP San Andreas"
!define PRODUCT_VERSION "${VERSION}"
!define UNINST_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\XMP"
!define COMPAT_KEY "SOFTWARE\Multi Theft Auto: San Andreas All\1.7"

; MUI2
!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "FileFunc.nsh"

!define MUI_ABORTWARNING
!define MUI_ICON "..\branding\assets\xmp.ico"
!define MUI_UNICON "..\branding\assets\xmp.ico"
!define MUI_HEADERIMAGE
!define MUI_HEADERIMAGE_BITMAP "..\branding\assets\installer-header.bmp"
!define MUI_WELCOMEFINISHPAGE_BITMAP "..\branding\assets\installer-welcome.bmp"
!define MUI_WELCOMEPAGE_TITLE "Welcome to XMP Setup"
!define MUI_WELCOMEPAGE_TEXT "This wizard will install XMP San Andreas ${PRODUCT_VERSION} on your computer.$\r$\n$\r$\nXMP is a premium launcher experience built on the open-source Multi Theft Auto: San Andreas engine.$\r$\n$\r$\nYou will need a legitimate copy of Grand Theft Auto: San Andreas (v1.0 US/EU) installed. XMP will ask for its location on first launch.$\r$\n$\r$\nClick Next to continue."
!define MUI_FINISHPAGE_TITLE "XMP installed"
!define MUI_FINISHPAGE_TEXT "XMP San Andreas has been installed on your computer.$\r$\n$\r$\nClick Finish to launch XMP."
!define MUI_FINISHPAGE_RUN ""
!define MUI_FINISHPAGE_RUN_FUNCTION "LaunchXMP"
!define MUI_FINISHPAGE_SHOWREADME "Read the XMP README"
!define MUI_FINISHPAGE_SHOWREADME_FUNCTION "OpenReadme"

VIProductVersion "1.7.0.0"
VIAddVersionKey /LANG=${LANG_ENGLISH} "ProductName" "${PRODUCT_FULLNAME}"
VIAddVersionKey /LANG=${LANG_ENGLISH} "CompanyName" "XMP"
VIAddVersionKey /LANG=${LANG_ENGLISH} "LegalCopyright" "(C) 2003-2025 Multi Theft Auto contributors; XMP branding (GPLv3)"
VIAddVersionKey /LANG=${LANG_ENGLISH} "FileDescription" "XMP Setup"
VIAddVersionKey /LANG=${LANG_ENGLISH} "FileVersion" "${PRODUCT_VERSION}"
VIAddVersionKey /LANG=${LANG_ENGLISH} "ProductVersion" "${PRODUCT_VERSION}"

Name "${PRODUCT_NAME} ${PRODUCT_VERSION}"
OutFile "${OUTFILE}"
InstallDir "$PROGRAMFILES\XMP"
InstallDirRegKey HKLM "${UNINST_KEY}" "InstallLocation"
ShowInstDetails show
ShowUnInstDetails show

; Finish-page helper functions must be defined BEFORE the page macros
Function LaunchXMP
  ExecShell "open" "$INSTDIR\Multi Theft Auto.exe" "" "$INSTDIR" SW_SHOWNORMAL
FunctionEnd

Function OpenReadme
  ExecShell "open" "$INSTDIR\XMP-README.txt" "" "$INSTDIR" SW_SHOWNORMAL
FunctionEnd

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "..\LICENSE"
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "English"

; Version info (after MUI_LANGUAGE so ${LANG_ENGLISH} is defined)
VIProductVersion "1.7.0.0"
VIAddVersionKey /LANG=${LANG_ENGLISH} "ProductName" "${PRODUCT_FULLNAME}"
VIAddVersionKey /LANG=${LANG_ENGLISH} "CompanyName" "XMP"
VIAddVersionKey /LANG=${LANG_ENGLISH} "LegalCopyright" "(C) 2003-2025 Multi Theft Auto contributors; XMP branding (GPLv3)"
VIAddVersionKey /LANG=${LANG_ENGLISH} "FileDescription" "XMP Setup"
VIAddVersionKey /LANG=${LANG_ENGLISH} "FileVersion" "${PRODUCT_VERSION}"
VIAddVersionKey /LANG=${LANG_ENGLISH} "ProductVersion" "${PRODUCT_VERSION}"

Function .onInit
  ; If a previous XMP install exists, offer its folder as the default.
  ReadRegStr $0 HKLM "${UNINST_KEY}" "InstallLocation"
  ${If} $0 != ""
    StrCpy $INSTDIR $0
  ${EndIf}
FunctionEnd

; ============================================================================
Section "XMP San Andreas (required)" SEC_MAIN
  SectionIn 1 RO
  SetOutPath "$INSTDIR"

  DetailPrint "Installing XMP San Andreas ${PRODUCT_VERSION}..."
  File /r "${INSTALLFILES_DIR}\*.*"

  ; Branded icon + readme inside the install folder (shortcut icon source)
  File "/oname=$INSTDIR\XMP.ico" "..\branding\assets\xmp.ico"
  File "/oname=$INSTDIR\XMP-README.txt" "..\installer\XMP-README.txt"

  ; Shortcuts - user-visible name is XMP, target keeps upstream exe name in v1
  CreateDirectory "$SMPROGRAMS\XMP"
  CreateShortCut "$SMPROGRAMS\XMP\XMP.lnk" "$INSTDIR\Multi Theft Auto.exe" "" "$INSTDIR\XMP.ico" 0 SW_SHOWNORMAL "" "XMP San Andreas"
  CreateShortCut "$SMPROGRAMS\XMP\Uninstall XMP.lnk" "$INSTDIR\Uninstall.exe" "" "$INSTDIR\XMP.ico" 0 SW_SHOWNORMAL "" "Uninstall XMP"
  CreateShortCut "$DESKTOP\XMP.lnk" "$INSTDIR\Multi Theft Auto.exe" "" "$INSTDIR\XMP.ico" 0 SW_SHOWNORMAL "" "XMP San Andreas"

  ; mtasa:// protocol (server-browser "connect" links) -> our executable
  WriteRegStr HKCR "mtasa" "" "URL:XMP San Andreas Protocol"
  WriteRegStr HKCR "mtasa" "URL Protocol" ""
  WriteRegStr HKCR "mtasa\DefaultIcon" "" "$INSTDIR\XMP.ico"
  WriteRegStr HKCR "mtasa\shell\open\command" "" '"$INSTDIR\Multi Theft Auto.exe" "%1"'

  ; Compat key: same location upstream uses, so the client/updater finds us
  WriteRegStr HKLM "${COMPAT_KEY}" "Last Install Location" "$INSTDIR"

  ; Uninstaller registration (branded XMP entry in Apps & features)
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  WriteRegStr HKLM "${UNINST_KEY}" "DisplayName" "${PRODUCT_FULLNAME} ${PRODUCT_VERSION}"
  WriteRegStr HKLM "${UNINST_KEY}" "Publisher" "XMP"
  WriteRegStr HKLM "${UNINST_KEY}" "DisplayIcon" "$INSTDIR\XMP.ico"
  WriteRegStr HKLM "${UNINST_KEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegStr HKLM "${UNINST_KEY}" "QuietUninstallString" '"$INSTDIR\Uninstall.exe" /S'
  WriteRegStr HKLM "${UNINST_KEY}" "InstallLocation" "$INSTDIR"
  WriteRegDWORD HKLM "${UNINST_KEY}" "NoModify" 1
  WriteRegDWORD HKLM "${UNINST_KEY}" "NoRepair" 1
  ${GetSize} "$INSTDIR" "/S=0K" $0 $1 $2
  WriteRegDWORD HKLM "${UNINST_KEY}" "EstimatedSize" "$0"
SectionEnd

; ============================================================================
Section "Uninstall"
  Delete "$DESKTOP\XMP.lnk"
  Delete "$SMPROGRAMS\XMP\XMP.lnk"
  Delete "$SMPROGRAMS\XMP\Uninstall XMP.lnk"
  RMDir "$SMPROGRAMS\XMP"

  DeleteRegKey HKCR "mtasa"
  DeleteRegKey HKLM "${UNINST_KEY}"
  ; NOTE: the compat key is intentionally left behind (upstream does the same;
  ; it only stores the last install path and is harmless if XMP is removed).

  RMDir /r "$INSTDIR"
  RMDir "$PROGRAMFILES\XMP"
SectionEnd
