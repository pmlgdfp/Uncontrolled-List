// ======================================================================
//  v156: pontos da STAR no fim da rota dos avioes que o EuroScope nao tem (ou que ele so liga ao destino por uma linha).
//  Le-se do sector do utilizador (LPPC-Package_*.ese), so quando se pede uma rota. Ordem de escolha:
//    1.o a STAR atribuida ao voo; 2.o a que vem escrita no plano de voo; 3.o a que comeca no ultimo ponto da rota, para a pista de
//    chegada ativa no EuroScope (sem pista ativa nesse aeroporto: a mais virada ao vento do METAR).
//  Mudar a STAR ou a pista ativa faz a rota ser calculada outra vez.
// ======================================================================
static char g_rtStarN[24] = "", g_rtActR[24] = ""; static int g_rtWd = -1;      // preparado no fio principal, usado no outro
struct RtActC { char ap[6], rw[24]; DWORD t; };
static const char *RtActive(const char *ap) {                                  // pistas de chegada ativas ("28"), vistas de 15 em 15 s
    static RtActC c[12]; const DWORD now = GetTickCount(); RtActC *o = &c[0];
    for (int i = 0; i < 12; i++) { if (c[i].ap[0] && scmp(c[i].ap, ap) == 0) { o = &c[i]; if (now - o->t < 15000) return o->rw; break; } if (!c[i].ap[0] || now - c[i].t > now - o->t) o = &c[i]; if (!c[i].ap[0]) break; }
    scpy(o->ap, ap, 6); o->t = now; o->rw[0] = 0; int k = 0; if (!g_msgPl) return o->rw;
    for (CSectorElement e = g_msgPl->SectorFileElementSelectFirst(SECTOR_ELEMENT_RUNWAY); e.IsValid(); e = g_msgPl->SectorFileElementSelectNext(e, SECTOR_ELEMENT_RUNWAY)) {
        const char *a = e.GetAirportName(); if (!a) continue; bool q = true; for (int i = 0; i < 4 && q; i++) q = a[i] == ap[i]; if (!q) continue;
        for (int i = 0; i < 2; i++) { const char *n = e.GetRunwayName(i); if (!n || !e.IsElementActive(false, i)) continue; if (k && k < 22) o->rw[k++] = ' '; for (; *n && *n != ' ' && k < 22; n++) o->rw[k++] = *n; o->rw[k] = 0; }
    }
    return o->rw;
}
static const char *RtStarOf(const char *cs) { if (!g_msgPl) return ""; CFlightPlan fp = g_msgPl->FlightPlanSelect(cs); if (!fp.IsValid()) return ""; static char s[24]; const char *n = fp.GetFlightPlanData().GetStarName(); scpy(s, n ? n : "", 24); return s; }
static DWORD RtStarKey(const char *cs, const char *dst) { if (upc(dst[0]) != 'L' || upc(dst[1]) != 'P') return 0; const char *s = RtStarOf(cs); DWORD h = RtHash(s, slen(s)) * 7; s = RtActive(dst); return h ^ RtHash(s, slen(s)) * 13; }
static int RtWind(const char *m) {                                             // rumo do vento no METAR, -1 = nao se sabe ou variavel
    for (; *m; m++) { int k = 0; while (m[k] >= '0' && m[k] <= '9') k++; if (k == 5 && (m[5] == 'K' || m[5] == 'G')) { int v = (m[0] - '0') * 100 + (m[1] - '0') * 10 + m[2] - '0', f = (m[3] - '0') * 10 + m[4] - '0'; return f ? v : -1; } while (*m && *m != ' ') m++; if (!*m) break; }
    return -1;
}
static void RtStarPrep(const char *cs, const char *dst) {
    g_rtStarN[0] = g_rtActR[0] = 0; g_rtWd = -1; if (upc(dst[0]) != 'L' || upc(dst[1]) != 'P') return;
    scpy(g_rtStarN, RtStarOf(cs), 24); scpy(g_rtActR, RtActive(dst), 24); const char *m = MetGet(dst); if (!*m) m = MetGet(g_apt); g_rtWd = RtWind(m);
}
static bool RtWord(const char *l, const char *w) { const int n = slen(w); while (*l) { int k = 0; while (l[k] && l[k] != ' ') k++; if (k == n) { int i = 0; while (i < n && l[i] == w[i]) i++; if (i == n) return true; } l += k; while (*l == ' ') l++; } return false; }
static void RtStar(RtTok *T, int &nt, const char *dst) {                       // no outro fio: acrescenta os pontos da STAR a T
    if (upc(dst[0]) != 'L' || upc(dst[1]) != 'P') return;
    char path[560]; int k = (int)GetModuleFileNameA(0, path, 260); while (k > 0 && path[k - 1] != '\\') k--; const char *m = "LPPC-Package_*.ese"; for (int i = 0; (path[k + i] = m[i]) != 0; i++) {}
    static SelFind f; char bn[128]; bn[0] = 0; HANDLE h = FindFirstFileA(path, &f); if (h == (HANDLE)(long)-1 || !h) return;
    do { if (scmp(f.name, bn) > 0) scpy(bn, f.name, 128); } while (FindNextFileA(h, &f)); FindClose(h);
    DWORD sz = 0; char *b = bn[0] ? RtRead(bn, sz) : 0; if (!b) return; const char *best = 0; int bs = 0, be = -1, bj = -1;
    for (const char *p = b; *p;) {
        const char *q = p; while (*q && *q != '\n') q++;
        if (istarts(p, "STAR:") && p[9] == ':' && istarts(p + 5, dst)) {
            char rw[6], nm[24]; int i = 0; const char *x = p + 10; for (; x < q && *x != ':'; x++) if (i < 5) rw[i++] = *x; rw[i] = 0; x++; i = 0; bool var = false;
            for (; x < q && *x != ':'; x++) { if (*x == 'x') var = true; if (i < 23) nm[i++] = *x; } nm[i] = 0; x++;
            const bool as = g_rtStarN[0] && ieq(nm, g_rtStarN); bool fp = false; for (int t = 0; t < nt && !fp; t++) fp = ieq(T[t].s, nm);
            if (as || !var) {
                int e = -1, je = -1, j = 0;
                for (const char *y = x; y < q; j++) { char w[12]; int n = 0; while (y < q && *y != ' ' && *y != '\r') { if (n < 11) w[n++] = *y; y++; } w[n] = 0; while (y < q && (*y == ' ' || *y == '\r')) y++; for (int t = nt - 1; t > e; t--) if (scmp(T[t].s, w) == 0) { e = t; je = j; break; } }
                int sc = as ? 1000 : fp ? 900 : e >= 0 ? 100 + e * 4 + (je == 0 ? 30 : 0) : 0;
                if (sc && !as) {
                    if (g_rtActR[0]) { if (RtWord(g_rtActR, rw)) sc += 10; else if (!fp) sc = 0; }
                    else if (g_rtWd >= 0) { int d = stoi(rw) * 10 - g_rtWd; if (d < 0) d = -d; if (d > 180) d = 360 - d; sc += (180 - d) / 20; }
                }
                if (sc > bs) { bs = sc; best = x; be = e; bj = je; }
            }
        }
        p = *q ? q + 1 : q;
    }
    if (best) {
        if (be >= 0) nt = be + 1; int j = 0;
        for (const char *y = best; *y && *y != '\r' && *y != '\n' && nt < RT_MAX; j++) {
            RtTok &t = T[nt]; int n = 0; while (*y > ' ') { if (n < 11) t.s[n++] = *y; y++; } t.s[n] = 0; while (*y == ' ') y++;
            if (j <= bj || n < 2) continue; t.len = n; t.h = RtHash(t.s, n); t.canon = nt; for (int i = 0; i < nt; i++) if (scmp(T[i].s, t.s) == 0) { t.canon = T[i].canon; break; } nt++;
        }
    }
    RtFree(b);
}
