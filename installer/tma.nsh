LangString T2 ${LANG_ENGLISH} "No LPPC-Package .ese was found in this folder. Choose the EuroScope folder and install the LPPC package first."
LangString T2 ${LANG_PORTUGUESE} "Não há nenhum LPPC-Package .ese nesta pasta. Escolhe a pasta do EuroScope e instala primeiro o pacote LPPC."
LangString T3 ${LANG_ENGLISH} "The sectors of Faro are different in this package. Get the newest version of LPFR TMA."
LangString T3 ${LANG_PORTUGUESE} "Os setores de Faro são diferentes neste pacote. Descarrega a versão mais nova do LPFR TMA."
Section
  InitPluginsDir
  SetOutPath "$PLUGINSDIR"
  File "${KIT}\LPFR-TMA.exe"
  ExecWait '"$PLUGINSDIR\LPFR-TMA.exe" add "$INSTDIR"' $0
  DetailPrint "LPFR_U_APP: $0"
  SetOutPath "$TEMP"
  ${If} $0 = 2
    MessageBox MB_ICONSTOP "$(T2)" ${SDOK}
    Abort
  ${ElseIf} $0 = 3
    MessageBox MB_ICONSTOP "$(T3)" ${SDOK}
    Abort
  ${ElseIf} $0 > 1
    MessageBox MB_ICONSTOP "$(INUSE)" ${SDOK}
    Abort
  ${EndIf}
  !insertmacro PUT "${SRC}\LPFR-TMA.dll" "$INSTDIR\LPPC\Plugins\LPFR-TMA.dll"   ; loaded in EuroScope, it puts the position back when a new sector file comes
SectionEnd
