// ======================================================================
//  Ligado = retangulo a volta do indicativo, da cor da etiqueta. Ao desligar = tracejado branco a piscar durante
//  CP_END ms e depois desaparece. O TopSky so poe [indicativo]; o EuroScope nao diz onde esta a etiqueta, por isso
//  o plugin procura o indicativo no que acabou de ser desenhado a volta do aviao.
// ======================================================================
static const DWORD CP_END = 15000; static const int CP_LET = 62;
struct CpRec { char cs[12]; bool used, on, seen, has; DWORD off, miss; int ox, oy; };   // ox, oy: etiqueta em relacao ao aviao
static CpRec g_cp[32];
static CpRec *CpFind(const char *cs) { for (int i = 0; i < 32; i++) if (g_cp[i].used && scmp(g_cp[i].cs, cs) == 0) return &g_cp[i]; return 0; }
static bool CpFlag(CFlightPlan &fp) {                      // o TopSky guarda "/cpdlc/" nas anotacoes da ficha do voo enquanto esta ligado
    CFlightPlanControllerAssignedData ad = fp.GetControllerAssignedData();
    for (int i = 0; i < 9; i++) { const char *s = ad.GetFlightStripAnnotation(i); if (s && hasSub(s, "/cpdlc/")) return true; }
    return false;
}
// 0 = sem CPDLC, 1 = ligado, 2 = a desligar (tracejado), 3 = a desligar (parte apagada do piscar)
static int CpState(const char *cs) {
    CpRec *r = CpFind(cs); if (!r) return 0;
    if (r->on) return 1;
    DWORD e = GetTickCount() - r->off; return e >= CP_END ? 0 : ((e / 1000) & 1 ? 3 : 2);
}
static bool CpTick(CPlugIn *pl) {                          // 1 vez por segundo; true = e preciso redesenhar
    bool ch = false; for (int i = 0; i < 32; i++) g_cp[i].seen = false;
    for (CFlightPlan fp = pl->FlightPlanSelectFirst(); fp.IsValid(); fp = pl->FlightPlanSelectNext(fp)) {
        const char *cs = fp.GetCallsign(); if (!cs || !*cs) continue;
        bool on = CpFlag(fp); CpRec *r = CpFind(cs);
        if (!r) {
            if (!on) continue;
            for (int i = 0; i < 32 && !r; i++) if (!g_cp[i].used) r = &g_cp[i];
            if (!r) continue;
            scpy(r->cs, cs, 12); r->used = true; r->has = false; r->miss = 0; r->off = 0; r->on = true; ch = true;
        }
        r->seen = true;
        if (on != r->on) { r->on = on; if (!on) r->off = GetTickCount(); ch = true; }
        if (!r->on) ch = true;                              // a piscar
    }
    for (int i = 0; i < 32; i++) if (g_cp[i].used && (!g_cp[i].seen || (!g_cp[i].on && GetTickCount() - g_cp[i].off >= CP_END))) { g_cp[i].used = false; ch = true; }
    return ch;
}

// ---- procurar o texto: pontos acesos e apagados do modelo contra a luminosidade da imagem
struct CpTpl { int n, m, w, h; short on[900][2], of[900][2]; };
static void CpMake(CpTpl &t, const unsigned char *a, int W, int w, int h) {
    t.n = t.m = 0; t.w = w; t.h = h; int k = 0;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        int v = a[y * W + x];
        if (v >= 150) { if (t.n < 900) { t.on[t.n][0] = (short)x; t.on[t.n++][1] = (short)y; } }
        else if (v <= 40 && (k++ & 1)) { if (t.m < 900) { t.of[t.m][0] = (short)x; t.of[t.m++][1] = (short)y; } }
    }
}
// -1000..1000: correlacao entre o modelo e a imagem com o canto em (x0, y0)
static int CpScore(const CpTpl &t, const unsigned char *L, int W, int x0, int y0) {
    const unsigned char *p = L + y0 * W + x0; if (t.n < 10 || t.m < 20) return -1000;
    int s1 = 0, s0 = 0; const int st = t.n / 10;                                 // primeiro 10 pontos de cada, para sair depressa
    for (int i = 0; i < 10; i++) s1 += p[t.on[i * st][1] * W + t.on[i * st][0]];
    for (int i = 0; i < 10; i++) { int q = i * t.m / 10; s0 += p[t.of[q][1] * W + t.of[q][0]]; }
    if (s1 - s0 < 160) return -1000;
    double a = 0, b = 0, aa = 0, bb = 0;
    for (int i = 0; i < t.n; i++) { double v = p[t.on[i][1] * W + t.on[i][0]]; a += v; aa += v * v; }
    for (int i = 0; i < t.m; i++) { double v = p[t.of[i][1] * W + t.of[i][0]]; b += v; bb += v * v; }
    double n = t.n, m = t.m, N = n + m, mu = (a + b) / N, var = (aa + bb) / N - mu * mu, d = a / n - b / m;
    if (var < 1 || d <= 0) return -1000;
    return (int)(1000.0 * d * TrfSqrt(n * m) / N / TrfSqrt(var));
}
static int CpSearch(const CpTpl &t, const unsigned char *L, int W, int H, int cx, int cy, int r, int &bx, int &by) {   // r < 0: em todo o lado
    int x0 = 0, x1 = W - t.w, y0 = 0, y1 = H - t.h, best = -1000;
    if (r >= 0) { if (cx - r > x0) x0 = cx - r; if (cx + r < x1) x1 = cx + r; if (cy - r > y0) y0 = cy - r; if (cy + r < y1) y1 = cy + r; }
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { int s = CpScore(t, L, W, x, y); if (s > best) { best = s; bx = x; by = y; } }
    return best;
}
// todas as letras batem certo? (para nao confundir TAP1093 com TAP1094)
static bool CpLetters(const CpTpl &t, const unsigned char *L, int W, int x0, int y0, int n) {
    int cw = t.w / (n > 0 ? n : 1), a[16], na[16], b[16], nb[16]; if (cw < 1 || n > 16) return false;
    for (int i = 0; i < 16; i++) a[i] = na[i] = b[i] = nb[i] = 0;
    for (int i = 0; i < t.n; i++) { int c = t.on[i][0] / cw; if (c < n) { a[c] += L[(y0 + t.on[i][1]) * W + x0 + t.on[i][0]]; na[c]++; } }
    for (int i = 0; i < t.m; i++) { int c = t.of[i][0] / cw; if (c < n) { b[c] += L[(y0 + t.of[i][1]) * W + x0 + t.of[i][0]]; nb[c]++; } }
    int d[16], md = 0; for (int i = 0; i < n; i++) { d[i] = (na[i] ? a[i] / na[i] : 0) - (nb[i] ? b[i] / nb[i] : 0); md += d[i]; }
    md /= n; for (int i = 0; i < n; i++) if (d[i] * 100 < md * CP_LET) return false;
    return true;
}
