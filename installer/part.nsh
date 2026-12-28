Section
  SetOutPath "$INSTDIR"
  !insertmacro PUT "${SRC}\${REPO}.dll" "$INSTDIR\${REPO}.dll"
!ifdef EXTRA1
  !insertmacro PUT "${SRC}\${EXTRA1}" "$INSTDIR\${EXTRA1}"
!endif
!ifdef EXTRA2
  !insertmacro PUT "${SRC}\${EXTRA2}" "$INSTDIR\${EXTRA2}"
!endif
SectionEnd
