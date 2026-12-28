// ======================================================================
//  v159: quadrado da fita (RWY Sequence): clicar e escrever logo, sem a caixa de texto do EuroScope.
//  Fica amarelo enquanto espera pela letra. Enter / Esc / clicar noutro sitio / 2,5 s depois da ultima letra = acaba. Backspace = apaga.
//  Ate 2 letras. Com Ctrl ou Alt carregados as teclas passam para o EuroScope.
// ======================================================================
static void PkMark(); static char *PkBox(const char *cs);                                       // tower/dep_sequence.h: a letra de uma calha da DEP Sequence
static char g_bxCs[12] = ""; static DWORD g_bxAt = 0; static int g_bxN = 0;
static void BoxStart(const char *cs) { scpy(g_bxCs, cs, 12); g_bxAt = GetTickCount(); g_bxN = 0; }
static void BoxEnd() { if (g_bxCs[0]) { g_bxCs[0] = 0; RefreshAllLfr(); } }
static void BoxTick() { if (g_bxCs[0] && GetTickCount() - g_bxAt > (g_bxN ? 2500u : 12000u)) BoxEnd(); }
static bool BoxKey(WPARAM wp, LPARAM lp) {                                // true = tecla usada aqui (o EuroScope nao a ve)
    if (!g_bxCs[0] || (GetKeyState(0x11) & 0x8000) || (GetKeyState(0x12) & 0x8000)) return false; BoxTick(); int sd, ix;
    if (!g_bxCs[0]) return false; char *bx = 0; const bool sq = SeqFind(g_bxCs, sd, ix); if (sq) bx = (sd ? g_below[ix] : g_above[ix]).box; else bx = PkBox(g_bxCs); if (!bx) { BoxEnd(); return false; }
    const bool up = (lp & 0x80000000) != 0; const char c = (wp >= 'A' && wp <= 'Z') || (wp >= '0' && wp <= '9') ? (char)wp : wp >= 0x60 && wp <= 0x69 ? (char)('0' + wp - 0x60) : 0;
    if (wp == 0x0D || wp == 0x1B) { if (!up) BoxEnd(); return true; }
    if (wp != 0x08 && wp != 0x2E && !c) return false; if (up) return true;
    if (!c) { bx[0] = 0; g_bxN = 0; }
    else { if (!g_bxN) bx[0] = 0; int n = slen(bx); if (n < 2) { bx[n] = c; bx[n + 1] = 0; } g_bxN++; }
    if (sq) SyMark(); else PkMark(); g_bxAt = GetTickCount(); RefreshAllLfr(); return true;
}
