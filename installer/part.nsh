Section
  SetOutPath "$INSTDIR"
  !insertmacro PUT "${SRC}\${REPO}.dll" "$INSTDIR\${REPO}.dll"
!ifdef EXTRA1
  !insertmacro PUT "${SRC}\${EXTRA1}" "$INSTDIR\${EXTRA1}"
!endif
!ifdef EXTRA2
  !insertmacro PUT "${SRC}\${EXTRA2}" "$INSTDIR\${EXTRA2}"
!endif
!ifdef RECIPE                                          ; the lines of settings that this tool needs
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
  ${GetParent} "$INSTDIR" $R1
  ${GetParent} "$R1" $R1
  ExecWait '"$PLUGINSDIR\plugon.exe" do "$PLUGINSDIR\${REPO}.recipe" "$R1"' $0
  DetailPrint "$R1: $0"
  SetOutPath "$TEMP"
!endif
SectionEnd
