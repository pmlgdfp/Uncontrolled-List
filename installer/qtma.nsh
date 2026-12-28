LangString T2 ${LANG_ENGLISH} "No LPPC-Package .ese was found in this folder. Choose the EuroScope folder and install the LPPC package first."
LangString T2 ${LANG_PORTUGUESE} "Não há nenhum LPPC-Package .ese nesta pasta. Escolhe a pasta do EuroScope e instala primeiro o pacote LPPC."
LangString T3 ${LANG_ENGLISH} "The sectors of Faro are different in this package. Get the newest version of LPFR TMA."
LangString T3 ${LANG_PORTUGUESE} "Os setores de Faro são diferentes neste pacote. Descarrega a versão mais nova do LPFR TMA."
Section
  SetOutPath "$PLUGINSDIR"
  File "${KIT}\LPFR-TMA.exe"
  ExecWait '"$PLUGINSDIR\LPFR-TMA.exe" add "$INSTDIR"' $R3
  SetOutPath "$TEMP"
  ${If} $R3 = 1                                        ; it was there already
    !insertmacro PLUGIN state
    ${If} $0 <> 1
      StrCpy $DONE 1
      !insertmacro ASKOUT end
      !insertmacro PLUGIN off
      ExecWait '"$PLUGINSDIR\LPFR-TMA.exe" remove "$INSTDIR"' $0
      ${If} $0 > 1
        !insertmacro TELL MB_ICONSTOP "$(QBAD)"
      ${Else}
        !insertmacro TELL MB_ICONINFORMATION "$(QOUT)"
      ${EndIf}
      Goto end
    ${EndIf}
  ${ElseIf} $R3 = 2
    StrCpy $DONE 1
    !insertmacro TELL MB_ICONSTOP "$(T2)"
    Goto end
  ${ElseIf} $R3 = 3
    StrCpy $DONE 1
    !insertmacro TELL MB_ICONSTOP "$(T3)"
    Goto end
  ${ElseIf} $R3 > 1
    StrCpy $DONE 1
    !insertmacro TELL MB_ICONSTOP "$(QBAD)"
    Goto end
  ${EndIf}
  !insertmacro PLUGIN on                               ; the plug-in puts the position back when a new sector file comes
  end:
SectionEnd
