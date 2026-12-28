// ======================================================================
//  v143: um aviao, venha do EuroScope ou dos dados da rede, com tudo o que a etiqueta e a caixa preta mostram.
//  A mesma etiqueta e a mesma caixa servem para os avioes fora do alcance e para o segundo radar.
// ======================================================================
struct AcX {
    char cs[12], si[8], ty[10], sq[6], afl[6], cfl[6], npt[12], ades[6], rfl[6], xfl[6], ahdg[12], asp[8], arc[8], copx[12], copn[12], rate[6], ias[4], mch[4], q[6], tsq[6]; char wtc;
    int vs, gs, trk, hdg, st; bool full, vfr, mine, es, sa, ms; int cp; COLORREF c, cc, csi;          // c = etiqueta, cc = indicativo e nivel, csi = SI
};
struct LabPos { char cs[12]; int slot; bool mv; int ox, oy; DWORD t; };                   // onde esta cada etiqueta: [0] radar, [1] segundo radar
static LabPos g_lab[2][400];
static LabPos &LabGet(int m, const char *cs) {
    LabPos *o = 0; const DWORD now = GetTickCount();
    for (int i = 0; i < 400; i++) { LabPos &l = g_lab[m][i]; if (l.cs[0] && scmp(l.cs, cs) == 0) { l.t = now; return l; } if (!o || (o->cs[0] && (!l.cs[0] || now - l.t > now - o->t))) o = &l; }
    scpy(o->cs, cs, 12); o->slot = 0; o->mv = false; o->ox = o->oy = 0; o->t = now; return *o;
}
struct AxCtx { int m; RECT ra; int LH, CW, AS, nu; RECT used[200]; };                         // m: 0 radar, 1 segundo radar
static AxCtx g_ax;
static TfHit g_tfH2[340]; static int g_nTfH2 = 0; static RECT g_s2Rc; static void *g_s2RcScr = 0; static int g_hvM = 0;   // o mesmo, no segundo radar
static void AxHit(int m, RECT r, POINT p, const char *cs) { if (!m) { TfHitAdd(r, p, cs); return; } if (g_nTfH2 >= 340) return; TfHit &h = g_tfH2[g_nTfH2++]; h.r = r; h.p = p; scpy(h.cs, cs, 12); }
static bool InR(POINT c, const RECT &r) { return c.x >= r.left && c.x < r.right && c.y >= r.top && c.y < r.bottom; }
static const TfHit *AxHitAt(void *scr, POINT c, int &m) {                                 // o que esta debaixo do rato (o segundo radar tapa o mapa)
    m = 0; if (scr == g_s2RcScr && InR(c, g_s2Rc)) { m = 1; for (int i = 0; i < g_nTfH2; i++) if (InR(c, g_tfH2[i].r)) return &g_tfH2[i]; return 0; }
    return TfHitAt(scr, c);
}
