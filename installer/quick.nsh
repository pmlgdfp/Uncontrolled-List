; The quick installer: double-click and it is done. It finds EuroScope, installs, switches the plug-in on in the profiles and says so.
; Opened again, with everything in its place, it offers to take it out.      /test = the messages go to %TEMP%\quick.log
!include WordFunc.nsh
Var TT
Var RT
Var DONE
LangString QOPEN ${LANG_ENGLISH} "EuroScope is open.$\r$\n$\r$\nClose it and press OK."
LangString QOPEN ${LANG_PORTUGUESE} "O EuroScope está aberto.$\r$\n$\r$\nFecha-o e carrega em OK."
LangString QFIND ${LANG_ENGLISH} "The package of your vACC was not found.$\r$\n$\r$\nNext, choose the EuroScope folder."
LangString QFIND ${LANG_PORTUGUESE} "Não encontrei o pacote da tua vACC.$\r$\n$\r$\nA seguir, escolhe a pasta do EuroScope."
LangString QDIR ${LANG_ENGLISH} "The EuroScope folder"
LangString QDIR ${LANG_PORTUGUESE} "A pasta do EuroScope"
LangString QASK ${LANG_ENGLISH} "${NAME} is already installed.$\r$\n$\r$\nDo you want to take it out?"
LangString QASK ${LANG_PORTUGUESE} "O ${NAME} já está instalado.$\r$\n$\r$\nQueres tirá-lo?"
LangString QOUT ${LANG_ENGLISH} "Taken out. EuroScope is as it was before."
LangString QOUT ${LANG_PORTUGUESE} "Tirado. O EuroScope está como antes."
LangString QHAND ${LANG_ENGLISH} "The plug-in is in its place, but no profile uses this package.$\r$\n$\r$\nIn EuroScope: OTHER SET > Plug-ins... > Load > ${REPO}.dll"
LangString QHAND ${LANG_PORTUGUESE} "O plugin está no sítio, mas nenhum perfil usa este pacote.$\r$\n$\r$\nNo EuroScope: OTHER SET > Plug-ins... > Load > ${REPO}.dll"
LangString QHAS ${LANG_ENGLISH} "The complete plug-in is already in your EuroScope and it has this tool. Nothing was changed."
LangString QHAS ${LANG_PORTUGUESE} "O plugin completo já está no teu EuroScope e traz esta ferramenta. Não mudei nada."
LangString QBAD ${LANG_ENGLISH} "Windows did not let it write in the EuroScope folder. Close EuroScope and try again."
LangString QBAD ${LANG_PORTUGUESE} "O Windows não deixou gravar na pasta do EuroScope. Fecha o EuroScope e tenta outra vez."
!ifdef SHARP
LangString QEXE ${LANG_ENGLISH} "EuroScope.exe was not found.$\r$\n$\r$\nIn the window that opens now, press Choose... and show where it is."
LangString QEXE ${LANG_PORTUGUESE} "Não encontrei o EuroScope.exe.$\r$\n$\r$\nNa janela que abre agora, carrega em Escolher... e mostra onde está."
!endif
LangString QDONE ${LANG_ENGLISH} "${QFIN_EN}"
LangString QDONE ${LANG_PORTUGUESE} "${QFIN_PT}"
LangString QRST ${LANG_ENGLISH} "The new font is installed, but Windows is still using the old one.$\r$\n$\r$\nRestart the computer (Restart, not Shut down) and then open EuroScope."
LangString QRST ${LANG_PORTUGUESE} "A letra nova está instalada, mas o Windows ainda está a usar a antiga.$\r$\n$\r$\nReinicia o computador (Reiniciar, não Encerrar) e depois abre o EuroScope."
!define ROOTS '"$RT" "$APPDATA\EuroScope" "$PROGRAMFILES32\EuroScope" "$PROGRAMFILES64\EuroScope" "$DOCUMENTS\EuroScope"'
!macro TELL ICON TEXT
  ${If} $TT == 1
    FileOpen $9 "$TEMP\quick.log" a
    FileSeek $9 0 END
    FileWriteUTF16LE $9 "${TEXT}$\r$\n"
    FileClose $9
  ${Else}
    MessageBox MB_OK|${ICON}|MB_SETFOREGROUND|MB_TOPMOST "${TEXT}"
  ${EndIf}
!macroend
!macro ASKOUT NO                                       ; goes on only if the answer is yes
  ${If} $TT == 1
    !insertmacro TELL MB_ICONQUESTION "$(QASK)"
  ${Else}
    MessageBox MB_YESNO|MB_ICONQUESTION|MB_SETFOREGROUND|MB_TOPMOST "$(QASK)" IDNO ${NO}
  ${EndIf}
!macroend
!macro BROWSE CANCEL                                   ; $RT = the folder that the person chooses
  !insertmacro TELL MB_ICONINFORMATION "$(QFIND)"
  ${If} $TT == 1
    Goto ${CANCEL}
  ${EndIf}
  nsDialogs::SelectFolderDialog "$(QDIR)" "$PROGRAMFILES32"
  Pop $RT
  ${If} $RT == "error"
    StrCpy $RT ""
    Goto ${CANCEL}
  ${EndIf}
  ${GetFileName} "$RT" $1                              ; the Plugins folder or the one of the package: go up to the one of EuroScope
  ${If} $1 == "Plugins"
    ${GetParent} "$RT" $RT
  ${EndIf}
  ${If} ${FileExists} "$RT\Plugins\*.*"
    ${GetParent} "$RT" $RT
  ${EndIf}
