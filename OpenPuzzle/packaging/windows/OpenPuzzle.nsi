Unicode true
!include "x64.nsh"

Name "OpenPuzzle ${VERSION}"
OutFile "${OUTPUT}"
InstallDir "$LOCALAPPDATA\Programs\OpenPuzzle\${VERSION}"
RequestExecutionLevel user
SetCompressor /SOLID lzma
Icon "${__FILEDIR__}/openpuzzle.ico"
UninstallIcon "${__FILEDIR__}/openpuzzle.ico"

Page instfiles
UninstPage uninstConfirm
UninstPage instfiles

!define UninstallKey "Software\Microsoft\Windows\CurrentVersion\Uninstall\OpenPuzzle-${VERSION}"

Function .onInit
  ${IfNot} ${RunningX64}
    MessageBox MB_ICONSTOP "OpenPuzzle requires 64-bit Windows."
    Abort
  ${EndIf}
FunctionEnd

Section "OpenPuzzle"
  SetShellVarContext current
  SetOutPath "$INSTDIR"
  File /r "${PAYLOAD}/*"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  CreateShortCut "$SMPROGRAMS\OpenPuzzle ${VERSION}.lnk" "$INSTDIR\openpuzzle-ui.exe" "" "$INSTDIR\openpuzzle-ui.exe" 0
  WriteRegStr HKCU "${UninstallKey}" "DisplayName" "OpenPuzzle ${VERSION}"
  WriteRegStr HKCU "${UninstallKey}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKCU "${UninstallKey}" "Publisher" "OpenPuzzle Project"
  WriteRegStr HKCU "${UninstallKey}" "DisplayIcon" "$INSTDIR\openpuzzle-ui.exe,0"
  WriteRegStr HKCU "${UninstallKey}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKCU "${UninstallKey}" "UninstallString" '$\"$INSTDIR\Uninstall.exe$\"'
  WriteRegDWORD HKCU "${UninstallKey}" "NoModify" 1
  WriteRegDWORD HKCU "${UninstallKey}" "NoRepair" 1
SectionEnd

!macro RemoveInstalledFile path
  ClearErrors
  Delete "${path}"
  ${If} ${Errors}
    MessageBox MB_OK|MB_ICONSTOP "Could not remove this file:$\r$\n${path}$\r$\nClose any application using it and run the uninstaller again." /SD IDOK
    Abort
  ${EndIf}
!macroend

Section "Uninstall"
  SetShellVarContext current
  SetOutPath "$TEMP"
  StrCpy $0 "$SMPROGRAMS\OpenPuzzle ${VERSION}.lnk"
  ClearErrors
  Delete "$0"
  ${If} ${Errors}
    MessageBox MB_OK|MB_ICONSTOP "Could not remove the Start menu shortcut:$\r$\n$0$\r$\nThe application is still installed." /SD IDOK
    Abort
  ${EndIf}
  ; Check each file separately. Non-empty user directories may legitimately remain.
  !define /file RemovalList "${UNINSTALL_FILES}"
  !searchreplace CheckedList '${RemovalList}' 'Delete "$INSTDIR\' '!insertmacro RemoveInstalledFile "$INSTDIR\'
  !tempfile CheckedRemovalFile
  !appendfile "${CheckedRemovalFile}" '${CheckedList}'
  !include "${CheckedRemovalFile}"
  !delfile "${CheckedRemovalFile}"
  !insertmacro RemoveInstalledFile "$INSTDIR\Uninstall.exe"
  DeleteRegKey HKCU "${UninstallKey}"
  RMDir "$INSTDIR"
  ; SHCNE_DELETE, SHCNF_PATHW. Win32 LONG is 32 bits (NSIS System type i).
  System::Call 'shell32::SHChangeNotify(i 0x00000004, i 0x0005, w "$SMPROGRAMS\OpenPuzzle ${VERSION}.lnk", p 0)'
SectionEnd
