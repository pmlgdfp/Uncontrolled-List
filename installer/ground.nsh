LangString G2 ${LANG_ENGLISH} "No LPPC-Package .sct was found in the EuroScope folder. Install the LPPC package and run this again."
LangString G2 ${LANG_PORTUGUESE} "Não há nenhum LPPC-Package .sct na pasta do EuroScope. Instala o pacote LPPC e abre isto outra vez."
LangString G4 ${LANG_ENGLISH} "The ground of Faro is different in this sector file. Get the newest version of LPFR Airport Map."
LangString G4 ${LANG_PORTUGUESE} "O chão de Faro é diferente neste sector. Descarrega a versão mais nova do LPFR Airport Map."
!macro GROUND                                          ; the copy of the sector, and then the files and the line of settings of the recipe
  !insertmacro NEED "Plugins\GroundRadar\GRpluginMaps.txt"
  InitPluginsDir
  SetOutPath "$PLUGINSDIR"
  File "${KIT}\kit.exe"
  File "${KIT}\sector_patch.txt"
  File "${KIT}\sector_lines.txt"
  File "${KIT}\plugon.exe"
  File "/oname=$PLUGINSDIR\${REPO}.recipe" "${RECIPE}"
  File "${SRC}\${EXTRA1}"
  File "${SRC}\${EXTRA2}"
  ${GetParent} "$INSTDIR" $2
  ExecWait '"$PLUGINSDIR\kit.exe" faro "$2" "$PLUGINSDIR"' $0
  DetailPrint "LPFR_Ground.sct: $0"
  ${If} $0 = 2
    MessageBox MB_ICONSTOP "$(G2)" ${SDOK}
    Abort
  ${ElseIf} $0 = 4
    MessageBox MB_ICONSTOP "$(G4)" ${SDOK}
    Abort
  ${ElseIf} $0 <> 0
    MessageBox MB_ICONSTOP "$(INUSE)" ${SDOK}
    Abort
  ${EndIf}
  ExecWait '"$PLUGINSDIR\plugon.exe" do "$PLUGINSDIR\${REPO}.recipe" "$2"' $0
  DetailPrint "$2: $0"
  SetOutPath "$TEMP"
  ${If} $0 > 1
    MessageBox MB_ICONSTOP "$(INUSE)" ${SDOK}
    Abort
  ${EndIf}
!macroend
Section
!ifdef QUICK                                           ; opened again, with everything in its place: take it out?
  ${GetParent} "$INSTDIR" $2
  ExecWait '"$PLUGINSDIR\plugon.exe" done "$PLUGINSDIR\${REPO}.recipe" "$2"' $0
  ${If} $0 = 0
    StrCpy $DONE 1
    !insertmacro ASKOUT end
    ExecWait '"$PLUGINSDIR\plugon.exe" undo "$PLUGINSDIR\${REPO}.recipe" "$2"' $0
    ${If} $0 > 1
      !insertmacro TELL MB_ICONSTOP "$(QBAD)"
    ${Else}
      !insertmacro TELL MB_ICONINFORMATION "$(QOUT)"
    ${EndIf}
    Goto end
  ${EndIf}
!endif
  !insertmacro GROUND
!ifdef QUICK
  end:
!endif
SectionEnd
