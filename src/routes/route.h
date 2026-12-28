// ======================================================================
//  v137: plano de voo e rota dos avioes fora do alcance (traffic/beyond_range.h)
//  Clique na etiqueta ou no simbolo = Extended Label; clique no tipo de aeronave (caixa preta) = mostrar/esconder a rota.
//  Os pontos e as rotas aereas vem dos ficheiros NavData da vACC (isec.txt, airway.txt, icao.txt), lidos
//  num fio a parte e so quando se clica.
// ======================================================================
struct RtPt { char n[12]; double la, lo; };
static const int RT_MAX = 96, RT_N = 48;
struct RtCache { char cs[12]; DWORD key; volatile int st; bool show; DWORD t; int n; RtPt p[RT_MAX]; };   // st: 0 livre, 1 a espera, 2 a calcular, 3 pronta
static RtCache g_rt[RT_N];
static volatile int g_rtBusy = 0, g_rtDone = 0; static RtCache *g_rtCur = 0;
static bool g_rtNames = false, g_rtTimes = true;         // o que a rota do TopSky mostra (FlightLeg_Label_Point / _Time)
static char g_rtStr[TRF_RTE], g_rtDep[6], g_rtDst[6]; static double g_rtLa = 0, g_rtLo = 0;

struct RtTok { char s[12]; int len; DWORD h; int canon; };
struct RtFix { int tok; double la, lo; };
struct RtRow { int tok; RtPt p, a, b; };

