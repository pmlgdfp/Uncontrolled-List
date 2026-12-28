Section
  look:
  !insertmacro PLUGIN state
  ${If} $0 = 0
    StrCpy $DONE 1
    !insertmacro ASKOUT end
    !insertmacro PLUGIN off
    ${If} $0 > 1
      !insertmacro TELL MB_ICONSTOP "$(QBAD)"
    ${Else}
      !insertmacro TELL MB_ICONINFORMATION "$(QOUT)"
    ${EndIf}
    Goto end
  ${ElseIf} $0 = 2
    !insertmacro BROWSE none
    Goto look
    none:
    StrCpy $DONE 1
    Goto end
  ${EndIf}
  !insertmacro PLUGIN on
  ${If} $0 = 3
    StrCpy $DONE 1
    !insertmacro TELL MB_ICONEXCLAMATION "$(QHAND)"
  ${ElseIf} $0 = 5
    StrCpy $DONE 1
    !insertmacro TELL MB_ICONSTOP "$(QBAD)"
  ${ElseIf} $0 = 7
    StrCpy $DONE 1
    !insertmacro TELL MB_ICONINFORMATION "$(QHAS)"
  ${EndIf}
  end:
SectionEnd
