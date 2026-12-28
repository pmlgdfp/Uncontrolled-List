; the normal installer of the tools that are files and lines of settings: plugon.exe does it, from the recipe
LangString RBAD ${LANG_ENGLISH} "Windows did not let it write in the EuroScope folder. Close EuroScope and try again."
LangString RBAD ${LANG_PORTUGUESE} "O Windows não deixou gravar na pasta do EuroScope. Fecha o EuroScope e tenta outra vez."
Section
  !insertmacro NEED "Plugins"
  InitPluginsDir
  SetOutPath "$PLUGINSDIR"
  File "${KIT}\plugon.exe"
  File "/oname=$PLUGINSDIR\${REPO}.recipe" "${RECIPE}"
!ifdef EXTRA1
  File "${SRC}\${EXTRA1}"
!endif
!ifdef EXTRA2
  File "${SRC}\${EXTRA2}"
!endif
!ifdef EXTRA3
  File "${SRC}\${EXTRA3}"
!endif
  ${GetParent} "$INSTDIR" $R1
  ExecWait '"$PLUGINSDIR\plugon.exe" do "$PLUGINSDIR\${REPO}.recipe" "$R1"' $0
  DetailPrint "$R1: $0"
  ${If} $0 > 1
    MessageBox MB_ICONSTOP "$(RBAD)" ${SDOK}
    Abort
  ${EndIf}
  SetOutPath "$TEMP"
SectionEnd
