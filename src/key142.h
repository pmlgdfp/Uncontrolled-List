// ======================================================================
//  Ctrl+F = funcao de cima da tecla; Ctrl+Shift+F = funcao de baixo. As do TopSky passam pelos atalhos Alt+letra que ele ja tem.
// ======================================================================
static void FkAlt(int vk) {                                          // carregar em Alt+letra
    keybd_event(0x11, 0x1D, 2, 0); keybd_event(0x10, 0x2A, 2, 0);
    keybd_event(0x12, 0x38, 0, 0); keybd_event((unsigned char)vk, 0, 0, 0); keybd_event((unsigned char)vk, 0, 2, 0); keybd_event(0x12, 0x38, 2, 0);
}
static void ScAll(int i);                                            // abrir/fechar uma janela do LPFR Tools
static bool FkKey(WPARAM wp, LPARAM lp) {
    if (wp < 0x70 || wp > 0x7B || !(GetKeyState(0x11) & 0x8000)) return false;
    // letra do Alt+letra do TopSky (TopSkySettings.txt), ou -(janela + 1) do LPFR Tools; 0 = sem funcao na VATSIM
    static const short UP[12] = { 0, -10, 'R', 'S', 'Q', 'U', 0, 0, 'E', 'A', 'F', 'M' }, DN[12] = { 'T', 'D', 'I', 'O', -11, 0, 0, 0, 0, -13, -14, 'N' };
    int f = (GetKeyState(0x10) & 0x8000 ? DN : UP)[wp - 0x70]; if (!f) return false;
    if (lp & 0xC0000000) return true;                                // repeticao ou largar a tecla
    if (f > 0) FkAlt(f); else ScAll(-f - 1);
    return true;
}
