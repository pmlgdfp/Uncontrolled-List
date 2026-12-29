// ======================================================================
//  v203: as etiquetas da janela APP do radar de solo funcionam como na do Ground Radar: clicar no indicativo = menu do voo (assumir, passar, largar, plano de voo);
//  clicar na stand = escolher outra. A stand nova vai tambem para o Ground Radar de todos, pela mensagem que ele usa ("GRP/S/201" no scratch pad), e volta o texto que la estava.
// ======================================================================
static char g_apCs[12] = ""; static CLfrScreen *g_apScr = 0; static POINT g_apPt; static void ApFpl();   // o voo do menu e onde se clicou; abrir o plano de voo (lpfr.cpp, precisa do ecra)
static bool StandTell(CPlugIn *pl, const char *cs, const char *v) {      // para o Ground Radar; o EuroScope so deixa num voo que ninguem tem ou que e meu
    CFlightPlan f = pl->FlightPlanSelect(cs); if (!f.IsValid()) return false; const char *t = f.GetTrackingControllerCallsign(); if (!f.GetTrackingControllerIsMe() && t && *t) return false;
    CFlightPlanControllerAssignedData ad = f.GetControllerAssignedData(); const char *p = ad.GetScratchPadString(); char o[128], m[20]; scpy(o, p ? p : "", 128); if (istarts(o, "GRP/") || istarts(o, "LFR/")) o[0] = 0;
    scpy(m, "GRP/S/", 8); scpy(m + 6, v, 8); if (!ad.SetScratchPadString(m)) return false; ad.SetScratchPadString(o); return true;
}
static void SgNew(CPlugIn *pl, const char *cs, const char *v);           // tower/stand_for_all.h: para os outros controladores e para o Ground Radar
static void StandPut(CPlugIn *pl, const char *cs, const char *v, bool man) {   // stand escolhida para uma chegada, com ou sem fita
    char s[8]; scpy(s, v, 8); if (!s[0]) return; SetStandOf(cs, s); int sd, ix; if (SeqFind(cs, sd, ix)) { Strip &st = sd ? g_below[ix] : g_above[ix]; scpy(st.stand, s, 8); st.standManual = man; SyMark(); }
    SgNew(pl, cs, s); RefreshAllLfr();
}
static void StandMenu(CPlugIn *pl, RECT a, const char *cs, const char *cur, bool aut, int fn) {   // fn = escolhida, fn + 1 = AUTO, fn + 2 = escrever. As ocupadas dizem por quem
    pl->OpenPopupList(a, "Stand", 2); int idx[200], n = 0; for (int i = 0; i < g_nStands && n < 200; i++) idx[n++] = i;
    for (int i = 1; i < n; i++) for (int j = i; j > 0 && standCmp(g_stands[idx[j - 1]].name, g_stands[idx[j]].name) > 0; j--) { const int t = idx[j]; idx[j] = idx[j - 1]; idx[j - 1] = t; }
    for (int i = 0; i < n; i++) { const char *nm = g_stands[idx[i]].name, *who = StandBusy(pl, nm, cs); pl->AddPopupListElement(nm, who, fn, ieq(nm, cur), POPUP_ELEMENT_NO_CHECKBOX, *who != 0, false); }
    pl->AddPopupListElement("AUTO", "", fn + 1, aut, POPUP_ELEMENT_NO_CHECKBOX, false, true); pl->AddPopupListElement("Write...", "", fn + 2, false, POPUP_ELEMENT_NO_CHECKBOX, false, true);
}
static const char *ApStand(const char *cs) { int sd, ix; if (SeqFind(cs, sd, ix)) { const Strip &s = sd ? g_below[ix] : g_above[ix]; if (s.stand[0]) return s.stand; } return StandOf(cs); }
static void ApMenu(CPlugIn *pl, RECT a) {
    CFlightPlan fp = pl->FlightPlanSelect(g_apCs); if (!fp.IsValid()) return; const int st = fp.GetState(); const char *t = fp.GetTrackingControllerCallsign(), *nx = fp.GetCoordinatedNextController();
    const bool me = fp.GetTrackingControllerIsMe(), to = st == FLIGHT_PLAN_STATE_TRANSFER_TO_ME_INITIATED, no = !me && !(t && *t), nc = me && nx && *nx && pl->ControllerSelect(nx).IsValid(), arr = ieq(fp.GetFlightPlanData().GetDestination(), g_apt);
    char b[28]; scpy(b, "Trans ", 8); scpy(b + 6, nc ? nx : "", 20); const auto e = [&](const char *s, bool on) { pl->AddPopupListElement(s, "", 7210, false, POPUP_ELEMENT_NO_CHECKBOX, !on, false); };
    pl->OpenPopupList(a, g_apCs, 1); e("Assume", no || to); if (to) e("Refuse", true); e(b, nc); e("Man Tfr", me); e("Free", me); e("FPL", true); if (arr) e("Stand", true);
}
static void ApTfr(CPlugIn *pl, RECT a) {                                 // a quem passar: os do mesmo pais primeiro
    pl->OpenPopupList(a, "Transfer to", 2); const char *me = pl->ControllerMyself().IsValid() ? pl->ControllerMyself().GetCallsign() : ""; int n = 0;
    for (int w = 0; w < 2; w++) for (CController c = pl->ControllerSelectFirst(); c.IsValid() && n < 40; c = pl->ControllerSelectNext(c)) {
        const char *k = c.GetCallsign(); const double f = c.GetPrimaryFrequency(); if (!k || !*k || !c.IsController() || ieq(k, me) || hasSub(k, "_ATIS") || f < 117 || f > 137 || (k[0] == g_apt[0] && k[1] == g_apt[1]) != (w == 0)) continue;
        char q[12]; const int z = (int)(f * 1000 + 0.5); int j = itos(z / 1000, q); q[j++] = '.'; { const int w = z % 1000; q[j++] = (char)('0' + w / 100); q[j++] = (char)('0' + w / 10 % 10); q[j++] = (char)('0' + w % 10); q[j] = 0; } pl->AddPopupListElement(k, q, 7211, false, POPUP_ELEMENT_NO_CHECKBOX, false, false); n++;
    }
    if (!n) pl->AddPopupListElement("No controllers online", "", 7211, false, POPUP_ELEMENT_NO_CHECKBOX, true, false);
}
static void PnAsk(int k, RECT a);                                       // tower/sid_menu.h: abrir outra lista a seguir a esta
static void ApFn(CPlugIn *pl, int id, const char *s, RECT a) {
    if (!g_apCs[0]) return; const char *r = 0; char v[24]; int k = 0; for (const char *p = s ? s : ""; *p && k < 22; p++) v[k++] = *p; v[k] = 0;
    if (id == 7210) {
        if (v[0] == 'A') r = CmDo(pl, "ASSUME", g_apCs, ""); else if (v[0] == 'R') r = CmDo(pl, "REFUSE", g_apCs, ""); else if (v[0] == 'T') { if (v[6]) r = CmDo(pl, "TRANSFER", g_apCs, v + 6); } else if (v[0] == 'M') { PnAsk(3, a); return; }
        else if (istarts(v, "Free")) r = CmDo(pl, "RELEASE", g_apCs, ""); else if (v[0] == 'F') { ApFpl(); return; } else if (v[0] == 'S') { PnAsk(4, a); return; }
    }
    else if (id == 7211) r = CmDo(pl, "TRANSFER", g_apCs, v);
    else if (id == 7212) { char q[8]; int j = 0; for (int i = 0; v[i] && j < 7; i++) if (v[i] != ' ') q[j++] = upc(v[i]); q[j] = 0; StandPut(pl, g_apCs, q, true); }
    else if (id == 7213) { const char *q = AutoStand(pl, g_apCs); if (*q) StandPut(pl, g_apCs, q, false); else r = "No free stand for this aircraft"; }
    else if (id == 7214) { pl->OpenPopupEdit(a, 7212, ApStand(g_apCs)); g_lastFnId = 0; return; }
    if (r) LfrSay(pl, "Message", LFR_NAME, r, true, true, false, false, false); RefreshAllLfr();
}
