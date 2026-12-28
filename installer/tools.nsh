
Section
  !insertmacro NEED "LPPC\Plugins\topsky\TopSky.dll"
  !insertmacro KEEP "$INSTDIR\LPPC ACS.prf"
  !insertmacro KEEP "$INSTDIR\LPPC APS.prf"
  !insertmacro KEEP "$INSTDIR\LPPC_CTR.prf"
  CreateDirectory "$INSTDIR\LPPC\Plugins\LPFRTools"
  !insertmacro PUT "${TREE}\LPPC\Plugins\LPFRTools\${DLLNAME}" "$INSTDIR\LPPC\Plugins\LPFRTools\${DLLNAME}"
  SetOutPath "$INSTDIR"
  File /r "${TREE}\*.*"
  InitPluginsDir                                       ; copies of these files in VirtualStore would hide the new ones
  File "/oname=$PLUGINSDIR\plugon.exe" "${KIT}\plugon.exe"
  File "/oname=$PLUGINSDIR\files.txt" "${LIST}"
  ExecWait '"$PLUGINSDIR\plugon.exe" top "$PLUGINSDIR\files.txt" "$INSTDIR"' $0
  DetailPrint "VirtualStore: $0"
  !insertmacro FONTFILE "${TREE}\LPPC\Letra\EuroScope.ttf" "EuroScope.ttf" "EuroScope"
SectionEnd
