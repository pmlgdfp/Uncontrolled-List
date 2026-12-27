// ======================================================================
//  v143: o mesmo mapa do radar principal para o "Secondary Situation Display"
//  Le os ficheiros que o TopSky usa (TopSkySettings, TopSkyMaps, TopSkyAreas) e o sector (.sct) da pasta do EuroScope:
//  os mapas ligados ao entrar, com as mesmas cores, tracos, simbolos, letras e limites de zoom, e as restricoes ativas
//  (sempre ativas, por horario e pelo AUP do LARA, que e o que o TopSky vai buscar). Nada disto vai dentro do plugin.
// ======================================================================
struct TmIt { unsigned char k, st, w; short map; float z, a, o, a2, o2; COLORREF c; int tx, n; };   // k: 1 linha, 2 simbolo, 3 texto, 4 poligono cheio, 5 setor ativo
struct TmMap { char f[16], n[28]; bool base, on, ex, top; int r0, rn; };                                 // r0..: regras ACTIVE / AND_ACTIVE; ex: mapa do APP, vai sempre para o APP SCREEN (mapa.js)
struct TmPt { char n[6]; float a, o; };
struct TmReq { char sec, st, w; short map; float z; COLORREF c; char n[44]; };
struct TmSym { char n[12]; short op0, nop; };
struct TaArea { char n[12], ty; bool fill, act, pre; float la, lo; int p0, np, lo0, hi0, lo1, hi1, preS, r0, rn; };
struct TaAup { char n[14]; int lo, hi, t0, t1; };                  // t0, t1 = minutos desde 1 jan 2020 (UTC)
enum { TM_IT = 14000, TM_PT = 6000, TM_PP = 9000, TM_RQ = 260, TM_MP = 90, TM_RL = 200, TA_N = 130, TA_AUP = 90 };
static TmIt *g_tm = 0; static int g_nTm = 0; static float (*g_tmP)[2] = 0; static int g_nTmP = 0; static TmPt *g_tmPt = 0; static int g_nTmPt = 0;
static TmMap g_tmM[TM_MP]; static int g_nTmM = 0; static TmReq *g_tmR = 0; static int g_nTmR = 0;
static struct { char n[14]; COLORREF c; } g_tmC[60]; static int g_nTmC = 0; static TmSym g_tmS[24]; static int g_nTmS = 0; static signed char g_tmO[900][9]; static int g_nTmO = 0;
static const char *g_tmL[TM_RL]; static int g_nTmL = 0;          // linhas ACTIVE (apontam para os ficheiros em memoria)
static TaArea g_ta[TA_N]; static int g_nTa = 0; static TaAup g_aup[TA_AUP], g_aupNext[TA_AUP]; static int g_nAup = 0, g_nAupNext = 0; static volatile int g_aupReady = 0;
static bool g_tmIn = false; static int g_tmRev = 0; static char *g_tmTxt = 0; static DWORD g_tmAt = 0;
static bool TmDms(const char *&p, double &v) {                    // N037.35.51.000
    while (*p == ' ' || *p == '\t') p++;
    const char h = *p; if (h != 'N' && h != 'S' && h != 'E' && h != 'W') return false; p++; int f[4] = { 0, 0, 0, 0 };
    for (int i = 0; i < 4; i++) { if (*p < '0' || *p > '9') return false; while (*p >= '0' && *p <= '9') f[i] = f[i] * 10 + *p++ - '0'; if (i < 3) { if (*p != '.') return false; p++; } }
    v = f[0] + f[1] / 60.0 + (f[2] + f[3] / 1000.0) / 3600.0; if (h == 'S' || h == 'W') v = -v; return true;
}
static const char *TmEol(const char *p) { while (*p && *p != '\n' && *p != '\r') p++; return p; }
static const char *TmNext(const char *p) { p = TmEol(p); while (*p == '\r' || *p == '\n') p++; return p; }
static int TmFld(const char *p, int i, char *o, int max) {        // campo i separado por ":" (ate ao fim da linha); devolve o comprimento
    const char *e = TmEol(p); while (i > 0 && p < e) if (*p++ == ':') i--;
    int k = 0; if (i == 0) while (p < e && *p != ':' && !(*p == '/' && p[1] == '/') && k < max - 1) o[k++] = *p++; while (k && (o[k - 1] == ' ' || o[k - 1] == '\t')) k--; o[k] = 0; return k;
}
static bool TmKey(const char *p, const char *k) { while (*k) if (*p++ != *k++) return false; return true; }
static bool TmPoint(const char *n, double &a, double &o) { for (int i = 0; i < g_nTmPt; i++) if (scmp(g_tmPt[i].n, n) == 0) { a = g_tmPt[i].a; o = g_tmPt[i].o; return true; } return false; }
static void TmAdd(const TmIt &t) { if (g_nTm < TM_IT) g_tm[g_nTm++] = t; }
static int TmPoly(double a, double o) { if (g_nTmP < TM_PP) { g_tmP[g_nTmP][0] = (float)a; g_tmP[g_nTmP][1] = (float)o; g_nTmP++; } return g_nTmP; }
// "pasta\mapa" ligado ao entrar? (Setup_LoadMap / Setup_HideMap, nas seccoes que servem a esta posicao)
static bool TmSec(const char *p, const char *cs, const char *id) {   // [LPFR_] = o indicativo contem; {FRTMA} = o ID e esse
    char t[24]; int k = 0; const char q = *p == '[' ? ']' : '}'; const bool br = *p == '['; p++; while (*p && *p != q && *p != '\n' && k < 23) t[k++] = *p++; t[k] = 0;
    return br ? hasSub(cs, t) : ieq(id, t);
}
static bool TmLoaded(const char *s1, const char *s2, const char *cs, const char *id, const char *f, const char *n, bool def) {
    bool on = def; const char *S[2] = { s1, s2 };
    for (int i = 0; i < 2; i++) {
        bool sec = true; if (!S[i]) continue;
        for (const char *p = S[i]; *p; p = TmNext(p)) {
            if (*p == '[' || *p == '{') { sec = TmSec(p, cs, id); continue; }
            const bool l = TmKey(p, "Setup_LoadMap="), h = !l && TmKey(p, "Setup_HideMap="); if (!sec || (!l && !h)) continue;
            p += 14; const char *q = p; int k = 0; while (f[k] && q[k] == f[k]) k++; if (f[k]) continue; q += k;
            if (*q == '\\') { q++; k = 0; while (n[k] && q[k] == n[k]) k++; if (n[k] || (q[k] && q[k] != '\r' && q[k] != '\n' && q[k] != ' ' && q[k] != '/')) continue; }
            else if (*q && *q != '\r' && *q != '\n' && *q != ' ') continue;
            on = l;
        }
    }
    return on;
}
static COLORREF TmCol(const char *n) {
    for (int i = 0; i < g_nTmC; i++) if (scmp(g_tmC[i].n, n) == 0) return g_tmC[i].c;
    static const struct { const char *n; COLORREF c; } D[] = { { "Active_Map_Type_1", RGB(87, 87, 164) }, { "Active_Map_Type_2", RGB(80, 162, 74) }, { "Active_Map_Type_3", RGB(179, 180, 180) }, { "Active_Map_Type_4", RGB(200, 53, 18) }, { "Active_Map_Type_5", RGB(198, 174, 58) }, { "Active_Map_Type_15", RGB(227, 213, 29) }, { "Active_Map", RGB(198, 174, 58) }, { "Active_Text_Map", RGB(190, 190, 190) }, { "Preactive_Map", RGB(185, 185, 185) } };
    for (unsigned i = 0; i < sizeof(D) / sizeof(D[0]); i++) if (scmp(D[i].n, n) == 0) return D[i].c;
    return RGB(125, 125, 125);
}
static COLORREF TaCol(const TaArea &a) {                            // cor do contorno: a do tipo da zona (1 a 5), como o TopSky
    if (!a.act) return TmCol("Preactive_Map"); char n[20]; scpy(n, "Active_Map_Type_4", 20); if (a.ty >= '1' && a.ty <= '5') n[16] = a.ty; else return TmCol("Active_Map"); return TmCol(n);
}
static bool TmEx(const char *f, const char *n) { return ieq(n, "rep_main_nl") || (ieq(f, "APPFAR") && (ieq(n, "rep_faro") || ieq(n, "obst_faro"))); }   // pontos e obstaculos que a posicao APP tem ligados
static void TmParse(const char *b, const char *s1, const char *s2, const char *cs, const char *id) {   // TopSkyMaps.txt
    char t[64], u[24]; int map = -1, sym = -1, st = 0, w = 1; bool use = false; float z = 0; COLORREF c = RGB(125, 125, 125); static float cp[600][2]; int nc = 0;
    for (const char *p = b; *p; p = TmNext(p)) {
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '/' || *p == ';' || *p == '{' || *p == '}' || !*p) continue;
        if (TmKey(p, "COLORDEF:")) { if (g_nTmC < 60) { int v[3]; TmFld(p, 1, g_tmC[g_nTmC].n, 14); for (int i = 0; i < 3; i++) { TmFld(p, 2 + i, t, 8); v[i] = stoi(t); } g_tmC[g_nTmC++].c = RGB(v[0], v[1], v[2]); } continue; }
        if (TmKey(p, "SYMBOLDEF:")) { map = -1; use = false; sym = -1; if (g_nTmS < 24) { sym = g_nTmS++; TmFld(p, 1, g_tmS[sym].n, 12); g_tmS[sym].op0 = (short)g_nTmO; g_tmS[sym].nop = 0; } continue; }
        if (TmKey(p, "MAP:")) {
            sym = -1; nc = 0; st = 0; w = 1; z = 0; c = RGB(125, 125, 125); use = false; map = -1; if (g_nTmM >= TM_MP) continue;
            char f[16] = ""; bool act = false; const char *q = TmNext(p); TmFld(p, 1, t, 28);
            for (; *q && !TmKey(q, "MAP:") && !TmKey(q, "SYMBOLDEF:"); q = TmNext(q)) { if (TmKey(q, "FOLDER:")) TmFld(q, 1, f, 16); else if (TmKey(q, "ACTIVE:")) act = true; }
            const bool on = TmLoaded(s1, s2, cs, id, f, t, false); const bool ex = TmEx(f, t); if (!on && !act && !ex) { p = q; if (!*p) break; while (p > b && p[-1] != '\n') p--; p--; continue; }
            map = g_nTmM++; TmMap &m = g_tmM[map]; scpy(m.f, f, 16); scpy(m.n, t, 28); m.base = on; m.on = on; m.ex = ex; m.top = true; m.r0 = g_nTmL; m.rn = 0; use = true; continue;
        }
        if (sym >= 0) {                                             // desenho de um simbolo
            const int k = TmKey(p, "MOVETO:") ? 1 : TmKey(p, "LINETO:") ? 2 : TmKey(p, "SETPIXEL:") ? 3 : TmKey(p, "POLYGON:") ? 4 : TmKey(p, "ARC:") ? 5 : TmKey(p, "ELLIPSE:") ? 5 : 0;
            if (!k || g_nTmO >= 900) continue; signed char *o = g_tmO[g_nTmO]; for (int i = 0; i < 9; i++) o[i] = 0; o[0] = (signed char)k; int n = 0;
            for (int i = 1; i <= 8; i++) { if (!TmFld(p, i, t, 8)) break; o[i] = (signed char)TrfInt(t); n = i; } if (k == 4) o[0] = (signed char)(40 + n / 2);
            g_nTmO++; g_tmS[sym].nop++; continue;
        }
        if (!use) continue;
        if (TmKey(p, "ACTIVE:") || TmKey(p, "AND_ACTIVE:")) { if (g_nTmL < TM_RL) { g_tmL[g_nTmL++] = p; g_tmM[map].rn++; } }
        else if (TmKey(p, "COLOR:")) { TmFld(p, 1, t, 24); c = TmCol(t); }
        else if (TmKey(p, "STYLE:")) { TmFld(p, 1, t, 16); st = ieq(t, "Dot") ? 2 : ieq(t, "Dash") || ieq(t, "Alternate") ? 1 : istarts(t, "DashDot") ? 3 : ieq(t, "Null") ? 9 : 0; w = TmFld(p, 2, t, 6) ? stoi(t) : 1; if (w < 1) w = 1; if (w > 9) w = 9; }
        else if (TmKey(p, "LAYER:")) { TmFld(p, 1, t, 8); g_tmM[map].top = t[0] != '-'; }                      // por cima das zonas (LAYER maior que 0 ou sem LAYER) ou por baixo
        else if (TmKey(p, "ZOOM:")) { TmFld(p, 1, t, 10); z = (float)TrfNum(t); }
        else if (TmKey(p, "SCTDATA:") && g_nTmR < TM_RQ) {
            const char *q = p + 8; const int s = TmKey(q, "GEO\\") ? 1 : TmKey(q, "ARTCC LOW\\") ? 2 : TmKey(q, "ARTCC HIGH\\") ? 3 : TmKey(q, "ARTCC\\") ? 4 : TmKey(q, "SID\\") ? 5 : TmKey(q, "STAR\\") ? 6 : 0; if (!s) continue;
            while (*q != '\\') q++; TmReq &r = g_tmR[g_nTmR++]; r.sec = (char)s; r.st = (char)st; r.w = (char)w; r.map = (short)map; r.z = z; r.c = c; q++; int k = 0; while (*q && *q != '\r' && *q != '\n' && !(*q == '/' && q[1] == '/') && k < 43) r.n[k++] = *q++; while (k && r.n[k - 1] == ' ') k--; r.n[k] = 0;
        }
        else {
            TmIt i; i.k = 0; i.st = (unsigned char)st; i.w = (unsigned char)w; i.map = (short)map; i.z = z; i.c = c; i.tx = i.n = 0; double a, o, a2, o2;
            if (TmKey(p, "LINE:")) {
                bool ok = false; const char *q = p + 5; if (TmDms(q, a) && *q++ == ':' && TmDms(q, o) && *q++ == ':' && TmDms(q, a2) && *q++ == ':' && TmDms(q, o2)) ok = true;
                else { char v[24]; TmFld(p, 1, u, 24); TmFld(p, 2, v, 24); ok = TmPoint(u, a, o) && TmPoint(v, a2, o2); }
                if (ok) { i.k = 1; i.a = (float)a; i.o = (float)o; i.a2 = (float)a2; i.o2 = (float)o2; TmAdd(i); }
            }
            else if (TmKey(p, "COORD:")) { const char *q = p + 6; bool ok = TmDms(q, a) && *q++ == ':' && TmDms(q, o); if (!ok) { TmFld(p, 1, u, 24); ok = TmPoint(u, a, o); } if (ok && nc < 600) { cp[nc][0] = (float)a; cp[nc++][1] = (float)o; } }
            else if (TmKey(p, "COORD_CIRCLE:")) {
                const char *q = p + 13; if (TmDms(q, a) && *q++ == ':' && TmDms(q, o) && *q++ == ':') { double r = TrfNum(q) / 60.0, cl = sind(90.0 - a); for (int d = 0; d <= 360 && nc < 600; d += 6) { cp[nc][0] = (float)(a + r * sind(90.0 - d)); cp[nc++][1] = (float)(o + r * sind((double)d) / cl); } }
            }
            else if (TmKey(p, "COORDLINE")) { i.k = 1; for (int j = 0; j + 1 < nc; j++) { i.a = cp[j][0]; i.o = cp[j][1]; i.a2 = cp[j + 1][0]; i.o2 = cp[j + 1][1]; TmAdd(i); } nc = 0; }
            else if (TmKey(p, "COORDPOLY:")) {
                TmFld(p, 1, t, 8); i.k = 1; for (int j = 0; j < nc; j++) { int q = (j + 1) % nc; i.a = cp[j][0]; i.o = cp[j][1]; i.a2 = cp[q][0]; i.o2 = cp[q][1]; TmAdd(i); }
                if (stoi(t) >= 50 && nc > 2) { i.k = 4; i.tx = g_nTmP; i.n = nc; for (int j = 0; j < nc; j++) TmPoly(cp[j][0], cp[j][1]); TmAdd(i); } nc = 0;
            }
            else if (TmKey(p, "SYMBOL:")) {
                TmFld(p, 1, t, 12); int s = -1, s0 = -1; for (int j = 0; j < g_nTmS; j++) { if (scmp(g_tmS[j].n, t) == 0) s = j; if (scmp(g_tmS[j].n, "WPT") == 0) s0 = j; } if (s < 0 && ieq(t, "FIX")) s = s0; if (s < 0) continue;   // FIX = simbolo do proprio TopSky (triangulo)
                const char *q = p; while (*q != ':') q++; q++; while (*q && *q != ':' && *q != '\n') q++; if (*q == ':') q++; const char *q0 = q; bool ok = TmDms(q, a) && *q++ == ':' && TmDms(q, o);
                if (!ok) { TmFld(q0, 0, u, 24); ok = TmPoint(u, a, o); } if (ok) { i.k = 2; i.tx = s; i.a = (float)a; i.o = (float)o; TmAdd(i); }
            }
            else if (TmKey(p, "TEXT:")) {
                const char *q = p + 5; bool ok = TmDms(q, a) && *q++ == ':' && TmDms(q, o) && *q++ == ':'; if (!ok) { TmFld(p, 1, u, 24); ok = TmPoint(u, a, o); q = p + 5; while (*q && *q != ':') q++; if (*q) q++; }
                if (ok) { i.k = 3; i.a = (float)a; i.o = (float)o; i.tx = (int)(q - b); int k = 0; while (q[k] && q[k] != ':' && q[k] != '\r' && q[k] != '\n' && k < 40) k++; i.n = k; TmAdd(i); }
            }
        }
    }
}
static void TmPoints(const char *b) {                              // pontos do sector: VOR, NDB, FIXES, AIRPORT
    int s = 0;
    for (const char *p = b; *p; p = TmNext(p)) {
        if (*p == '[') { s = TmKey(p, "[FIXES]") || TmKey(p, "[VOR]") || TmKey(p, "[NDB]") || TmKey(p, "[AIRPORT]"); continue; }
        if (!s || *p == ';' || *p == ' ' || g_nTmPt >= TM_PT) continue;
        TmPt &t = g_tmPt[g_nTmPt]; int k = 0; const char *q = p; while (*q && *q != ' ' && *q != '\t' && *q != '\n') { if (k < 5) t.n[k] = *q; k++; q++; } if (k > 5) continue; t.n[k] = 0;
        const char *e = TmEol(q); double a, o; while (q < e && !((*q == 'N' || *q == 'S') && q[1] >= '0' && q[1] <= '9')) q++;
        if (q < e && TmDms(q, a) && TmDms(q, o)) { t.a = (float)a; t.o = (float)o; g_nTmPt++; }
    }
}
static void TmSct(const char *b, const char *own) {                // linhas do sector pedidas pelos mapas (SCTDATA) e o setor da posicao
    int s = 0; short hit[8]; int nh = 0; bool mine = false; int m0 = -1; char n[64];
    for (const char *p = b; *p; p = TmNext(p)) {
        if (*p == '[') { s = TmKey(p, "[GEO]") ? 1 : TmKey(p, "[ARTCC LOW]") ? 2 : TmKey(p, "[ARTCC HIGH]") ? 3 : TmKey(p, "[ARTCC]") ? 4 : TmKey(p, "[SID]") ? 5 : TmKey(p, "[STAR]") ? 6 : 0; nh = 0; mine = false; continue; }
        if (!s || *p == ';') continue; const char *q = p, *e = TmEol(p);
        if (*p != ' ' && *p != '\t') {
            while (q < e && !((q[0] == 'N' || q[0] == 'S') && q[1] >= '0' && q[1] <= '9' && q > p && q[-1] == ' ')) q++;
            int k = 0; for (const char *r = p; r < q && k < 63; r++) n[k++] = *r; while (k && n[k - 1] == ' ') k--; n[k] = 0; nh = 0;
            for (int i = 0; i < g_nTmR && nh < 8; i++) if (g_tmR[i].sec == s && scmp(g_tmR[i].n, n) == 0) hit[nh++] = (short)i;
            mine = s == 2 && scmp(n, own) == 0;
        }
        if (!nh && !mine) continue; double a, o, a2, o2; if (!TmDms(q, a) || !TmDms(q, o) || !TmDms(q, a2) || !TmDms(q, o2)) continue;
        TmIt i; i.k = 1; i.tx = i.n = 0; i.a = (float)a; i.o = (float)o; i.a2 = (float)a2; i.o2 = (float)o2;
        for (int j = 0; j < nh; j++) { const TmReq &r = g_tmR[hit[j]]; i.st = (unsigned char)r.st; i.w = (unsigned char)r.w; i.map = r.map; i.z = r.z; i.c = r.c; TmAdd(i); }
        if (mine) { if (m0 < 0) { m0 = g_nTm; i.k = 5; i.map = -1; i.z = 0; i.st = 0; i.w = 1; i.c = RGB(45, 47, 48); i.tx = g_nTmP; i.n = 0; TmAdd(i); } if (m0 < g_nTm) { TmPoly(a, o); g_tm[m0].n = g_nTmP - g_tm[m0].tx; } }
    }
}
static void TaParse(const char *b) {                               // TopSkyAreas.txt: so as zonas TSA (as que se veem no mapa)
    TaArea *A = 0; char t[24];
    for (const char *p = b; *p; p = TmNext(p)) {
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '/' || *p == ';' || !*p) continue;
        if (TmKey(p, "AREA:")) {
            A = 0; TmFld(p, 1, t, 12); if (!((t[0] >= '1' && t[0] <= '5') || (t[0] == 'T' && !t[1])) || g_nTa >= TA_N) continue;
            A = &g_ta[g_nTa++]; char *z = (char *)A; for (unsigned i = 0; i < sizeof(TaArea); i++) z[i] = 0; A->fill = t[1] == 'F'; A->ty = t[0]; TmFld(p, 2, A->n, 12); A->p0 = g_nTmP; A->hi0 = 999; A->preS = 1800; A->r0 = g_nTmL; A->la = 999; continue;
        }
        if (!A) continue; double a, o;
        if (TmKey(p, "ACTIVE:") || TmKey(p, "AND_ACTIVE:")) { if (g_nTmL < TM_RL) { g_tmL[g_nTmL++] = p; A->rn++; } }
        else if (TmKey(p, "LIMITS:")) { TmFld(p, 1, t, 8); A->lo0 = stoi(t); TmFld(p, 2, t, 8); A->hi0 = stoi(t); }
        else if (TmKey(p, "TIMES:")) { TmFld(p, 1, t, 8); A->preS = stoi(t); }
        else if (TmKey(p, "LABEL:")) { const char *q = p + 6; if (TmDms(q, a) && *q++ == ':' && TmDms(q, o)) { A->la = (float)a; A->lo = (float)o; } }
        else if (TmKey(p, "CIRCLE:")) { const char *q = p + 7; if (TmDms(q, a) && *q++ == ':' && TmDms(q, o) && *q++ == ':') { double r = TrfNum(q) / 60.0, cl = sind(90.0 - a); for (int d = 0; d < 360; d += 6) TmPoly(a + r * sind(90.0 - d), o + r * sind((double)d) / cl); A->np = g_nTmP - A->p0; } }
        else { const char *q = p; if (TmKey(q, "COORD:")) q += 6; if ((*q == 'N' || *q == 'S') && TmDms(q, a)) { if (*q == ':') q++; if (TmDms(q, o)) { TmPoly(a, o); A->np = g_nTmP - A->p0; } } }
    }
    // zona sem linha LABEL: o TopSky nao lhe escreve os niveis (T74, T75, LE124D, LER86D, LER86E: sao pedacos de outra que ja os tem). Aqui tambem nao
}
static char *TmRead(const char *rel) { DWORD n = 0; return RtRead(rel, n); }
static char g_tmCs[16] = "", *g_taTxt = 0;
static void TmLoad(CPlugIn *pl) {
    char cs[16] = "", id[12] = ""; { CController c = pl->ControllerMyself(); if (c.IsValid() && c.IsController()) { scpy(cs, c.GetCallsign(), 16); scpy(id, c.GetPositionId(), 12); } } if (!cs[0]) scpy(cs, "LPFR_TWR", 16);
    if (g_tmIn && scmp(cs, g_tmCs) == 0) return;                   // ja esta; volta a ler se a posicao mudar
    if (g_tm) HeapFree(GetProcessHeap(), 0, g_tm); if (g_tmP) HeapFree(GetProcessHeap(), 0, g_tmP); if (g_tmTxt) RtFree(g_tmTxt); if (g_taTxt) RtFree(g_taTxt); g_tm = 0; g_tmP = 0; g_tmTxt = g_taTxt = 0;
    g_nTm = g_nTmP = g_nTmPt = g_nTmM = g_nTmR = g_nTmC = g_nTmS = g_nTmO = g_nTmL = g_nTa = 0; g_tmIn = true; scpy(g_tmCs, cs, 16); g_tmAt = 0; g_tmRev++;
    g_tm = (TmIt *)HeapAlloc(GetProcessHeap(), 0, sizeof(TmIt) * TM_IT); g_tmP = (float (*)[2])HeapAlloc(GetProcessHeap(), 0, 8 * (TM_PP + 1)); g_tmPt = (TmPt *)HeapAlloc(GetProcessHeap(), 0, sizeof(TmPt) * TM_PT); g_tmR = (TmReq *)HeapAlloc(GetProcessHeap(), 0, sizeof(TmReq) * TM_RQ);
    if (!g_tm || !g_tmP || !g_tmPt || !g_tmR) return;
    char path[560]; int k = (int)GetModuleFileNameA(0, path, 260); while (k > 0 && path[k - 1] != '\\') k--;
    const char *m = "LPPC-Package_*.sct"; for (int i = 0; (path[k + i] = m[i]) != 0; i++) {}
    static SelFind f; char bn[128]; bn[0] = 0; HANDLE h = FindFirstFileA(path, &f);
    if (h != (HANDLE)(long)-1 && h) { do { if (scmp(f.name, bn) > 0) scpy(bn, f.name, 128); } while (FindNextFileA(h, &f)); FindClose(h); }   // o mais recente (a data vem no nome)
    char *sct = bn[0] ? TmRead(bn) : 0, *s1 = TmRead("LPPC\\Plugins\\topsky\\TopSkySettings.txt"), *s2 = TmRead("LPPC\\Plugins\\topsky\\TopSkySettingsLocal.txt");
    g_tmTxt = TmRead("LPPC\\Plugins\\topsky\\TopSkyMaps.txt"); char *ar = g_taTxt = TmRead("LPPC\\Plugins\\topsky\\TopSkyAreas.txt");      // estes dois ficam em memoria (regras e textos)
    if (sct) TmPoints(sct); if (g_tmTxt) TmParse(g_tmTxt, s1, s2, cs, id);
    if (sct) TmSct(sct, g_faro && hasSub(cs, g_apt) ? (hasSub(cs, "_APP") || TmaCs(cs) ? "LPFR TMA" : "LPFR Tower CTR") : "-"); if (ar) TaParse(ar);
    if (sct) RtFree(sct); if (s1) RtFree(s1); if (s2) RtFree(s2);
    HeapFree(GetProcessHeap(), 0, g_tmPt); g_tmPt = 0; g_nTmPt = 0; HeapFree(GetProcessHeap(), 0, g_tmR); g_tmR = 0; g_nTmR = 0; g_tmRev++;
}
// ---- o que esta ativo agora
static bool TmListHas(const char *f, const char *n) {              // "A,B,C" contem n?
    while (*f) { int k = 0; while (f[k] && f[k] != ',') k++; int j = 0; while (j < k && n[j] && upc(n[j]) == upc(f[j])) j++; if (j == k && !n[j]) return true; f += k; if (*f == ',') f++; } return false;
}
static bool TmRwyOn(CPlugIn *pl, const char *r, bool dep) {        // "LPPT02"
    for (CSectorElement e = pl->SectorFileElementSelectFirst(SECTOR_ELEMENT_RUNWAY); e.IsValid(); e = pl->SectorFileElementSelectNext(e, SECTOR_ELEMENT_RUNWAY)) {
        const char *a = e.GetAirportName(); if (!a) continue; bool ap = true; for (int i = 0; i < 4; i++) if (a[i] != r[i]) { ap = false; break; } if (!ap) continue;
        for (int i = 0; i < 2; i++) { const char *n = e.GetRunwayName(i); if (!n) continue; char t[8]; scpy(t, n, 8); int k = slen(t); while (k && t[k - 1] == ' ') t[--k] = 0; if (scmp(t, r + 4) == 0 && e.IsElementActive(dep, i)) return true; }
    }
    return false;
}
static bool TmAll(CPlugIn *pl, const char *f, int kind, bool any) {   // kind: 0 pista chegada, 1 partida, 2 ID online, 3 indicativo online, 4 zona ativa; any = basta uma
    char t[24]; bool all = true, one = false;
    while (*f) {
        int k = 0; while (*f && *f != ',') { if (k < 23) t[k++] = *f; f++; } t[k] = 0; if (*f == ',') f++; bool on = false;
        if (kind < 2) on = TmRwyOn(pl, t, kind == 1);
        else if (kind < 4) { for (CController c = pl->ControllerSelectFirst(); c.IsValid() && !on; c = pl->ControllerSelectNext(c)) on = c.IsController() && ieq(kind == 2 ? c.GetPositionId() : c.GetCallsign(), t); }
        else for (int i = 0; i < g_nTa && !on; i++) on = g_ta[i].act && ieq(g_ta[i].n, t);
        if (on) one = true; else all = false;
    }
    return any ? one : all;
}
struct TmNow { int d, wd, m, s, at; char cs[16], id[12]; };        // d = MMDD, wd = 1 (segunda) a 7, m = minuto do dia, at = minutos desde 2020
// 0 = nao, 1 = ativa, 2 = quase (pre-active); lo/hi mudam se a regra trouxer niveis
static int TmCond(CPlugIn *pl, const char *p, const TmNow &w, int preS, int lo0, int hi0, int &lo, int &hi) {
    char t[200], u[200]; while (*p && *p != ':') p++; p++;          // salta "ACTIVE" / "AND_ACTIVE"
    TmFld(p, 0, t, 24);
    if (scmp(t, "1") == 0) return 1;
    const bool grp = TmKey(p, "AUP_GROUP:");
    if (grp || TmKey(p, "AUP:")) {
        int best = 0;
        for (int f = 1; f <= 2 && !best; f++) {
            if (!TmFld(p, f, t, 200)) break;
            for (int i = 0; i < g_nAup; i++) {
                const TaAup &a = g_aup[i]; bool ok = TmListHas(t, a.n);
                if (!ok && grp) for (const char *q = t; *q && !ok;) { int k = 0; while (q[k] && q[k] != ',') k++; int j = 0; while (j < k && a.n[j] == q[j]) j++; ok = j == k; q += k; if (*q == ',') q++; }
                if (!ok || (grp && (a.hi <= lo0 || a.lo >= hi0))) continue;
                const bool in = w.at >= a.t0 && w.at < a.t1; const int d = (a.t0 - w.at) * 60 - w.s;
                int l = a.lo, h = a.hi; if (grp) { if (l < lo0) l = lo0; if (h > hi0) h = hi0; }
                if (in) { lo = l; hi = h; return 1; } if (!best && d > 0 && d <= preS) { best = 2; lo = l; hi = h; }
            }
        }
        return best;
    }
    if (TmKey(p, "RWY:")) { TmFld(p, 2, t, 200); TmFld(p, 4, u, 200); if (!(t[0] == '*' || TmAll(pl, t, 0, false))) return 0; return u[0] == '*' || TmAll(pl, u, 1, false); }
    if (TmKey(p, "ID:") || TmKey(p, "CALLSIGN:")) {
        const bool id = p[0] == 'I'; const char *me = id ? w.id : w.cs; const int k = id ? 2 : 3;
        TmFld(p, 1, t, 200); if (t[0] != '*' && !TmListHas(t, me)) return 0; TmFld(p, 2, t, 200); if (t[0] && t[0] != '*' && TmListHas(t, me)) return 0;
        TmFld(p, 3, t, 200); if (t[0] && t[0] != '*' && !TmAll(pl, t, k, false)) return 0; TmFld(p, 4, t, 200); if (t[0] && t[0] != '*' && TmAll(pl, t, k, true)) return 0; return 1;
    }
    if (TmKey(p, "AREA:")) { TmFld(p, 1, t, 200); if (t[0] != '*' && !TmAll(pl, t, 4, false)) return 0; TmFld(p, 2, t, 200); if (t[0] && t[0] != '*' && TmAll(pl, t, 4, true)) return 0; return 1; }
    if (t[0] >= '0' && t[0] <= '9') {                               // horario: MMDD:MMDD:dias:HHMM:HHMM[:lo:hi:texto]
        int f[4]; int a = stoi(t); if (slen(t) == 6) a %= 10000; TmFld(p, 1, t, 10); int b = stoi(t); if (slen(t) == 6) b %= 10000; TmFld(p, 2, t, 10); TmFld(p, 3, u, 8); f[0] = stoi(u); TmFld(p, 4, u, 8); f[1] = stoi(u);
        if (!(a <= b ? w.d >= a && w.d <= b : w.d >= a || w.d <= b)) return 0; bool day = t[0] == '0'; for (const char *q = t; *q; q++) if (*q - '0' == w.wd) day = true; if (!day) return 0;
        int s = f[0] / 100 * 60 + f[0] % 100, e = f[1] / 100 * 60 + f[1] % 100; bool in = s <= e ? w.m >= s && w.m < e : w.m >= s || w.m < e; if (!in) { int d = (s - w.m + 1440) % 1440; return d > 0 && d * 60 <= preS ? 2 : 0; }
        if (TmFld(p, 5, u, 8)) lo = stoi(u) / 100; if (TmFld(p, 6, u, 8)) hi = stoi(u) / 100; return 1;
    }
    return 0;                                                       // NOTAM da LPPC: nao ha aqui esses dados
}
static int TmRules(CPlugIn *pl, int r0, int rn, const TmNow &w, int preS, int lo0, int hi0, int &lo, int &hi) {   // ACTIVE = "ou"; AND_ACTIVE = "e" com a linha de cima
    int best = 0;
    for (int i = r0; i < r0 + rn;) {
        int l = lo0, h = hi0, v = TmCond(pl, g_tmL[i++], w, preS, lo0, hi0, l, h);
        while (i < r0 + rn && g_tmL[i][1] == 'N') { int x = 0, y = 0, q = TmCond(pl, g_tmL[i++], w, preS, lo0, hi0, x, y); if (!q) v = 0; else if (q == 2 && v == 1) v = 2; }
        if (v == 1) { lo = l; hi = h; return 1; } if (v == 2 && !best) { best = 2; lo = l; hi = h; }
    }
    return best;
}
// ---- plano do dia (AUP do LARA). E o plugin que o descarrega, de 5 em 5 min, e o escreve em topsky\TopSkyAUP.txt; o TopSky le esse ficheiro
// (HTTP_AUP_URL=.\TopSkyAUP.txt) de 30 em 30 s. Assim o radar grande e o segundo radar tem sempre as mesmas restricoes ativas.
static void AupPd(int v, int n, char *o) { for (int i = n - 1; i >= 0; i--) { o[i] = (char)('0' + v % 10); v /= 10; } o[n] = 0; }
static int AupDay(int y, int m, int d) { if (m < 3) { y--; m += 12; } return 365 * y + y / 4 - y / 100 + y / 400 + (153 * (m - 3) + 2) / 5 + d - 1 - 737730; }   // dias desde 1 jan 2020
static void AupDate(int t, char *o) {                              // minutos desde 2020 -> AAMMDD
    int n = t / 1440, y = 2020; for (;;) { const int k = y % 4 ? 365 : 366; if (n < k) break; n -= k; y++; } static const int M[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    int m = 0; for (;; m++) { const int k = M[m] + (m == 1 && y % 4 == 0); if (n < k) break; n -= k; } AupPd(y % 100, 2, o); AupPd(m + 1, 2, o + 2); AupPd(n + 1, 2, o + 4);
}
// O TopSky so vai buscar o plano depois de a janela das zonas (AMS > TSA) ter sido aberta uma vez, e aqui ela fica fechada: por isso o radar grande ficava com o 070 de sempre
// em Beja. O plugin entrega-lho pela mesma mensagem com que dois TopSky trocam o plano entre si (WM_COPYDATA 667, "AUP_DATA:"). Se for outra versao que nao a conheca, nao faz nada.
struct AupCds { DWORD id, n; const void *p; };
static bool AupOwn() {                                             // so se o TopSky estiver a ler o plano em texto (TopSkySettingsLocal.txt)
    static int r = -1; if (r >= 0) return r != 0; r = 0; char *b = TmRead("LPPC\\Plugins\\topsky\\TopSkySettingsLocal.txt"); if (!b) return false;
    for (const char *p = b; *p; p = TmNext(p)) if (TmKey(p, "HTTP_AUP_URL=.\\TopSkyAUP.txt")) r = 1; RtFree(b); return r != 0;
}
static void AupFeed(const char *t, int n) {
    static char b[TA_AUP * 64 + 240]; if (n < 1 || n > TA_AUP * 64 + 200 || !AupOwn()) return; int k = 0; for (const char *h = "AUP_DATA:"; *h; h++) b[k++] = *h; for (int i = 0; i < n; i++) b[k++] = t[i]; b[k++] = 0;
    AupCds c = { 667, (DWORD)k, b }; HWND h = 0;
    for (int i = 0; i < 40 && (h = FindWindowExA(0, h, "TopSkyHiddenWindowClass", "TopSkyHiddenWindow")) != 0; i++) { DWORD pid = 0; GetWindowThreadProcessId(h, &pid); if (pid == GetCurrentProcessId()) SendMessageA(h, 0x4a, 0, (LPARAM)&c); }   // so o deste EuroScope
}
static char g_aupB[TA_AUP * 64 + 200]; static int g_aupN = 0;
static void AupWrite() {
    char *b = g_aupB; int n = 0; const char *h = "REFRESH_INTERVAL:99999\r\n"; while (*h) b[n++] = *h++;   // quem o renova e o plugin
    for (int i = 0; i < g_nAup; i++) {
        const TaAup &a = g_aup[i]; for (const char *p = a.n; *p; p++) b[n++] = *p; char t[16];
        for (int k = 0; k < 2; k++) { b[n++] = ':'; AupDate(k ? a.t1 : a.t0, t); for (int j = 0; j < 6; j++) b[n++] = t[j]; } b[n++] = ':'; b[n++] = '0';
        for (int k = 0; k < 2; k++) { const int m = (k ? a.t1 : a.t0) % 1440; b[n++] = ':'; AupPd(m / 60 * 100 + m % 60, 4, t); for (int j = 0; j < 4; j++) b[n++] = t[j]; }
        for (int k = 0; k < 2; k++) { b[n++] = ':'; itos((k ? a.hi : a.lo) * 100, t); for (const char *p = t; *p; p++) b[n++] = *p; } b[n++] = '\r'; b[n++] = '\n';
    }
    g_aupN = n; char path[300]; int k = (int)GetModuleFileNameA(0, path, 220); while (k > 0 && path[k - 1] != '\\') k--; const char *r = "LPPC\\Plugins\\topsky\\TopSkyAUP.txt"; int j = k; while (*r) path[j++] = *r++; path[j] = 0;
    HANDLE f = CreateFileA(path, 0x40000000, 1, 0, 2, 0x80, 0); if (f == (HANDLE)(long)-1 || !f) return; DWORD w = 0; WriteFile(f, b, n, &w, 0); CloseHandle(f);
}
static void AupTick() {
    g_aupWant = true; static DWORD t0 = 0, at = 0; const DWORD now = GetTickCount(); if (!t0) t0 = Nz(now); bool nw = false;
    if (g_aupReady) { for (int i = 0; i < g_nAupNext; i++) g_aup[i] = g_aupNext[i]; g_nAup = g_nAupNext; g_aupReady = 0; g_tmAt = 0; AupWrite(); nw = true; }
    if (g_aupN && (nw || now - at > (now - t0 < 180000 ? 5000u : 60000u))) { at = now; AupFeed(g_aupB, g_aupN); }   // ao entrar repete-se mais: o TopSky ainda pode estar a carregar as zonas
}
static void TmTick(CPlugIn *pl) {                                  // de 10 em 10 s: o que mudou?
    DWORD now = GetTickCount(); AupTick();
    if (!g_tmIn || !g_tm || (g_tmAt && now - g_tmAt < 10000)) return; g_tmAt = Nz(now);
    LFR_SYSTEMTIME st; GetSystemTime(&st); TmNow w; w.d = st.wMonth * 100 + st.wDay; w.wd = st.wDayOfWeek ? st.wDayOfWeek : 7; w.m = st.wHour * 60 + st.wMinute; w.s = st.wSecond; w.at = AupDay(st.wYear, st.wMonth, st.wDay) * 1440 + w.m; w.cs[0] = w.id[0] = 0;
    { CController c = pl->ControllerMyself(); if (c.IsValid()) { scpy(w.cs, c.GetCallsign(), 16); scpy(w.id, c.GetPositionId(), 12); } } bool ch = false;
    for (int i = 0; i < g_nTa; i++) { TaArea &a = g_ta[i]; int lo = a.lo0, hi = a.hi0, v = TmRules(pl, a.r0, a.rn, w, a.preS, a.lo0, a.hi0, lo, hi); if (a.act != (v == 1) || a.pre != (v == 2) || (v && (a.lo1 != lo || a.hi1 != hi))) ch = true; a.act = v == 1; a.pre = v == 2; a.lo1 = lo; a.hi1 = hi; }
    for (int i = 0; i < g_nTmM; i++) { TmMap &m = g_tmM[i]; int x = 0, y = 0; bool on = m.base || TmRules(pl, m.r0, m.rn, w, 0, 0, 0, x, y) == 1; if (on != m.on) { m.on = on; ch = true; } }
    if (ch) g_tmRev++;
}
// AUP do LARA: {"name": "LPD25", "minimum_fl": 55, "maximum_fl": 140, "start_time": "08:00:00", "end_time": "17:00:00", ...}
static int AupIso(const char *q, const char *key) {              // "chave": "2026-12-23T08:00:00" -> minutos desde 2020 (-1 = nao tem)
    for (; *q; q++) if (TmKey(q, key)) {
        q += slen(key); while (*q && (*q < '0' || *q > '9')) q++; int v[5]; for (int i = 0; i < 5; i++) { v[i] = 0; while (*q >= '0' && *q <= '9') v[i] = v[i] * 10 + *q++ - '0'; if (*q) q++; }
        return v[0] > 2019 && v[0] < 2100 && v[1] > 0 && v[1] < 13 && v[2] > 0 && v[2] < 32 && v[3] < 25 && v[4] < 60 ? AupDay(v[0], v[1], v[2]) * 1440 + v[3] * 60 + v[4] : -1;
    }
    return -1;
}
static int TaAupParse(const char *b, TaAup *o, int max) {
    // "valid_wef": "2026-12-23T08:00:00" diz de que dia sao as horas (antes das 08:00 = dia seguinte)
    int n = 0; const char *p = b; int d0 = -1, m0 = 0; const int f = AupIso(b, "\"valid_wef\""), g = AupIso(b, "\"valid_til\""); if (f >= 0) { d0 = f / 1440; m0 = f % 1440; }
    if (d0 < 0) { LFR_SYSTEMTIME st; GetSystemTime(&st); d0 = AupDay(st.wYear, st.wMonth, st.wDay); m0 = 0; }
    while (*p && n < max) {
        while (*p && !TmKey(p, "\"name\"")) p++; if (!*p) break; const char *e = p; while (*e && *e != '}') e++; TaAup a; a.n[0] = 0; a.lo = 0; a.hi = 999; a.t0 = a.t1 = -1;
        for (; p < e; p++) {
            if (*p != '"') continue; const bool nm = TmKey(p, "\"name\""), lo = TmKey(p, "\"minimum_fl\""), hi = TmKey(p, "\"maximum_fl\""), st = TmKey(p, "\"start_time\""), en = TmKey(p, "\"end_time\""); if (!nm && !lo && !hi && !st && !en) continue;
            p++; while (p < e && *p != '"') p++; p++; while (p < e && (*p == ' ' || *p == ':')) p++;
            if (nm && *p == '"') { p++; int k = 0; while (p < e && *p != '"') { if (k < 13) a.n[k++] = *p; p++; } a.n[k] = 0; }
            else if (lo) a.lo = stoi(p); else if (hi) a.hi = stoi(p);
            else if (*p == '"') { p++; if (p + 8 <= e) { int v = ((p[0] - '0') * 10 + p[1] - '0') * 60 + (p[3] - '0') * 10 + p[4] - '0'; if (v >= 0 && v <= 1440) { if (st) a.t0 = v; else a.t1 = v; } } while (p < e && *p != '"') p++; }
        }
        if (a.n[0] && a.t0 >= 0 && a.t1 >= 0) { if (a.t1 <= a.t0) a.t1 += 1440; int k = d0 * 1440; if (a.t0 < m0 && (g < 0 || k + 1440 + a.t0 < g)) k += 1440; a.t0 += k; a.t1 += k; o[n++] = a; } p = e;
    }
    return n;
}
static void AupTake(const char *b) { if (g_aupReady) return; const int n = TaAupParse(b, g_aupNext, TA_AUP); if (n > 0 || hasSub(b, "\"areas\"")) { g_nAupNext = n; g_aupReady = 1; } }   // no fio dos downloads
