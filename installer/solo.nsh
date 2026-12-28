; only three things in a normal EuroScope: DEP ARR Timer, Runway Sequence and the position LPFR_TMA. The complete plug-in goes out of the profiles
LangString T3 ${LANG_ENGLISH} "The sectors of Faro are different in this package. The position LPFR_TMA was not added."
LangString T3 ${LANG_PORTUGUESE} "Os setores de Faro são diferentes neste pacote. A posição LPFR_TMA não foi posta."
!macro STEP CMD
  ${If} $R4 <> 5
    ExecWait '"$PLUGINSDIR\plugon.exe" ${CMD} ${ROOTS}' $0
    ${If} $0 = 5
      StrCpy $R4 5
    ${EndIf}
  ${EndIf}
!macroend
Section
  StrCpy $R4 0
  SetOutPath "$PLUGINSDIR"
  File "${KIT}\LPFR-TMA.exe"
  File "${SOLO}\LPFR-Faro.recipe"
  File "${SOLO}\Tags_TopSky.txt"
  File "/oname=DEP-ARR-Timer.dll" "${BASE}"
  CopyFiles /SILENT "$PLUGINSDIR\DEP-ARR-Timer.dll" "$PLUGINSDIR\Runway-Sequence.dll"
  CopyFiles /SILENT "$PLUGINSDIR\DEP-ARR-Timer.dll" "$PLUGINSDIR\LPFR-TMA.dll"
  !insertmacro STEP 'without "LPFRTools*"'
  !insertmacro STEP 'without "LPPC-Tools*"'
  !insertmacro STEP 'without "Radar-Tools*"'
  !insertmacro STEP 'do "$PLUGINSDIR\LPFR-Faro.recipe"'
  !insertmacro STEP 'on "$PLUGINSDIR\DEP-ARR-Timer.dll"'
  !insertmacro STEP 'on "$PLUGINSDIR\Runway-Sequence.dll"'
  ${IfNot} ${FileExists} "$INSTDIR\LPPC\Plugins\janelas.txt"          ; the two windows only on the ground radar
    File "/oname=$INSTDIR\LPPC\Plugins\janelas.txt" "${SOLO}\janelas.txt"
  ${EndIf}
  ExecWait '"$PLUGINSDIR\LPFR-TMA.exe" add "$INSTDIR"' $R3
  SetOutPath "$TEMP"
  ${If} $R3 = 5
  ${OrIf} $R4 = 5
    StrCpy $DONE 1
    !insertmacro TELL MB_ICONSTOP "$(QBAD)"
  ${ElseIf} $R3 > 1
    StrCpy $DONE 1
    !insertmacro TELL MB_ICONEXCLAMATION "$(T3)"
  ${Else}
    !insertmacro STEP 'on "$PLUGINSDIR\LPFR-TMA.dll"'
  ${EndIf}
SectionEnd
