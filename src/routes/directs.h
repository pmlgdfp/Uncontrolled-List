// ======================================================================
//  v185: para que ponto vai o aviao de direto, para a rota, a etiqueta, a caixa preta, a Extended Label e a APP Screen se atualizarem sozinhas.
//   . Direto posto no EuroScope por qualquer controlador: e esse, logo, ate o aviao passar o ponto (antes a linha voltava para tras depois de o passar).
//   . Direto dado so por voz: o EuroScope nao o sabe, mas ve-se. Quando o aviao, a direito, deixa de apontar para o proximo ponto da rota e aponta para outro
//     dos seguintes, sempre o mesmo, durante uns 25 s, e para esse que vai. Se depois virar para outro lado, deixa de contar.
//   . Com uma proa dada nao se adivinha nada; so se ao fim de minuto e meio o aviao ja nao a leva (retomou a navegacao e ninguem a apagou).
//  O TopSky mostra o direto no campo AHDG da etiqueta (e o ponto em NPT): nesses dois campos dele, e em DIAS e DMACH quando nao tem valor, entra o que se sabe aqui.
// ======================================================================
static double DtDiff(double a, double b) { double d = a - b; while (d > 180) d -= 360; while (d < -180) d += 360; return d < 0 ? -d : d; }
static double DtTol(double nm) { const double t = 0.7 + 17.0 / (nm < 1 ? 1 : nm); return t > 3 ? 3 : t; }      // graus: 0,7 mais 0,3 NM no ponto
// b[0..m-1] = pontos por onde pode ir; nx = o proximo da rota (-1 = nenhum); a = onde esta
static void DtEval(DtS &s, const TjP *b, int m, int nx, const CPosition &a, DWORD now, bool hold, int hdg) {
    if (s.n && s.la[s.n - 1] == a.m_Latitude && s.lo[s.n - 1] == a.m_Longitude) return; if (s.n && now - s.at[s.n - 1] > 40000) s.n = 0;
    if (s.n == 4) { for (int i = 0; i < 3; i++) { s.la[i] = s.la[i + 1]; s.lo[i] = s.lo[i + 1]; s.at[i] = s.at[i + 1]; } s.n = 3; }
    s.la[s.n] = a.m_Latitude; s.lo[s.n] = a.m_Longitude; s.at[s.n] = now; s.n++; if (s.n < 4 || hold) return;
    const double D = P(s.la[0], s.lo[0]).DirectionTo(a); double w = 0; for (int i = 0; i < 3; i++) { const double d = DtDiff(P(s.la[i], s.lo[i]).DirectionTo(P(s.la[i + 1], s.lo[i + 1])), D); if (d > w) w = d; }
    if (w > 1.5) {
        s.cd[0] = 0; if (s.pt[0]) for (int i = 0; i < m; i++) if (ieq(b[i].n, s.pt)) { const CPosition q = P(b[i].la, b[i].lo); if (a.DistanceTo(q) > 3 && DtDiff(a.DirectionTo(q), P(s.la[2], s.lo[2]).DirectionTo(a)) > 25) s.pt[0] = 0; break; } return;
    }
    if (hdg > 0 && DtDiff(D, hdg) < 12) { s.pt[0] = s.cd[0] = 0; return; }   // leva a proa dada
    int c = -1; double cs = 1e9; for (int i = 0; i < m; i++) { const double d = a.DistanceTo(P(b[i].la, b[i].lo)); if (d < 4 || i == nx) continue; const double e = DtDiff(a.DirectionTo(P(b[i].la, b[i].lo)), D) / DtTol(d); if (e <= 1 && e < cs - 0.15) { cs = e; c = i; } }
    if (s.pt[0]) {                                                       // ja se sabia: continua a ir para la?
        int i = 0; while (i < m && !ieq(b[i].n, s.pt)) i++; const double d = i < m ? a.DistanceTo(P(b[i].la, b[i].lo)) : 0, e = i < m ? DtDiff(a.DirectionTo(P(b[i].la, b[i].lo)), D) : 180;
        if (i < m && (d < 2.5 ? e < 80 : e <= 1.4 * DtTol(d) + 0.5)) { s.bdAt = 0; s.cd[0] = 0; return; }
        if (i < m && e < 90) { if (!s.bdAt) s.bdAt = Nz(now); if (now - s.bdAt < 12000) return; } s.pt[0] = 0; s.bdAt = 0;   // passou-o, ou virou para outro lado
    }
    if (nx >= 0 && nx < m) { const double d = a.DistanceTo(P(b[nx].la, b[nx].lo)), e = DtDiff(a.DirectionTo(P(b[nx].la, b[nx].lo)), D); if (d < 2.5 || e <= 3 || (e < 60 && d * sind(e) < 0.5)) { s.cd[0] = 0; return; } }   // segue a rota
    if (c < 0) { s.cd[0] = 0; return; } if (!ieq(s.cd, b[c].n)) { scpy(s.cd, b[c].n, 12); s.cdAt = now; return; } if (now - s.cdAt >= 9000) { scpy(s.pt, s.cd, 12); s.cd[0] = 0; s.bdAt = 0; RefreshAllLfr(); }
}
static void DtFeed(CPlugIn *pl, CFlightPlan &fp, CRadarTarget &rt) {
    const CPosition a = rt.GetPosition().GetPosition(); const DWORD now = GetTickCount(); DtS *g = DtFind(fp.GetCallsign(), true); if (!g) return; DtS &s = *g; s.seen = now; if (SdOn(fp.GetCallsign())) { s.pt[0] = s.cd[0] = 0; s.n = 0; return; }   // RWY HDG: os primeiros pontos das SID ficam em frente a pista, e parecia ir de direto para la
    CFlightPlanControllerAssignedData ad = fp.GetControllerAssignedData(); const char *dn = ad.GetDirectToPointName(); if (!dn) dn = ""; const int h = ad.GetAssignedHeading();
    if (scmp(s.dn, dn) != 0) { scpy(s.dn, dn, 12); if (dn[0] && now - s.born > 3000) { s.nwAt = Nz(now); RefreshAllLfr(); } s.dMin = 1e9; s.gone = false; s.pt[0] = s.cd[0] = 0; s.n = 0; } if (h != s.hd) { s.hd = h; s.hdAt = now; s.pt[0] = s.cd[0] = 0; s.n = 0; }
    static TjP B[44]; CFlightPlanExtractedRoute er = fp.GetExtractedRoute(); const int n = er.GetPointsNumber();
    if (s.dn[0]) {                                                       // direto do EuroScope: ja o passou?
        if (s.gone) goto look; double la = 0, lo = 0; int i = 0, mi = 0; while (i < n && !ieq(er.GetPointName(i), s.dn)) i++;
        if (i < n) { const CPosition q = er.GetPointPosition(i); la = q.m_Latitude; lo = q.m_Longitude; mi = er.GetPointDistanceInMinutes(i); } else if (!TjFix(pl, s.dn, la, lo)) return;
        const double d = a.DistanceTo(P(la, lo)); if (d < s.dMin) s.dMin = d; const bool bk = s.n > 0 && a.DistanceTo(P(s.la[0], s.lo[0])) > 0.2 && DtDiff(a.DirectionTo(P(la, lo)), P(s.la[0], s.lo[0]).DirectionTo(a)) > 90;
        if ((s.dMin < 3 && d > s.dMin + 0.8 && bk) || (mi < 0 && bk)) { s.gone = true; s.n = 0; RefreshAllLfr(); } else { s.pt[0] = s.cd[0] = 0; DtEval(s, B, 0, -1, a, now, true, 0); return; }
    }
look:;
    int k = er.GetPointsCalculatedIndex(), f, m = 0, nx = -1; if (n < 3 || k < 0) { s.pt[0] = 0; return; } while (k < n - 1 && er.GetPointDistanceInMinutes(k) < 0) k++; f = k > 3 ? k - 3 : 0;
    for (int i = f; i < n - 1 && m < 44; i++) { const CPosition q = er.GetPointPosition(i); if (i == k) nx = m; TjP &p = B[m++]; scpy(p.n, er.GetPointName(i), 12); p.la = q.m_Latitude; p.lo = q.m_Longitude; }
    DtEval(s, B, m, nx, a, now, h > 0 && now - s.hdAt < 90000, h);
}
static int DtNext(const RtCache &c, const Trf &r, double la, double lo) { const char *p = DtPt(r.cs); if (p[0]) for (int i = 0; i < c.n; i++) if (ieq(c.p[i].n, p)) return i; return RtNext(c, r, la, lo); }
static void DtTick(CPlugIn *pl) {                                       // 1 vez por segundo: os do EuroScope ate 350 NM de Faro e, dos outros, os que tem a rota carregada
    const CPosition f = P(ARP_LA, ARP_LO); const DWORD now = GetTickCount(); { bool ch = false; for (int i = 0; i < 300; i++) if (g_dt[i].nwAt && now - g_dt[i].nwAt >= 5000) { g_dt[i].nwAt = 0; ch = true; } if (ch) RefreshAllLfr(); }
    for (CRadarTarget t = pl->RadarTargetSelectFirst(); t.IsValid(); t = pl->RadarTargetSelectNext(t)) {
        CRadarTargetPositionData p = t.GetPosition(); if (!p.IsValid() || p.GetReportedGS() < 100 || p.GetPressureAltitude() < 1000 || f.DistanceTo(p.GetPosition()) > 350) continue;
        CFlightPlan fp = FpOf(pl, t); if (fp.IsValid()) DtFeed(pl, fp, t);
    }
    for (int i = 0; i < RT_N; i++) {
        const RtCache &c = g_rt[i]; if (c.st != 3 || c.n < 3) continue; const Trf *r = TrfFind(c.cs); if (!r || r->gs < 100 || now - r->f[0].t > 90000 || pl->RadarTargetSelect(c.cs).IsValid()) continue;
        DtS *g = DtFind(c.cs, true); if (!g) continue; g->seen = now; static TjP B[44]; const CPosition a = P(r->f[0].la, r->f[0].lo); const int k = RtNext(c, *r, r->f[0].la, r->f[0].lo); int m = 0, nx = -1;
        for (int j = k > 3 ? k - 3 : 0; j < c.n - 1 && m < 44; j++) { if (j == k) nx = m; TjP &p = B[m++]; scpy(p.n, c.p[j].n, 12); p.la = c.p[j].la; p.lo = c.p[j].lo; } DtEval(*g, B, m, nx, a, now, false, 0);
    }
}
// proximo ponto do voo. 0 = o seguinte da rota, 1 = direto posto no EuroScope, 2 = direto visto pelo rumo, 3 = o direto do EuroScope ja passou, segue a rota, 4 = com proa: o ponto onde volta a rota, 5 = ponto da rota de um VFR (routes/vfr.h), 6 = VFR a quem so falta o destino
static int NptOf(CFlightPlan &fp, char *o) {
    const char *cs = fp.GetCallsign(), *p = DtPt(cs), *d = fp.GetControllerAssignedData().GetDirectToPointName(); o[0] = 0; if (p[0]) { scpy(o, p, 12); return 2; }
    const bool g = d && d[0] && DtGone(cs, d), h = fp.GetControllerAssignedData().GetAssignedHeading() > 0 || SdOn(cs); if (d && d[0] && !g && (!h || VcDir(cs))) { if (TgBell() && DtNew(cs)) { o[0] = '{'; o[1] = 0; return 4; } scpy(o, d, 12); return 1; }   // v196: o quadrado (coordenada) tambem nos primeiros 5 s depois de se dar um direto: o voo sai de onde esta
    if (h && TgBell()) { o[0] = '{'; o[1] = 0; return 4; }
    if (h) for (int i = 0; i < g_nVc; i++) if (g_vc[i].rj[0] && scmp(g_vc[i].cs, cs) == 0) { scpy(o, g_vc[i].rj, 12); return 4; } if (d && d[0] && !g) { scpy(o, d, 12); return 1; }
    if (VfIs(fp) && g_msgPl) { CRadarTarget rt = g_msgPl->RadarTargetSelect(cs); VfC *w = VfGet(g_msgPl, fp, rt); if (w && w->n > 2) { if (w->nx >= w->n - 1) return 6; scpy(o, w->p[w->nx].n, 12); return 5; } }   // v193: ponto VFR
    CFlightPlanExtractedRoute er = fp.GetExtractedRoute(); const int n = er.GetPointsNumber(); int k = er.GetPointsCalculatedIndex(); if (g) while (k >= 0 && k < n - 2 && er.GetPointDistanceInMinutes(k) < 0) k++;
    if (k >= 0 && k < n && !ieq(er.GetPointName(k), fp.GetFlightPlanData().GetDestination())) { scpy(o, er.GetPointName(k), 12); if (TgBell() && o[0] >= '0' && o[0] <= '9' && slen(o) >= 7) { o[0] = '{'; o[1] = 0; return 4; } } return g ? 3 : 0;   // v190: coordenadas (37N008W) tambem nao tem nome
}
