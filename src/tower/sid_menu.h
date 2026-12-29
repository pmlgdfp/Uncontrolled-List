// ======================================================================
//  v222: clicar na SID de uma partida (DEP Sequence e RWY Sequence) abre uma lista: as SID da pista de partida, RWY HDG e "Edit route..."; clicar no destino abre logo o plano de voo do EuroScope,
//  onde se muda a rota. No radar de solo a rota nao se ve: por isso vem escrita no texto do rato.
//   RWY HDG: a calha diz RWY HDG em vez da SID, em todos os que tem o plugin (chave H<voo>, core/shared_values.h), e a proa da pista fica dada no EuroScope, para quem nao o tem.
//   v224: tambem na Departure List (coluna SID, e clicar la abre esta lista), na Sector List e na ETWR List. Depois de descolar continua: a etiqueta diz RWY HDG no campo da proa e a rota e so a linha
//   na proa da pista (routes/prediction.h). "HDG..." e "DCT..." = proa ou ponto para depois de descolar ("after departure fly heading 230"): fica no EuroScope, como se a APP a tivesse dado, e nas listas em vez da SID
//   ate descolar (chave G); depois e a proa ou o direto de sempre na etiqueta e na rota. VFR: a casa diz o primeiro ponto do plano de voo, ou o que se escolher: CIRCUIT, um ponto ou texto (chave F).
//   RWY HDG acaba quando se escolhe uma SID (aqui ou noutra lista), quando muda a pista de partida, quando a APP da outra proa ou um direto, ou a tira, e quando o aviao vira.
// ======================================================================
struct SdIt { char n[16], v[16], r[4]; bool in; }; enum { SD_MAX = 90 }; static SdIt g_sd[SD_MAX]; static int g_nSd = 0; static char g_sdCs[12] = "";   // nome no EuroScope, nome no AIP, pista
struct SdHd { char cs[12], w[24], rw[4], dn[12], tc[16]; int h; bool ok, re; DWORD at, dv; }; static SdHd g_sdH[24];   // voos com RWY HDG: a SID que estava escrita na rota, a pista, o direto que havia, quem tem o voo e a proa;
// ok = o EuroScope ja tem a proa; re = mudou de controlador (at = quando): ver se ela se perdeu; dv = desde quando voa para outro lado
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
static bool SdHas(CPlugIn *pl, CFlightPlan &f) { CFlightPlanData d = f.GetFlightPlanData(); const char *o = d.GetOrigin(); if (ieq(o, g_apt)) return true; if (!o || !*o || f.GetDistanceFromOrigin() > 40) return false; SdList(pl, o, d.GetDepartureRwy()); return g_nSd > 0; }   // Sector List: so para quem parte de um aeroporto que esta no sector, e ainda ao pe dele
static bool SdGnd(CPlugIn *pl, const char *cs) { CRadarTarget t = pl->RadarTargetSelect(cs); if (!t.IsValid() || !t.GetPosition().IsValid()) return true; return t.GetPosition().GetReportedGS() <= 60 || t.GetPosition().GetPressureAltitude() <= g_elev + 300; }
static void Sd3(int h, char *o) { o[0] = (char)('0' + h / 100 % 10); o[1] = (char)('0' + h / 10 % 10); o[2] = (char)('0' + h % 10); o[3] = 0; }
static void SdTxt(CPlugIn *pl, CFlightPlan &f, bool arr, char *o, bool vp) {
    char cs[12]; scpy(cs, f.GetCallsign(), 12); CFlightPlanData d = f.GetFlightPlanData(); o[0] = 0;
    if (VfIs(f)) { const char *t = KvGet(KvCs('F', cs)); if (*t || !vp) { scpy(o, t, 12); return; } CRadarTarget r = pl->RadarTargetSelect(cs); VfC *w = VfGet(pl, f, r); if (w && w->n > 2) scpy(o, w->p[arr ? w->n - 2 : 1].n, 12); return; }
    if (arr) { scpy(o, ProcName(d.GetStarName()), 12); return; } if (SdOn(cs)) { scpy(o, "RWY HDG", 12); return; }
    if (SdGnd(pl, cs)) {                                                   // proa ou direto dados ainda no chao, aqui ou por quem nao tem o plugin
        CFlightPlanControllerAssignedData ad = f.GetControllerAssignedData(); const char *g = KvGet(KvCs('G', cs)), *n = ad.GetDirectToPointName(); int h = ad.GetAssignedHeading(); if (*g) { h = *g <= '9' ? stoi(g) : 0; n = h ? "" : g; }
        if (n && *n && (h <= 0 || VcDir(cs))) { const bool sh = slen(n) < 8; scpy(o, sh ? "DCT " : "", 12); scpy(o + (sh ? 4 : 0), n, sh ? 8 : 12); return; } if (h > 0) { scpy(o, "HDG ", 12); Sd3(h, o + 4); return; }
    }
    scpy(o, ProcName(d.GetSidName()), 12);
}
static RECT g_sdA;                                                        // onde se clicou: as listas que se abrem a seguir
static void SdEl(CPlugIn *pl, const char *n, int fn, bool sel, bool fix) { pl->AddPopupListElement(n, "", fn, sel, POPUP_ELEMENT_NO_CHECKBOX, false, fix); }
static void SdVfr(CPlugIn *pl, CFlightPlan &f, bool arr) {               // VFR: circuito, ponto de reporte ou texto. Os de Faro sao os do AIP (ENR 1.2, pontos de reporte e tunel), mais Quarteira; nos outros aeroportos, os do plano de voo
    static const char *const A[] = { "ALBUF", "ALCIL", "FZETA", "LOULE", "PECHA", "PFARO", "QUART", "QUELF", "SBRAS", "SJVEN", "TAVIR", "VLMRA" }; char c[12]; SdTxt(pl, f, arr, c, true); const bool man = *KvGet(KvCs('F', f.GetCallsign())) != 0;
    pl->OpenPopupList(g_sdA, "VFR", 1); SdEl(pl, "CIRCUIT", 7223, ieq(c, "CIRCUIT"), false); const int n = ieq(g_apt, "LPFR") ? 12 : 0; for (int i = 0; i < n; i++) SdEl(pl, A[i], 7223, ieq(c, A[i]), false);
    CRadarTarget r = pl->RadarTargetSelect(f.GetCallsign()); if (VfC *w = VfGet(pl, f, r)) for (int i = 1; i + 1 < w->n; i++) { bool in = false; for (int k = 0; k < n && !in; k++) in = ieq(A[k], w->p[i].n); for (int k = 1; k < i && !in; k++) in = ieq(w->p[k].n, w->p[i].n); if (!in) SdEl(pl, w->p[i].n, 7223, ieq(c, w->p[i].n), false); }
    SdEl(pl, "AUTO", 7223, !man, true); SdEl(pl, "Write...", 7223, false, true); SdEl(pl, "Edit route...", 7223, false, true);
}
static int SdCrs(CPlugIn *pl, const char *ap, const char *rw);
static void SdHdg(CPlugIn *pl, CFlightPlan &f) {
    CFlightPlanData d = f.GetFlightPlanData(); const char *g = KvGet(KvCs('G', f.GetCallsign())); int h = *g && *g <= '9' ? stoi(g) : f.GetControllerAssignedData().GetAssignedHeading(); const bool on = h > 0; if (!on) h = SdCrs(pl, d.GetOrigin(), d.GetDepartureRwy()); h = (h + 2) / 5 * 5 % 360; if (!h) h = 360;
    pl->OpenPopupList(g_sdA, "HDG", 1); for (int i = 5; i <= 360; i += 5) { char b[4]; Sd3(i, b); SdEl(pl, b, 7221, i == h, false); } if (on) SdEl(pl, "---", 7221, false, true);
}
static void SdDct(CPlugIn *pl, CFlightPlan &f) {                         // direto: os pontos da rota, ou outro escrito a mao
    CFlightPlanData d = f.GetFlightPlanData(); const char *g = KvGet(KvCs('G', f.GetCallsign())); char c[12]; scpy(c, *g > '9' ? g : f.GetControllerAssignedData().GetDirectToPointName(), 12); CFlightPlanExtractedRoute er = f.GetExtractedRoute(); const int n = er.GetPointsNumber(); int m = 0;
    pl->OpenPopupList(g_sdA, "DCT", 1); for (int i = 0; i < n && m < 40; i++) { const char *q = er.GetPointName(i); if (!q || slen(q) < 2 || slen(q) > 11 || ieq(q, d.GetOrigin()) || ieq(q, d.GetDestination())) continue; bool in = false; for (int k = 0; k < i && !in; k++) in = ieq(er.GetPointName(k), q); if (!in) { SdEl(pl, q, 7222, ieq(q, c), false); m++; } }
    SdEl(pl, "Write...", 7222, false, m > 0); if (c[0]) SdEl(pl, "---", 7222, false, true);
}
static void SdMenu(CPlugIn *pl, RECT a, const char *cs) {
    CFlightPlan f = pl->FlightPlanSelect(cs); if (!f.IsValid()) return; g_sdA = a; if (VfIs(f)) { scpy(g_sdCs, cs, 12); SdVfr(pl, f, !ieq(f.GetFlightPlanData().GetOrigin(), g_apt)); return; } CFlightPlanData d = f.GetFlightPlanData(); const char *o = d.GetOrigin(), *r = d.GetDepartureRwy(); char ap[6], rw[4], c[16]; scpy(ap, o && *o ? o : g_apt, 6); scpy(rw, r ? r : "", 4);
    scpy(g_sdCs, cs, 12); SdList(pl, ap, rw); scpy(c, ProcName(d.GetSidName()), 16); char t[12]; SdTxt(pl, f, false, t); const bool h = SdOn(cs), fx = g_nSd > 0, hg = !h && istarts(t, "HDG "), dr = !h && !hg && istarts(t, "DCT "); pl->OpenPopupList(a, "SID", rw[0] ? 1 : 2);
    for (int i = 0; i < g_nSd; i++) pl->AddPopupListElement(g_sd[i].v, rw[0] ? "" : g_sd[i].r, 7220, !h && !hg && !dr && ieq(g_sd[i].v, c), POPUP_ELEMENT_NO_CHECKBOX, false, false);
    SdEl(pl, "RWY HDG", 7220, h, fx); SdEl(pl, "HDG...", 7220, hg, fx); SdEl(pl, "DCT...", 7220, dr, fx); SdEl(pl, "Edit route...", 7220, false, fx);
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
    CFlightPlanControllerAssignedData ad = f.GetControllerAssignedData(); const char *q = ad.GetDirectToPointName(), *t = f.GetTrackingControllerCallsign(); scpy(h->dn, q ? q : "", 12); scpy(h->tc, t ? t : "", 16); h->ok = h->re = false; h->at = h->dv = 0;
}
static int SdDir(const char *cs) { if (!SdOn(cs)) return 0; const SdHd *h = SdOf(cs); return h ? h->h : 0; }
static void SdSet(CPlugIn *pl, CFlightPlan &f, bool on) {
    char cs[12]; scpy(cs, f.GetCallsign(), 12); if (!on && !SdOn(cs)) return; if (on) { SdKeep(pl, f); KvSet(KvCs('G', cs), ""); } KvSet(KvCs('H', cs), on ? "1" : ""); SdHd *h = SdOf(cs); if (!h) return; CFlightPlanControllerAssignedData ad = f.GetControllerAssignedData();
    if (h->h && on) ad.SetAssignedHeading(h->h); else if (h->h && ad.GetAssignedHeading() == h->h) ad.SetAssignedHeading(0); if (!on) h->cs[0] = 0;
}
// ---- proa ou direto para depois de descolar. O EuroScope guarda-os e passa-os; a chave G e para os outros o lerem ja nas listas e para o por a quem assumir, se se perder pelo caminho
struct SdAf { char cs[12], v[12], w[24], tc[16]; bool ok, re; DWORD at; }; static SdAf g_sdG[24];
static void SdGive(CFlightPlan &f, const char *v) {                      // da ao voo: "230" = proa, "EVURA" = direto, "" = nada
    char cs[12]; scpy(cs, f.GetCallsign(), 12); CFlightPlanControllerAssignedData ad = f.GetControllerAssignedData(); const char *d = ad.GetDirectToPointName();
    if (*v && *v <= '9') { ad.SetAssignedHeading(stoi(v)); CmVec(ad, cs); } else if (*v) { ad.SetDirectToPointName(v); VcMark(cs, true); if (ad.GetAssignedHeading() > 0) ad.SetAssignedHeading(0); }
    else { if (ad.GetAssignedHeading() > 0) ad.SetAssignedHeading(0); if (d && *d) { ad.SetDirectToPointName(""); VcMark(cs, false); } }
}
static void SdPut(CPlugIn *pl, CFlightPlan &f, const char *v) { char cs[12]; scpy(cs, f.GetCallsign(), 12); if (SdOn(cs)) SdSet(pl, f, false); for (SdAf &q : g_sdG) if (q.cs[0] && ieq(q.cs, cs)) q.cs[0] = 0; KvSet(KvCs('G', cs), v); SdGive(f, v); }
static void SdAfter(CPlugIn *pl, KvR &r, DWORD now) {                    // 1 vez por segundo, para cada voo com G
    char cs[12]; scpy(cs, r.k + 1, 12); CFlightPlan f = pl->FlightPlanSelect(cs); if (!f.IsValid()) return; const int n = r.v[0] <= '9' ? stoi(r.v) : 0; CFlightPlanControllerAssignedData ad = f.GetControllerAssignedData();
    const int ah = ad.GetAssignedHeading(); const char *dn = ad.GetDirectToPointName(), *tc = f.GetTrackingControllerCallsign(); if (!dn) dn = ""; if (!tc) tc = ""; const bool cur = n ? ah == n : ieq(dn, r.v); SdAf *a = 0; for (SdAf &q : g_sdG) if (q.cs[0] && ieq(q.cs, cs)) a = &q;
    if (!a || !ieq(a->v, r.v)) { if (!a) for (SdAf &q : g_sdG) if (!q.cs[0]) { a = &q; break; } if (!a) a = &g_sdG[0]; scpy(a->cs, cs, 12); scpy(a->v, r.v, 12); SdWord(f, a->w); scpy(a->tc, tc, 16); a->ok = cur; a->re = true; a->at = now; RefreshAllLfr(); return; }
    if (cur) a->ok = true; if (!ieq(tc, a->tc)) { scpy(a->tc, tc, 16); a->at = now; a->re = true; a->ok = false; }
    if (a->re && now - a->at > 2000) { a->re = false; if (!cur && ah <= 0 && !*dn && f.GetTrackingControllerIsMe()) SdGive(f, r.v); }
    bool end = (ah > 0 && ah != n) || (*dn && !ieq(dn, r.v) && VcDir(cs)) || (a->ok && !cur);                                                       // deram-lhe outra coisa, ou tiraram-na
    if (!end && SdGnd(pl, cs)) { char w[24]; SdWord(f, w); if (w[0] && !ieq(w, a->w)) { SdPut(pl, f, ""); RefreshAllLfr(); } return; }              // escolheram outra SID
    if (!end) { CRadarTarget t = pl->RadarTargetSelect(cs); if (P(ARP_LA, ARP_LO).DistanceTo(t.GetPosition().GetPosition()) > 10) { a->cs[0] = 0; KvPut(r.k, "", false); } return; }                 // ja vai longe: fica so o que esta no EuroScope
    a->cs[0] = 0; char k[14]; scpy(k, r.k, 14); KvSet(k, ""); RefreshAllLfr();
}
static void SdTick(CPlugIn *pl) {                                        // 1 vez por segundo
    for (SdHd &h : g_sdH) if (h.cs[0] && !SdOn(h.cs)) h.cs[0] = 0;       // o outro controlador tirou-o: se o voltar a por, comeca de novo
    const DWORD now = GetTickCount(); for (SdAf &q : g_sdG) if (q.cs[0] && !*KvGet(KvCs('G', q.cs))) q.cs[0] = 0;
    for (KvR &r : g_kv) if (r.v[0] && (r.k[0] == 'H' || r.k[0] == 'G' || r.k[0] == 'F') && now - r.t > 600000 && !pl->FlightPlanSelect(r.k + 1).IsValid()) KvPut(r.k, "", false);   // o voo ja nao existe
    for (KvR &r : g_kv) {
        if (r.k[0] == 'G' && r.v[0]) { SdAfter(pl, r, now); continue; } if (r.k[0] != 'H' || !r.v[0]) continue; const char *cs = r.k + 1; CFlightPlan f = pl->FlightPlanSelect(cs); if (!f.IsValid()) continue; SdHd *h = SdOf(cs); if (!h) { SdKeep(pl, f); RefreshAllLfr(); continue; }
        CFlightPlanControllerAssignedData ad = f.GetControllerAssignedData(); const int ah = ad.GetAssignedHeading(); const char *dn = ad.GetDirectToPointName(), *tc = f.GetTrackingControllerCallsign(), *q = f.GetFlightPlanData().GetDepartureRwy(); if (!tc) tc = "";
        if (!ieq(tc, h->tc)) { scpy(h->tc, tc, 16); h->at = now; h->re = true; h->ok = false; }                                             // passou para outro controlador
        if (h->re && now - h->at > 2000) { h->re = false; if (!ah && h->h && f.GetTrackingControllerIsMe()) ad.SetAssignedHeading(h->h); }   // passou para mim e a proa perdeu-se pelo caminho
        bool end = (ah > 0 && h->h && ah != h->h) || (h->ok && !ah) || (dn && *dn && !ieq(dn, h->dn) && VcDir(cs)); if (h->h && ah == h->h) h->ok = true;
        CRadarTarget t = pl->RadarTargetSelect(cs); const bool v = t.IsValid() && t.GetPosition().IsValid(), air = v && t.GetPosition().GetReportedGS() > 60 && t.GetPosition().GetPressureAltitude() > g_elev + 300;
        if (!end && !air) { char w[24]; SdWord(f, w); if (!h->rw[0] && q && *q) SdKeep(pl, f); else end = (w[0] && !ieq(w, h->w)) || (q && *q && !ieq(q, h->rw)); }
        else if (!end) {
            const CPosition a = t.GetPosition().GetPosition(); if (P(ARP_LA, ARP_LO).DistanceTo(a) > 80) { h->cs[0] = 0; KvPut(r.k, "", false); continue; }
            if (h->h && DtDiff(TrkOf(t), VcTrue(a, h->h)) > 30) { if (!h->dv) h->dv = Nz(now); else if (now - h->dv > 15000) end = true; } else h->dv = 0;                              // ja virou: deram-lhe outra coisa pela radio
        }
        if (end) { SdSet(pl, f, false); RefreshAllLfr(); }
    }
}
// ---- uma lista aberta por quem escolheu noutra lista nao fica: o EuroScope fecha a antiga (e a nova com ela) depois de nos chamar. Por isso abre-se um instante depois
static int g_pnK = 0; static UINT g_pnT = 0; static RECT g_pnA;
static void __stdcall PnTm(HWND, UINT, UINT, DWORD) {
    KillTimer(0, g_pnT); g_pnT = 0; CPlugIn *pl = g_msgPl; const int k = g_pnK; if (!pl) return;
    if (k == 3) ApTfr(pl, g_pnA); else if (k == 4) StandMenu(pl, g_pnA, g_apCs, ApStand(g_apCs), false, 7212); else { CFlightPlan f = pl->FlightPlanSelect(g_sdCs); if (f.IsValid()) { if (k == 1) SdHdg(pl, f); else SdDct(pl, f); } }
}
static void PnAsk(int k, RECT a) { g_pnK = k; g_pnA = a; if (g_pnT) KillTimer(0, g_pnT); g_pnT = SetTimer(0, 0, 40, PnTm); }
static void SdFn(CPlugIn *pl, int id, const char *s) {                    // o que se escolheu nas listas
    if (!g_sdCs[0] || !s) return; CFlightPlan f = pl->FlightPlanSelect(g_sdCs); if (!f.IsValid()) return; const char *e = 0; char t[12]; int k = 0;
    if (id == 7220) {
        if (!*s) return; if (istarts(s, "Edit route")) { ApFpl(); return; } if (istarts(s, "HDG...") || istarts(s, "DCT...")) { PnAsk(s[0] == 'H' ? 1 : 2, g_sdA); return; }
        if (istarts(s, "RWY HDG")) SdSet(pl, f, true); else for (int i = 0; i < g_nSd; i++) if (ieq(g_sd[i].v, s)) { SdSet(pl, f, false); if (SdGnd(pl, g_sdCs)) SdPut(pl, f, ""); char v[24]; scpy(v, g_sd[i].n, 16); int j = slen(v); v[j++] = '/'; scpy(v + j, g_sd[i].r, 4); e = CmRoute(f, v, false); break; }
    } else if (id == 7221) SdPut(pl, f, s[0] == '-' ? "" : s);
    else if (id == 7222 && istarts(s, "Write")) { pl->OpenPopupEdit(g_sdA, 7225, ""); g_lastFnId = 0; return; }
    else if (id == 7223 && istarts(s, "Write")) { SdTxt(pl, f, !ieq(f.GetFlightPlanData().GetOrigin(), g_apt), t, true); pl->OpenPopupEdit(g_sdA, 7224, t); g_lastFnId = 0; return; }
    else if (id == 7223 && istarts(s, "Edit route")) { ApFpl(); return; }
    else if (id == 7223 || id == 7224) { if (id == 7224 || !ieq(s, "AUTO")) for (const char *q = s; *q && k < 9; q++) { const char c = upc(*q); if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '-' || c == '/' || (c == ' ' && k)) t[k++] = c; } while (k && t[k - 1] == ' ') k--; t[k] = 0; KvSet(KvCs('F', g_sdCs), t); }
    else if (id == 7222 || id == 7225) { if (s[0] != '-') for (const char *q = s; *q && k < 11; q++) { const char c = upc(*q); if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) t[k++] = c; } t[k] = 0; if (id == 7225 && !k) return; if (k && t[0] <= '9') e = "Not a point"; else SdPut(pl, f, t); }
    if (e) LfrSay(pl, "Message", LFR_NAME, e, true, true, false, false, false); RefreshAllLfr();
}
