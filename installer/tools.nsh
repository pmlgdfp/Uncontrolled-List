
Section
  !insertmacro NEED "LPPC\Plugins\topsky\TopSky.dll"
  !insertmacro KEEP "$INSTDIR\LPPC ACS.prf"
  !insertmacro KEEP "$INSTDIR\LPPC APS.prf"
  !insertmacro KEEP "$INSTDIR\LPPC_CTR.prf"
  CreateDirectory "$INSTDIR\LPPC\Plugins\LPFRTools"
  !insertmacro PUT "${TREE}\LPPC\Plugins\LPFRTools\${DLLNAME}" "$INSTDIR\LPPC\Plugins\LPFRTools\${DLLNAME}"
  SetOutPath "$INSTDIR"
  File /r "${TREE}\*.*"
  !insertmacro FONTFILE "${TREE}\LPPC\Letra\EuroScope.ttf" "EuroScope.ttf" "EuroScope"
SectionEnd
