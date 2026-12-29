// ======================================================================
//  DEP Sequence: as partidas que ainda estao no stand, com plano de voo, por hora de saida (EOBT). v219: uma lista so, com ou sem autorizacao; dar o CLR so poe o botao verde.
//   - Com o PUSH a calha passa sozinha para a RWY Sequence, com a letra que tiver. Se tirarem o PUSH ou se o aviao voltar ao stand, volta para aqui.
//   - Arrastar muda a ordem; largar em cima da RWY Sequence poe o PUSH. Botao direito tira; volta quando houver PUSH.
//  LINE UP ou TAKE OFF: a calha passa para cima da linha vermelha. Se voltar a TAXI, volta para baixo.
// ======================================================================
struct Park { char cs[12]; char box[4]; char stand[8]; short key, eo, mk, ms, ct; bool clr, hand; };        // eo = a que horas sai do stand: o EOBT, ou o CTOT menos a rolagem se for mais tarde (em minutos, -1 = nao ha); ct = CTOT; key = quanto falta para a hora dela, para a ordem
// hand = arrastada: fica na hora mk, a seguir (ms > 0) ou antes (ms < 0) da que la esta. As outras continuam por EOBT, tambem as que chegarem depois
static Park g_pk[SQ_N]; static int g_npk = 0, g_pkR = 12; static char g_pkOff[32][12]; static int g_dragX = 0;
static int PkFind(const char *cs) { for (int i = 0; i < g_npk; i++) if (ieq(g_pk[i].cs, cs)) return i; return -1; }
static char *PkBox(const char *cs) { const int i = PkFind(cs); return i < 0 ? 0 : g_pk[i].box; }
static int PkRel(int m) { LFR_SYSTEMTIME t; GetSystemTime(&t); return m < 0 ? 9999 : (m - t.wHour * 60 - t.wMinute + 720 + 2880) % 1440; }    // minutos ate la, com 12 horas para tras
static int PkVal(const Park &p) { return p.key * 64 + 32 + (p.hand ? p.ms : 0); }
static void PkDel(int i) { for (; i < g_npk - 1; i++) g_pk[i] = g_pk[i + 1]; g_npk--; }
static void PkHide(const char *cs) { int f = 0; for (int i = 0; i < 32; i++) { if (ieq(g_pkOff[i], cs)) return; if (!g_pkOff[i][0]) f = i; } scpy(g_pkOff[f], cs, 12); const int i = PkFind(cs); if (i >= 0) PkDel(i); }
static bool PkOk(CPlugIn *pl, const char *cs, char *st) {               // parada aqui, com plano de voo, e ainda nao esta na RWY Sequence. st = o stand
    CFlightPlan fp = pl->FlightPlanSelect(cs); int sd, ix; if (!fp.IsValid() || SeqFind(cs, sd, ix)) return false; CFlightPlanData fd = fp.GetFlightPlanData(); CRadarTarget rt = pl->RadarTargetSelect(cs); if (!rt.IsValid() || !rt.GetPosition().IsValid()) return false;
    CRadarTargetPositionData p = rt.GetPosition(); const CPosition ac = p.GetPosition(); const double a = P(THR10_LA, THR10_LO).DistanceTo(ac), b = P(THR28_LA, THR28_LO).DistanceTo(ac); const int agl = p.GetPressureAltitude() - g_elev, gs = p.GetReportedGS();
    if (!SqHere(fd, true, a < b ? a : b, agl, gs)) return false; const Dismiss *d = FindDismiss(cs); if (IsDepState(fp.GetGroundState()) && (!d || d->man || !*StandAt(ac))) return false;   // ja tem PUSH: esta na outra, ou tiraram-na de la. Voltou ao stand: conta, mesmo com o TAXI por tirar
    if (st) scpy(st, StandAt(ac), 8); return true;
}
static void PkTake(const char *cs, char *box) { const int i = PkFind(cs); if (i < 0) return; scpy(box, g_pk[i].box, 4); PkDel(i); }
static bool PkLess(const Park &a, const Park &b) { const int x = PkVal(a), y = PkVal(b); return x != y ? x < y : scmp(a.cs, b.cs) < 0; }
static void PkSort() { for (int i = 1; i < g_npk; i++) for (int j = i; j > 0 && PkLess(g_pk[j], g_pk[j - 1]); j--) { const Park t = g_pk[j]; g_pk[j] = g_pk[j - 1]; g_pk[j - 1] = t; } }
static void PkMove(int i, int k) {                                       // para a posicao k: fica com a hora da que esta por cima
    if (k > i) k--; if (k > g_npk - 1) k = g_npk - 1; if (k < 0) k = 0; if (k == i || g_npk < 2) return; const Park t = g_pk[i]; PkDel(i); for (int j = g_npk; j > k; j--) g_pk[j] = g_pk[j - 1]; g_pk[k] = t; g_npk++;
    const auto at = [](Park &p, const Park &a, int d) { p.mk = a.hand ? a.mk : a.eo; p.ms = (short)((a.hand ? a.ms : 0) + d); if (p.ms > 17) p.ms = 17; if (p.ms < -17) p.ms = -17; p.key = a.key; p.hand = true; };
    if (k) at(g_pk[k], g_pk[k - 1], 1); else at(g_pk[0], g_pk[1], -1); for (int j = k + 1; j < g_npk && PkVal(g_pk[j]) <= PkVal(g_pk[j - 1]); j++) at(g_pk[j], g_pk[j - 1], 1); PkMark();   // as que tinham a mesma hora ficam por baixo dela
}
static bool GsSay(CPlugIn *pl, const char *cs, const char *st) {         // muda o estado no chao: o EuroScope aceita-o pelo scratch pad; volta o texto que la estava
    CFlightPlan f = pl->FlightPlanSelect(cs); if (!f.IsValid()) return false; const char *t = f.GetTrackingControllerCallsign(); if (!f.GetTrackingControllerIsMe() && t && *t) return false; CFlightPlanControllerAssignedData ad = f.GetControllerAssignedData(); const char *p = ad.GetScratchPadString(); char o[128]; scpy(o, p ? p : "", 128); if (GsMap(o) || istarts(o, "GRP/") || istarts(o, "LFR/")) o[0] = 0;
    if (!ad.SetScratchPadString(st)) return false; ad.SetScratchPadString(o); return true;
}
static int SqBhOf(CPlugIn *pl, int i, bool any);                         // tower/line_up_behind.h: por cima da vermelha, a espera de uma chegada
static void SqLineUp(CPlugIn *pl) {
    for (int side = 0; side < 2; side++) for (int i = 0; i < (side ? g_nb : g_na); i++) {
        Strip &s = side ? g_below[i] : g_above[i]; if (s.arr) continue; CFlightPlan fp = pl->FlightPlanSelect(s.cs); if (!fp.IsValid()) continue; const unsigned char g = SqGs(fp), o = s.g; s.g = g; if (g == o) continue;
        if (side && g == 2) { Strip q = SeqTake(1, i); q.rwy = true; SeqPut(0, g_na, q); i--; } else if (!side && o == 2 && g == 1 && SqBhOf(pl, i, true) < 0) { CRadarTarget r = pl->RadarTargetSelect(s.cs); if (!SqStill(r)) continue; Strip q = SeqTake(0, i); q.rwy = q.seen = false; SeqPut(1, 0, q); i--; }
    }
}
static void SqSync(CPlugIn *pl);                                         // tower/ground_states.h
static void PkLate(Park &p);                                             // tower/strip_sync.h: o que ja se sabia desta calha pelos outros controladores
static void PkTick(CPlugIn *pl) {                                        // 1 vez por segundo, a seguir ao SeqUpdate
    SqLineUp(pl); SqSync(pl); static int was = 0; char st[8];
    for (int i = 0; i < g_npk; i++) if (!PkOk(pl, g_pk[i].cs, 0)) { PkDel(i); i--; } for (auto &o : g_pkOff) if (o[0] && !PkOk(pl, o, 0)) o[0] = 0;
    for (CFlightPlan f = pl->FlightPlanSelectFirst(); f.IsValid() && g_npk < SQ_N; f = pl->FlightPlanSelectNext(f)) {
        const char *cs = f.GetCallsign(); if (!cs || !*cs) continue; bool off = false; for (auto &o : g_pkOff) if (o[0] && ieq(o, cs)) off = true; if (off || !PkOk(pl, cs, st)) continue;
        int i = PkFind(cs); const bool c = f.GetClearenceFlag(); if (i < 0) { i = g_npk++; Park &p = g_pk[i]; scpy(p.cs, cs, 12); p.box[0] = 0; p.hand = false; p.clr = c; p.eo = -2; } Park &p = g_pk[i]; scpy(p.stand, st, 8); p.clr = c;
        const char *h = f.GetFlightPlanData().GetEstimatedDepartureTime(); const int v = h && *h ? stoi(h) : -1, eb = v < 0 ? -1 : v / 100 * 60 + v % 100; int tx = SLOT_TAXI; NcOf(cs, &tx); const int ct = CtotMin(cs), ob = ct < 0 ? -1 : (ct - tx + 1440) % 1440, e = ob >= 0 && (eb < 0 || (ob - eb + 2160) % 1440 > 720) ? ob : eb;     // com CTOT: a hora de sair do stand e o CTOT menos a rolagem, se for depois do EOBT
        p.ct = (short)ct; if (e != p.eo) { const bool nw = p.eo == -2; p.eo = (short)e; p.hand = false; if (nw) PkLate(p); } p.key = (short)PkRel(p.hand ? p.mk : e); if (st[0]) if (DepStand *d = DepStandGet(cs, true)) if (!d->man) scpy(d->st, st, 8);
    }
    if (!g_dragCs[0]) PkSort(); int h = g_npk; for (int i = 0; i < g_npk; i++) { for (const char *q = g_pk[i].cs; *q; q++) h = h * 31 + *q; h = h * 2 + (g_pk[i].clr ? 1 : 0); h = h * 31 + g_pk[i].ct; } if (h != was) { was = h; RefreshAllLfr(); }
}
