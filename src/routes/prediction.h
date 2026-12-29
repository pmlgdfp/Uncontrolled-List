// ======================================================================
//  v182: rota prevista com vetores e diretos (radar, 2nd radar e APP Screen)
//   . vetor fechado: sabe-se onde o aviao vira. E o sitio onde se clica com o vetor do TopSky (clicar na bolinha do aviao, esticar, clicar outra vez).
//   . vetor aberto: so a proa (menu AHDG, ou dada por outro controlador). Supoe-se que a voa 3 minutos; a volta a rota vai a tracejado.
//   . RWY HDG (v224): so a linha na proa da pista, a tracejado, ate 10 minutos, como o TopSky faz com uma proa dada. Sem volta a rota: nao se sabe quando e.
//  O ponto onde volta depende do angulo: ver TjNear. Um direto, dado por quem for, comeca a rota nesse ponto.
// ======================================================================
enum { TJ_MAX = 96, VC_N = 24 };
struct TjP { char n[12]; double la, lo; int min; unsigned char k; };     // k: 0 = ponto da rota, 1 = fim do vetor, 4 = fim suposto, 2 = onde volta a rota, 3 = direto, 5 = RWY HDG; min = minutos ate la (-1 = nao se sabe)
struct VecSt { char cs[12]; int h; double la, lo; bool cl; char rj[12]; };   // rj = ponto onde volta a rota
static VecSt g_vc[VC_N]; static int g_nVc = 0;
static char g_vcCs[12] = ""; static double g_vcLa = 0, g_vcLo = 0; static DWORD g_vcAt = 0;                             // segundo clique do vetor: onde ficou a ponta
static char g_vdCs[12] = ""; static CLfrScreen *g_vdScr = 0; static POINT g_vdPt; static DWORD g_vdAt = 0, g_vdMv = 0;   // vetor a ser esticado agora
// v184: vetor de ensaio: Ctrl + clicar na bolinha de qualquer aviao, mesmo sem o assumir. So desenha neste ecra: nao da nada ao voo nem se ve nos outros controladores
static char g_teCs[12] = ""; static CLfrScreen *g_teScr = 0; static POINT g_tePt; static int g_teSt = 0; static double g_teLa = 0, g_teLo = 0; static DWORD g_teAt = 0, g_teMv = 0; static bool g_teUp = false, g_teUpR = false;   // g_teSt: 1 = a esticar, 2 = desenhado (1 minuto)
// v186: o mesmo vetor, mas a serio (g_teM): num voo assumido da mesmo a proa (ou o direto). g_teF: 0 = radar, 1 = 2nd radar
static bool g_teM = false, g_teHold = false, g_teArm = false; static int g_teF = 0; static POINT g_teDn; static DWORD g_teArmAt = 0; static char g_teNm[12] = "", g_teErr[60] = "";
static bool MineFp(CFlightPlan &f) { const int s = f.GetState(); return f.GetTrackingControllerIsMe() || s == FLIGHT_PLAN_STATE_ASSUMED || s == FLIGHT_PLAN_STATE_TRANSFER_FROM_ME_INITIATED; }   // tambem num segundo EuroScope ligado ao primeiro
static void TeButton(CLfrScreen *s); static bool TeFrom(CLfrScreen *s, const char *cs); static void CvTake(CLfrScreen *s, HDC dc, int f); static void CvEnd(CLfrScreen *s, HDC dc);   // routes/vectors.h
static RECT g_teBt = { 0, 0, 0, 0 };                                    // botao Vector na barra de cima
static void VcDel(int i) { for (; i + 1 < g_nVc; i++) g_vc[i] = g_vc[i + 1]; if (g_nVc > 0) g_nVc--; }
static double VcTrue(CPosition a, double mag) { double v = mag - a.DirectionTo(P(a.m_Latitude + 0.5, a.m_Longitude)); while (v < 0) v += 360; while (v >= 360) v -= 360; return v; }
static void VcGo(CPosition a, double tr, double nm, double &la, double &lo) { la = a.m_Latitude + nm / 60 * sind(tr + 90); lo = a.m_Longitude + nm / 60 * sind(tr) / sind(90.0 - absd(a.m_Latitude)); }
static int VcHdg(CPosition a, CPosition e) { const int h = (int)(a.DirectionTo(e) / 5 + 0.5) * 5 % 360; return h ? h : 360; }
static struct { char cs[12]; bool d; } g_vm[32];                        // o que foi dado por ultimo a cada voo: proa ou direto (d)
static void VcMark(const char *cs, bool d) { static int nx = 0; int i = 0; while (i < 32 && scmp(g_vm[i].cs, cs) != 0) i++; if (i == 32) { i = nx; nx = (nx + 1) % 32; scpy(g_vm[i].cs, cs, 12); } g_vm[i].d = d; }
static bool VcDir(const char *cs) { for (int i = 0; i < 32; i++) if (scmp(g_vm[i].cs, cs) == 0) return g_vm[i].d; return false; }
// v185: para onde vai cada voo (routes/directs.h): pt = direto visto pelo rumo, dn = o que esta no EuroScope, gone = esse ponto ja passou
struct DtS { char cs[12], pt[12], cd[12], dn[12]; double la[4], lo[4], dMin; DWORD at[4], cdAt, bdAt, hdAt, seen, born, nwAt; int n, hd; bool gone; };   // v196: nwAt = quando o direto foi dado
static DtS g_dt[300];
static DtS *DtFind(const char *cs, bool mk) {
    DtS *o = 0; const DWORD now = GetTickCount(); for (int i = 0; i < 300; i++) { DtS &d = g_dt[i]; if (d.cs[0] && scmp(d.cs, cs) == 0) return &d; if (mk && (!o || (o->cs[0] && (!d.cs[0] || now - d.seen > now - o->seen)))) o = &d; }
    if (!mk || (o->cs[0] && now - o->seen < 5000)) return 0; scpy(o->cs, cs, 12); o->pt[0] = o->cd[0] = o->dn[0] = 0; o->dMin = 1e9; o->cdAt = o->bdAt = 0; o->hdAt = o->seen = o->born = now; o->nwAt = 0; o->n = 0; o->hd = 0; o->gone = false; return o;
}
static bool DtNew(const char *cs) { const DtS *d = DtFind(cs, false); return d && d->nwAt && GetTickCount() - d->nwAt < 5000; }   // v196: direto dado ha menos de 5 s
static const char *DtPt(const char *cs) { const DtS *d = DtFind(cs, false); return d && GetTickCount() - d->seen < 90000 ? d->pt : ""; }
static bool DtGone(const char *cs, const char *dn) { const DtS *d = DtFind(cs, false); return d && d->gone && scmp(d->dn, dn) == 0; }
static VecSt *VcSync(CFlightPlan &fp, CRadarTarget &rt) {              // vetor em curso deste voo (0 = sem proa)
    const char *cs = fp.GetCallsign(); int i = 0; while (i < g_nVc && scmp(g_vc[i].cs, cs) != 0) i++; int h = fp.GetControllerAssignedData().GetAssignedHeading(); if (h <= 0) { const char *g = SdAft(cs, false); if (*g) h = stoi(g); }
    if (h <= 0 || (rt.IsValid() && rt.GetPosition().IsValid() && rt.GetPosition().GetReportedGS() < 60) || (VcDir(cs) && fp.GetControllerAssignedData().GetDirectToPointName()[0])) { if (i < g_nVc) VcDel(i); return 0; } if (!rt.IsValid() || !rt.GetPosition().IsValid()) return 0;
    const CPosition a = rt.GetPosition().GetPosition(); int gs = rt.GetPosition().GetReportedGS(); if (gs < 90) gs = 90; const double tr = VcTrue(a, h);
    const bool ck = g_vcAt && GetTickCount() - g_vcAt < 4000 && scmp(g_vcCs, cs) == 0; if (i < g_nVc && (g_vc[i].h != h || ck)) { VcDel(i); i = g_nVc; }
    if (i >= g_nVc) {                                                    // proa nova
        if (g_nVc == VC_N) VcDel(0); i = g_nVc++; VecSt &v = g_vc[i]; scpy(v.cs, cs, 12); v.h = h; v.cl = false; v.rj[0] = 0; VcGo(a, tr, gs / 20.0, v.la, v.lo);
        if (ck) { const CPosition q = P(g_vcLa, g_vcLo); double d = a.DirectionTo(q) - h; while (d > 180) d -= 360; while (d < -180) d += 360; g_vcAt = 0; if (absd(d) <= 6 && a.DistanceTo(q) > 0.3) { v.la = g_vcLa; v.lo = g_vcLo; v.cl = true; char t[40]; int k = 0; const int q3[3] = { h, (int)(v.la * 10000 + (v.la < 0 ? -.5 : .5)), (int)(v.lo * 10000 + (v.lo < 0 ? -.5 : .5)) }; for (int j = 0; j < 3; j++) { if (j) t[k++] = '/'; int u = q3[j]; if (u < 0) { t[k++] = '-'; u = -u; } k += itos(u, t + k); } t[k] = 0; if (MineFp(fp)) KvSet(KvCs('V', cs), t); } }
        else if (const char *p = KvGet(KvCs('V', cs))) if (stoi(p) == h) {   // v190: esticado por outro controlador: o fim do vetor veio dele
            int q3[3] = { 0, 0, 0 }; for (int j = 0; j < 3; j++) { const bool g = *p == '-'; if (g) p++; q3[j] = g ? -stoi(p) : stoi(p); while (*p && *p != '/') p++; if (*p) p++; } const CPosition q = P(q3[1] / 10000.0, q3[2] / 10000.0);
            double d = a.DirectionTo(q) - h; while (d > 180) d -= 360; while (d < -180) d += 360; if (absd(d) <= 12 && a.DistanceTo(q) > 0.3 && a.DistanceTo(q) < 200) { v.la = q.m_Latitude; v.lo = q.m_Longitude; v.cl = true; }
        }
    }
    VecSt &v = g_vc[i]; const double cl = sind(90.0 - absd(a.m_Latitude)), al = (v.la - a.m_Latitude) * 60 * sind(tr + 90) + (v.lo - a.m_Longitude) * 60 * cl * sind(tr);
    if (al < gs / 60.0) { v.cl = false; VcGo(a, tr, gs / 60.0, v.la, v.lo); }   // ja passou o fim e continua com a proa: o fim anda um minuto a frente do aviao
    return &v;
}
static void VcTick(CPlugIn *pl) {                                       // 1 vez por segundo: proas dos voos assumidos
    for (int i = g_nVc - 1; i >= 0; i--) if (!pl->FlightPlanSelect(g_vc[i].cs).IsValid()) VcDel(i);
    for (CFlightPlan fp = pl->FlightPlanSelectFirst(); fp.IsValid(); fp = pl->FlightPlanSelectNext(fp)) if (MineFp(fp) && fp.GetControllerAssignedData().GetAssignedHeading() > 0) { CRadarTarget rt = pl->RadarTargetSelect(fp.GetCallsign()); VcSync(fp, rt); }
}
static bool TjFix(CPlugIn *pl, const char *nm, double &la, double &lo) {   // coordenadas de um ponto do sector (os ultimos 12 ficam guardados)
    static struct { char n[12]; double la, lo; bool ok; } C[12]; static int nx = 0; for (int i = 0; i < 12; i++) if (C[i].n[0] && ieq(C[i].n, nm)) { la = C[i].la; lo = C[i].lo; return C[i].ok; }
    const int k = nx; nx = (nx + 1) % 12; scpy(C[k].n, nm, 12); C[k].ok = false; const int T[3] = { SECTOR_ELEMENT_FIX, SECTOR_ELEMENT_VOR, SECTOR_ELEMENT_NDB }; pl->SelectActiveSectorfile();
    for (int t = 0; t < 3; t++) for (CSectorElement e = pl->SectorFileElementSelectFirst(T[t]); e.IsValid(); e = pl->SectorFileElementSelectNext(e, T[t])) if (ieq(e.GetName(), nm)) { CPosition p; if (!e.GetPosition(&p, 0)) continue; C[k].la = la = p.m_Latitude; C[k].lo = lo = p.m_Longitude; C[k].ok = true; return true; }
    return false;
}
// serve e outro a 122 ja nao: liga ao seguinte). Se nenhum servir, o de menor viragem. O aeroporto (o ultimo) so se nao houver outro
static int TjNear(const TjP *b, int n, double la, double lo, const CPosition &a) {
    int j = 0; double m = -2; const int e = n > 1 ? n - 1 : n; const double c = sind(90.0 - absd(la)), vx = (lo - a.m_Longitude) * c, vy = la - a.m_Latitude, v = TrfSqrt(vx * vx + vy * vy);
    for (int i = 0; i < e; i++) { const double wx = (b[i].lo - lo) * c, wy = b[i].la - la, w = TrfSqrt(wx * wx + wy * wy), q = v > 1e-6 && w > 0.005 ? (vx * wx + vy * wy) / (v * w) : 1; if (q >= -0.17365) return i; if (q > m) { m = q; j = i; } }   // -0,17365 = cosseno de 100 graus
    return j;
}
// v187: horas quando o vetor ou o direto muda a rota. Antes contava a velocidade de agora ate ao ponto; agora a que o aviao vai tendo: a descer, 3 graus ate ao destino e os limites do AIP
// (ENR 1.5: 280 kt abaixo de FL245, 250 de FL100, 220 de FL070, 200 de 4000 ft, 180 no IF e 160 a 4 NM); a subir acelera ate ao RFL; nivelado fica a de agora.
struct TjV { double h, gs, ia, tot, rc, rfl, s, t; };                    // altitude, velocidade no solo e indicada de agora, milhas ate ao destino, razao de subida (0 = nao sobe), RFL; s, t = milhas e minutos ja contados
static double TjSr(double h) { const double r = 1 - 6.8756e-6 * (h < 0 ? 0 : h > 41000 ? 41000 : h); return r * r * IsPw(r, 0.1279); }
static double TjGo(TjV &v, double to) {                                  // minutos ate a milha "to"
    while (v.s < to - 1e-6) {
        const double ds = to - v.s > 1 ? 1 : to - v.s, x = v.s + ds / 2, lf = v.tot - x, up = v.h + v.rc * v.t, hc = v.rc > 0 && up > v.rfl ? v.rfl : up; double hd = lf * 318, g = v.gs; if (hd < v.h - 420 * x) hd = v.h - 420 * x;
        const bool dn = hd < hc; if (dn || v.rc > 0) {
            const double h = dn ? hd : hc; double i = v.rc > 0 ? (h < 10000 ? 250 : 290) : v.ia; if (dn) { const double l = h > 24500 ? 999 : h > 10000 ? 280 : h > 7000 ? 250 : h > 4000 ? 220 : 200; if (i > l) i = l; if (lf < 11 && i > 180) i = 180; if (lf < 5 && i > 150) i = 150; }
            g = i / TjSr(h); const double m = v.rc > 0 ? v.gs + 20 + 60 * v.t : v.gs; if (g > m) g = m; if (g > 460 && g > v.gs) g = 460;
        }
        if (g < 90) g = v.gs < 90 ? v.gs : 90; v.t += ds / g * 60; v.s += ds;
    }
    return v.t;
}
static int TjBuild(CPlugIn *pl, CFlightPlan &fp, CRadarTarget &rt, TjP *o, int mx, const CPosition *ve = 0, bool raw = false) {   // ve = ponta do vetor que esta a ser esticado; raw = so os pontos que faltam, sem vetor nem direto
    static TjP B[TJ_MAX]; int nb = 0; if (!fp.IsValid() || !rt.IsValid() || !rt.GetPosition().IsValid()) return 0;
    const CPosition a = rt.GetPosition().GetPosition(); const int gs = rt.GetPosition().GetReportedGS(); const char *cs = fp.GetCallsign(); CFlightPlanExtractedRoute er = fp.GetExtractedRoute(); const int n = er.GetPointsNumber();
    if (const int rh = ve || raw ? 0 : SdDir(cs)) { int m = 0; for (; m < 2 && m < mx; m++) { TjP &t = o[m]; scpy(t.n, m ? "RWY HDG" : "", 12); VcGo(a, VcTrue(a, rh), (gs < 160 ? 200 : gs) / 60.0 * 5 * (m + 1), t.la, t.lo); t.min = gs >= 40 ? 5 * (m + 1) : -1; t.k = 5; } return m; }
    int k0 = er.GetPointsAssignedIndex(), k2 = k0; if (k0 < 0 || k0 >= n) { k0 = er.GetPointsCalculatedIndex(); if (k0 < 0 || k0 >= n) k0 = 0; k2 = k0 + 1; } int k = k0; while (k < n && er.GetPointDistanceInMinutes(k) < 0) k++; if (k >= n) k = k2 < n ? k2 : k0;   // os que ja passou ficam de fora
    if (n - k <= 1 && n - k2 > 1) k = k2;                                // sem tempos do EuroScope: conta a partir do troco onde vai
    const char *di = ve || raw ? "" : DtPt(cs); if (di[0]) { int x = 0; while (x < n && !ieq(er.GetPointName(x), di)) x++; if (x < n) k = x; }   // v185: voa de direto para este
    for (; k < n && nb < TJ_MAX; k++) { const CPosition q = er.GetPointPosition(k); TjP &p = B[nb++]; scpy(p.n, er.GetPointName(k), 12); p.la = q.m_Latitude; p.lo = q.m_Longitude; p.min = er.GetPointDistanceInMinutes(k); p.k = 0; }
    if (VfC *w = VfGet(pl, fp, rt); w && w->n > 2) {                     // v193: VFR, pelos pontos de reporte do plano de voo
        int x = w->nx; const char *dd = di[0] ? di : ve || raw ? "" : fp.GetControllerAssignedData().GetDirectToPointName(); if (dd && dd[0]) for (int i = x; i < w->n; i++) if (ieq(w->p[i].n, dd)) { x = i; break; }
        const bool bk = VfBack(*w, x); nb = 0; for (int i = x; i < w->n && nb < TJ_MAX && (i == x || bk || !VfBack(*w, i)); i++) { TjP &p = B[nb++]; scpy(p.n, w->p[i].n, 12); p.la = w->p[i].la; p.lo = w->p[i].lo; p.min = -1; p.k = 0; }
    } else if (nb <= 1) {                                                // so ficava uma linha para o destino: a rota da rede, com a STAR, se tiver mais pontos
        Trf *r = TrfFind(cs); RtCache *c = r ? RtGet(*r, 1) : 0; if (c && c->st == 3) { int x = RtNext(*c, *r, a.m_Latitude, a.m_Longitude); if (c->n - x > nb) for (nb = 0; x < c->n && nb < TJ_MAX; x++) { TjP &p = B[nb++]; scpy(p.n, c->p[x].n, 12); p.la = c->p[x].la; p.lo = c->p[x].lo; p.min = -1; p.k = 0; } }
    }
    VecSt *v = ve || raw || di[0] ? 0 : VcSync(fp, rt); const char *dn = fp.GetControllerAssignedData().GetDirectToPointName(); if (!dn || !*dn) dn = SdAft(cs, true); int m = 0, j = 0; if (di[0]) dn = di; else if (dn && DtGone(cs, dn)) dn = 0;
    if (ve || v) { TjP &t = o[m++]; t.n[0] = 0; t.la = ve ? ve->m_Latitude : v->la; t.lo = ve ? ve->m_Longitude : v->lo; t.min = -1; t.k = ve || v->cl ? 1 : 4; if (nb) { j = TjNear(B, nb, t.la, t.lo, a); B[j].k = 2; if (!ve) scpy(v->rj, B[j].n, 12); } }
    else if (dn && dn[0] && !raw) {
        while (j < nb && !ieq(B[j].n, dn)) j++; if (j < nb) B[j].k = 3;
        else { j = 0; double la, lo; if (TjFix(pl, dn, la, lo)) { TjP &t = o[m++]; scpy(t.n, dn, 12); t.la = la; t.lo = lo; t.min = -1; t.k = 3; if (nb) { j = TjNear(B, nb, la, lo, a); B[j].k = 2; } } }
    }
    const int mk = m; const bool ch = mk > 0 || j > 0 || di[0]; for (int i = j; i < nb && m < mx; i++) o[m++] = B[i];
    double la = a.m_Latitude, lo = a.m_Longitude, d = 0; int ba = -1, b0 = 0; TjV w; w.h = rt.GetPosition().GetPressureAltitude(); w.gs = gs; w.ia = gs * TjSr(w.h); w.tot = w.s = w.t = 0; w.rfl = fp.GetFinalAltitude();
    { const int vs = rt.GetVerticalSpeed(); w.rc = vs > 400 && w.h < w.rfl - 800 ? (vs > 2200 ? 2200 : vs) : 0; } for (int i = 0; i < m; i++) w.tot += i ? RtNm(o[i - 1].la, o[i - 1].lo, o[i].la, o[i].lo) : RtNm(la, lo, o[i].la, o[i].lo);
    for (int i = 0; i < m; i++) {                                        // horas: as do EuroScope; no que o vetor ou o direto muda, pela distancia e pela velocidade que o aviao vai tendo
        d += RtNm(la, lo, o[i].la, o[i].lo); la = o[i].la; lo = o[i].lo; const int by = gs >= 40 ? (int)(TjGo(w, d) + 0.5) : -1, es = i >= mk ? o[i].min : -1;
        if (!ch) { if (o[i].min < 0) o[i].min = by; } else if (es >= 0 && ba >= 0) o[i].min = ba + es - b0; else { o[i].min = by; if (es >= 0 && by >= 0) { ba = by; b0 = es; } }
    }
    return m;
}
