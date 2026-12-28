// ======================================================================
//   . o alerta e o do TopSky (core/topsky_hooks.h pergunta-lhe): nada e calculado aqui;
//   . o sino e uma letra da "LPFR Radar", posta no 1.o campo da linha de cima da etiqueta (essa linha existe sempre, vazia: a etiqueta nao sai do sitio);
//  MSAW: o mesmo aviso do TopSky, para o 2nd radar e o APP Screen o mostrarem tambem.
// ======================================================================
struct StR { char cs[12]; DWORD t, ms, sq, lq; RECT r; POINT c0, c1; };                // t = visto em alerta STCA; ms = com aviso MSAW; r = etiqueta no ecra; sq = quando foi desenhada; c0, c1 = linha do simbolo a etiqueta
static const int STN = 64; static bool CfOn(const char *cs);          // alerts/conflict_all.h
static StR g_st[STN]; static DWORD g_stSq = 0, g_stDn = 0; static COLORREF g_stC = RGB(250, 30, 28), g_stM = RGB(250, 30, 28);
static StR *StFind(const char *cs) { for (int i = 0; i < STN; i++) if ((g_st[i].t || g_st[i].ms) && scmp(g_st[i].cs, cs) == 0) return &g_st[i]; return 0; }
static bool StOn(const char *cs) { const StR *e = StFind(cs); return e && e->t && GetTickCount() - e->t < 5000; }
static bool StMs(const char *cs) { const StR *e = StFind(cs); return e && e->ms && GetTickCount() - e->ms < 5000; }
static void StSet(const char *cs, bool ms, bool on) {
    StR *e = StFind(cs); if (!on) { if (e) (ms ? e->ms : e->t) = 0; return; } const DWORD n = GetTickCount();
    if (!e) { e = &g_st[0]; DWORD old = 0; for (int i = 0; i < STN; i++) { const StR &q = g_st[i]; if (!q.t && !q.ms) { e = &g_st[i]; break; } const DWORD a = n - (q.t ? q.t : q.ms); if (a > old) { old = a; e = &g_st[i]; } } scpy(e->cs, cs, 12); e->t = e->ms = 0; e->sq = e->lq = 0; }
    (ms ? e->ms : e->t) = Nz(n);
}
// o EuroScope esta a desenhar uma etiqueta e acabou de medir mais um campo. b = base das variaveis dessa funcao (as posicoes sao confirmadas byte a byte em TgFind)
static LONG g_stTop = 0; static bool g_stHit = false, g_stHit2 = false;                // etiqueta a ser desenhada agora: ja passou o indicativo; cimo da linha do sino
static void VsDraw(const char *cs);                                    // routes/vfr.h
static void StLab(const char *b, const char *s, int n, const SIZE *z) {
    const char *cs = *(const char *const *)(b - 0x168); if (!cs || !cs[0] || cs[0] == '/') return; VsDraw(cs); StR *e = StFind(cs); if (!e || !StOn(cs)) return;
    const LONG *r = *(const LONG *const *)(b - 0xfc); if (!r) return; const LONG x = *(const LONG *)(b - 0xb0), y = *(const LONG *)(b - 0xc8), h = *(const LONG *)(b - 0xf0);
    const int c = slen(cs); for (int i = 0; i + c <= n && !g_stHit; i++) { int k = 0; while (k < c && s[i + k] == cs[k]) k++; if (k == c) { g_stHit = true; g_stHit2 = false; g_stTop = y - h; } } if (!g_stHit) return;
    RECT q = mkrect(r[4] < x ? r[4] : x, r[5] < y ? r[5] : y, r[6] > x + z->cx ? r[6] : x + z->cx, r[7] > y + h ? r[7] : y + h); if (q.top > g_stTop) q.top = g_stTop; const bool ln = e->lq && e->lq == e->sq && g_stHit2; e->r = q; e->sq = ++g_stSq; if (ln) e->lq = e->sq; g_stHit2 = true;
    LONG *ax = (LONG *)(b - 0x16c); if (!*ax || !*(const LONG *)(b - 0x124)) return; const char *o = *(const char *const *)(b - 0xf8); if (!o) return; e->c0 = *(const POINT *)(o + 0x28); e->c1.x = *(const LONG *)(b - 0x108); e->c1.y = *(const LONG *)(b - 0x104); e->lq = e->sq; *ax = 0;
}
// ponto onde a linha de a (fora) para b entra no retangulo r. false = a ja esta la dentro, ou a linha nao lhe toca
static bool StEdge(POINT a, POINT b, const RECT &r, POINT &o) {
    double t0 = 0, t1 = 1; const double d[2] = { (double)(b.x - a.x), (double)(b.y - a.y) }; const LONG p[2] = { a.x, a.y }, lo[2] = { r.left, r.top }, hi[2] = { r.right - 1, r.bottom - 1 };
    for (int i = 0; i < 2; i++) { if (d[i] == 0) { if (p[i] < lo[i] || p[i] > hi[i]) return false; continue; } double u = (lo[i] - p[i]) / d[i], v = (hi[i] - p[i]) / d[i]; if (u > v) { const double q = u; u = v; v = q; } if (u > t0) t0 = u; if (v < t1) t1 = v; }
    if (t0 >= t1 || t0 <= 0) return false; o.x = a.x + (int)(d[0] * t0 + (d[0] < 0 ? -.5 : .5)); o.y = a.y + (int)(d[1] * t0 + (d[1] < 0 ? -.5 : .5)); return true;
}
