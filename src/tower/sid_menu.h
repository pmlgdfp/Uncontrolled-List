// ======================================================================
//  v222: clicar na SID de uma partida (DEP Sequence e RWY Sequence) abre uma lista: as SID da pista de partida, RWY HDG e "Edit route..."; clicar no destino abre logo o plano de voo do EuroScope,
//  onde se muda a rota. No radar de solo a rota nao se ve: por isso vem escrita no texto do rato.
//   RWY HDG: a calha diz RWY HDG em vez da SID, em todos os que tem o plugin (chave H<voo>, core/shared_values.h), e a proa da pista fica dada no EuroScope, para quem nao o tem.
//   Acaba quando se escolhe uma SID (aqui ou noutra lista), quando muda a pista de partida ou depois de descolar.
// ======================================================================
struct SdIt { char n[16], v[16], r[4]; bool in; }; enum { SD_MAX = 90 }; static SdIt g_sd[SD_MAX]; static int g_nSd = 0; static char g_sdCs[12] = "";   // nome no EuroScope, nome no AIP, pista
struct SdHd { char cs[12], w[24], rw[4]; int h; }; static SdHd g_sdH[24];   // voos com RWY HDG: a SID que estava escrita na rota, a pista e a proa
static void SdAdd(const char *n, const char *r) {                        // as "SOTEX2VxELVAR" do sector sao a SOTEX2V
    if (g_nSd >= SD_MAX || !n || !*n || slen(n) > 15) return; const char *v = ProcName(n); for (int i = 0; i < g_nSd; i++) if (ieq(g_sd[i].v, v) && ieq(g_sd[i].r, r)) { if (ieq(n, ProcBase(n))) scpy(g_sd[i].n, n, 16); return; }
    SdIt &d = g_sd[g_nSd++]; scpy(d.n, n, 16); scpy(d.v, v, 16); scpy(d.r, r, 4); d.in = false;
}
static void SdList(CPlugIn *pl, const char *ap, const char *rw) {       // o .ese diz o que e SID e o que e STAR; do EuroScope vem as que estao carregadas. Sem .ese: a SID comeca ao pe do aeroporto e acaba longe
    g_nSd = 0; char bn[128]; DWORD z = 0; char *t = SuNewest("LPPC-Package_*.ese", bn) ? RtRead(bn, z) : 0;
    if (t) {
        t[z] = 0; char k[16]; int j = 0; for (const char *q = "SID:"; *q; q++) k[j++] = *q; for (const char *q = ap; *q && j < 10; q++) k[j++] = upc(*q); k[j++] = ':'; k[j] = 0;
        for (const char *p = t; *p; p = TmNext(p)) if (TmKey(p, k)) { char r[6], n[20]; TmFld(p, 2, r, 6); if (rw[0] && !ieq(r, rw)) continue; TmFld(p, 3, n, 20); SdAdd(n, r); } RtFree(t);
    }
    const CPosition a = P(ARP_LA, ARP_LO); int hit = 0, any = 0;
    for (int w = 0; w < 2; w++) {
        for (CSectorElement e = pl->SectorFileElementSelectFirst(SECTOR_ELEMENT_SIDS_STARS); e.IsValid(); e = pl->SectorFileElementSelectNext(e, SECTOR_ELEMENT_SIDS_STARS)) {
            const char *q = e.GetAirportName(), *x = e.GetRunwayName(0), *n = e.GetName(); if (!q || !x || !n || !istarts(q, ap) || (rw[0] && !ieq(x, rw))) continue; any++;
            if (!w) { const char *v = ProcName(n); for (int i = 0; i < g_nSd; i++) if (ieq(g_sd[i].v, v) && ieq(g_sd[i].r, x)) { g_sd[i].in = true; hit++; } continue; }
            CPosition f, l, p; if (!e.GetPosition(&f, 0)) continue; l = f; for (int i = 1; i < 80 && e.GetPosition(&p, i); i++) l = p; if (a.DistanceTo(f) <= a.DistanceTo(l)) SdAdd(n, x);
        }
        if (hit) { int k = 0; for (int i = 0; i < g_nSd; i++) if (g_sd[i].in) g_sd[k++] = g_sd[i]; g_nSd = k; } if (w || hit || !any) break; g_nSd = 0;      // nenhuma bate certo: o .ese da pasta nao e o que esta aberto
    }
    for (int i = 1; i < g_nSd; i++) for (int j = i; j > 0 && scmp(g_sd[j - 1].v, g_sd[j].v) > 0; j--) { const SdIt q = g_sd[j]; g_sd[j] = g_sd[j - 1]; g_sd[j - 1] = q; }
}
static void SdMenu(CPlugIn *pl, RECT a, const char *cs) {
    CFlightPlan f = pl->FlightPlanSelect(cs); if (!f.IsValid()) return; CFlightPlanData d = f.GetFlightPlanData(); const char *o = d.GetOrigin(), *r = d.GetDepartureRwy(); char ap[6], rw[4], c[16]; scpy(ap, o && *o ? o : g_apt, 6); scpy(rw, r ? r : "", 4);
    scpy(g_sdCs, cs, 12); SdList(pl, ap, rw); scpy(c, ProcName(d.GetSidName()), 16); const bool h = SdOn(cs), fx = g_nSd > 0; pl->OpenPopupList(a, "SID", rw[0] ? 1 : 2);
    for (int i = 0; i < g_nSd; i++) pl->AddPopupListElement(g_sd[i].v, rw[0] ? "" : g_sd[i].r, 7220, !h && ieq(g_sd[i].v, c), POPUP_ELEMENT_NO_CHECKBOX, false, false);
    pl->AddPopupListElement("RWY HDG", "", 7220, h, POPUP_ELEMENT_NO_CHECKBOX, false, fx); pl->AddPopupListElement("Edit route...", "", 7220, false, POPUP_ELEMENT_NO_CHECKBOX, false, fx);
}
static int SdCrs(CPlugIn *pl, const char *ap, const char *rw) {          // proa da pista, como esta no sector
    if (ap && *ap && rw && *rw) for (CSectorElement e = pl->SectorFileElementSelectFirst(SECTOR_ELEMENT_RUNWAY); e.IsValid(); e = pl->SectorFileElementSelectNext(e, SECTOR_ELEMENT_RUNWAY)) { const char *q = e.GetAirportName(); if (q && istarts(q, ap)) for (int i = 0; i < 2; i++) if (ieq(e.GetRunwayName(i), rw)) { const int h = e.GetRunwayHeading(i); return h > 0 ? h : 360; } } return 0;
}
static void SdWord(CFlightPlan &f, char *w) {                            // a SID escrita no principio da rota ("EVURA3V/28"); vazio se so la estiver a pista ("LPFR/28") ou nada
    w[0] = 0; CFlightPlanData d = f.GetFlightPlanData(); const char *r = d.GetRoute(), *o = d.GetOrigin(); if (!r || !o || !*o) return; while (*r == ' ') r++; int n = 0; while (r[n] && r[n] != ' ') n++; if (n < 23 && !istarts(r, o) && CmProc(r, n, o)) scpy(w, r, n + 1);
}
static SdHd *SdOf(const char *cs) { for (SdHd &h : g_sdH) if (h.cs[0] && ieq(h.cs, cs)) return &h; return 0; }
static void SdKeep(CPlugIn *pl, CFlightPlan &f) {
    SdHd *h = SdOf(f.GetCallsign()); for (SdHd &q : g_sdH) if (!h && !q.cs[0]) h = &q; if (!h) h = &g_sdH[0]; CFlightPlanData d = f.GetFlightPlanData(); scpy(h->cs, f.GetCallsign(), 12); SdWord(f, h->w); scpy(h->rw, d.GetDepartureRwy(), 4); h->h = SdCrs(pl, d.GetOrigin(), h->rw);
}
static void SdSet(CPlugIn *pl, CFlightPlan &f, bool on) {
    char cs[12]; scpy(cs, f.GetCallsign(), 12); if (!on && !SdOn(cs)) return; if (on) SdKeep(pl, f); KvSet(KvCs('H', cs), on ? "1" : ""); SdHd *h = SdOf(cs); if (!h) return; CFlightPlanControllerAssignedData ad = f.GetControllerAssignedData();
    if (h->h && on) ad.SetAssignedHeading(h->h); else if (h->h && ad.GetAssignedHeading() == h->h) ad.SetAssignedHeading(0); if (!on) h->cs[0] = 0;
}
static void SdTick(CPlugIn *pl) {                                        // 1 vez por segundo
    for (KvR &r : g_kv) {
        if (r.k[0] != 'H' || !r.v[0]) continue; CFlightPlan f = pl->FlightPlanSelect(r.k + 1); if (!f.IsValid()) continue; SdHd *h = SdOf(r.k + 1); if (!h) { SdKeep(pl, f); continue; }
        CRadarTarget t = pl->RadarTargetSelect(r.k + 1); if (t.IsValid() && t.GetPosition().IsValid() && t.GetPosition().GetReportedGS() > 90 && t.GetPosition().GetPressureAltitude() > g_elev + 1500) { int s, i; if (SeqFind(r.k + 1, s, i) && t.GetPosition().GetPressureAltitude() < g_elev + 8000) continue; h->cs[0] = 0; KvPut(r.k, "", false); continue; }   // ja vai no ar e a calha ja saiu: a proa fica, o RWY HDG acaba
        char w[24]; SdWord(f, w); const char *q = f.GetFlightPlanData().GetDepartureRwy(); if (!h->rw[0] && q && *q) SdKeep(pl, f); else if ((w[0] && !ieq(w, h->w)) || (q && *q && !ieq(q, h->rw))) { SdSet(pl, f, false); RefreshAllLfr(); }
    }
}
static void SdFn(CPlugIn *pl, const char *s) {                           // o que se escolheu na lista
    if (!g_sdCs[0] || !s || !*s) return; if (istarts(s, "Edit route")) { ApFpl(); return; } CFlightPlan f = pl->FlightPlanSelect(g_sdCs); if (!f.IsValid()) return; const char *e = 0;
    if (istarts(s, "RWY HDG")) SdSet(pl, f, true); else for (int i = 0; i < g_nSd; i++) if (ieq(g_sd[i].v, s)) { SdSet(pl, f, false); char v[24]; scpy(v, g_sd[i].n, 16); int k = slen(v); v[k++] = '/'; scpy(v + k, g_sd[i].r, 4); e = CmRoute(f, v, false); break; }
    if (e) LfrSay(pl, "Message", LFR_NAME, e, true, true, false, false, false); RefreshAllLfr();
}
