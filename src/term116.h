// ======================================================================
//  plano de voo termina na aterragem e o alvo deixa de ser da torre no ecra radar. Aqui faz-se o mesmo:
//  quando uma chegada a Faro que eu sigo acaba de aterrar (no chao, menos de 40 kt), passa para o GND se
//  houver um LPFR GND online; se nao houver, deixa de ser seguida (fica so no radar de solo).
//  .LFRTERM liga/desliga.
// ======================================================================
static bool g_term = true;
static bool g_hideGnd = true;   // v123: avioes no chao em Faro escondidos no radar (.LFRGND)
struct AirRec { char cs[12]; DWORD air; bool done; bool used; };
static AirRec g_airRec[48];
static AirRec *AirFind(const char *cs, bool make) {
    int f = -1, old = 0;
    for (int i = 0; i < 48; i++) {
        if (g_airRec[i].used && ieq(g_airRec[i].cs, cs)) return &g_airRec[i];
        if (!g_airRec[i].used && f < 0) f = i;
        if (g_airRec[i].air < g_airRec[old].air) old = i;
    }
    if (!make) return 0;
    if (f < 0) f = old;
    scpy(g_airRec[f].cs, cs, 12); g_airRec[f].used = true; g_airRec[f].done = false; g_airRec[f].air = 0;
    return &g_airRec[f];
}
static void TermUpdate(CPlugIn *pl) {
    DWORD now = GetTickCount();
    CPosition t10 = P(THR10_LA, THR10_LO), t28 = P(THR28_LA, THR28_LO);
    for (CFlightPlan fp = pl->FlightPlanSelectFirst(); fp.IsValid(); fp = pl->FlightPlanSelectNext(fp)) {
        if (!ieq(fp.GetFlightPlanData().GetDestination(), g_apt)) continue;
        CRadarTarget rt = RtOf(pl, fp);
        if (!rt.IsValid() || !rt.GetPosition().IsValid()) continue;
        CRadarTargetPositionData pos = rt.GetPosition();
        const char *cs = fp.GetCallsign();
        int agl = pos.GetPressureAltitude() - g_elev, gs = pos.GetReportedGS();
        if (agl > 150) { AirRec *a = AirFind(cs, true); a->air = now; a->done = false; continue; }   // ainda no ar
        AirRec *a = AirFind(cs, false);
        if (!a || a->done || now - a->air > 180000) continue;              // so logo a seguir a aterrar
        if (gs > 40 || !fp.GetTrackingControllerIsMe() || !g_term) continue;
        double d1 = t10.DistanceTo(pos.GetPosition()), d2 = t28.DistanceTo(pos.GetPosition());
        if ((d1 < d2 ? d1 : d2) > 2.5) continue;
        a->done = true;
        const char *gnd = 0; CController me = pl->ControllerMyself();
        for (CController c = pl->ControllerSelectFirst(); c.IsValid(); c = pl->ControllerSelectNext(c)) {
            const char *n = c.GetCallsign();
            if (c.IsController() && istarts(n, g_apt) && hasSub(n, "_GND") && !(me.IsValid() && ieq(n, me.GetCallsign()))) { gnd = n; break; }
        }
        if (gnd) fp.InitiateHandoff(gnd); else fp.EndTracking();
    }
}
