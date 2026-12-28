// ======================================================================
//  v209: linhas que certas partes precisam nos ficheiros da vACC, quando andam sem o pacote completo (nele ja la estao). Escrevem-se uma vez, so se faltarem:
//   . Ground Traffic Filter: uma zona sem radar por cima de cada aeroporto no .ese (HOLE, ate 700 ft acima do chao). No chao o EuroScope deixa de mostrar o aviao no radar, assumido ou nao;
//   . Ground Traffic Filter, Radar Mouse, LPPC Airspace Plan e TopSky Fonts: linhas no TopSkySettingsLocal.txt, na pasta do TopSky.
//  Cada parte escreve um bloco com o nome dela (NOME-START / NOME-END). O ficheiro que la estava fica guardado ao lado, com .before no fim do nome. O instalador rapido tira o bloco.
// ======================================================================
static volatile int g_gfSt = 0; static int g_gfN = 0;                      // 1 escrito, 2 ja la estava, 3 sem [RADAR], 4 nao deixa gravar, 5 sem ficheiros do sector
static char *GfRead(const char *p, DWORD &n) { n = 0; HANDLE h = MRawOpen(p, false); if (!h) return 0; const DWORD z = GetFileSize(h, 0); char *b = z == 0xFFFFFFFF ? 0 : SuNew(z + 2); if (b) { DWORD k = 0; ReadFile(h, b, z, &k, 0); n = k; b[k] = 0; } CloseHandle(h); return b; }
static bool GfWrite(const char *p, const char *a, DWORD an, const char *m, DWORD mn, const char *c, DWORD cn) {   // tres bocados seguidos, num ficheiro novo que depois troca de lugar com o que la estava
    char t[330], k[330]; int j = MCpy(t, p, 300); MCpy(t + j, ".new", 6); MCpy(k, p, 300); MCpy(k + j, ".before", 10); HANDLE h = MRawOpen(t, true); if (!h) return false; DWORD w = 0, s = 0; bool ok = true;
    const struct { const char *b; DWORD n; } q[3] = { { a, an }, { m, mn }, { c, cn } }; for (const auto &x : q) if (x.n) { WriteFile(h, x.b, x.n, &w, 0); s += w; } CloseHandle(h); ok = s == an + mn + cn;
    if (ok && MIs(p)) { CopyFileA(p, k, 1); ok = CopyFileA(t, p, 0) != 0; } else if (ok) ok = CopyFileA(t, p, 0) != 0; MRawDel(t); return ok;
}
static void GfDeg(char *o, int &k, double v, char pos, char neg) {        // N037.00.02.013
    o[k++] = v < 0 ? neg : pos; if (v < 0) v = -v; int ms = (int)(v * 3600000.0 + 0.5); const int d = ms / 3600000, m = ms / 60000 % 60, s = ms / 1000 % 60, f = ms % 1000; const auto put = [&](int x, int n) { for (int i = n - 1; i >= 0; i--) { o[k + i] = (char)('0' + x % 10); x /= 10; } k += n; };
    put(d, 3); o[k++] = '.'; put(m, 2); o[k++] = '.'; put(s, 2); o[k++] = '.'; put(f, 3);
}
struct GfAp { char id[5]; double la[16], lo[16]; int n; };
static int GfRun(char *out, int max) {                                     // as zonas de todos os aeroportos com pista no .sct
    DWORD n = 0; char *s = GfRead(g_sct, n); if (!s) return 0; static GfAp A[96]; int na = 0, k = 0; const char *p = SuFind(s, "[RUNWAY]");
    if (p) for (p = SuEol(p); *p; p = SuEol(p)) {
        p++; const char *e = SuEol(p); while (*p == ' ' || *p == '\t') p++; if (*p == '[') break; if (*p == ';' || *p < '0' || *p > '9') { p = e > p ? e - 1 : p; if (!*p) break; continue; }
        char w[9][20]; int c = 0; const char *q = p; while (q < e && c < 9) { while (q < e && (*q == ' ' || *q == '\t' || *q == '\r')) q++; if (q >= e || *q == ';') break; int j = 0; while (q < e && *q > ' ') { if (j < 19) w[c][j++] = *q; q++; } w[c][j] = 0; c++; } p = e - 1;
        if (c < 9 || slen(w[8]) != 4 || (upc(w[4][0]) != 'N' && upc(w[4][0]) != 'S') || (upc(w[5][0]) != 'E' && upc(w[5][0]) != 'W')) continue;
        GfAp *a = 0; for (int i = 0; i < na; i++) if (ieq(A[i].id, w[8])) a = &A[i]; if (!a) { if (na == 96) continue; a = &A[na++]; scpy(a->id, w[8], 5); a->n = 0; } if (a->n > 14) continue;
        for (int i = 0; i < 2; i++) { a->la[a->n] = parseCoord(w[4 + 2 * i]); a->lo[a->n++] = parseCoord(w[5 + 2 * i]); }
    }
    RtFree(s); const auto add = [&](const char *t) { while (*t && k < max - 200) out[k++] = *t++; };
    for (int i = 0; i < na; i++) {                                         // retangulo ao longo da pista maior: 0.19 NM para la das pontas e 0.75 NM para cada lado
        GfAp &a = A[i]; const double cl = sind(90.0 - a.la[0]); if (cl < 0.05) continue; double bx = 0, by = 0, L = 0; for (int j = 0; j + 1 < a.n; j += 2) { const double x = (a.lo[j + 1] - a.lo[j]) * cl * 60, y = (a.la[j + 1] - a.la[j]) * 60, d = TrfSqrt(x * x + y * y); if (d > L) { L = d; bx = x / d; by = y / d; } } if (L <= 0.05) continue;
        double u0 = 1e9, u1 = -1e9, v0 = 1e9, v1 = -1e9; for (int j = 0; j < a.n; j++) { const double x = (a.lo[j] - a.lo[0]) * cl * 60, y = (a.la[j] - a.la[0]) * 60, u = x * bx + y * by, v = y * bx - x * by; if (u < u0) u0 = u; if (u > u1) u1 = u; if (v < v0) v0 = v; if (v > v1) v1 = v; }
        u0 -= .19; u1 += .19; v0 -= .75; v1 += .75; if (k > max - 700) break; const int top = AptElev(a.id) + 700; char b[16]; itos(top, b); add(";"); add(a.id); add("\r\nHOLE:"); add(b); add(":"); add(b); add(":"); add(b); add("\r\n");
        const double C[5][2] = { { u0, v0 }, { u1, v0 }, { u1, v1 }, { u0, v1 }, { u0, v0 } }; for (const auto &c : C) { const double x = c[0] * bx - c[1] * by, y = c[0] * by + c[1] * bx; add("COORD:"); GfDeg(out, k, a.la[0] + y / 60, 'N', 'S'); add(":"); GfDeg(out, k, a.lo[0] + x / 60 / cl, 'E', 'W'); add("\r\n"); } g_gfN++;
    }
    out[k] = 0; return k;
}
static DWORD WINAPI GfThread(void *mod) {
    int st = 5; DWORD n = 0; char *t = g_ese[0] && g_sct[0] ? GfRead(g_ese, n) : 0;
    if (t) {
        const char *r = 0; for (const char *p = t; *p && !r; p = *SuEol(p) ? SuEol(p) + 1 : SuEol(p)) if (istarts(p, "[RADAR]")) r = p; bool any = false; const char *e = 0; if (r) for (e = *SuEol(r) ? SuEol(r) + 1 : SuEol(r); *e && *e != '['; e = *SuEol(e) ? SuEol(e) + 1 : SuEol(e)) if (istarts(e, "RADAR")) any = true;
        if (SuFind(t, "GROUND-TRAFFIC-FILTER-START") || SuFind(t, "LPFR-CHAO-INICIO")) st = 2; else if (!any) st = 3;
        else { char *b = SuNew(66000); int k = 0; if (b) { const char *h = ";GROUND-TRAFFIC-FILTER-START\r\n"; while (*h) b[k++] = *h++; const int g = GfRun(b + k, 64000); k += g; h = ";GROUND-TRAFFIC-FILTER-END\r\n"; while (*h) b[k++] = *h++; st = !g ? 5 : GfWrite(g_ese, t, (DWORD)(e - t), b, (DWORD)k, e, n - (DWORD)(e - t)) ? 1 : 4; HeapFree(GetProcessHeap(), 0, b); } }
        HeapFree(GetProcessHeap(), 0, t);
    }
    g_gfSt = st; if (mod) FreeLibraryAndExitThread((HINSTANCE)mod, 0); return 0;
}
static void GfStart() { static bool on = false; if (on) return; on = true; HINSTANCE mod = 0; GetModuleHandleExA(4, (const char *)&GfThread, &mod); HANDLE t = CreateThread(0, 0, GfThread, mod, 0, 0); if (t) CloseHandle(t); }
static void GfTick(CPlugIn *pl) {
    static bool said = false; if (said || !g_gfSt) return; said = true; const int s = g_gfSt; if (s == 2) return;
    LfrSay(pl, "Message", LFR_NAME, s == 1 ? "Ground Traffic Filter ready. Close and open EuroScope: aircraft on the ground no longer show on the radar." : s == 3 ? "Ground Traffic Filter: this sector file has no [RADAR] section, so EuroScope cannot hide the aircraft on the ground." : s == 4 ? "Ground Traffic Filter: Windows did not let it write in the .ese file. Open EuroScope once with right click > Run as administrator." : "Ground Traffic Filter: the sector file (.sct and .ese) was not found.", true, true, s != 1, false, false);
}
// ---- linhas do TopSkySettingsLocal.txt. O instalador rapido le daqui as mesmas (mkdist.py)
struct LnP { int x; const char *n, *l; };
static const LnP LN_P[] = {
    { MX_GND, "GROUND-TRAFFIC-FILTER", "System_FPASD=0\r\n" },              // sem os avioes que o TopSky desenha so pelo plano de voo: apareciam no aeroporto antes de descolar
    { MX_MOU, "RADAR-MOUSE", "Shortcut_RadarMenu_Combo=0x00\r\nShortcut_RadarMenu=0x87\r\n" },
    { MX_AUP, "LPPC-AIRSPACE-PLAN", "HTTP_AUP_URL=.\\TopSkyAUP.txt\r\n" },
    { MX_TSF, "TOPSKY-FONTS", "Areas_Label_Font=Radar Areas\r\nAreas_Label_FontSize=14\r\nMaps_Font=Radar Sans\r\n" } };
