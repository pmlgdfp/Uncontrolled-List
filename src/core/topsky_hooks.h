// ======================================================================
//  v182: ligacoes ao TopSky e ao Ground Radar, sem mexer nos ficheiros deles
//   . Ground Radar: com o rato na parte vazia da barra cinzenta ele deixava de esconder as etiquetas (apareciam os avioes com o transponder em STBY). Ja nao.
//   . TopSky, janela Flight Plan: Enter = Apply.
//   . TopSky, vetor AHDG: sabe-se quando ele esta mesmo a ser esticado (ver routes/prediction.h).
// ======================================================================
struct IaH { void **at; void *mod, *old, *nw; bool no; };
static bool IaSet(IaH &h, const char *dll, const char *fn, void *nw) {   // troca uma funcao importada por esse plugin. true = acabou de ligar
    if (h.at || h.no) return false; unsigned char *m = (unsigned char *)GetModuleHandleA(dll); if (!m) return false;
    h.no = true; if (m[0] != 'M' || m[1] != 'Z') return false; unsigned char *nt = m + *(DWORD *)(m + 0x3c); if (nt[0] != 'P' || nt[1] != 'E' || *(unsigned short *)(nt + 24) != 0x10b) return false;
    DWORD rva = *(DWORD *)(nt + 24 + 104); if (!rva) return false;
    for (DWORD *d = (DWORD *)(m + rva); d[3]; d += 5) {
        if (!d[0]) continue; DWORD *n = (DWORD *)(m + d[0]); void **a = (void **)(m + d[4]);
        for (; *n; n++, a++) if (!(*n & 0x80000000UL) && scmp((const char *)(m + *n + 2), fn) == 0) { h.old = *a; if (!h.old || !TsPut(a, nw)) return false; h.at = a; h.mod = m; h.nw = nw; h.no = false; return true; }
    }
    return false;
}
static void IaOff(IaH &h, const char *dll) { if (h.at && GetModuleHandleA(dll) == h.mod && *h.at == h.nw) TsPut(h.at, h.old); h.at = 0; }
typedef void (__fastcall *ADDOB)(void *, void *, int, const char *, RECT, bool, const char *);   // CRadarScreen::AddScreenObject (thiscall)
typedef BOOL (__stdcall *LNTO)(HDC, int, int);
static IaH g_iaGr, g_iaTs, g_iaLn;
static void __fastcall GrAdd(void *s, void *e, int t, const char *id, RECT r, bool mv, const char *ms) {
    static bool hid = false; if (id && id[0] == 'T') { if (scmp(id, "TopBarMouseOver") == 0) hid = true; else if (!hid && scmp(id, "TopBarArea") == 0) id = "TopBarPlain"; }   // (com a barra a esconder-se sozinha fica como estava)
    ((ADDOB)g_iaGr.old)(s, e, t, id, r, mv, ms);
}
// v185: OnGetTagItem do TopSky (13.a funcao virtual de CPlugIn): depois de ele responder, TsTagFix (lpfr.cpp) completa os campos que ele nao sabe
typedef void (__fastcall *TGITEM)(void *, void *, void *, void *, int, int, char *, int *, COLORREF *, double *);
static void **g_ttP = 0; static void *g_ttOld = 0, *g_ttMod = 0, *g_ttPl = 0; static int g_ttTd = 3; static bool g_ttNo = false;   // 3 = TAG_DATA_CORRELATED
static void TsTagFix(void *fv, void *rv, int code, char *s, int *col, COLORREF *rgb);
static void StTag(void *p, void *fv, void *rv, int code, int td, char *s, int *col, COLORREF *rgb);   // lpfr.cpp
static void VfTag(void *fv, int code, int *col, COLORREF *rgb);
static void EvTag(void *fv, int code, char *s, int *col, COLORREF *rgb);   // labels/level_fields.h
static void __fastcall TsTag(void *p, void *e, void *fv, void *rv, int code, int td, char *s, int *col, COLORREF *rgb, double *fs) {
    ((TGITEM)g_ttOld)(p, e, fv, rv, code, td, s, col, rgb, fs); if (code == 22 || code == 72 || code == 78 || (code >= 270 && code <= 275) || code == 10011 || code == 10012) { StTag(p, fv, rv, code, td, s, col, rgb); if (code == 22) VfTag(fv, 22, col, rgb); return; } if (code == 15) { VfTag(fv, 15, col, rgb); return; } if (code == 19 || code == 51 || code == 53) { EvTag(fv, code, s, col, rgb); return; } if (code == 233 || code == 234 || code == 166 || code == 167 || code == 253 || code == 405 || code == 404) TsTagFix(fv, rv, code, s, col, rgb);
}
static void TtHook(void *scr) {                                      // uma vez, quando o TopSky desenha: a tabela e a funcao tem de ser dele
    if (g_ttP || g_ttNo || !scr) return; unsigned char *m = (unsigned char *)GetModuleHandleA("TopSky.dll"); void *pl = ((CRadarScreen *)scr)->GetPlugIn(); if (!m || !pl || m[0] != 'M' || m[1] != 'Z') return;
    g_ttNo = true; const DWORD z = *(DWORD *)(m + *(DWORD *)(m + 0x3c) + 24 + 56); void **a = *(void ***)pl + 13; if ((unsigned char *)a < m || (unsigned char *)a + 4 > m + z || (unsigned char *)*a < m || (unsigned char *)*a >= m + z) return;
    g_ttOld = *a; g_ttPl = pl; if (TsPut(a, (void *)TsTag)) { g_ttP = a; g_ttMod = m; g_ttNo = false; }
}
// v187: pergunta ao TopSky (campo 139, "TSSR with STCA alert"): vem a vermelho so quando esse voo esta mesmo num alerta STCA. Campo 68: o texto do aviso MSAW
static bool StRed(COLORREF c) { return (int)(c & 255) > 150 && (int)((c >> 8) & 255) < 90 && (int)((c >> 16) & 255) < 90; }
static bool StAsk(void *p, void *fv, void *rv, int code, int td, COLORREF &c) {
    char s[64]; int q = 0; COLORREF k = 0; double f = 0; s[0] = 0; ((TGITEM)g_ttOld)(p, 0, fv, rv, code, td, s, &q, &k, &f); if (code == 139 ? q != TAG_COLOR_RGB_DEFINED || !StRed(k) : !s[0]) return false; c = q == TAG_COLOR_RGB_DEFINED ? k : g_stC; return true;
}
static bool CfAsk(const char *cs); extern unsigned char *g_cfAt;       // alerts/conflict_all.h
static void StTick(CPlugIn *pl) {                                    // 1 vez por segundo: todos os voos, para o 2nd radar e o APP Screen (e para os que estao fora do ecra). MSAW: os que estao perto de Faro
    if (!g_ttP || !g_ttPl || GetModuleHandleA("TopSky.dll") != g_ttMod) return; const CPosition f = P(ARP_LA, ARP_LO);
    for (CRadarTarget t = pl->RadarTargetSelectFirst(); t.IsValid(); t = pl->RadarTargetSelectNext(t)) {
        CRadarTargetPositionData p = t.GetPosition(); if (!p.IsValid() || p.GetReportedGS() < 40) continue; CFlightPlan fp = t.GetCorrelatedFlightPlan(); if (!fp.IsValid()) continue;
        const char *cs = fp.GetCallsign(); COLORREF c = 0; const bool nr = f.DistanceTo(p.GetPosition()) <= 150; bool on = CfOn(cs); if (!on) { if (g_cfAt) on = CfAsk(cs); else if (nr && StAsk(g_ttPl, *(void **)&fp, *(void **)&t, 139, g_ttTd, c)) { on = true; g_stC = c; } } if (on || StFind(cs)) StSet(cs, false, on);
        if (nr) { on = StAsk(g_ttPl, *(void **)&fp, *(void **)&t, 68, g_ttTd, c); if (on) g_stM = c; if (on || StFind(cs)) StSet(cs, true, on); }
    }
}
static void TtOff() { if (g_ttP && GetModuleHandleA("TopSky.dll") == g_ttMod && *g_ttP == (void *)TsTag) TsPut(g_ttP, g_ttOld); g_ttP = 0; g_ttNo = false; }
static void *g_fwS = 0; static int g_fwT = -1; static RECT g_fwR; static DWORD g_fwAt = 0, g_fwEn = 0;   // botao Apply da janela Flight Plan: so existe enquanto se altera um plano
static void __fastcall TsAdd(void *s, void *e, int t, const char *id, RECT r, bool mv, const char *ms) {
    if (!g_ttP) TtHook(s);
    if (id && id[0] == 'C' && scmp(id, "CREAPL") == 0) g_fwT = t; else if (t == g_fwT && id && id[0] == 'A' && scmp(id, "Apply") == 0) { g_fwS = s; g_fwR = r; g_fwAt = Nz(GetTickCount()); }
    ((ADDOB)g_iaTs.old)(s, e, t, id, r, mv, ms);
}
static DWORD g_vdOk = 0;                                             // o TopSky desenhou agora uma linha ate ao rato = esta a esticar o vetor
// v186: ferramenta do TopSky a meio (QDM, SEP...): o clique e dela. Sabe-se por uma linha dele que acaba no rato em todos os redesenhos seguidos, com o rato a andar
static POINT g_msPt = { -999, -999 }, g_msO[4], g_tlP = { -999, -999 }; static DWORD g_msT[4]; static int g_msN = 0, g_tlN = 0; static DWORD g_tlAt = 0; static bool g_tlHit = false;
static void MsMove(POINT c) { g_msPt = c; g_msO[g_msN & 3] = c; g_msT[g_msN & 3] = GetTickCount(); g_msN++; }
static void TlPass() {                                               // o radar acabou de ser desenhado
    const int ex = g_msPt.x - g_tlP.x, ey = g_msPt.y - g_tlP.y; if (!g_tlHit) g_tlN = 0; else { g_tlAt = GetTickCount(); if (!g_tlN || ex * ex + ey * ey > 200) { g_tlN++; g_tlP = g_msPt; } } g_tlHit = false;
}
static HCURSOR g_cuX = 0; static struct { HCURSOR h; bool x; } g_cuK[8]; static struct { POINT p; bool x; } g_cuP[12]; static int g_cuN = 0, g_cuT = 0, g_cuC = 0; static DWORD g_cuAt = 0; static DWORD g_cuHx = 0, g_cuHy = 0;
static bool CuMono(HCURSOR h, DWORD &x, DWORD &y) { LFR_ICI i; i.mask = i.color = 0; i.hx = i.hy = 0; if (!h || !GetIconInfo(h, &i)) return false; const bool m = !i.color; if (i.mask) DeleteObject(i.mask); if (i.color) DeleteObject(i.color); x = i.hx; y = i.hy; return m; }
static HCURSOR CuCross() {                                           // a cruz do TopSky (ficheiro ao lado dele); sem ela, a do Windows
    static bool no = false; if (g_cuX || no) return g_cuX; char p[300]; void *m = GetModuleHandleA("TopSky.dll"); int n = m ? (int)GetModuleFileNameA((HINSTANCE)m, p, 260) : 0; while (n > 0 && p[n - 1] != '\\') n--;
    if (n) { scpy(p + n, "TopSkyCursorCross.cur", 40); g_cuX = LoadCursorFromFileA(p); } if (!g_cuX) g_cuX = LoadCursorA(0, (const char *)32515); no = !g_cuX; if (!CuMono(g_cuX, g_cuHx, g_cuHy)) g_cuHx = 0xffff; return g_cuX;
}
static void CuTick(POINT c) {                                        // rato a andar: guarda se o cursor era a cruz (a nossa nao conta)
    const DWORD t = GetTickCount(); if (t - g_cuAt < 40) return; g_cuAt = t; HCURSOR h = GetCursor(); if (!h || !CuCross()) return; bool x = false;
    if (h != g_cuX) { int i = 0; while (i < 8 && g_cuK[i].h && g_cuK[i].h != h) i++; if (i == 8) { for (i = 0; i < 8; i++) g_cuK[i].h = 0; i = 0; } if (!g_cuK[i].h) { DWORD a = 0, b = 0; const bool m = CuMono(h, a, b); g_cuK[i].h = h; g_cuK[i].x = m && a == g_cuHx && b == g_cuHy; } x = g_cuK[i].x; g_cuT++; if (x) g_cuC++; if (g_cuT > 4000) { g_cuT /= 2; g_cuC /= 2; } }
    g_cuP[g_cuN % 12].p = c; g_cuP[g_cuN % 12].x = x; g_cuN++;
}
static bool CuTool(POINT c) {                                        // o cursor vinha em cruz antes de chegar aqui (em cima da bolinha nao se conta, para nao depender do que o TopSky la poe). Se o cursor for sempre a cruz, nao quer dizer nada
    if (g_cuT > 60 && g_cuC * 10 > g_cuT * 9) return false;
    for (int k = g_cuN - 1; k >= 0 && k > g_cuN - 12; k--) { const int dx = g_cuP[k % 12].p.x - c.x, dy = g_cuP[k % 12].p.y - c.y; if (dx * dx + dy * dy > 200) return g_cuP[k % 12].x; } return false;
}
static bool TsTool(POINT c) { return (g_tlN >= 3 && GetTickCount() - g_tlAt < 1500) || CuTool(c); }
static BOOL __stdcall TsLine(HDC dc, int x, int y) {
    if (!g_tlHit) { const DWORD n = GetTickCount(); for (int i = 0; i < 4 && i < g_msN; i++) { const int k = (g_msN - 1 - i) & 3; if (i && n - g_msT[k] > 150) break; const int dx = x - g_msO[k].x, dy = y - g_msO[k].y; if (dx >= -3 && dx <= 3 && dy >= -3 && dy <= 3) { g_tlHit = true; break; } } }
    if (g_vdCs[0]) { const int dx = x - g_vdPt.x, dy = y - g_vdPt.y; if (dx >= -6 && dx <= 6 && dy >= -6 && dy <= 6) g_vdOk = Nz(GetTickCount()); } return ((LNTO)g_iaLn.old)(dc, x, y);
}
static bool VdSeen() { return !g_iaLn.at || (g_vdOk && (int)(GetTickCount() - g_vdOk) < 3000); }
static void IaTick() {                                               // 1 vez por segundo, ate ligar
    static const char *AO = "?AddScreenObject@CRadarScreen@EuroScopePlugIn@@QAEXHPBDUtagRECT@@_N0@Z";
    IaSet(g_iaGr, "GRplugin.dll", AO, (void *)GrAdd); IaSet(g_iaTs, "TopSky.dll", AO, (void *)TsAdd); IaSet(g_iaLn, "TopSky.dll", "LineTo", (void *)TsLine);
}
static void IaStop() { TtOff(); IaOff(g_iaGr, "GRplugin.dll"); IaOff(g_iaTs, "TopSky.dll"); IaOff(g_iaLn, "TopSky.dll"); g_fwEn = 0; g_vdCs[0] = 0; }
static void FwKey() {                                                // Enter
    if (!g_fwAt || GetTickCount() - g_fwAt > 8000) return; HWND c = CmdLine(); if (c && GetFocus() == c) { char b[4]; b[0] = 0; SendMessageA(c, 0x000D, sizeof(b), (LPARAM)b); if (b[0]) return; }   // e uma mensagem que se esta a escrever
    g_fwEn = Nz(GetTickCount());
}
static void FwTick() {                                               // o campo fica guardado primeiro; depois e o mesmo que clicar em Apply
    if (!g_fwEn) return; const DWORD n = GetTickCount(), d = n - g_fwEn; if (d > 2500) { g_fwEn = 0; return; } if (d < 250) return;
    if ((int)(g_fwAt - g_fwEn) < 100) { static DWORD rq = 0; if (n - rq > 200) { rq = n; RefreshAllLfr(); } return; }   // a espera que a janela seja desenhada outra vez: se o Apply ja la nao estiver, nao ha nada a fazer
    g_fwEn = 0; POINT p; p.x = (g_fwR.left + g_fwR.right) / 2; p.y = (g_fwR.top + g_fwR.bottom) / 2; ((CRadarScreen *)g_fwS)->OnClickScreenObject(g_fwT, "Apply", p, g_fwR, BUTTON_LEFT);
}
