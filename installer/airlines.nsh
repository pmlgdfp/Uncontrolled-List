LangString R3 ${LANG_ENGLISH} "It was not possible to write in ICAO_Airlines.txt. Close EuroScope and try again."
LangString R3 ${LANG_PORTUGUESE} "Não deu para escrever no ICAO_Airlines.txt. Fecha o EuroScope e tenta outra vez."
Section
  StrCpy $1 "$INSTDIR\ICAO\ICAO_Airlines.txt"
  ${IfNot} ${FileExists} "$1"
    StrCpy $1 "$INSTDIR\ICAO_Airlines.txt"
  ${EndIf}
  ${IfNot} ${FileExists} "$1"
    MessageBox MB_ICONSTOP "$(WRONG) ICAO\ICAO_Airlines.txt" ${SDOK}
    Abort
  ${EndIf}
  InitPluginsDir
  SetOutPath "$PLUGINSDIR"
  File "${KIT}\kit.exe"
  File "${SRC}\companhias.txt"
  ExecWait '"$PLUGINSDIR\kit.exe" airlines "$1" "$PLUGINSDIR\companhias.txt"' $0
  DetailPrint "$1: $0"
  ${If} $0 <> 0
    MessageBox MB_ICONSTOP "$(R3)" ${SDOK}
    Abort
  ${EndIf}
  SetOutPath "$TEMP"
SectionEnd
