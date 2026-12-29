Unicode true
!include MUI2.nsh
!include LogicLib.nsh
!include FileFunc.nsh
!include WinMessages.nsh
SetCompressor /SOLID lzma
!ifdef QUICK                                          ; the quick one: no pages, only the messages
SilentInstall silent
!define SDOK ""
!define SDCANCEL ""
!else
!define SDOK "/SD IDOK"
!define SDCANCEL "/SD IDCANCEL"
!endif
Name "${NAME}"
OutFile "${OUT}"
BrandingText "${NAME} ${VER}"
VIProductVersion "${VER}.0"
VIAddVersionKey "ProductName" "${NAME}"
!ifdef QUICK
VIAddVersionKey "FileDescription" "${NAME} Quick Setup"
!else
VIAddVersionKey "FileDescription" "${NAME} Setup"
!endif
VIAddVersionKey "CompanyName" "Pedro Pinto"
VIAddVersionKey "LegalCopyright" "(c) 2026-2027 Pedro Pinto"
VIAddVersionKey "FileVersion" "${VER}"
VIAddVersionKey "ProductVersion" "${VER}"
!ifdef ICO
!define MUI_ICON "${ICO}"
!endif
!ifdef APP
!ifdef QUICK
RequestExecutionLevel admin
!else
RequestExecutionLevel user
!endif
InstallDir "$LOCALAPPDATA\Programs\${REPO}"
!else
RequestExecutionLevel admin
InstallDir "$PROGRAMFILES32\EuroScope"
!endif
ShowInstDetails show
!define MUI_ABORTWARNING
!ifndef FONT
!define MUI_DIRECTORYPAGE_TEXT_TOP "$(DIRTXT)"
!insertmacro MUI_PAGE_DIRECTORY
!endif
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_TEXT "$(FINTXT)"
!ifdef APP
!define MUI_FINISHPAGE_RUN "$INSTDIR\${REPO}.exe"
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!endif
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "Portuguese"
LangString DIRTXT ${LANG_ENGLISH} "${DIR_EN}"
LangString DIRTXT ${LANG_PORTUGUESE} "${DIR_PT}"
LangString FINTXT ${LANG_ENGLISH} "${FIN_EN}"
LangString FINTXT ${LANG_PORTUGUESE} "${FIN_PT}"
LangString INUSE ${LANG_ENGLISH} "A file is in use. Close EuroScope and press Retry."
LangString INUSE ${LANG_PORTUGUESE} "Há um ficheiro em uso. Fecha o EuroScope e carrega em Repetir."
LangString WRONG ${LANG_ENGLISH} "This is not the right folder. Missing here:"
LangString WRONG ${LANG_PORTUGUESE} "Esta não é a pasta certa. Falta aqui:"
!macro PUT SRC DST                                     ; copies one file; if it is in use, asks to close EuroScope
  !define ID ${__LINE__}
  again_${ID}:
  ClearErrors
  SetOverwrite try
  File "/oname=${DST}" "${SRC}"
  IfErrors 0 ok_${ID}
  MessageBox MB_RETRYCANCEL|MB_ICONEXCLAMATION "$(INUSE)" ${SDCANCEL} IDRETRY again_${ID}
  Abort
  ok_${ID}:
  SetOverwrite on
  !undef ID
!macroend
!macro KEEP F                                          ; the file that was there is kept as <name>.before (only the first time)
  ${If} ${FileExists} "${F}"
  ${AndIfNot} ${FileExists} "${F}.before"
    CopyFiles /SILENT "${F}" "${F}.before"
  ${EndIf}
!macroend
!macro FONTFILE SRC FILE FACE                         ; kit\fontset.exe puts the font in Windows and says if it is the one in use
  Push $0
  InitPluginsDir
  SetOutPath "$PLUGINSDIR"
  File "/oname=fontset.exe" "${FNTSET}"
  File "/oname=${FILE}" "${SRC}"
  ExecWait '"$PLUGINSDIR\fontset.exe" "$PLUGINSDIR\${FILE}" "${FILE}" "${FACE}"' $0
  ${If} $0 = 1
    SetRebootFlag true
  ${ElseIf} $0 != 0
    MessageBox MB_OK|MB_ICONSTOP "$(FNTBAD)" ${SDOK}
    Abort
  ${EndIf}
  Pop $0
!macroend
LangString FNTBAD ${LANG_ENGLISH} "Windows did not let it install the font. Restart the computer and try again."
LangString FNTBAD ${LANG_PORTUGUESE} "O Windows não deixou instalar a letra. Reinicia o computador e tenta outra vez."
!macro NEED P
  ${IfNot} ${FileExists} "$INSTDIR\${P}"
    MessageBox MB_ICONSTOP "$(WRONG) ${P}" ${SDOK}
    Abort
  ${EndIf}
!macroend
!ifdef QUICK
!include "${QK}"
!endif
!include "${BODY}"
!ifndef QUICK
!ifndef NOINIT
!macro LOOK ROOT                                         ; the first place that has a package wins
  ${If} $R2 == ""
!ifdef ES
    ${If} ${FileExists} "${ROOT}\LPPC-Package_*.*"
      StrCpy $R2 "${ROOT}"
    ${EndIf}
!else
    ${If} ${FileExists} "${ROOT}\LPPC\Plugins\*.*"
      StrCpy $R2 "${ROOT}\LPPC$R0"
    ${Else}
      FindFirst $0 $1 "${ROOT}\*"
      ${DoWhile} $1 != ""
        ${If} $1 != "."
        ${AndIf} $1 != ".."
        ${AndIf} ${FileExists} "${ROOT}\$1\Plugins\*.*"
          StrCpy $R2 "${ROOT}\$1$R0"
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
!ifdef PART                                            ; the Plugins folder of the package
  StrCpy $R0 "\Plugins"
!else
  StrCpy $R0 ""
!endif
!ifndef APP
  ${If} $INSTDIR != "$PROGRAMFILES32\EuroScope"            ; /D= on the command line
    Return
  ${EndIf}
  StrCpy $R2 ""
  !insertmacro LOOK "$APPDATA\EuroScope"
  !insertmacro LOOK "$PROGRAMFILES32\EuroScope"
  !insertmacro LOOK "$DOCUMENTS\EuroScope"
  ${If} $R2 != ""
    StrCpy $INSTDIR $R2
  ${EndIf}
!endif
FunctionEnd
!endif
!endif
