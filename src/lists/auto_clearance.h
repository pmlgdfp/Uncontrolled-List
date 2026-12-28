// ======================================================================
//  v182: Departure List com o CFL e o squawk ja postos (.LFRAUTO liga / desliga)
//  So voos IFR a sair de Faro, no chao, que mais ninguem tem, e so na posicao LPFR_ mais baixa que estiver ligada (DEL, GND, TWR, APP). Uma vez por voo:
//  o que se mudar a mao fica. CFL = FL100, como nas cartas das SID ("climb FL100"; AIP LPFR AD 2.24), ou o RFL se for mais baixo. v187: nas SID de XAPAS e FL060.
//  v187: 1.o ponto do plano = NARTA, BAROK ou BEXAL: sai por ETTOL; OSLAD, AMSEL ou ORTOP: sai por OKARI (notas das cartas das SID). O ponto entra na rota e o EuroScope ja poe a SID.
//  Squawk = codigo livre das gamas sem condicoes do TopSkySSRcodes.txt deste computador (as que o TopSky usa).
// ======================================================================
struct AuR { char cs[12]; unsigned char did; int cf; DWORD t; };     // did: 1 = CFL, 2 = squawk, 4 = ponto da SID; cf = CFL posto aqui
static bool CmProc(const char *b, int n, const char *ap);              // core/local_server.h
static AuR g_au[96]; static bool g_auOn = true;
static int AuRank(const char *cs) { return !cs || !HomeCs(cs) || TmaCs(cs) ? 0 : hasSub(cs, "_DEL") ? 1 : hasSub(cs, "_GND") ? 2 : hasSub(cs, "_TWR") ? 3 : hasSub(cs, "_APP") || hasSub(cs, "_DEP") ? 4 : 0; }
static bool AuMine(CPlugIn *pl) {
    CController me = pl->ControllerMyself(); const int r = me.IsValid() && me.IsController() ? AuRank(me.GetCallsign()) : 0; if (!r) return false;
    for (CController c = pl->ControllerSelectFirst(); c.IsValid(); c = pl->ControllerSelectNext(c)) { const int q = c.IsController() ? AuRank(c.GetCallsign()) : 0; if (q && q < r) return false; } return true;
}
static bool AuUsed(CPlugIn *pl, const char *c) {
    for (CRadarTarget t = pl->RadarTargetSelectFirst(); t.IsValid(); t = pl->RadarTargetSelectNext(t)) if (t.GetPosition().IsValid() && ieq(t.GetPosition().GetSquawk(), c)) return true;
    for (CFlightPlan f = pl->FlightPlanSelectFirst(); f.IsValid(); f = pl->FlightPlanSelectNext(f)) if (ieq(f.GetControllerAssignedData().GetSquawk(), c)) return true;
    for (int i = 0; i < g_nTrf; i++) if (ieq(g_trf[i].sq, c) || ieq(g_trf[i].asq, c)) return true; return false;
}
static bool AuCode(CPlugIn *pl, const char *cs, char *o) {
    static unsigned short R[24][2]; static int n = -1, tot = 0; const auto oct = [](const char *p) { int v = 0; for (int i = 0; i < 4; i++) { if (p[i] < '0' || p[i] > '7') return -1; v = v * 8 + p[i] - '0'; } return v; };
    if (n < 0) {
        n = 0; DWORD z = 0; char *b = RtRead("LPPC\\Plugins\\topsky\\TopSkySSRcodes.txt", z); if (!b) return false; int a = -1, e = -1; bool cnd = false;
        for (const char *p = b;; ) {                                     // uma gama acaba na RANGE seguinte ou no fim; com outra linha qualquer tem condicoes
            const bool end = !*p; if (end || istarts(p, "RANGE:")) { if (a > 0 && e >= a && !cnd && a < 07000 && n < 24) { R[n][0] = (unsigned short)a; R[n][1] = (unsigned short)e; n++; tot += e - a + 1; } if (end) break; a = oct(p + 6); e = p[10] == ':' ? oct(p + 11) : -1; cnd = false; }
            else if (*p != '\r' && *p != '\n' && *p != ' ' && *p != '/') cnd = true; while (*p && *p != '\n') p++; if (*p) p++;
        }
        RtFree(b);
    }
    if (tot < 1) return false; DWORD s = GetTickCount(); for (const char *p = cs; *p; p++) s = s * 31 + (unsigned char)*p; s = s * 1103515245u + 12345u; int k = (int)((s >> 8) % (DWORD)tot);
    for (int t = 0; t < tot; t++, k = (k + 1) % tot) { int q = k, i = 0; while (q > R[i][1] - R[i][0]) { q -= R[i][1] - R[i][0] + 1; i++; } const int v = R[i][0] + q; if (!(v & 077)) continue; for (int j = 0; j < 4; j++) o[j] = (char)('0' + (v >> (9 - 3 * j) & 7)); o[4] = 0; if (!AuUsed(pl, o)) return true; }
    return false;
}
static const char *AuPt(const char *p, int n) {                         // ponto onde acaba a SID que serve este 1.o ponto da rota
    static const char *const T[6] = { "NARTA", "BAROK", "BEXAL", "OSLAD", "AMSEL", "ORTOP" }; int k = 0; while (k < n && p[k] != '/') k++; if (k != 5) return 0;
    for (int i = 0; i < 6; i++) { int j = 0; while (j < 5 && upc(p[j]) == T[i][j]) j++; if (j == 5) return i < 3 ? "ETTOL" : "OKARI"; } return 0;
}
static bool AuRoute(CFlightPlanData &fd) {                               // true = o ponto entrou na rota
    const char *r = fd.GetRoute(), *sn = fd.GetSidName(); if (!r || !fd.IsReceived() || slen(r) > 1400) return false; if (sn && !sn[0]) sn = 0; static char o[1500]; int k = 0;
    for (const char *p = r;;) {                                          // antes do 1.o ponto so pode haver "LPFR/28", velocidade e nivel, DCT ou o nome de uma SID que nao existe
        while (*p == ' ') p++; int n = 0; while (p[n] && p[n] != ' ') n++; if (!n) return false; int dg = 0; for (int i = 1; i < n; i++) if (p[i] >= '0' && p[i] <= '9') dg++;
        const bool ap = n >= 4 && upc(p[0]) == 'L' && upc(p[1]) == 'P' && upc(p[2]) == 'F' && upc(p[3]) == 'R' && (n == 4 || p[4] == '/'), sp = n >= 7 && dg >= n - 2 && (upc(p[0]) == 'N' || upc(p[0]) == 'K' || upc(p[0]) == 'M');
        if (ap || sp) { for (int i = 0; i < n; i++) o[k++] = p[i]; o[k++] = ' '; p += n; continue; }
        if ((n == 3 && ((upc(p[0]) == 'D' && upc(p[1]) == 'C' && upc(p[2]) == 'T') || (upc(p[0]) == 'S' && upc(p[1]) == 'I' && upc(p[2]) == 'D'))) || CmProc(p, n, g_apt)) { p += n; continue; }
        const char *x = AuPt(p, n); if (!x) return false; if (sn) { while (*sn && *sn != 'x') sn++; for (int i = 0; i < 5; i++) if (!sn[0] || upc(sn[i + 1]) != upc(p[i])) return false; }   // ja tem SID (so conta se for uma "ETOL1VxNARTA")
        for (; *x; x++) o[k++] = *x; for (const char *q = " DCT "; *q; q++) o[k++] = *q; for (; *p; p++) o[k++] = *p; o[k] = 0; break;
    }
    return fd.SetRoute(o) && fd.AmendFlightPlan();
}
static void AutoTick(CPlugIn *pl) {                                      // de 5 em 5 segundos
    if (!g_auOn || !AuMine(pl)) return; const DWORD now = GetTickCount(); const CPosition arp = P(ARP_LA, ARP_LO); bool ch = false;
    for (CFlightPlan fp = pl->FlightPlanSelectFirst(); fp.IsValid(); fp = pl->FlightPlanSelectNext(fp)) {
        CFlightPlanData fd = fp.GetFlightPlanData(); const char *pt = fd.GetPlanType(); if (!ieq(fd.GetOrigin(), g_apt) || !pt || (upc(pt[0]) != 'I' && upc(pt[0]) != 'Y')) continue;
        CRadarTarget rt = pl->RadarTargetSelect(fp.GetCallsign()); if (!rt.IsValid() || !rt.GetPosition().IsValid()) continue; CRadarTargetPositionData q = rt.GetPosition(); if (q.GetPressureAltitude() > 400 || q.GetReportedGS() > 40 || arp.DistanceTo(q.GetPosition()) > 4) continue;
        const char *tk = fp.GetTrackingControllerCallsign(); if (!fp.GetTrackingControllerIsMe() && tk && tk[0]) continue;
        AuR *r = 0, *o = &g_au[0]; for (int i = 0; i < 96 && !r; i++) { if (g_au[i].cs[0] && scmp(g_au[i].cs, fp.GetCallsign()) == 0) r = &g_au[i]; else if (!g_au[i].cs[0] || (o->cs[0] && now - g_au[i].t > now - o->t)) o = &g_au[i]; }
        if (!r) { r = o; scpy(r->cs, fp.GetCallsign(), 12); r->did = 0; r->cf = 0; } if (now - r->t > 600000) { r->did = 0; r->cf = 0; } r->t = now;   // saiu e voltou a ligar-se: outra vez
        CFlightPlanControllerAssignedData ad = fp.GetControllerAssignedData();
        if (!(r->did & 4) && AuRoute(fd)) { r->did |= 4; ch = true; }
        { const char *sn = fd.GetSidName(); const bool xa = sn && istarts(sn, "XAPAS"); const int f = fp.GetFinalAltitude(), c = ad.GetClearedAltitude(), m = xa ? 6000 : 10000, w = f > 0 && f < m ? f : m;
          if (!(r->did & 1) ? c == 0 : r->cf > 0 && c == r->cf && w != c && (xa || c == 6000)) { if (ad.SetClearedAltitude(w)) { r->cf = w; ch = true; } } r->did |= 1; }   // depois so muda se a SID passar a ser (ou deixar de ser) de XAPAS e o CFL ainda for o que se pos aqui
        if (!(r->did & 2)) { r->did |= 2; const char *s = ad.GetSquawk(); char c[8]; if ((!s || !s[0] || ieq(s, "0000") || (s[0] && s[1] && s[2] == '0' && s[3] == '0')) && AuCode(pl, fp.GetCallsign(), c) && ad.SetSquawk(c)) ch = true; }
    }
    if (ch) RefreshAllLfr();
}
