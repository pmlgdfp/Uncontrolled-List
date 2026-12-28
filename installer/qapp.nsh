; the program, and its plug-in switched on in EuroScope (if there is a package here)
!include "${NSI}/app.nsh"
Section
  ReadRegStr $1 HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\${REPO}" "DisplayVersion"
  ReadRegStr $2 HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\${REPO}" "DisplayName"
  ${If} $1 == "${VER}"
  ${AndIf} ${FileExists} "$INSTDIR\${REPO}.exe"
    StrCpy $DONE 1
!ifdef DLL
    !insertmacro PLUGIN state
    ${If} $0 = 1                                       ; the program is here, but EuroScope does not have the plug-in on
      !insertmacro PLUGIN on
      StrCpy $DONE 0
      Goto end
    ${EndIf}
!endif
    !insertmacro ASKOUT end
!ifdef DLL
    !insertmacro PLUGIN off
!endif
!ifdef SHARP
    ExecWait '"$INSTDIR\${REPO}.exe" /off'
!endif
    ExecWait '"$INSTDIR\Uninstall.exe" /S _?=$INSTDIR'
    Delete "$INSTDIR\Uninstall.exe"
    RMDir "$INSTDIR"
    !insertmacro TELL MB_ICONINFORMATION "$(QOUT)"
    Goto end
  ${EndIf}
  Call Put
!ifdef DLL
  !insertmacro PLUGIN on
  ${If} $0 = 5
    !insertmacro TELL MB_ICONSTOP "$(QBAD)"
  ${EndIf}
!endif
!ifdef SHARP
  ExecWait '"$INSTDIR\${REPO}.exe" /on' $0
  ${If} $0 = 2                                         ; EuroScope.exe is in another place: the window of the program asks for it
    StrCpy $DONE 1
    !insertmacro TELL MB_ICONINFORMATION "$(QEXE)"
    ${If} $TT != 1
      Exec '"$WINDIR\explorer.exe" "$INSTDIR\${REPO}.exe"'
    ${EndIf}
  ${EndIf}
!endif
  end:
SectionEnd
