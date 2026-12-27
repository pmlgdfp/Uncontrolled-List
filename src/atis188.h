// ======================================================================
//   . quando o EuroScope vai buscar o texto do ATIS de Faro ao endereco que tem na janela dele, a resposta e dada aqui. Nada muda nos ficheiros;
//   . a letra e a do EuroScope. METAR, nivel de transicao (tabela do AIP ENR 1.7), taxiways fechadas (NOTAM) e posicoes ligadas entram sozinhos;
//   . na janela do ATIS (atisw188.h) muda-se a pista, a aproximacao, o LVP e as linhas de informacao.
//   . v207: serve para qualquer aeroporto. Ha um lugar (AtP) para o aeroporto da pessoa e um para cada ATIS da janela de ATIS do EuroScope; o que esta ligado sai sempre com este texto.
// ======================================================================
extern "C" { __declspec(dllimport) void WINAPI Sleep(DWORD); }
// v190: tudo o que se ve na janela, menos o vento, muda-se a mao. ov = campos escritos a mao (vazio = automatico, "-" = sem essa linha); inf = linhas acrescentadas; del = linhas dos NOTAM tiradas ou trocadas
enum { AO_TRL, AO_CLR, AO_DEP, AO_VIS, AO_RVR, AO_WX, AO_CLD, AO_T, AO_D, AO_QNH, AO_N, AT_INF = 6, AT_LN = 22, AT_EN = 12, AT_P = 5 };
struct AtS { char rw[44]; int ap; bool apM, lvp; char inf[AT_INF][56], del[AT_INF][56], ov[AO_N][56]; };   // rw vazio = a pista ativa no EuroScope; "27L/27R" = chegadas/partidas. apM = aproximacao escolhida a mao
struct AtM { char tm[8], wnd[96], vis[24], rvr[48], wx[48], cld[120]; int t, d, q; bool cav, ok; };
static const char *const AT_AP[5] = { "ILS", "RNP", "DVOR", "LOC", "VISUAL" };
struct AtP { char ap[5], Let, tm[8], en[AT_EN][4], ra[44], rd[44], L[AT_LN][100], Clr[48], Dep[40], Pub[1600]; AtS D, A; AtM M; unsigned char ac[AT_EN]; bool act, on; int N, Tl, nEn, pn, miss; volatile int PubN; unsigned h0, c0; DWORD Up, ch, wait, old; };   // D = o que esta na janela, A = o que esta no ar, L = linhas, Pub = o ultimo texto entregue ao EuroScope
static AtP g_atP[AT_P]; static int g_atW = 0; static volatile int g_atK = 0; static DWORD g_atUi = 0; static char g_atAsk[5] = "";   // lugar 0 = o aeroporto da pessoa; g_atW = o que se ve na janela
static AtP *AtOf(const char *a) { if (a && *a) for (AtP &P : g_atP) if (P.ap[0] && ieq(P.ap, a)) return &P; return 0; }
static void AtLock() { while (__atomic_exchange_n(&g_atK, 1, __ATOMIC_ACQUIRE)) Sleep(0); }
static void AtFree() { __atomic_store_n(&g_atK, 0, __ATOMIC_RELEASE); }
static bool AtDg(const char *p, int n) { for (int i = 0; i < n; i++) if (p[i] < '0' || p[i] > '9') return false; return true; }
static int AtNm(const char *p, int n) { int v = 0; while (n--) v = v * 10 + *p++ - '0'; return v; }
static int AtC(char *d, int k, const char *s, int max) { for (; s && *s && k < max - 1; s++) d[k++] = *s; d[k] = 0; return k; }
static int AtI(char *d, int k, int v, int max) { char b[14]; b[itos(v, b)] = 0; return AtC(d, k, b, max); }
static bool AtWx(const char *w, char *o, int max) {                  // -RA, SHRA, BR, VCSH ... -> FBL RA, MOD SHRA, BR
    static const char K[] = "MIBCPRDRBLSHTSFZDZRASNSGPLGRGSUPBRFGFUVADUSAHZPYPOSQFCSSDS"; const char c = *w; bool vc = false; if (c == '+' || c == '-') w++; else if (w[0] == 'V' && w[1] == 'C') { vc = true; w += 2; } const int n = slen(w); if (n < 2 || n > 8 || n & 1) return false; bool pr = false;
    for (int i = 0; i < n; i += 2) { bool ok = false; for (int j = 0; K[j]; j += 2) if (w[i] == K[j] && w[i + 1] == K[j + 1]) { ok = true; if (j >= 16 && j < 32) pr = true; } if (!ok) return false; }
    int k = slen(o); if (k) k = AtC(o, k, " ", max); k = AtC(o, k, vc ? "VC " : c == '+' ? "HVY " : c == '-' ? "FBL " : pr ? "MOD " : "", max); AtC(o, k, w, max); return true;
}
static void AtMet(const char *m, AtM &o, const char *st, const char *rw) {   // st = estacao, rw = pista em uso (para o RVR certo)
    o.tm[0] = o.wnd[0] = o.vis[0] = o.rvr[0] = o.wx[0] = o.cld[0] = 0; o.t = o.d = -99; o.q = 0; o.cav = o.ok = false; char w[28], pf = 0; int nr = 0; while (rw[nr] && rw[nr] != ' ') nr++;
    while (*m) {
        while (*m && *m <= ' ') m++; int k = 0; while (*m > ' ') { if (k < 27) w[k++] = upc(*m); m++; } while (k && w[k - 1] == '=') k--; w[k] = 0; if (!k) break; if (ieq(w, "NOSIG") || ieq(w, "BECMG") || ieq(w, "TEMPO") || ieq(w, "RMK")) break; if (ieq(w, "METAR") || ieq(w, "SPECI") || ieq(w, "AUTO") || ieq(w, "COR") || ieq(w, st)) continue;
        if (k == 7 && w[6] == 'Z' && AtDg(w, 6)) { for (int i = 0; i < 4; i++) o.tm[i] = w[2 + i]; o.tm[4] = 'Z'; o.tm[5] = 0; continue; }
        const bool mps = k >= 8 && w[k - 3] == 'M' && w[k - 2] == 'P' && w[k - 1] == 'S'; const char *const un = mps ? " MPS" : " KT";
        if (((k >= 7 && w[k - 2] == 'K' && w[k - 1] == 'T') || mps) && AtDg(w + 3, 2) && (AtDg(w, 3) || istarts(w, "VRB"))) {
            const int s = AtNm(w + 3, 2), g = w[5] == 'G' && AtDg(w + 6, 2) ? AtNm(w + 6, 2) : 0; int n = AtC(o.wnd, 0, "WND TDZ ", 96); if (!s) { AtC(o.wnd, n, "CALM", 96); continue; }
            if (w[0] == 'V') n = AtC(o.wnd, n, "VRB ", 96); else { char d[4] = { w[0], w[1], w[2], 0 }; n = AtC(o.wnd, n, d, 96); n = AtC(o.wnd, n, " DEG ", 96); } n = AtI(o.wnd, n, s, 96); n = AtC(o.wnd, n, un, 96); if (g) { n = AtC(o.wnd, n, " MAX ", 96); n = AtI(o.wnd, n, g, 96); AtC(o.wnd, n, un, 96); } continue;
        }
        if (k == 7 && w[3] == 'V' && AtDg(w, 3) && AtDg(w + 4, 3)) { char a[4] = { w[0], w[1], w[2], 0 }; int n = AtC(o.wnd, slen(o.wnd), " VRB BTN ", 96); n = AtC(o.wnd, n, a, 96); n = AtC(o.wnd, n, " AND ", 96); n = AtC(o.wnd, n, w + 4, 96); AtC(o.wnd, n, " DEG", 96); continue; }
        if (ieq(w, "CAVOK")) { o.cav = true; continue; }
        if (k == 1 && AtDg(w, 1)) { pf = w[0]; continue; } if (k > 2 && w[k - 1] == 'M' && w[k - 2] == 'S') { w[k - 2] = 0; const char *p = w; int n = AtC(o.vis, 0, "VIS ", 24); if (*p == 'P') { p++; n = AtC(o.vis, n, "ABV ", 24); } else if (*p == 'M') { p++; n = AtC(o.vis, n, "BLW ", 24); } if (pf && hasSub(p, "/")) { o.vis[n++] = pf; o.vis[n++] = ' '; } n = AtC(o.vis, n, p, 24); AtC(o.vis, n, " SM", 24); continue; }
        if ((k == 4 || (k == 7 && istarts(w + 4, "NDV"))) && AtDg(w, 4)) { const int v = AtNm(w, 4); int n = AtC(o.vis, 0, "VIS ", 24); if (v >= 9999) AtC(o.vis, n, "10KM", 24); else if (v >= 5000) { n = AtI(o.vis, n, v / 1000, 24); AtC(o.vis, n, "KM", 24); } else { n = AtI(o.vis, n, v, 24); AtC(o.vis, n, " M", 24); } continue; }
        if (w[0] == 'R' && AtDg(w + 1, 2)) { const char *p = w; while (*p && *p != '/') p++; if (!*p || (o.rvr[0] && !(nr && p - w == nr + 1 && [&] { for (int i = 0; i < nr; i++) if (w[1 + i] != rw[i]) return false; return true; }()))) continue; p++; const char c = *p; if (c == 'P' || c == 'M') p++; if (!AtDg(p, 4)) continue; int n = AtC(o.rvr, 0, "RVR TDZ ", 48); n = AtC(o.rvr, n, c == 'P' ? "ABV " : c == 'M' ? "BLW " : "", 48); n = AtI(o.rvr, n, AtNm(p, 4), 48); AtC(o.rvr, n, " M", 48); continue; }
        if (k == 5 && (w[0] == 'Q' || w[0] == 'A') && AtDg(w + 1, 4)) { o.q = w[0] == 'Q' ? AtNm(w + 1, 4) : (int)(AtNm(w + 1, 4) * 0.338639); continue; }
        { const char *p = w; const bool a = *p == 'M'; if (a) p++; if (AtDg(p, 2) && p[2] == '/') { const char *q = p + 3; const bool b = *q == 'M'; if (b) q++; if (AtDg(q, 2) && !q[2]) { o.t = a ? -AtNm(p, 2) : AtNm(p, 2); o.d = b ? -AtNm(q, 2) : AtNm(q, 2); continue; } } }
        const bool cl = istarts(w, "FEW") || istarts(w, "SCT") || istarts(w, "BKN") || istarts(w, "OVC"), vv = istarts(w, "VV");
        if ((cl && AtDg(w + 3, 3)) || (vv && AtDg(w + 2, 3))) { int n = slen(o.cld); n = AtC(o.cld, n, n ? ". " : "CLD ", 120); if (vv) n = AtC(o.cld, n, "OBSC VER VIS", 120); else { char a[4] = { w[0], w[1], w[2], 0 }; n = AtC(o.cld, n, a, 120); if (hasSub(w + 6, "CB")) n = AtC(o.cld, n, " CB", 120); else if (hasSub(w + 6, "TCU")) n = AtC(o.cld, n, " TCU", 120); } n = AtC(o.cld, n, " ", 120); n = AtI(o.cld, n, AtNm(w + (vv ? 2 : 3), 3) * 100, 120); AtC(o.cld, n, " FT", 120); continue; }
        if (ieq(w, "NSC") || ieq(w, "NCD") || ieq(w, "SKC") || ieq(w, "CLR")) { AtC(o.cld, 0, w, 120); continue; }
        AtWx(w, o.wx, 48);
    }
    o.ok = o.tm[0] && o.wnd[0] && o.q > 0;
}
static int AtTrl(int q, int ta) { return (q < 943 ? 75 : q < 960 ? 70 : q < 978 ? 65 : q < 996 ? 60 : q < 1014 ? 55 : q < 1032 ? 50 : q < 1051 ? 45 : 40) + (ta - 4000 + 499) / 500 * 5; }   // AIP ENR 1.7: a tabela dos 4000 ft; nas outras altitudes de transicao sobe o mesmo que elas
static int AtTa(CPlugIn *pl, const char *ap) {                       // altitude de transicao: em Portugal a do AIP (ENR 1.7), nos outros a que esta no EuroScope
    static const struct { char a[5]; int t; } T[] = { { "LPMA", 5000 }, { "LPPS", 5000 }, { "LPFL", 5000 }, { "LPHR", 5000 }, { "LPLA", 5000 }, { "LPPI", 5000 }, { "LPGR", 5000 }, { "LPSJ", 5000 }, { "LPCR", 5000 }, { "LPPD", 6000 }, { "LPVR", 8000 }, { "LPBG", 8000 } };
    for (const auto &t : T) if (ieq(t.a, ap)) return t.t; if (istarts(ap, "LP")) return 4000; const int v = pl->GetTransitionAltitude(); return v >= 2000 && v <= 20000 ? v : 5000;
}
static int AtDefAp(const char *ap, const char *rw) {                 // aproximacao sem ninguem mexer: ILS, ou RNP nas pistas que nao tem ILS (AIP AD 2.19)
    static const char *const N[] = { "LPMA", "LPPS", "LPCS", "LPHR", "LPFL", "LPGR", "LPSJ", "LPCR", "LPEV", "LPVR", "LPBG", "LPPM", "LPPR35", "LPPD12", "LPAZ36", "LPPI09" };
    for (const char *q : N) if (istarts(q, ap) && (!q[4] || istarts(rw, q + 4))) return 1; return 0;
}
static const char *AtApN(const AtP &P, int i) { return i == 2 && !ieq(P.ap, "LPFR") && !ieq(P.ap, "LPPS") && !ieq(P.ap, "LPPR") && !ieq(P.ap, "LPCS") ? "VOR" : AT_AP[i]; }
static void AtRwy(const AtP &P, const AtS &s, char *a, char *d) {    // pistas em uso: a = chegadas (ou todas), d = partidas, so quando sao outras
    if (!s.rw[0]) { scpy(a, P.ra, 44); scpy(d, P.rd, 44); return; } int k = 0; const char *p = s.rw; while (*p && *p != '/') a[k++] = *p++; a[k] = 0; scpy(d, *p ? p + 1 : "", 44);
}
static int AtAp(const AtP &P, const AtS &s) { char a[44], d[44]; if (s.apM) return s.ap; AtRwy(P, s, a, d); return AtDefAp(P.ap, a); }
static bool AtRwIn(const char *p, char *o) {                         // "27l 27r/26" -> "27L AND 27R/26"
    int k = 0; bool sep = false, had = false; o[0] = 0; while (*p) {
        while (*p == ' ' || *p == ',') p++; if (!*p) break; if (*p == '/') { if (sep || !had) return false; sep = true; had = false; o[k++] = '/'; o[k] = 0; p++; continue; } if (istarts(p, "AND ")) { p += 4; continue; }
        char r[4]; int n = 0; for (; *p && *p != ' ' && *p != '/' && *p != ','; p++, n++) if (n < 3) r[n] = upc(*p); if (n > 3) return false; if (n == 1) { r[1] = r[0]; r[0] = '0'; n = 2; } r[n] = 0; if (!AtDg(r, 2) || AtNm(r, 2) < 1 || AtNm(r, 2) > 36 || (n == 3 && r[2] != 'L' && r[2] != 'C' && r[2] != 'R')) return false;
        if (k > 34) return false; if (had) k = AtC(o, k, " AND ", 44); k = AtC(o, k, r, 44); had = true; }
    return !sep || had;
}
static int AtInf(const AtP &P, const AtS &s, char o[AT_INF][56], signed char *src = 0) {   // linhas de informacao: as dos NOTAM (src -1) e as escritas a mao (src = qual)
    int n = 0; char t[3][8]; const int c = NotTwy(t, 3, P.ap); for (int i = 0; i < c; i++) { int k = AtC(o[n], 0, "TWY ", 56); k = AtC(o[n], k, t[i], 56); AtC(o[n], k, " CLSD", 56); bool d = false; for (int j = 0; j < AT_INF; j++) if (s.del[j][0] && ieq(s.del[j], o[n])) d = true; if (d) continue; if (src) src[n] = -1; n++; }
    for (int i = 0; i < AT_INF && n < AT_INF; i++) if (s.inf[i][0]) { scpy(o[n], s.inf[i], 56); if (src) src[n] = (signed char)i; n++; } return n;
}
static int AtSg(const char *p) { return *p == '-' ? -stoi(p + 1) : stoi(p); }
// texto do campo como sai no ATIS (sem a primeira palavra). man = foi escrito a mao
static const char *AtVal(const AtP &P, const AtS &s, int i, char *b, bool *man = 0) {
    const AtM &m = P.M; if (man) *man = s.ov[i][0] != 0; if (s.ov[i][0]) return s.ov[i]; b[0] = 0; const bool x = s.ov[AO_RVR][0] || s.ov[AO_WX][0] || s.ov[AO_CLD][0];
    switch (i) { case AO_TRL: AtI(b, 0, P.Tl, 56); break; case AO_CLR: return P.Clr; case AO_DEP: return P.Dep; case AO_VIS: return m.cav ? x ? "10KM" : "CAVOK" : m.vis[0] ? m.vis + 4 : ""; case AO_RVR: return m.rvr[0] ? m.rvr + 4 : ""; case AO_WX: return m.wx; case AO_CLD: return istarts(m.cld, "CLD ") ? m.cld + 4 : m.cld;
        case AO_T: case AO_D: { const int v = i == AO_T ? m.t : m.d; if (v > -99) { int k = 0; if (v < 0) b[k++] = '-'; AtI(b, k, v < 0 ? -v : v, 56); } } break; case AO_QNH: if (m.q) AtI(b, 0, m.q, 56); break; } return b;
}
// o que se escreveu, arrumado: "5000" = 5KM, "BKN012" = BKN 1200 FT, "M2" = -2. false = nao serve
static bool AtNorm(int i, const char *v, char *o) {
    while (*v == ' ') v++; o[0] = 0; if (!*v) return true; if (*v == '-' && !v[1]) { scpy(o, i == AO_VIS || i == AO_RVR || i == AO_WX || i == AO_CLD || i == AO_CLR || i == AO_DEP || i == AO_TRL ? "-" : "", 56); return true; } const int n = slen(v); bool dg = true; for (int j = 0; j < n; j++) if (v[j] < '0' || v[j] > '9') dg = false;
    if (i == AO_TRL) { if (istarts(v, "FL")) v += 2; const int q = stoi(v); if (q < 20 || q > 200) return false; AtI(o, 0, q, 56); return true; }
    if (i == AO_QNH) { if (upc(*v) == 'Q') v++; const int q = stoi(v); if (q < 900 || q > 1090) return false; AtI(o, 0, q, 56); return true; }
    if (i == AO_T || i == AO_D) { bool g = false; while (*v == '-' || upc(*v) == 'M' || upc(*v) == 'S' || *v == ' ') { if (*v == '-' || upc(*v) == 'M') g = true; v++; } if (*v < '0' || *v > '9') return false; const int q = stoi(v); if (q > 60) return false; int k = 0; if (g && q) o[k++] = '-'; AtI(o, k, q, 56); return true; }
    if (i == AO_VIS) { if (istarts(v, "VIS ")) v += 4; if (dg) { const int q = stoi(v); int k; if (q >= 9999 || q == 10) AtC(o, 0, "10KM", 56); else if (q >= 5000 || q < 10) { k = AtI(o, 0, q < 10 ? q : q / 1000, 56); AtC(o, k, "KM", 56); } else { k = AtI(o, 0, q, 56); AtC(o, k, " M", 56); } return true; } scpy(o, v, 56); return true; }
    if (i == AO_RVR) { if (istarts(v, "RVR ")) v += 4; if (dg) { int k = AtC(o, 0, "TDZ ", 56); k = AtI(o, k, stoi(v), 56); AtC(o, k, " M", 56); return true; } scpy(o, v, 56); return true; }
    if (i == AO_CLD) { if (istarts(v, "CLD ")) v += 4; int k = 0; for (const char *p = v; *p;) { while (*p == ' ') p++; char w[16]; int c = 0; while (*p && *p != ' ') { if (c < 15) w[c++] = *p; p++; } w[c] = 0; if (!c) break; const bool cl = (istarts(w, "FEW") || istarts(w, "SCT") || istarts(w, "BKN") || istarts(w, "OVC")) && AtDg(w + 3, 3); if (k) k = AtC(o, k, cl ? ". " : " ", 56); if (cl) { char a[4] = { w[0], w[1], w[2], 0 }; k = AtC(o, k, a, 56); if (hasSub(w + 6, "CB")) k = AtC(o, k, " CB", 56); else if (hasSub(w + 6, "TCU")) k = AtC(o, k, " TCU", 56); k = AtC(o, k, " ", 56); k = AtI(o, k, AtNm(w + 3, 3) * 100, 56); k = AtC(o, k, " FT", 56); } else k = AtC(o, k, w, 56); } return true; }
    scpy(o, v, 56); return true;
}
static int AtBuild(const AtP &P, const AtS &s, char o[AT_LN][100]) { // o texto todo, linha a linha. \x01 = letra
    char b[56], ra[44], rd[44]; int n = 0, k; const AtM &m = P.M; AtRwy(P, s, ra, rd); k = AtC(o[n], 0, P.ap, 100); AtC(o[n++], k, " ATIS \x01", 100);
    k = AtC(o[n], 0, m.tm, 100); k = AtC(o[n], k, " EXP ", 100); k = AtC(o[n], k, AtApN(P, AtAp(P, s)), 100); AtC(o[n++], k, " APCH", 100); if (ra[0]) { k = AtC(o[n], 0, rd[0] ? "ARR RWY " : "RWY IN USE ", 100); AtC(o[n++], k, ra, 100); } if (rd[0]) { k = AtC(o[n], 0, "DEP RWY ", 100); AtC(o[n++], k, rd, 100); }
    const auto put = [&](int i, const char *pre) { const char *v = AtVal(P, s, i, b); if (!*v || ieq(v, "-")) return; const int q = AtC(o[n], 0, pre, 100); AtC(o[n++], q, v, 100); }; put(AO_TRL, "TRL ");
    if (s.lvp) scpy(o[n++], "LVP IN FORCE", 100); char f[AT_INF][56]; const int c = AtInf(P, s, f); for (int i = 0; i < c; i++) scpy(o[n++], f[i], 100);
    put(AO_CLR, "FOR ATC CLEARANCE CTC "); put(AO_DEP, "AFT DEP CTC ");
    scpy(o[n++], m.wnd, 100); { const char *v = AtVal(P, s, AO_VIS, b); put(AO_VIS, ieq(v, "CAVOK") ? "" : "VIS "); } put(AO_RVR, "RVR "); put(AO_WX, ""); { const char *v = AtVal(P, s, AO_CLD, b); put(AO_CLD, istarts(v, "FEW") || istarts(v, "SCT") || istarts(v, "BKN") || istarts(v, "OVC") || istarts(v, "OBSC") ? "CLD " : ""); }
    k = 0; const int tt = s.ov[AO_T][0] ? AtSg(s.ov[AO_T]) : m.t, td = s.ov[AO_D][0] ? AtSg(s.ov[AO_D]) : m.d; if (tt > -99) { const auto tp = [&](int v) { if (v < 0) { k = AtC(o[n], k, "MS", 100); v = -v; } k = AtI(o[n], k, v, 100); }; k = AtC(o[n], k, "T ", 100); tp(tt); k = AtC(o[n], k, " DP ", 100); tp(td); k = AtC(o[n], k, " ", 100); } k = AtC(o[n], k, "QNH ", 100); AtC(o[n++], k, AtVal(P, s, AO_QNH, b), 100); scpy(o[n++], "ACK INFO \x01", 100); return n;
}
static void AtCtl(CPlugIn *pl, AtP &P) {                             // com quem se fala: DEL, GND, TWR, APP ou o centro, conforme quem esta ligado
    const bool fr = ieq(P.ap, "LPFR"), lp = istarts(P.ap, "LP"), az = lp && (ieq(P.ap, "LPAZ") || ieq(P.ap, "LPPD") || ieq(P.ap, "LPLA") || ieq(P.ap, "LPHR") || ieq(P.ap, "LPPI") || ieq(P.ap, "LPFL") || ieq(P.ap, "LPGR") || ieq(P.ap, "LPSJ") || ieq(P.ap, "LPCR"));
    double fq[6] = { 0, 0, 0, 0, 0, 0 }; const auto see = [&](CController c, bool me) {
        if (!c.IsValid() || !c.IsController()) return; const char *s = c.GetCallsign(); const int n = slen(s); const double f = c.GetPrimaryFrequency(); if (n < 8 || isAtis(s) || f < 118 || f > 137) return; const char *e = s + n - 4; int i = -1; if (TmaCs(s)) return; const bool ce = istarts(e, "_CTR") || istarts(e, "_FSS");
        if (istarts(s, P.ap) && s[4] == '_') i = istarts(e, "_DEL") ? 0 : istarts(e, "_GND") ? 1 : istarts(e, "_TWR") ? 2 : istarts(e, "_APP") ? 3 : istarts(e, "_DEP") ? 5 : -1; if (i < 0 && ce && (az ? istarts(s, "LPPO_") || istarts(s, "LPAZ_") : lp ? istarts(s, "LPPC_") : me || (s[0] == P.ap[0] && s[1] == P.ap[1]))) i = 4; if (i >= 0 && !fq[i]) fq[i] = f; };
    see(pl->ControllerMyself(), true); for (CController c = pl->ControllerSelectFirst(); c.IsValid(); c = pl->ControllerSelectNext(c)) see(c, false); if (fr && !fq[0] && !fq[1] && !fq[2] && !fq[3] && !fq[4]) { fq[2] = 120.755; fq[3] = 119.405; }
    const char *const N[6] = { "DELIVERY ", "GROUND ", "TOWER ", "APP ", az ? "SANTA MARIA " : lp ? "LISBOA CONTROL " : "CONTROL ", "DEPARTURE " }; char b[12]; int i = 0; while (i < 4 && !fq[i]) i++; P.Clr[0] = P.Dep[0] = 0; if (!fq[i]) return; fmt_freq(fq[i], b); int k = AtC(P.Clr, 0, N[i], 48); AtC(P.Clr, k, b, 48);
    const int j = fq[5] ? 5 : fq[3] ? 3 : 4; if (i < j && fq[j]) { fmt_freq(fq[j], b); k = AtC(P.Dep, 0, N[j], 40); AtC(P.Dep, k, b, 40); }
}
static void AtRws(CPlugIn *pl) {                                     // pistas de cada aeroporto no ficheiro do sector, e quais estao ativas no EuroScope
    for (AtP &P : g_atP) { P.nEn = 0; P.act = false; } for (CSectorElement e = pl->SectorFileElementSelectFirst(SECTOR_ELEMENT_RUNWAY); e.IsValid(); e = pl->SectorFileElementSelectNext(e, SECTOR_ELEMENT_RUNWAY)) {
        const char *a = e.GetAirportName(); if (!a) continue; for (AtP &P : g_atP) if (P.ap[0] && istarts(a, P.ap)) for (int i = 0; i < 2; i++) {
            const char *n = e.GetRunwayName(i); if (!n) continue; while (*n == ' ') n++; char r[4]; int k = 0; for (; n[k] && n[k] != ' ' && k < 3; k++) r[k] = upc(n[k]); r[k] = 0; if (k < 2 || !AtDg(r, 2)) continue; const unsigned char c = (unsigned char)((e.IsElementActive(false, i) ? 1 : 0) | (e.IsElementActive(true, i) ? 2 : 0)); if (c) P.act = true;
            int j = 0; while (j < P.nEn && scmp(P.en[j], r) != 0) j++; if (j < P.nEn) { P.ac[j] |= c; continue; } if (P.nEn >= AT_EN) continue; for (j = P.nEn++; j && scmp(P.en[j - 1], r) > 0; j--) { scpy(P.en[j], P.en[j - 1], 4); P.ac[j] = P.ac[j - 1]; } scpy(P.en[j], r, 4); P.ac[j] = c; } }
    for (AtP &P : g_atP) if (P.act) {
        P.ra[0] = P.rd[0] = 0; int na = 0, nd = 0, a = 0, d = 0; bool df = false; for (int i = 0; i < P.nEn; i++) { const int c = P.ac[i]; if (c & 1) { if (na < 5) AtC(P.ra, AtC(P.ra, slen(P.ra), na ? " AND " : "", 44), P.en[i], 44); na++; a = AtNm(P.en[i], 2); } if (c & 2) { if (nd < 5) AtC(P.rd, AtC(P.rd, slen(P.rd), nd ? " AND " : "", 44), P.en[i], 44); nd++; d = AtNm(P.en[i], 2); } if (c == 1 || c == 2) df = true; }
        if (!na) scpy(P.ra, P.rd, 44); if (!na || !nd || !df || (na == 1 && nd == 1 && (a - d == 18 || d - a == 18))) P.rd[0] = 0; }   // a mesma pista nas duas pontas: vale a das chegadas
}
static void AtWnd(AtP &P) {                                          // sem pista ativa no EuroScope: a do vento. Vento calmo: em Faro a 28, nos outros uma com ILS
    const char *w = P.M.wnd; const int d = slen(w) > 11 && AtDg(w + 8, 3) ? AtNm(w + 8, 3) : -1; P.rd[0] = 0; if (ieq(P.ap, "LPFR")) { scpy(P.ra, d >= 20 && d < 180 ? "10" : "28", 44); return; }
    P.ra[0] = 0; int b = 999; for (int i = 0; i < P.nEn; i++) { int f = d < 0 ? AtDefAp(P.ap, P.en[i]) : d - AtNm(P.en[i], 2) * 10; if (f < 0) f = -f; if (f > 180) f = 360 - f; if (f < b) { b = f; scpy(P.ra, P.en[i], 44); } }
}
static void AtMake(CPlugIn *pl, AtP &P) {
    if (!P.ap[0]) return; AtMet(MetGet(P.ap), P.M, P.ap, P.ra); if (P.M.ok) { if (P.tm[0] && scmp(P.tm, P.M.tm) != 0) for (int i = AO_VIS; i < AO_N; i++) { P.A.ov[i][0] = P.D.ov[i][0] = 0; if (&P == g_atP) KvPut(Kv2('o', i), "", false); } scpy(P.tm, P.M.tm, 8); }   // METAR novo: o tempo escrito a mao ja nao vale
    AtCtl(pl, P); if (!P.act) AtWnd(P); P.Tl = AtTrl(P.M.q, AtTa(pl, P.ap)); static char l[AT_LN][100]; const int n = P.M.ok ? AtBuild(P, P.A, l) : 0; AtLock(); P.N = n; for (int i = 0; i < n; i++) scpy(P.L[i], l[i], 100); AtFree();
}
// ---- o texto para o EuroScope: tudo seguido, cada linha cheia de espacos ate 32 letras, mais um a separar (na rede ele junta linhas curtas; assim nao cabem duas na mesma)
static int AtText(char *o, int max, char let, const char *ap) {
    int k = 0; AtLock(); if (const AtP *P = AtOf(ap)) for (int i = 0; i < P->N && k < max - 140; i++) { int c = 0; for (const char *p = P->L[i]; *p; p++, c++) o[k++] = *p == '\x01' ? let : *p; for (int e = c + 2 > 33 ? c + 2 : 33; c < e; c++) o[k++] = ' '; } AtFree(); o[k] = 0; return k;
}
static unsigned char *AtEs();
static char *AtEnt(int i) { unsigned char *m = AtEs(); if (!m) return 0; char *a = *(char **)(m + 0x2ef858), *c = a ? *(char **)(a + 0x1f0) : 0; return c ? c + 8 + i * 0x78 : 0; }   // os 4 ATIS da janela do EuroScope
static bool AtIc(const char *a) { return (unsigned)a > 0xffff && IcLet(a, 4) && !a[4]; }
static bool AtOwn(const char *t) { return t && IcLet(t, 4) && istarts(t + 4, " ATIS ") && hasSub(t + 4, "          "); }   // um texto feito aqui
static bool AtUrl(const char *u, char &let, char *ap) {              // e um pedido de ATIS? De que aeroporto e com que letra
    if (!u) return false; for (int i = 0; i < 4; i++) {              // o endereco e o que o EuroScope acabou de montar para um dos ATIS dele: serve com qualquer endereco que la esteja
        const char *e = AtEnt(i); if (!e) break; const char *a = *(const char *const *)(e + 0x2c), *x = *(const char *const *)(e + 0x70); if (!AtIc(a) || !x || !*x || scmp(x, u) != 0) continue; let = upc(e[0x68]); if (let < 'A' || let > 'Z') continue; for (int j = 0; j < 5; j++) ap[j] = upc(a[j]); return true; }
    let = 0; for (const char *p = u; *p && !let; p++) if (istarts(p, "info=") && (p == u || p[-1] == '&' || p[-1] == '?')) { let = upc(p[5]); if (let < 'A' || let > 'Z' || (p[6] && p[6] != '&')) return false; } if (!let) return false;   // noutras versoes do EuroScope: "...icao=LPPT...info=A..."
    bool f = false; AtLock(); for (const char *p = u; *p && !f; p++) for (const AtP &P : g_atP) if (P.ap[0] && istarts(p, P.ap)) { scpy(ap, P.ap, 5); f = true; break; } if (!f) for (const char *p = u; *p; p++) { const int n = istarts(p, "icao=") ? 5 : istarts(p, "metar=") ? 6 : istarts(p, "airport=") ? 8 : 0; if (n && IcLet(p + n, 4) && !(p[n + 4] >= 'A' && p[n + 4] <= 'Z')) { for (int j = 0; j < 4; j++) g_atAsk[j] = upc(p[n + j]); g_atAsk[4] = 0; break; } } AtFree(); return f;
}
typedef int(__cdecl *CUOPT)(void *, int, void *, void *); typedef int(__cdecl *CUDO)(void *); typedef unsigned(__cdecl *CUWR)(const char *, unsigned, unsigned, void *); typedef int(__cdecl *ISSP)(int);
static IaH g_iaCo, g_iaCd, g_iaSp; struct AtR { void *h, *fn, *ud; char let, ap[5]; }; static AtR g_atR[6]; static const unsigned char *g_atRet = 0;
static int __cdecl AtOpt(void *h, int o, void *v, void *v2) {
    if (o == 10002) { char l = 0, a[5] = ""; const bool m = AtUrl((const char *)v, l, a); AtLock(); int f = -1; for (int i = 0; i < 6; i++) { if (g_atR[i].h == h) g_atR[i].h = 0; if (!g_atR[i].h && f < 0) f = i; } if (m && f >= 0) { AtR &r = g_atR[f]; r.h = h; r.fn = r.ud = 0; r.let = l; scpy(r.ap, a, 5); } AtFree(); }
    else if (o == 20011 || o == 10001) { AtLock(); for (int i = 0; i < 6; i++) if (h && g_atR[i].h == h) (o == 20011 ? g_atR[i].fn : g_atR[i].ud) = v; AtFree(); }
    return ((CUOPT)g_iaCo.old)(h, o, v, v2);
}
static int __cdecl AtDo(void *h) {
    AtR r; r.h = 0; AtLock(); for (int i = 0; i < 6; i++) if (h && g_atR[i].h == h) { r = g_atR[i]; g_atR[i].h = 0; } AtFree();
    if (r.h && r.fn) { const bool ui = GetCurrentThreadId() == g_atUi; if (!ui) Sleep(700); char t[2900]; int n = AtText(t, sizeof(t), r.let, r.ap); for (int i = 0; i < 8 && !n && !ui; i++) { Sleep(500); n = AtText(t, sizeof(t), r.let, r.ap); }   // 0,7 s: o METAR que fez pedir o texto novo ja chegou tambem aqui. Aeroporto acabado de por: espera pelo METAR dele
        if (n > 40 && ((CUWR)r.fn)(t, 1, n, r.ud) == (unsigned)n) { AtLock(); if (AtP *P = AtOf(r.ap)) { scpy(P->Pub, t, sizeof(P->Pub)); P->Let = r.let; P->PubN = P->PubN + 1; } AtFree(); return 0; } }
    return ((CUDO)g_iaCd.old)(h);
}
// Ao mandar o ATIS para a rede o EuroScope parte o texto em palavras (com isspace) e junta-as em linhas de 64 letras. No nosso, uma "palavra" e uma linha do ATIS: os espacos so separam depois da 32.a letra
static int __cdecl AtSpace(int c) {
    if (c == ' ' && g_atRet) {
        void **f = (void **)__builtin_frame_address(0); if (f[1] == g_atRet) {
            const char *b = (const char *)f[0], *msg = *(const char *const *)(b + 12), *tok = *(const char *const *)(b - 16); const unsigned char *ca = *(const unsigned char *const *)(b + 4);
            if (msg && tok && ca[0] == 0x88 && ca[1] == 0x85 && AtOwn(msg)) { const int n = *(const int *)(tok - 12); return !n || (n >= 32 && tok[n - 1] == ' '); }
        }
    }
    return ((ISSP)g_iaSp.old)(c);
}
static const unsigned char *AtFind() {                               // sitio exato dessa chamada, no EuroScope 3.2.9
    unsigned char *m = (unsigned char *)GetModuleHandleA("EuroScope.exe"); if (!m || !g_iaSp.at) return 0; const unsigned char *p = m + 0x33164; static const unsigned char A[] = { 0x83, 0xc4, 0x04, 0x85, 0xc0, 0x74, 0x29, 0x8b, 0x45, 0xf0, 0x83, 0x78, 0xf4, 0x00, 0x0f, 0x84 };
    if (*(DWORD *)(m + *(DWORD *)(m + 0x3c) + 24 + 56) < 0x2f0000 || p[0] != 0xff || p[1] != 0x15 || *(void ***)(p + 2) != g_iaSp.at) return 0; for (unsigned i = 0; i < sizeof(A); i++) if (p[6 + i] != A[i]) return 0; return p + 6;
}
// ---- pedir um ATIS novo: o mesmo que o EuroScope faz quando chega um METAR (letra seguinte e texto novo). So se estas funcoes forem byte a byte as da versao 3.2.9
static unsigned char *AtEs() {
    static int ok = -1; unsigned char *m = (unsigned char *)GetModuleHandleA("EuroScope.exe"); if (!m) return 0;
    if (ok < 0) {
        ok = 0; static const unsigned char G[] = { 0x55, 0x8b, 0xec, 0x51, 0xa1 }, H[] = { 0x85, 0xc0, 0x74, 0x04, 0x8b, 0xe5, 0x5d, 0xc3 },
            N[] = { 0x55, 0x8b, 0xec, 0x51, 0x8a, 0x51, 0x68, 0xfe, 0xc2, 0x56, 0x80, 0xfa, 0x5a, 0x0f, 0xb6, 0xc2, 0xbe, 0x41, 0, 0, 0, 0x0f, 0x4f, 0xc6, 0x88, 0x45, 0xfc, 0xff, 0x75, 0xfc, 0xe8, 0x2d, 0xf6, 0xff, 0xff, 0x5e, 0x8b, 0xe5, 0x5d, 0xc3 },
            M[] = { 0x80, 0x7e, 0x4c, 0x00, 0x74, 0x14, 0x80, 0x7e, 0x74, 0x00, 0x74, 0x0e, 0x8b, 0xce, 0xe8, 0x3b, 0x01, 0, 0, 0x8b, 0xce, 0xe8, 0xf4, 0xe2, 0xff, 0xff, 0x5e, 0x5d, 0xc2, 0x04 }, L[] = { 0x8d, 0x70, 0x08, 0x89, 0x45, 0xfc, 0x8d, 0xbe, 0xe0, 0x01, 0, 0 }, O[] = { 0x8b, 0x8a, 0xf0, 0x01, 0, 0 }, T[] = { 0x83, 0xc6, 0x78 };
        const auto eq = [](const unsigned char *a, const unsigned char *b, int n) { while (n-- > 0) if (*a++ != *b++) return false; return true; }; if (*(DWORD *)(m + *(DWORD *)(m + 0x3c) + 24 + 56) < 0x2f0000) return 0;
        if (eq(m + 0x48ff0, G, 5) && *(unsigned char **)(m + 0x48ff5) == m + 0x2ef858 && eq(m + 0x48ff9, H, 8) && eq(m + 0x34520, N, sizeof(N)) && eq(m + 0x343d2, M, sizeof(M) - 1) && eq(m + 0x339a9, L, sizeof(L)) && eq(m + 0x339dc, T, 3) && eq(m + 0x32f1a, O, 6)) ok = 1;
    }
    return ok == 1 ? m : 0;
}
typedef void(__thiscall *ATFN)(void *);
static int AtConn(const char *ap, int go, bool *old = 0) {           // ligacoes ATIS deste aeroporto. go: 0 = so contar, 1 = letra nova e texto novo, 2 = so o texto. old = a que esta ligada ainda tem um texto que nao e daqui
    unsigned char *m = AtEs(); int n = 0; if (!m || !ap[0]) return 0;
    for (int i = 0; i < 4; i++) {
        char *e = AtEnt(i); if (!e) return n; const char *a = *(const char *const *)(e + 0x2c), *t = *(const char *const *)(e + 0x44); if (!e[0x4c] || !a || !ieq(a, ap)) continue; n++; if (old && e[0x74] && t && !(AtOwn(t) && istarts(t, ap))) *old = true;
        if (go == 1) ((ATFN)(void *)(m + 0x34520))(e); if (go) ((ATFN)(void *)(m + 0x326e0))(e);
    }
    return n;
}
static bool AtDiff(const AtP &P) {                                   // o texto de agora ja nao e o que foi para o ar
    if (!P.M.ok) return false; static char l[AT_LN][100]; const int n = AtBuild(P, P.A, l); bool d = false; AtLock(); const char *p = P.Pub; if (*p) { for (int i = 0; i < n && !d; i++) { for (const char *q = l[i]; *q && !d; q++, p++) d = *p != (*q == '\x01' ? P.Let : *q); while (*p == ' ') p++; } d = d || *p; } AtFree(); return d;
}
// v190: o que se escreveu num campo. i = AO_... ; -1 = linha de informacao (g_atEi: -1 = era de um NOTAM, -2 = nova, senao qual); AO_N = pista. g_atEa = o aeroporto que estava na janela
static char g_atEd[56] = "", g_atEa[5] = ""; static int g_atEi = -2;
static bool AtTyped(int i, const char *t) {
    char v[56], o[56]; int k = 0; for (const char *p = t ? t : ""; *p && k < 55; p++) if (*p >= ' ' && *p < 127 && *p != '[' && *p != ']' && *p != '{' && *p != '}' && *p != '$' && *p != '%') v[k++] = *p == ':' || *p == ';' ? ' ' : upc(*p); while (k && v[k - 1] == ' ') k--; v[k] = 0; const char *u = v; while (*u == ' ') u++; AtP *P = AtOf(g_atEa); if (!P) P = &g_atP[g_atW]; AtS &s = P->D;
    if (i == AO_N) { if (!AtRwIn(u, o)) return false; scpy(s.rw, o, 44); if (o[0]) { char a[44], d[44], q[44]; const AtS z = {}; AtRwy(*P, z, a, d); int k2 = AtC(q, 0, a, 44); if (d[0]) AtC(q, AtC(q, k2, "/", 44), d, 44); if (ieq(q, o)) s.rw[0] = 0; } return true; }
    if (i >= 0) { if (!AtNorm(i, u, o)) return false; s.ov[i][0] = 0; char b[56]; if (!ieq(AtVal(*P, s, i, b), o)) scpy(s.ov[i], o, 56); return true; }
    if (g_atEi >= 0 && g_atEi < AT_INF) { scpy(s.inf[g_atEi], u, 56); if (!*u) for (int j = g_atEi; j < AT_INF; j++) scpy(s.inf[j], j + 1 < AT_INF ? s.inf[j + 1] : "", 56); if (!*u) g_atEi = -3; return true; }
    if (g_atEi == -3) return true; if (g_atEi == -1) { if (ieq(u, g_atEd)) return true; for (int j = 0; j < AT_INF; j++) if (!s.del[j][0]) { scpy(s.del[j], g_atEd, 56); break; } }
    g_atEi = -3; if (*u) for (int j = 0; j < AT_INF; j++) if (!s.inf[j][0]) { scpy(s.inf[j], u, 56); g_atEi = j; break; } return true;   // o EuroScope pode chamar duas vezes: a segunda nao repete a linha
}
// v190: o que se mandou para o ar passa para os outros controladores (kv190.h). Quem tiver o ATIS ligado manda-o sozinho
static void AtKvOut() {
    const AtS &s = g_atP[0].A; char t[60]; int k = AtC(t, 0, s.rw[0] ? s.rw : "0", 60); for (int i = 0; i < k; i++) if (t[i] == '/') t[i] = '+'; k = AtC(t, k, "/", 60); k = AtI(t, k, AtAp(g_atP[0], s), 60); AtC(t, k, s.lvp ? "/1" : "/0", 60); KvSet("a0", t);
    for (int i = 0; i < AO_N; i++) KvSet(Kv2('o', i), s.ov[i]); for (int i = 0; i < AT_INF; i++) { KvSet(Kv2('i', i), s.inf[i]); KvSet(Kv2('j', i), s.del[i]); }
}
static void AtKvIn(char g, int i, const char *v) {                   // so o aeroporto da pessoa: e o que se partilha
    AtP &P = g_atP[0]; if (!P.ap[0]) return; for (int w = 0; w < 2; w++) {
        AtS &s = w ? P.A : P.D; if (g == 'a' && !i) {
            char r[44], q[44], a[44], d[44]; int k = 0; const char *p = v; for (; *p && *p != '/'; p++) if (k < 43) r[k++] = *p == '+' ? '/' : *p; r[k] = 0; s.rw[0] = 0; if (scmp(r, "0") != 0 && AtRwIn(r, q)) scpy(s.rw, q, 44);
            if (*p) { const int x = stoi(++p); s.ap = x >= 0 && x < 5 ? x : 0; while (*p && *p != '/') p++; s.lvp = *p && p[1] == '1'; AtRwy(P, s, a, d); s.apM = s.ap != AtDefAp(P.ap, a); } }
        else if (g == 'o' && i < AO_N) scpy(s.ov[i], v, 56); else if (g == 'i' && i < AT_INF) scpy(s.inf[i], v, 56); else if (g == 'j' && i < AT_INF) scpy(s.del[i], v, 56);
    }
}
static bool AtPend(const AtP &P) {                                   // mexeu-se na janela e ainda nao se carregou em SEND
    if (!P.M.ok) return false; static char a[AT_LN][100], b[AT_LN][100]; const int n = AtBuild(P, P.D, a); if (n != AtBuild(P, P.A, b)) return true; for (int i = 0; i < n; i++) if (scmp(a[i], b[i]) != 0) return true; return false;
}
// ---- v189: sempre atual. O EuroScope so mudava o ATIS quando lhe chegava o METAR dele, minutos depois do que esta na barra de cima. Agora quem manda em Faro e o AtTick:
//      METAR, pista, taxiways fechadas ou frequencias diferentes do que esta no ar -> letra seguinte e texto novo. Para a letra nao andar duas vezes, as duas chamadas que o
//      EuroScope faz ao guardar o METAR (0x343e0 letra, 0x343e7 texto) passam por aqui e em Faro nao fazem nada
static unsigned char *g_atPa = 0;
static bool AtOurs(char *e) { const char *a = *(const char *const *)(e + 0x2c); if (!a || !g_iaCd.at || !g_iaCo.at) return false; const AtP *P = AtOf(a); return P && P->Pub[0]; }
static void __fastcall AtNx(char *e, void *) { if (g_atPa && !AtOurs(e)) ((ATFN)(void *)(g_atPa + 0x34520))(e); }
static void __fastcall AtTx(char *e, void *) { if (g_atPa && !AtOurs(e)) ((ATFN)(void *)(g_atPa + 0x326e0))(e); }
static void AtPatch(bool on) {
    if (on == (g_atPa != 0)) return; unsigned char *m = on ? AtEs() : g_atPa; if (!m || (!on && (unsigned char *)GetModuleHandleA("EuroScope.exe") != m)) return; DWORD a = 0, b = 0; if (!VirtualProtect(m + 0x343e0, 12, 0x40, &a)) return;
    const auto put = [&](int r, void *f) { *(int *)(m + r + 1) = (int)((unsigned char *)f - (m + r + 5)); }; g_atPa = on ? m : 0; put(0x343e0, on ? (void *)AtNx : (void *)(m + 0x34520)); put(0x343e7, on ? (void *)AtTx : (void *)(m + 0x326e0)); VirtualProtect(m + 0x343e0, 12, a, &b);
}
static void AtAuto(AtP &P) {
    const DWORD n = GetTickCount(); const auto hs = [](unsigned h, const char *p) { for (; *p; p++) h = (h ^ (unsigned char)*p) * 16777619u; return h; };
    const unsigned c = hs(hs(2166136261u, P.Clr), P.Dep); unsigned h = c; for (int i = 0; i < P.N; i++) h = hs(h, P.L[i]); if (h != P.h0) { P.wait = P.c0 && c != P.c0 ? 60000 : 5000; P.h0 = h; P.c0 = c; P.ch = n; P.miss = 0; }   // quem entra e sai da frequencia: espera 1 minuto a ver se fica
    if (!P.N || !g_iaCd.at || !g_iaCo.at || n - P.ch < P.wait || (P.Up && n - P.Up < 30000) || P.miss > 2 || !AtDiff(P) || !AtConn(P.ap, 0)) return;
    P.miss = P.Up && P.PubN == P.pn ? P.miss + 1 : 0; P.pn = P.PubN; P.Up = Nz(n); AtConn(P.ap, P.miss ? 2 : 1);
}
static void AtNew(AtP &P, const char *a) {                           // lugar novo (ou vazio, com "")
    AtLock(); char *z = (char *)&P; for (unsigned i = 0; i < sizeof(AtP); i++) z[i] = 0; for (int i = 0; i < 4 && a[i]; i++) P.ap[i] = upc(a[i]); AtFree(); if (P.ap[0] && !*MetGet(P.ap)) scpy(g_metAsk, P.ap, 5);
}
static void AtSlots() {                                              // de que aeroportos se faz ATIS: o da pessoa e os que estao na janela de ATIS do EuroScope
    static char ask[5] = ""; bool use[AT_P] = { true }; AtP &O = g_atP[0]; if (!ieq(O.ap, g_apt) && (AtIc(g_apt) || O.ap[0])) { AtP *q = AtOf(g_apt); if (!q && O.ap[0]) for (int i = 1; i < AT_P && !q; i++) if (!g_atP[i].ap[0]) q = &g_atP[i]; if (q) { static AtP t; AtLock(); t = O; O = *q; *q = t; AtFree(); } if (!ieq(O.ap, g_apt)) AtNew(O, AtIc(g_apt) ? g_apt : ""); }
    if (g_atAsk[0]) { AtLock(); scpy(ask, g_atAsk, 5); g_atAsk[0] = 0; AtFree(); }
    for (int i = 0; i < 5; i++) {
        const char *e = i < 4 ? AtEnt(i) : 0, *a = i < 4 ? e ? *(const char *const *)(e + 0x2c) : 0 : ask; if (!AtIc(a)) continue; AtP *P = AtOf(a); for (int j = 1; j < AT_P && !P; j++) if (!g_atP[j].ap[0]) { AtNew(g_atP[j], a); P = &g_atP[j]; } if (!P) continue; use[P - g_atP] = true;
    }
    for (int i = 1; i < AT_P; i++) { if (!use[i] && g_atP[i].ap[0]) AtNew(g_atP[i], ""); scpy(g_metX[i], g_atP[i].ap, 5); } for (AtP &P : g_atP) { const bool c = AtConn(P.ap, 0) > 0; if (c && !P.on) g_atW = (int)(&P - g_atP); P.on = c; } if (!g_atP[g_atW].ap[0]) g_atW = 0;   // acabou de se ligar: e esse que a janela mostra
}
static void AtTick(CPlugIn *pl) {
    g_atUi = GetCurrentThreadId(); IaSet(g_iaCo, "EuroScope.exe", "curl_easy_setopt", (void *)AtOpt); IaSet(g_iaCd, "EuroScope.exe", "curl_easy_perform", (void *)AtDo); if (IaSet(g_iaSp, "EuroScope.exe", "isspace", (void *)AtSpace)) g_atRet = AtFind(); AtSlots(); AtRws(pl); AtPatch(true);
    const DWORD n = GetTickCount(); for (AtP &P : g_atP) { if (!P.ap[0]) continue; AtMake(pl, P); bool o = false; if (g_iaCd.at && g_iaCo.at && P.N && (!P.old || n - P.old > 20000) && AtConn(P.ap, 0, &o) && o) { P.old = P.Up = Nz(n); AtConn(P.ap, 2); } AtAuto(P); }   // acabou de se ligar com o texto da ultima vez
}
static void AtStop() { AtPatch(false); g_atRet = 0; IaOff(g_iaCd, "EuroScope.exe"); IaOff(g_iaCo, "EuroScope.exe"); IaOff(g_iaSp, "EuroScope.exe"); }