static void LnTick(CPlugIn *pl) {                                          // uma vez, com o TopSky ja carregado
    static int done = 0; void *ts = GetModuleHandleA("TopSky.dll"); if (!ts) return; char p[330]; int k = (int)GetModuleFileNameA((HINSTANCE)ts, p, 260); while (k > 0 && p[k - 1] != '\\') k--; if (!k) return; MCpy(p + k, "TopSkySettingsLocal.txt", 40);
    for (const LnP &q : LN_P) {
        if (!X(q.x) || (done & q.x)) continue; done |= q.x; DWORD n = 0; char *t = GfRead(p, n); bool all = true; for (const char *l = q.l; *l && all; l = SuEol(l) + 1) { char w[80]; int j = 0; while (l[j] && l[j] != '\r' && j < 79) { w[j] = l[j]; j++; } w[j] = 0; if (!t || !SuFind(t, w)) all = false; }
        if (!all) { char b[400]; int j = 0; const auto add = [&](const char *s) { while (*s && j < 390) b[j++] = *s++; }; add("//"); add(q.n); add("-START\r\n"); add(q.l); add("//"); add(q.n); add("-END\r\n"); const bool ok = GfWrite(p, "", 0, b, (DWORD)j, t ? t : "", n);
            char m[160]; int i = 0; for (const ModName &a : g_modN) if (a.x == q.x) i = MCpy(m, a.n, 60); MCpy(m + i, ok ? " ready. Close and open EuroScope once." : ": Windows did not let it write in the TopSky folder. Open EuroScope once with right click > Run as administrator.", 158 - i); if (!ok || q.x != MX_GND) LfrSay(pl, "Message", LFR_NAME, m, true, true, !ok, false, false); }   // o do chao diz ele (GfTick)
        if (t) HeapFree(GetProcessHeap(), 0, t);
    }
}
