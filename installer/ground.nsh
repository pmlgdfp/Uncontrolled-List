LangString G2 ${LANG_ENGLISH} "No LPPC-Package .sct was found in the EuroScope folder. Install the LPPC package and run this again."
LangString G2 ${LANG_PORTUGUESE} "Não há nenhum LPPC-Package .sct na pasta do EuroScope. Instala o pacote LPPC e abre isto outra vez."
LangString G4 ${LANG_ENGLISH} "The ground of Faro is different in this sector file. Get the newest version of LPFR Airport Map."
LangString G4 ${LANG_PORTUGUESE} "O chão de Faro é diferente neste sector. Descarrega a versão mais nova do LPFR Airport Map."
Section
  !insertmacro NEED "Plugins\GroundRadar\GRpluginMaps.txt"
  InitPluginsDir
  SetOutPath "$PLUGINSDIR"
  File "${KIT}\kit.exe"
  File "${KIT}\sector_patch.txt"
  File "${KIT}\sector_lines.txt"
  ${GetParent} "$INSTDIR" $2
  ExecWait '"$PLUGINSDIR\kit.exe" faro "$2" "$PLUGINSDIR"' $0
  DetailPrint "LPFR_Ground.sct: $0"
  SetOutPath "$TEMP"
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
  !insertmacro KEEP "$INSTDIR\Plugins\GroundRadar\GRpluginMaps.txt"
  !insertmacro KEEP "$INSTDIR\Plugins\GroundRadar\GRpluginStands.txt"
  !insertmacro KEEP "$INSTDIR\Plugins\GroundRadar\GRpluginSymbols.txt"
  !insertmacro PUT "${SRC}\GRpluginMaps.txt" "$INSTDIR\Plugins\GroundRadar\GRpluginMaps.txt"
  !insertmacro PUT "${SRC}\GRpluginStands.txt" "$INSTDIR\Plugins\GroundRadar\GRpluginStands.txt"
  !insertmacro PUT "${SRC}\GRpluginSymbols.txt" "$INSTDIR\Plugins\GroundRadar\GRpluginSymbols.txt"
SectionEnd