struct SecP { char n[12]; double la, lo; }; enum { SP_MAX = 9000 }; static SecP *g_sp = 0; static int g_nSp = 0; static DWORD g_spAt = 0; static bool g_rtVfr = false; static void SpLoad(); static bool VfPlace(const char *w, const char *n);   // pontos do sector: routes/vfr.h
static DWORD RtHash(const char *s, int n) { DWORD h = 2166136261u; for (int i = 0; i < n; i++) h = (h ^ (unsigned char)s[i]) * 16777619u; return h; }
static double RtNm(double a1, double o1, double a2, double o2) {
    double dy = (a2 - a1) * 60, dl = o2 - o1; if (dl > 180) dl -= 360; if (dl < -180) dl += 360;
    double dx = dl * 60 * sind(90.0 - absd(a1 + a2) / 2); return TrfSqrt(dx * dx + dy * dy);
}
static char *RtRead(const char *rel, DWORD &sz) {         // ficheiro da pasta do EuroScope
    char path[300]; int k = (int)GetModuleFileNameA(0, path, 260); while (k > 0 && path[k - 1] != '\\') k--;
    int j = 0; while (rel[j] && k + j < 298) { path[k + j] = rel[j]; j++; } path[k + j] = 0;
    HANDLE h = CreateFileA(path, 0x80000000, 1, 0, 3, 0x80, 0); if (h == (HANDLE)(long)-1 || !h) return 0;
    sz = GetFileSize(h, 0); if (sz == 0xFFFFFFFF || sz > 40000000) { CloseHandle(h); return 0; }
    char *b = (char *)HeapAlloc(GetProcessHeap(), 0, sz + 2);
    if (b) { DWORD rd = 0; ReadFile(h, b, sz, &rd, 0); sz = rd; b[rd] = '\n'; b[rd + 1] = 0; }
    CloseHandle(h); return b;
}
static void RtFree(void *b) { if (b) HeapFree(GetProcessHeap(), 0, b); }
static const char *RtFld(const char *p, const char *e) { while (p < e && *p != '\t') p++; return p < e ? p + 1 : e; }   // campo seguinte
static void RtName(char *d, const char *p, const char *e) { int k = 0; while (p < e && *p != '\t' && *p != '\r' && k < 11) d[k++] = *p++; d[k] = 0; }
static int RtMatch(const RtTok *t, int nt, const char *s, int n) {
    if (n < 2 || n > 11) return -1;
    DWORD h = RtHash(s, n);
    for (int i = 0; i < nt; i++) {
        if (t[i].canon != i || t[i].h != h || t[i].len != n) continue;
        int k = 0; while (k < n && s[k] == t[i].s[k]) k++; if (k == n) return i;
    }
    return -1;
}
static bool RtCoord(const char *s, double &la, double &lo) {   // 42N020W, 4200N02000W
    int i = 0, a = 0, o = 0; while (s[i] >= '0' && s[i] <= '9') a = a * 10 + s[i++] - '0';
    int n1 = i; char h = s[i]; if ((n1 != 2 && n1 != 4) || (h != 'N' && h != 'S')) return false;
    i++; int j = i; while (s[i] >= '0' && s[i] <= '9') o = o * 10 + s[i++] - '0';
    int n2 = i - j; char v = s[i]; if ((n2 != 3 && n2 != 5) || (v != 'E' && v != 'W') || s[i + 1]) return false;
    la = n1 == 2 ? a : a / 100 + (a % 100) / 60.0; lo = n2 == 3 ? o : o / 100 + (o % 100) / 60.0;
    if (h == 'S') la = -la; if (v == 'W') lo = -lo; return true;
}
// pontos de uma rota aerea entre dois pontos (sem os dois)
static bool RtWalk(const RtRow *R, int nr, int tok, const RtPt &from, const char *to, RtPt *out, int &no) {
    for (int i = 0; i < nr; i++) {
        if (R[i].tok != tok || scmp(R[i].p.n, from.n) != 0 || RtNm(R[i].p.la, R[i].p.lo, from.la, from.lo) > 5) continue;
        for (int side = 0; side < 2; side++) {
            RtPt prev = R[i].p, cur = side ? R[i].b : R[i].a; no = 0;
            while (cur.n[0]) {
                if (scmp(cur.n, to) == 0) return true;
                if (no >= RT_MAX) break;
                out[no++] = cur; RtPt nx; nx.n[0] = 0; nx.la = nx.lo = 0;
                for (int k = 0; k < nr && !nx.n[0]; k++) {
                    if (R[k].tok != tok || scmp(R[k].p.n, cur.n) != 0 || RtNm(R[k].p.la, R[k].p.lo, cur.la, cur.lo) > 5) continue;
                    if (scmp(R[k].a.n, prev.n) == 0) nx = R[k].b; else if (scmp(R[k].b.n, prev.n) == 0) nx = R[k].a;
                }
                prev = cur; cur = nx;
            }
        }
    }
    no = 0; return false;
}
static void RtAdd(RtPt *o, int &n, const char *nm, double la, double lo) {
    if (n >= RT_MAX || (n && scmp(o[n - 1].n, nm) == 0)) return;
    scpy(o[n].n, nm, 12); o[n].la = la; o[n].lo = lo; n++;
}
static int RtLine(const char *b, DWORD n, const char *key, int def) {   // opcao sim/nao do TopSky ("nome=0")
    for (DWORD i = 0; i < n; i++) if ((i == 0 || b[i - 1] == '\n') && istarts(b + i, key)) def = b[i + slen(key)] != '0';
    return def;
}
static void RtStar(RtTok *T, int &nt, const char *dst); static void RtStarPrep(const char *cs, const char *dst); static DWORD RtStarKey(const char *cs, const char *dst);   // routes/star_points.h
// rota -> pontos com coordenadas (inclui a partida e o destino); corre no fio a parte
static int RtBuild(const char *route, const char *dep, const char *dst, double acLa, double acLo, RtPt *out) {
    static RtTok T[RT_MAX]; int nt = 0;
    for (const char *p = route; *p && nt < RT_MAX;) {
        while (*p == ' ' || *p == '.' || *p == '+') p++;
        char s[12]; int k = 0; bool cut = false, big = false;
        while (*p && *p != ' ' && *p != '.') { if (*p == '/') cut = true; if (!cut) { if (k < 11) s[k++] = upc(*p); else big = true; } p++; }
        s[k] = 0; if (k < 2 || big || scmp(s, "DCT") == 0 || scmp(s, "VFR") == 0 || scmp(s, "IFR") == 0 || scmp(s, "SID") == 0 || scmp(s, "STAR") == 0 || ieq(s, dep) || ieq(s, dst)) continue;
        RtTok &t = T[nt]; scpy(t.s, s, 12); t.len = k; t.h = RtHash(s, k); t.canon = nt;
        for (int i = 0; i < nt; i++) if (scmp(T[i].s, s) == 0) { t.canon = T[i].canon; break; }
        nt++;
    }
    RtStar(T, nt, dst);
    const int MF = 4000, MR = 6000; int nf = 0, nr = 0, n = 0;
    RtFix *F = (RtFix *)HeapAlloc(GetProcessHeap(), 0, sizeof(RtFix) * MF); RtRow *R = (RtRow *)HeapAlloc(GetProcessHeap(), 0, sizeof(RtRow) * MR);
    RtPt *W = (RtPt *)HeapAlloc(GetProcessHeap(), 0, sizeof(RtPt) * (RT_MAX + 1));
    if (!F || !R || !W) { RtFree(F); RtFree(R); RtFree(W); return 0; }
    DWORD sz = 0; char *b; bool hD = false, hA = false; double dLa = acLa, dLo = acLo, aLa = 0, aLo = 0;
    if ((b = RtRead("LPPC\\NavData\\icao.txt", sz)) != 0) {
        for (const char *p = b, *e = b + sz; p < e;) {
            const char *q = p; while (q < e && *q != '\n') q++;
            if (*p != ';' && q - p > 8 && p[4] == '\t') {
                char id[6]; for (int i = 0; i < 4; i++) id[i] = p[i]; id[4] = 0;
                const char *x = p + 5, *y = RtFld(x, q);
                if (!hD && ieq(id, dep)) { dLa = TrfNum(x); dLo = TrfNum(y); hD = true; }
                if (!hA && ieq(id, dst)) { aLa = TrfNum(x); aLo = TrfNum(y); hA = true; }
            }
            p = q + 1;
        }
        RtFree(b);
    }
    if (nt && (b = RtRead("LPPC\\NavData\\isec.txt", sz)) != 0) {
        for (const char *p = b, *e = b + sz; p < e && nf < MF;) {
            const char *q = p; while (q < e && *q != '\n') q++;
            const char *x = RtFld(p, q); int m = *p == ';' ? -1 : RtMatch(T, nt, p, (int)(x - p) - 1);
            if (m >= 0) { F[nf].tok = m; F[nf].la = TrfNum(x); F[nf].lo = TrfNum(RtFld(x, q)); nf++; }
            p = q + 1;
        }
        RtFree(b);
    }
    if (nt && g_nSp) {                                      // v193: os do sector (pontos VFR). Num IFR so os nomes que o NavData nao tem
        static bool has[RT_MAX]; for (int i = 0; i < nt; i++) has[i] = false; for (int i = 0; i < nf; i++) has[F[i].tok] = true;
        for (int i = 0; i < g_nSp && nf < MF; i++) { int m = RtMatch(T, nt, g_sp[i].n, slen(g_sp[i].n)); if (m < 0 && g_rtVfr) for (int k = 0; k < nt && m < 0; k++) if (T[k].canon == k && !has[k] && VfPlace(T[k].s, g_sp[i].n)) m = k; if (m >= 0 && (g_rtVfr || !has[m])) { F[nf].tok = m; F[nf].la = g_sp[i].la; F[nf].lo = g_sp[i].lo; nf++; } }
    }
    if (nt > 2 && (b = RtRead("LPPC\\NavData\\airway.txt", sz)) != 0) {
        for (const char *p = b, *e = b + sz; p < e && nr < MR;) {
            const char *q = p; while (q < e && *q != '\n') q++;
            if (*p != ';') {
                const char *f[14]; f[0] = p; for (int i = 1; i < 14; i++) f[i] = RtFld(f[i - 1], q);
                int m = RtMatch(T, nt, f[4], (int)(f[5] - f[4]) - 1);
                if (m >= 0) {
                    RtRow &r = R[nr++]; r.tok = m;
                    RtName(r.p.n, f[0], q); r.p.la = TrfNum(f[1]); r.p.lo = TrfNum(f[2]);
                    RtName(r.a.n, f[6], q); r.a.la = TrfNum(f[7]); r.a.lo = TrfNum(f[8]);
                    RtName(r.b.n, f[11], q); r.b.la = TrfNum(f[12]); r.b.lo = TrfNum(f[13]);
                }
            }
            p = q + 1;
        }
        RtFree(b);
    }
    double cLa = dLa, cLo = dLo; if (hD) RtAdd(out, n, dep, dLa, dLo);
    bool lastFix = false;                                  // o ponto anterior da rota e um ponto conhecido?
    for (int i = 0; i < nt && n < RT_MAX - 1; i++) {
        double la = 0, lo = 0; const int c = T[i].canon;
        if (RtCoord(T[i].s, la, lo)) { RtAdd(out, n, T[i].s, la, lo); cLa = la; cLo = lo; lastFix = true; continue; }
        if (lastFix && i + 1 < nt) {                       // rota aerea entre o ponto anterior e o seguinte
            bool awy = false; for (int k = 0; k < nr && !awy; k++) awy = R[k].tok == c && scmp(R[k].p.n, out[n - 1].n) == 0;
            if (awy) {
                int nw = 0; if (RtWalk(R, nr, c, out[n - 1], T[i + 1].s, W, nw)) for (int k = 0; k < nw; k++) { RtAdd(out, n, W[k].n, W[k].la, W[k].lo); cLa = W[k].la; cLo = W[k].lo; }
                continue;
            }
        }
        double best = 1e9; for (int k = 0; k < nf; k++) if (F[k].tok == c) { double d = RtNm(cLa, cLo, F[k].la, F[k].lo); if (d < best) { best = d; la = F[k].la; lo = F[k].lo; } }
        lastFix = false; if (best > 1e8) continue;
        if (hA ? best + RtNm(la, lo, aLa, aLo) > RtNm(cLa, cLo, aLa, aLo) * 1.6 + 600 : best > 2500) continue;   // mesmo nome noutra parte do mundo
        RtAdd(out, n, T[i].s, la, lo); cLa = la; cLo = lo; lastFix = true;
    }
    if (hA) RtAdd(out, n, dst, aLa, aLo);
    if ((b = RtRead("LPPC\\Plugins\\topsky\\TopSkySettings.txt", sz)) != 0) { g_rtNames = RtLine(b, sz, "FlightLeg_Label_Point=", 1) != 0; g_rtTimes = RtLine(b, sz, "FlightLeg_Label_Time=", 1) != 0; RtFree(b); }
    if ((b = RtRead("LPPC\\Plugins\\topsky\\TopSkySettingsLocal.txt", sz)) != 0) { g_rtNames = RtLine(b, sz, "FlightLeg_Label_Point=", g_rtNames) != 0; g_rtTimes = RtLine(b, sz, "FlightLeg_Label_Time=", g_rtTimes) != 0; RtFree(b); }
    RtFree(F); RtFree(R); RtFree(W); return n;
}
static DWORD WINAPI RtThread(void *mod) {
    int n = RtBuild(g_rtStr, g_rtDep, g_rtDst, g_rtLa, g_rtLo, g_rtCur->p);
    g_rtCur->n = n; g_rtCur->st = 3; g_rtBusy = 0; g_rtDone = 1;
    if (mod) FreeLibraryAndExitThread((HINSTANCE)mod, 0);
    return 0;
}
static Trf *TrfFind(const char *cs) { for (int i = 0; i < g_nTrf; i++) if (scmp(g_trf[i].cs, cs) == 0) return &g_trf[i]; return 0; }
static DWORD RtKey(const Trf &r) { return RtHash(r.rte, slen(r.rte)) ^ RtHash(r.dep, slen(r.dep)) * 31 ^ RtHash(r.dst, slen(r.dst)) * 131 ^ RtStarKey(r.cs, r.dst); }
static RtCache *RtGet(const Trf &r, int create) {           // 0 = so se ja existir, 1 = criar, 2 = criar so se houver lugar livre ou parado
    RtCache *o = 0; DWORD key = RtKey(r), now = GetTickCount();
    for (int i = 0; i < RT_N; i++) if (g_rt[i].st && scmp(g_rt[i].cs, r.cs) == 0) {
        RtCache &c = g_rt[i]; if (c.key != key && c.st == 3) { c.key = key; c.st = 1; }   // plano de voo alterado
        c.t = now; return &c;
    }
    if (!create) return 0;
    for (int i = 0; i < RT_N; i++) { RtCache &c = g_rt[i]; if (c.st == 2) continue; if (!c.st) { o = &c; break; } if (!o || (o->show && !c.show) || (o->show == c.show && now - c.t > now - o->t)) o = &c; }
    if (!o || (create == 2 && o->st && now - o->t < 20000)) return 0;
    scpy(o->cs, r.cs, 12); o->key = key; o->show = false; o->n = 0; o->t = now; o->st = 1; return o;
}
static void RtTick() {                                     // fio principal: calcular a proxima rota pedida
    if (g_rtBusy) return;
    for (int i = 0; i < RT_N; i++) {
        RtCache &c = g_rt[i]; if (c.st != 1) continue;
        Trf *r = TrfFind(c.cs); if (!r) { c.st = 0; c.show = false; continue; }
        scpy(g_rtStr, r->rte, TRF_RTE); scpy(g_rtDep, r->dep, 5); scpy(g_rtDst, r->dst, 5); RtStarPrep(r->cs, r->dst); SpLoad(); g_rtVfr = upc(r->rul) == 'V'; g_rtLa = r->f[0].la; g_rtLo = r->f[0].lo;
        g_rtCur = &c; c.st = 2; g_rtBusy = 1;
        HINSTANCE mod = 0; GetModuleHandleExA(4, (const char *)&RtThread, &mod);
        HANDLE t = CreateThread(0, 0, RtThread, mod, 0, 0);
        if (t) CloseHandle(t); else { g_rtBusy = 0; c.st = 0; }
        return;
    }
}
// proximo ponto da rota (indice; c.n = nenhum)
static int RtNext(const RtCache &c, const Trf &r, double la, double lo) {
    if (c.st != 3 || c.n < 1) return c.n;
    double cl = sind(90.0 - absd(la)), best = 1e18; int nx = 0; if (cl < 0.05) cl = 0.05;
    for (int k = 0; k + 1 < c.n; k++) {                    // troco mais perto do aviao
        double ax = (c.p[k].lo - lo) * cl, ay = c.p[k].la - la, bx = (c.p[k + 1].lo - lo) * cl, by = c.p[k + 1].la - la;
        double dx = bx - ax, dy = by - ay, l2 = dx * dx + dy * dy, t = l2 > 0 ? -(ax * dx + ay * dy) / l2 : 0;
        t = t < 0 ? 0 : (t > 1 ? 1 : t); double x = ax + t * dx, y = ay + t * dy, d = x * x + y * y;
        if (d < best) { best = d; nx = k + 1; }
    }
    while (nx > 0 && nx + 1 < c.n && (c.p[nx].lo - lo) * cl * r.vlo * cl + (c.p[nx].la - la) * r.vla < 0) {   // ja ficou para tras: so se passou mesmo por ele
        const RtPt &a = c.p[nx - 1], &b = c.p[nx];                                                              // (a descolar para norte com a rota para sul ficava so a linha para o destino)
        if (((lo - a.lo) * (b.lo - a.lo) * cl * cl + (la - a.la) * (b.la - a.la)) < ((b.lo - a.lo) * (b.lo - a.lo) * cl * cl + (b.la - a.la) * (b.la - a.la)) && RtNm(la, lo, b.la, b.lo) > 3) break;
        nx++;
    }
    return nx;
}
// o que esta desenhado (para o clique e para o Radar Menu do botao direito)
struct TfHit { RECT r; POINT p; char cs[12]; };
static TfHit g_tfH[340]; static int g_nTfH = 0; static void *g_tfHScr = 0;
static void TfHitAdd(RECT r, POINT p, const char *cs) { if (g_nTfH >= 340) return; TfHit &h = g_tfH[g_nTfH++]; h.r = r; h.p = p; scpy(h.cs, cs, 12); }
static const TfHit *TfHitAt(void *scr, POINT c) {
    if (scr != g_tfHScr) return 0;
    for (int i = 0; i < g_nTfH; i++) if (c.x >= g_tfH[i].r.left && c.x < g_tfH[i].r.right && c.y >= g_tfH[i].r.top && c.y < g_tfH[i].r.bottom) return &g_tfH[i];
    return 0;
}
static char g_hvCs[12] = ""; static RECT g_hvBox, g_hvTy;                    // v142: aviao com o rato em cima (caixa preta com o plano de voo)
// v149: avioes que o EuroScope tem, com a rota ligada (clicar no tipo de aeronave). Fica ate se clicar outra vez
enum { NR_N = 24 }; static char g_nr[NR_N][12]; static int g_nNr = 0;
static void NrDel(int i) { if (i < 0 || i >= g_nNr) return; for (; i + 1 < g_nNr; i++) scpy(g_nr[i], g_nr[i + 1], 12); g_nNr--; }
static void NrAdd(const char *cs) { for (int i = 0; i < g_nNr; i++) if (scmp(g_nr[i], cs) == 0) return; if (g_nNr == NR_N) NrDel(0); scpy(g_nr[g_nNr++], cs, 12); }
static void NrToggle(const char *cs) { if (!cs || !*cs) return; for (int i = 0; i < g_nNr; i++) if (scmp(g_nr[i], cs) == 0) { NrDel(i); return; } NrAdd(cs); }
static bool g_extFar = false;                              // a Extended Label esta a mostrar um aviao fora do alcance
static char g_aselCs[12] = "";                             // ultimo aviao selecionado no EuroScope
