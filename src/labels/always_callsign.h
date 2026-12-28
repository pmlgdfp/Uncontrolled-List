// ======================================================================
//  v158: indicativo sempre a vista no mapa grande (como no 2nd Radar).
//  O EuroScope so liga o alvo ao plano com modo S (pelo indicativo) ou com o codigo atribuido; sem isso a etiqueta fica so com o
//  codigo do transponder. Aqui liga-se pelo indicativo da rede. O que nao se conseguir ligar mostra o indicativo na mesma (itens
// ======================================================================
static bool LinkAir(CRadarTargetPositionData &p) { return p.GetReportedGS() >= 50 || p.GetPressureAltitude() >= 1500; }
static void AutoLink(CPlugIn *pl) {
    static char cs[24][12]; int n = 0;                                    // primeiro a lista: ligar a meio mexia na lista que se esta a percorrer
    for (CRadarTarget t = pl->RadarTargetSelectFirst(); t.IsValid() && n < 24; t = pl->RadarTargetSelectNext(t)) {
        CRadarTargetPositionData p = t.GetPosition(); if (!p.IsValid() || !p.GetRadarFlags() || !p.GetTransponderC() || !LinkAir(p) || t.GetCorrelatedFlightPlan().IsValid()) continue;
        const char *c = t.GetCallsign(); if (c && *c) scpy(cs[n++], c, 12);
    }
    for (int i = 0; i < n; i++) {
        CFlightPlan fp = pl->FlightPlanSelect(cs[i]); if (!fp.IsValid() || fp.GetCorrelatedRadarTarget().IsValid()) continue;
        CRadarTarget t = pl->RadarTargetSelect(cs[i]); if (t.IsValid()) t.CorrelateWithFlightPlan(fp);
    }
}
static void LinkTag(CRadarTarget &t, int code, char *s, int *col, COLORREF *rgb) {   // 7150: indicativo (parado no chao: o codigo, como antes); 7151: indicativo
    if (!t.IsValid()) return; CRadarTargetPositionData p = t.GetPosition(); if (!p.IsValid() || !p.GetTransponderC()) return;   // transponder desligado: so a bola, tambem com o rato em cima
    const char *v = code == 7151 || LinkAir(p) ? t.GetCallsign() : p.GetSquawk(); if (!v) return;
    scpy(s, v, 15); if (col && rgb) { *col = TAG_COLOR_RGB_DEFINED; *rgb = RGB(135, 128, 118); }
}
