Section
  !insertmacro NEED "Plugins\topsky\TopSkyMaps.txt"
  !insertmacro KEEP "$INSTDIR\Plugins\topsky\TopSkyMaps.txt"
  !insertmacro KEEP "$INSTDIR\Plugins\topsky\TopSkyAreas.txt"
  !insertmacro KEEP "$INSTDIR\Plugins\topsky\TopSkySymbols.txt"
  !insertmacro PUT "${SRC}\TopSkyMaps.txt" "$INSTDIR\Plugins\topsky\TopSkyMaps.txt"
  !insertmacro PUT "${SRC}\TopSkyAreas.txt" "$INSTDIR\Plugins\topsky\TopSkyAreas.txt"
  !insertmacro PUT "${SRC}\TopSkySymbols.txt" "$INSTDIR\Plugins\topsky\TopSkySymbols.txt"
SectionEnd