!macroend
!macro QLOOK ROOT                                      ; the first place that has a package wins: $R2
  ${If} $R2 == ""
  ${AndIf} "${ROOT}" != ""
!ifdef ES
    ${If} ${FileExists} "${ROOT}\LPPC-Package_*.*"
      StrCpy $R2 "${ROOT}"
    ${EndIf}
!else
    ${If} ${FileExists} "${ROOT}\LPPC\Plugins\*.*"
      StrCpy $R2 "${ROOT}\LPPC"
    ${Else}
      FindFirst $0 $1 "${ROOT}\*"
      ${DoWhile} $1 != ""
        ${If} $1 != "."
        ${AndIf} $1 != ".."
        ${AndIf} ${FileExists} "${ROOT}\$1\Plugins\*.*"
          StrCpy $R2 "${ROOT}\$1"
          ${Break}
        ${EndIf}
        FindNext $0 $1
      ${Loop}
      FindClose $0
    ${EndIf}
!endif
  ${EndIf}
!macroend
Function .onInit
  StrCpy $TT 0
  StrCpy $RT ""
  StrCpy $DONE 0
  ${GetParameters} $0
  ClearErrors
  ${GetOptions} $0 "/test" $1
  ${IfNot} ${Errors}
    StrCpy $TT 1
  ${EndIf}
  InitPluginsDir
  File "/oname=$PLUGINSDIR\plugon.exe" "${KIT}\plugon.exe"
!ifdef DLL
  File "/oname=$PLUGINSDIR\${REPO}.dll" "${SRC}\${REPO}.dll"
!endif
!ifdef RECIPE                                          ; files and lines of settings that this tool needs
  File "/oname=$PLUGINSDIR\${REPO}.recipe" "${RECIPE}"
!endif
!ifdef EXTRA1
  File "/oname=$PLUGINSDIR\${EXTRA1}" "${SRC}\${EXTRA1}"
!endif
!ifdef EXTRA2
  File "/oname=$PLUGINSDIR\${EXTRA2}" "${SRC}\${EXTRA2}"
!endif
!ifdef EXTRA3
  File "/oname=$PLUGINSDIR\${EXTRA3}" "${SRC}\${EXTRA3}"
!endif
  open_:
  ExecWait '"$PLUGINSDIR\plugon.exe" running' $0
  ${If} $0 = 6
    ${If} $TT == 1
      Abort
    ${EndIf}
    MessageBox MB_OKCANCEL|MB_ICONEXCLAMATION|MB_SETFOREGROUND|MB_TOPMOST "$(QOPEN)" IDOK open_
    Abort
  ${EndIf}
!ifdef FOLDER                                          ; the files go to the LPPC package
  find_:
  StrCpy $R2 ""
  !insertmacro QLOOK "$RT"
  !insertmacro QLOOK "$APPDATA\EuroScope"
  !insertmacro QLOOK "$PROGRAMFILES32\EuroScope"
  !insertmacro QLOOK "$PROGRAMFILES64\EuroScope"
  !insertmacro QLOOK "$DOCUMENTS\EuroScope"
  ${If} $R2 == ""
    !insertmacro BROWSE stop_
    Goto find_
    stop_:
    Abort
  ${EndIf}
  StrCpy $INSTDIR $R2
!endif
FunctionEnd
Function .onInstSuccess
  ${If} $DONE = 0
    ${If} ${RebootFlag}
!ifdef FONT
      !insertmacro TELL MB_ICONEXCLAMATION "$(QRST)"
!else
      !insertmacro TELL MB_ICONEXCLAMATION "$(QDONE)$\r$\n$\r$\n$(QRST)"
!endif
    ${Else}
      !insertmacro TELL MB_ICONINFORMATION "$(QDONE)"
    ${EndIf}
  ${EndIf}
!ifdef APP
  ${If} $DONE = 0
  ${AndIf} $TT != 1
    Exec '"$WINDIR\explorer.exe" "$INSTDIR\${REPO}.exe"'
  ${EndIf}
!endif
FunctionEnd
!macro PLUGIN WHAT                                     ; $0 = answer of plugon
!ifdef ONLYRECIPE
!if "${WHAT}" == "state"
  ExecWait '"$PLUGINSDIR\plugon.exe" done "$PLUGINSDIR\${REPO}.recipe" ${ROOTS}' $0
!else if "${WHAT}" == "on"
  ExecWait '"$PLUGINSDIR\plugon.exe" do "$PLUGINSDIR\${REPO}.recipe" ${ROOTS}' $0
!else
  ExecWait '"$PLUGINSDIR\plugon.exe" undo "$PLUGINSDIR\${REPO}.recipe" ${ROOTS}' $0
!endif
!else
  ExecWait '"$PLUGINSDIR\plugon.exe" ${WHAT} "$PLUGINSDIR\${REPO}.dll" ${ROOTS}' $0
!endif
!macroend
