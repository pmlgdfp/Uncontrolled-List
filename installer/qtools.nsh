; the complete package changes many files: asks once before it starts
LangString QSURE ${LANG_ENGLISH} "This puts LPPC Tools in your LPPC package. The settings, the lists, the maps and the profiles of the package are replaced by the ones of LPPC Tools.$\r$\n$\r$\nDo you want to go on?"
LangString QSURE ${LANG_PORTUGUESE} "Isto põe o LPPC Tools no teu pacote LPPC. As definições, as listas, os mapas e os perfis do pacote são trocados pelos do LPPC Tools.$\r$\n$\r$\nQueres continuar?"
Section
  ${If} $TT != 1
    MessageBox MB_YESNO|MB_ICONQUESTION|MB_SETFOREGROUND|MB_TOPMOST "$(QSURE)" IDYES go_
    StrCpy $DONE 1
    Abort
    go_:
  ${EndIf}
SectionEnd
!include "${NSI}/tools.nsh"
