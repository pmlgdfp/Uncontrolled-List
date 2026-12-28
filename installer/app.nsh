Function Put
  SetOutPath "$INSTDIR"
  !insertmacro PUT "${SRC}\${REPO}.exe" "$INSTDIR\${REPO}.exe"
  !ifdef FULLAPP
  File "${SRC}\${REPO}.html"
  File "${SRC}\${REPO}.dll"
  !endif
  File "${MAN}\${REPO}-Manual-EN.pdf"
  File "${MAN}\${REPO}-Manual-PT.pdf"
  CreateShortCut "$SMPROGRAMS\${NAME}.lnk" "$INSTDIR\${REPO}.exe"
  CreateShortCut "$DESKTOP\${NAME}.lnk" "$INSTDIR\${REPO}.exe"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  !define UK "Software\Microsoft\Windows\CurrentVersion\Uninstall\${REPO}"
  WriteRegStr HKCU "${UK}" "DisplayName" "${NAME}"
  WriteRegStr HKCU "${UK}" "DisplayVersion" "${VER}"
  WriteRegStr HKCU "${UK}" "Publisher" "Pedro Pinto"
  WriteRegStr HKCU "${UK}" "DisplayIcon" "$INSTDIR\${REPO}.exe"
  WriteRegStr HKCU "${UK}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegDWORD HKCU "${UK}" "NoModify" 1
  WriteRegDWORD HKCU "${UK}" "NoRepair" 1
FunctionEnd
!ifndef QUICK
Section
  Call Put
SectionEnd
!endif
Section "Uninstall"
  Delete "$INSTDIR\${REPO}.exe"
  Delete "$INSTDIR\${REPO}.html"
  Delete "$INSTDIR\${REPO}.dll"
  Delete "$INSTDIR\${REPO}-Manual-EN.pdf"
  Delete "$INSTDIR\${REPO}-Manual-PT.pdf"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
  Delete "$SMPROGRAMS\${NAME}.lnk"
  Delete "$DESKTOP\${NAME}.lnk"
  DeleteRegKey HKCU "${UK}"
SectionEnd
