Unicode true
!include "MUI2.nsh"
!include "x64.nsh"
!include "FileFunc.nsh"
Name "DjVu Reader"
!ifndef OUTPUT
!define OUTPUT "release\DjVuReader-${VERSION}-Windows-x64-Setup.exe"
!endif
OutFile "${OUTPUT}"
!ifndef PAYLOAD
!define PAYLOAD "win\DjVu Reader"
!endif
InstallDir "$LOCALAPPDATA\Programs\DjVu Reader"
RequestExecutionLevel user
VIProductVersion "${VERSION}.0"
VIFileVersion "${VERSION}.0"
VIAddVersionKey "ProductName" "DjVu Reader"
VIAddVersionKey "CompanyName" "LeMarck"
VIAddVersionKey "ProductVersion" "${VERSION}"
VIAddVersionKey "FileVersion" "${VERSION}.0"
VIAddVersionKey "FileDescription" "DjVu Reader Setup"
VIAddVersionKey "OriginalFilename" "DjVuReader-${VERSION}-Windows-x64-Setup.exe"
VIAddVersionKey "LegalCopyright" "© 2026 LeMarck"
VIAddVersionKey "Comments" "GPL-2.0-or-later"
VIAddVersionKey "ReaderManifest" "1"
SetCompressor /SOLID lzma
!define CLASSES "Software\Classes"
!define DOC "OpenReader.DjVuReader.Document"
!define REG "Software\Microsoft\Windows\CurrentVersion\Uninstall\OpenReader.DjVuReader"
!define MUI_ICON "assets\DjVuReader.ico"
!define MUI_UNICON "assets\DjVuReader.ico"
!define MUI_ABORTWARNING
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN "$INSTDIR\DjVuReader.exe"
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "Russian"
Function .onInit
  ${IfNot} ${RunningX64}
    MessageBox MB_OK "Для DjVu Reader нужна 64-разрядная Windows."
    Abort
  ${EndIf}
  ; Export just the incoming manifest to the helper's private staging directory.
  ${GetParameters} $0
  ${If} $0 == "/ReaderManifest"
    SetSilent silent
    ClearErrors
    SetOutPath "$EXEDIR\DjVu Reader"
    SetOverwrite off
    File "${PAYLOAD}\package-files.txt"
    SetOverwrite on
    IfErrors 0 +3
    SetErrorLevel 1
    Quit
    SetErrorLevel 0
    Quit
  ${EndIf}
FunctionEnd
Section
  SetOutPath "$INSTDIR"
  File /r "${PAYLOAD}\*"
  WriteRegStr HKCU "${CLASSES}\${DOC}" "" "DjVu Reader"
  WriteRegStr HKCU "${CLASSES}\${DOC}\DefaultIcon" "" '"$INSTDIR\DjVuReader.exe",0'
  WriteRegStr HKCU "${CLASSES}\${DOC}\shell\open\command" "" '"$INSTDIR\DjVuReader.exe" "%1"'
  WriteRegStr HKCU "${CLASSES}\.djvu\OpenWithProgids" "${DOC}" ""
  WriteRegStr HKCU "${CLASSES}\.djv\OpenWithProgids" "${DOC}" ""
  System::Call 'shell32::SHChangeNotify(i 0x08000000, i 0, p 0, p 0)'
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  CreateShortcut "$SMPROGRAMS\DjVu Reader.lnk" "$INSTDIR\DjVuReader.exe"
  WriteRegStr HKCU "${REG}" "Publisher" "LeMarck"
  WriteRegStr HKCU "${REG}" "DisplayName" "DjVu Reader"
  WriteRegStr HKCU "${REG}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKCU "${REG}" "DisplayIcon" "$INSTDIR\DjVuReader.exe"
  WriteRegStr HKCU "${REG}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
SectionEnd
Section "Uninstall"
  Delete "$SMPROGRAMS\DjVu Reader.lnk"
  DeleteRegValue HKCU "${CLASSES}\.djvu\OpenWithProgids" "${DOC}"
  DeleteRegValue HKCU "${CLASSES}\.djv\OpenWithProgids" "${DOC}"
  DeleteRegKey HKCU "${CLASSES}\${DOC}"
  System::Call 'shell32::SHChangeNotify(i 0x08000000, i 0, p 0, p 0)'
  DeleteRegKey HKCU "${REG}"
  !include "files.nsh"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
SectionEnd
