// ======================================================================
//  v193: rota dos VFR pelos pontos de reporte (ALBUF, LOULE, TAVIR...), que so estao no sector: o EuroScope e o NavData nao os conhecem e a rota ficava uma linha para o destino.
//   . sao lidos do sector ativo; um nome por inteiro (ALBUFEIRA, TAVIRA, VILAMOURA) da o ponto de 5 letras correspondente.
//   . passou o ponto (por cima, ou ao lado ate 1,5 NM): o proximo e logo o seguinte. Se cortar caminho, conta o troco por onde vai e para que lado voa.
//   . os que ja passou nao se desenham: na ida so aparece a ida; a volta pelos mesmos pontos aparece quando ele virar.
//   . fora do alcance do EuroScope (routes/route.h) valem os mesmos pontos.
// ======================================================================
static void SpLoad() {                                                    // fio principal; nunca com o calculo de uma rota a correr
    static bool slow = false; const DWORD now = GetTickCount(); CPlugIn *pl = g_msgPl; if (!pl || g_rtBusy || (g_nSp && (slow || now - g_spAt < 600000)) || (!g_nSp && g_spAt && now - g_spAt < 5000)) return;
    if (!g_sp && !(g_sp = (SecP *)HeapAlloc(GetProcessHeap(), 0, sizeof(SecP) * SP_MAX))) return; g_spAt = Nz(now); g_nSp = 0; pl->SelectActiveSectorfile(); const int T[3] = { SECTOR_ELEMENT_FIX, SECTOR_ELEMENT_VOR, SECTOR_ELEMENT_NDB };
    for (int t = 0; t < 3; t++) for (CSectorElement e = pl->SectorFileElementSelectFirst(T[t]); e.IsValid() && g_nSp < SP_MAX; e = pl->SectorFileElementSelectNext(e, T[t])) {
        const char *n = e.GetName(); CPosition p; const int l = n ? slen(n) : 0; if (l < 2 || l > 11 || !e.GetPosition(&p, 0)) continue; SecP &s = g_sp[g_nSp++]; for (int i = 0; i <= l; i++) s.n[i] = upc(n[i]); s.la = p.m_Latitude; s.lo = p.m_Longitude;
    }
    slow = GetTickCount() - now > 200;
}
static bool VfPlace(const char *w, const char *n) {                      // nome da terra por inteiro -> ponto de 5 letras
    static const char *const A[][2] = { { "VILAMOURA", "VLMRA" }, { "PORTIMAO", "PTMAO" }, { "LISBOA", "LSBOA" } }; for (int i = 0; i < 3; i++) if (scmp(w, A[i][0]) == 0) return scmp(n, A[i][1]) == 0;
    int i = 0; for (; w[i]; i++) if (w[i] < 'A' || w[i] > 'Z') return false; if (i < 6 || slen(n) != 5) return false; for (i = 0; i < 5; i++) if (w[i] != n[i]) return false; return true;
}
enum { VF_N = 24, VF_P = 28 };
struct VfC { char cs[12]; DWORD key, t; int n, nx, cd; double dm, rLa, rLo; RtPt p[VF_P]; };   // nx = proximo ponto; cd = a confirmar; dm = o mais perto que esteve dele; r = sitio da ultima conta
static VfC g_vf[VF_N];
static bool VfIs(CFlightPlan &fp) { const char *t = fp.GetFlightPlanData().GetPlanType(); return t && upc(t[0]) == 'V'; }
static void VfAdd(VfC &c, const char *n, double la, double lo) { if (c.n >= VF_P || (c.n && scmp(c.p[c.n - 1].n, n) == 0)) return; scpy(c.p[c.n].n, n, 12); c.p[c.n].la = la; c.p[c.n].lo = lo; c.n++; }
static bool VfEr(CFlightPlanExtractedRoute &er, const char *n, double &la, double &lo) { const int m = er.GetPointsNumber(); for (int i = 0; i < m; i++) if (ieq(er.GetPointName(i), n)) { const CPosition q = er.GetPointPosition(i); la = q.m_Latitude; lo = q.m_Longitude; return true; } return false; }
static bool VfAp(CPlugIn *pl, CFlightPlanExtractedRoute &er, const char *n, double &la, double &lo) {   // aeroporto
    if (!n[0]) return false; if (VfEr(er, n, la, lo)) return true; pl->SelectActiveSectorfile();
    for (CSectorElement e = pl->SectorFileElementSelectFirst(SECTOR_ELEMENT_AIRPORT); e.IsValid(); e = pl->SectorFileElementSelectNext(e, SECTOR_ELEMENT_AIRPORT)) if (ieq(e.GetName(), n)) { CPosition p; if (!e.GetPosition(&p, 0)) return false; la = p.m_Latitude; lo = p.m_Longitude; return true; } return false;
}
static int VfLeg(const VfC &c, double la, double lo, double vx, double vy, int from) {   // fim do troco onde vai, a partir do ponto from; um troco para o lado contrario conta mais 3 NM
    const double cl = sind(90.0 - absd(la)); int nx = from; double m = 1e18; bool ov = false;
    for (int k = from - 1; k + 1 < c.n; k++) {
        const double ax = (c.p[k].lo - lo) * cl * 60, ay = (c.p[k].la - la) * 60, dx = (c.p[k + 1].lo - c.p[k].lo) * cl * 60, dy = (c.p[k + 1].la - c.p[k].la) * 60, l2 = dx * dx + dy * dy, t = l2 > 0 ? -(ax * dx + ay * dy) / l2 : 0, q = t < 0 ? 0 : t > 1 ? 1 : t, x = ax + q * dx, y = ay + q * dy;
        double d = TrfSqrt(x * x + y * y); if (dx * vx + dy * vy < 0) d += 3; if (d < m - 0.05) { m = d; nx = k + 1; ov = t > 1; }
    }
    return ov && nx + 1 < c.n ? nx + 1 : nx;
}
static VfC *VfGet(CPlugIn *pl, CFlightPlan &fp, CRadarTarget &rt) {      // rota de um VFR (0 = nao e VFR, ou ainda nao ha sector)
    if (!fp.IsValid() || !rt.IsValid() || !rt.GetPosition().IsValid() || !VfIs(fp)) return 0; CFlightPlanData fd = fp.GetFlightPlanData(); const char *cs = fp.GetCallsign(), *r = fd.GetRoute(); static char R[640]; scpy(R, r ? r : "", 640); r = R; char dep[6], dst[6]; scpy(dep, fd.GetOrigin(), 5); scpy(dst, fd.GetDestination(), 5);
    const DWORD key = RtHash(r, slen(r)) ^ RtHash(dep, slen(dep)) * 31 ^ RtHash(dst, slen(dst)) * 131, now = GetTickCount(); VfC *o = 0; for (int i = 0; i < VF_N && !o; i++) if (scmp(g_vf[i].cs, cs) == 0) o = &g_vf[i]; if (o && o->key == key) { o->t = now; return o; }
    SpLoad(); if (!g_nSp) return 0; if (!o) { o = &g_vf[0]; for (int i = 0; i < VF_N && o->cs[0]; i++) if (!g_vf[i].cs[0] || now - g_vf[i].t > now - o->t) o = &g_vf[i]; }
    VfC &c = *o; scpy(c.cs, cs, 12); c.key = key; c.t = now; c.n = c.cd = 0; c.nx = 1; c.dm = 1e9; CFlightPlanExtractedRoute er = fp.GetExtractedRoute(); double la = 0, lo = 0; if (VfAp(pl, er, dep, la, lo)) VfAdd(c, dep, la, lo); else { const CPosition a = rt.GetPosition().GetPosition(); VfAdd(c, "", a.m_Latitude, a.m_Longitude); }
    for (const char *p = r; *p && c.n < VF_P - 1;) {
        while (*p == ' ' || *p == '.' || *p == '+' || *p == ',' || *p == '-') p++; char s[12]; int k = 0; bool cut = false, big = false; while (*p && *p != ' ' && *p != '.' && *p != ',' && *p != '-') { if (*p == '/') cut = true; if (!cut) { if (k < 11) s[k++] = upc(*p); else big = true; } p++; } s[k] = 0;
        if (k < 2 || big || scmp(s, "DCT") == 0 || scmp(s, "VFR") == 0 || scmp(s, "IFR") == 0 || ieq(s, dep) || ieq(s, dst)) continue; if (RtCoord(s, la, lo)) { VfAdd(c, s, la, lo); continue; }
        const RtPt &b = c.p[c.n - 1]; double m = 300; const char *nm = 0; for (int w = 0; w < 2 && !nm; w++) for (int i = 0; i < g_nSp; i++) if (w ? VfPlace(s, g_sp[i].n) : scmp(s, g_sp[i].n) == 0) { const double d = RtNm(b.la, b.lo, g_sp[i].la, g_sp[i].lo); if (d < m) { m = d; nm = g_sp[i].n; la = g_sp[i].la; lo = g_sp[i].lo; } }
        if (nm) VfAdd(c, nm, la, lo); else if (VfEr(er, s, la, lo)) VfAdd(c, s, la, lo);
    }
    if (VfAp(pl, er, dst, la, lo)) VfAdd(c, dst, la, lo); const CPosition a = rt.GetPosition().GetPosition(); c.rLa = a.m_Latitude; c.rLo = a.m_Longitude;
    if (c.n > 2 && rt.GetPosition().GetReportedGS() >= 40 && RtNm(c.rLa, c.rLo, c.p[0].la, c.p[0].lo) > 4) { const double tr = rt.GetTrackHeading(); c.nx = VfLeg(c, c.rLa, c.rLo, sind(tr), sind(tr + 90), 1); } return o;   // ja vinha a voar
}
// o ponto i ja e a volta: um dos que passou, ou o mesmo troco ao contrario
static bool VfBack(const VfC &c, int i) { for (int j = 1; j < i; j++) if ((j < c.nx && scmp(c.p[j].n, c.p[i].n) == 0) || (scmp(c.p[j - 1].n, c.p[i].n) == 0 && scmp(c.p[j].n, c.p[i - 1].n) == 0)) return true; return false; }
static void VfTick(CPlugIn *pl) {                                       // 1 vez por segundo
    for (CRadarTarget t = pl->RadarTargetSelectFirst(); t.IsValid(); t = pl->RadarTargetSelectNext(t)) {
        if (!t.GetPosition().IsValid()) continue; CFlightPlan fp = FpOf(pl, t); VfC *w = VfGet(pl, fp, t); if (!w || w->n < 3 || w->nx >= w->n - 1 || t.GetPosition().GetReportedGS() < 40) continue;
        VfC &c = *w; const CPosition a = t.GetPosition().GetPosition(); const double la = a.m_Latitude, lo = a.m_Longitude; const int o = c.nx; const char *dn = fp.GetControllerAssignedData().GetDirectToPointName();
        if (dn && dn[0]) for (int i = c.nx; i < c.n; i++) if (ieq(c.p[i].n, dn)) { if (i > c.nx) { c.nx = i; c.dm = 1e9; c.cd = 0; } break; }   // direto dado
        const double d = RtNm(la, lo, c.p[c.nx].la, c.p[c.nx].lo); if (d < c.dm) c.dm = d;
        if (c.nx < c.n - 1 && (d < 0.6 || (c.dm < 1.5 && d > c.dm + 0.2))) { c.nx++; c.dm = 1e9; c.cd = 0; c.rLa = la; c.rLo = lo; }   // passou-o
        else if (RtNm(la, lo, c.rLa, c.rLo) >= 1.2) {                    // de 1,2 em 1,2 NM (uma volta sobre um ponto nao conta): por que troco vai
            const double vx = (lo - c.rLo) * sind(90.0 - absd(la)), vy = la - c.rLa; c.rLa = la; c.rLo = lo;
            if (c.nx > 1 || RtNm(la, lo, c.p[0].la, c.p[0].lo) > 5) { const int k = VfLeg(c, la, lo, vx, vy, c.nx); if (k <= c.nx) c.cd = 0; else if (c.cd && k >= c.cd) { c.nx = k; c.dm = 1e9; c.cd = 0; } else c.cd = k; }
        }
        if (c.nx != o) RefreshAllLfr();
    }
}
struct VsE { char cs[12]; DWORD see, on, t; }; static VsE g_vs[24];
static VsE &VsGet(const char *cs) { const DWORD n = GetTickCount(); int o = 0; for (int i = 0; i < 24; i++) { if (scmp(g_vs[i].cs, cs) == 0) { g_vs[i].t = n; return g_vs[i]; } if (n - g_vs[i].t > n - g_vs[o].t) o = i; } VsE &e = g_vs[o]; scpy(e.cs, cs, 12); e.see = e.on = 0; e.t = n; return e; }
static int g_vsN = 0;                                                    // as etiquetas estao mesmo a ser pedidas de segundo a segundo? So depois de se ver isso 8 vezes e que a falta de uma quer dizer alguma coisa
static void VsDraw(const char *cs) {                                     // etiqueta deste voo desenhada agora
    static char c0[12] = ""; static DWORD t0 = 0; const DWORD n = GetTickCount(), d = n - t0; if (g_vsN < 8) { if (scmp(cs, c0) == 0) { if (d > 300) { if (d < 3000) g_vsN++; t0 = n; } } else if (!t0 || d > 8000) { scpy(c0, cs, 12); t0 = Nz(n); } }
    for (int i = 0; i < 24; i++) if (g_vs[i].cs[0] == cs[0] && scmp(g_vs[i].cs, cs) == 0) { g_vs[i].see = Nz(n); return; }
}
static bool VsLost(const char *cs, bool on) {                            // on = esta dentro do mapa. true = ha 15 s que devia estar a vista e nao esta
    static DWORD last = 0; const DWORD n = GetTickCount(); if (n - last > 3000) for (int i = 0; i < 24; i++) g_vs[i].on = 0; last = n; VsE &e = VsGet(cs); if (!on) { e.on = 0; return false; } if (!e.on) e.on = Nz(n); return g_vsN >= 8 && n - e.on > 15000 && (!e.see || n - e.see > 15000);
}
