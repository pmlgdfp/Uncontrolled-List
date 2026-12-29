// ======================================================================
//  v228: line up behind (autorizacao condicional: "behind the landing traffic, line up and wait behind")
//   . Uma partida que se poe por cima da vermelha, para tras de uma chegada (ou de outra partida) que ainda nao passou por ela, fica a espera dela: a calha diz BEHIND e o estado continua TAXI.
//     Assim, se entrar na pista antes de tempo, o Ground Radar avisa (RWY INCURSION).
//   . Quando a chegada ja pousou e passou pelo aviao que espera, ou livrou a pista, ou sai de cima da vermelha, a partida fica LINE UP sozinha (SqSync, tower/ground_states.h). Se a chegada borregar,
//     a partida continua a espera: quem controla decide. Atras de outra partida e o mesmo: LINE UP quando ela ja vai a descolar. Para alinhar antes, poe-se a calha mais perto da vermelha.
//   . Conta a ordem das calhas, que ja e igual em todos os controladores com o plugin: nao ha mensagens novas entre eles.
// ======================================================================
static bool SqOnRw(CRadarTarget &r) {                                     // esta em cima da pista
    if (!r.IsValid() || !r.GetPosition().IsValid()) return false; const CPosition q = r.GetPosition().GetPosition(), a = P(THR10_LA, THR10_LO), b = P(THR28_LA, THR28_LO); const double c = a.DirectionTo(b), d = a.DistanceTo(q), g = a.DirectionTo(q) - c, al = d * sind(g + 90.0);
    return absd(d * sind(g)) < 0.025 && al > -0.05 && al < a.DistanceTo(b) + 0.05;
}
static bool SqPast(CPlugIn *pl, const Strip &s, const char *dep) {        // a da frente ja passou pela partida que esta a espera: a chegada a pousar (ou ja livrou a pista), a outra partida a descolar?
    CRadarTarget r = pl->RadarTargetSelect(s.cs), w = pl->RadarTargetSelect(dep); if (!r.IsValid() || !r.GetPosition().IsValid()) return !s.arr; CRadarTargetPositionData p = r.GetPosition();
    const CPosition q = p.GetPosition(), a = P(THR10_LA, THR10_LO), b = P(THR28_LA, THR28_LO); const double c = a.DirectionTo(b), len = a.DistanceTo(b), d = a.DistanceTo(q), g = a.DirectionTo(q) - c, al = d * sind(g + 90.0), xt = absd(d * sind(g));
    const int agl = p.GetPressureAltitude() - g_elev, gs = p.GetReportedGS(); if (!s.arr && (gs < 40 || agl > 100)) return gs >= 40; if (agl > 300 || al < -1.0 || al > len + 1.0) return false; if (s.arr && gs < 60 && xt > 0.06) return true;   // no chao e fora da pista: livrou
    if (xt > 0.12 || (s.arr && gs >= 60 && r.GetVerticalSpeed() > 400)) return false;   // a subir: borregou
    CFlightPlan f = pl->FlightPlanSelect(s.cs); const char *rw = !f.IsValid() ? "" : s.arr ? f.GetFlightPlanData().GetArrivalRwy() : f.GetFlightPlanData().GetDepartureRwy(); const int n = rw && *rw ? stoi(rw) : 0; const double h = (n > 0 && n <= 36 ? n * 10.0 : (double)TrkOf(r)) - c, up = sind(h + 90.0); if (absd(up) < 0.7) return false;
    double e = up > 0 ? 0.0 : len; if (w.IsValid() && w.GetPosition().IsValid()) { const CPosition k = w.GetPosition().GetPosition(); e = a.DistanceTo(k) * sind(a.DirectionTo(k) - c + 90.0); } return up > 0 ? al > e + 0.03 : al < e - 0.03;
}
static int SqBhOf(CPlugIn *pl, int i, bool any) {                         // a calha i, por cima da vermelha, esta a espera de qual? (-1 = de nenhuma); any = mesmo que ja esteja LINE UP
    if (i < 0 || i >= g_na || g_above[i].arr) return -1; CFlightPlan f = pl->FlightPlanSelect(g_above[i].cs); CRadarTarget r = pl->RadarTargetSelect(g_above[i].cs); if (!f.IsValid() || (!any && SqGs(f) == 2) || !SqStill(r)) return -1;
    for (int j = i + 1; j < g_na; j++) if (!SqPast(pl, g_above[j], g_above[i].cs)) return j; return -1;
}
static void SqPutAt(int idx, const Strip &s) {                            // por cima da vermelha, mesmo neste sitio. rwy = as que estao seguidas, junto a vermelha: as que tiverem abaixo uma que nao o e deixam de o ser (e a ordem que segue para os outros)
    if (g_na >= SQ_N) return; if (idx < 0) idx = 0; if (idx > g_na) idx = g_na; for (int i = g_na; i > idx; i--) g_above[i] = g_above[i - 1]; g_above[idx] = s; g_na++;
    int m = g_na - 1; while (m >= 0 && g_above[m].rwy) m--; for (int i = 0; i < m; i++) g_above[i].rwy = false;
}
