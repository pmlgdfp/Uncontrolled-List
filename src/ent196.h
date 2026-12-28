// ======================================================================
//  v196
//   . Triangulo a seguir ao nivel de um voo que ainda nao e meu: para baixo = entra no setor pelo teto; para cima = entra pelo chao; sem triangulo = entra pela parede.
//     Faro ve as chegadas "250" com o triangulo para baixo (a TMA acaba no FL245); o centro ve as saidas "240" com ele para cima. O nivel de saida (XFL) leva o mesmo, se sair pelo teto ou pelo chao.
//   . Chegadas que ja pararam na stand: saem das listas e nao voltam, nem quando o aviao se mexer outra vez.
// ======================================================================
struct EvSec { int lo, hi; char ow[6][7]; };                            // setor do .ese deste PC: limites (ft) e donos, por ordem
static EvSec *g_ev = 0; static int g_nEv = -1, g_evLo = 0, g_evHi = 0; static bool g_evB = false;   // limites do que e meu; g_evB = tambem tenho setores ate ao FL245
static void EvLoad() {
    g_nEv = 0; char path[300]; int k = (int)GetModuleFileNameA(0, path, 250); while (k > 0 && path[k - 1] != '\\') k--; scpy(path + k, "LPPC-Package_*.ese", 40);
    static SelFind f; char bn[128]; bn[0] = 0; HANDLE h = FindFirstFileA(path, &f); if (h == (HANDLE)(long)-1 || !h) return; do { if (scmp(f.name, bn) > 0) scpy(bn, f.name, 128); } while (FindNextFileA(h, &f)); FindClose(h);
    DWORD sz = 0; char *b = bn[0] ? RtRead(bn, sz) : 0; if (!b) return; if (!g_ev) g_ev = (EvSec *)HeapAlloc(GetProcessHeap(), 8, sizeof(EvSec) * 200);
    for (const char *p = b; g_ev && *p && g_nEv < 200;) {
        const char *q = p; while (*q && *q != '\n') q++;
        if (istarts(p, "SECTOR:")) { const char *x = p + 7; while (x < q && *x != ':') x++; if (x < q) { EvSec &s = g_ev[g_nEv++]; s.lo = stoi(++x); while (x < q && *x != ':') x++; s.hi = x < q ? stoi(x + 1) : 0; } }
        else if (g_nEv && istarts(p, "OWNER:")) { EvSec &s = g_ev[g_nEv - 1]; const char *x = p + 6; for (int i = 0; i < 6 && x < q && *x != '\r'; i++) { int n = 0; for (; x < q && *x != ':' && *x != '\r'; x++) if (n < 6) s.ow[i][n++] = *x; s.ow[i][n] = 0; if (x < q && *x == ':') x++; } }
        p = *q ? q + 1 : q;
    }
    RtFree(b);
}
static void EvTick(CPlugIn *pl) {                                       // de 10 em 10 s
    CController me = pl->ControllerMyself(); const char *cs = me.IsValid() ? me.GetCallsign() : 0; int lo = 0, hi = 0; bool low = false; if (!cs) cs = "";
    if (istarts(cs, "LPPC") && hasSub(cs, "_CTR")) {                    // centro: um setor e do primeiro dono que estiver ligado
        if (g_nEv < 0) EvLoad(); char id[7], on[48][7]; int n = 0; const char *c0 = me.GetPositionId(); scpy(id, c0 ? c0 : "", 7);
        for (CController c = pl->ControllerSelectFirst(); c.IsValid() && n < 48; c = pl->ControllerSelectNext(c)) { const char *q = c.GetPositionId(); if (c.IsController() && q && q[0]) scpy(on[n++], q, 7); }
        lo = 1000000; for (int i = 0; id[0] && i < g_nEv; i++) for (int j = 0; j < 6 && g_ev[i].ow[j][0]; j++) {
            if (ieq(g_ev[i].ow[j], id)) { if (g_ev[i].lo >= 24500) { if (g_ev[i].lo < lo) lo = g_ev[i].lo; if (g_ev[i].hi > hi) hi = g_ev[i].hi; } else low = true; break; }
            bool o = false; for (int m = 0; m < n && !o; m++) o = ieq(on[m], g_ev[i].ow[j]); if (o) break;
        }
        if (lo > hi) lo = hi = 0;
    } else if (istarts(cs, "LP") && !istarts(cs, "LPAM") && !hasSub(cs, "_CTR") && !hasSub(cs, "_FSS")) {   // aproximacoes e torres: do chao ao FL245; v205: LPFR_TMA do FL105 para cima e, com ela ligada, LPFR_APP e TWR do FL105 para baixo
        hi = 24500; if (TmaCs(cs)) lo = 10500; else if (istarts(cs, "LPFR")) for (CController c = pl->ControllerSelectFirst(); c.IsValid(); c = pl->ControllerSelectNext(c)) if (c.IsController() && TmaCs(c.GetCallsign())) hi = 10500;
    }
    if (lo != g_evLo || hi != g_evHi || low != g_evB) { g_evLo = lo; g_evHi = hi; g_evB = low; RefreshAllLfr(); }
}
static bool EvMine(int st) { return st == FLIGHT_PLAN_STATE_ASSUMED || st == FLIGHT_PLAN_STATE_TRANSFER_FROM_ME_INITIATED; }
static bool EvCo(int st) { return st == FLIGHT_PLAN_STATE_COORDINATED || st == FLIGHT_PLAN_STATE_TRANSFER_TO_ME_INITIATED; }
static char EvTri(CFlightPlan &f, int lv, bool ex) {                    // '\' = para baixo, '}' = para cima, 0 = nada
    const int st = f.GetState(), lo = g_evLo, hi = g_evHi; if (!hi || lv < 1000 || (!EvMine(st) && !EvCo(st) && st != FLIGHT_PLAN_STATE_NOTIFIED)) return 0;
    if (ex) { const int r = f.GetFinalAltitude(); return lv <= hi && lv > hi - 1000 && r > hi ? '}' : lo && lv >= lo && lv < lo + 1000 && r > lv + 900 ? '\\' : 0; }
    if (EvMine(st)) return 0; if (st == FLIGHT_PLAN_STATE_NOTIFIED) { const int p = f.GetEntryCoordinationAltitude(); if (p > 2 && (p - lv > 50 || lv - p > 50)) return 0; }
    if (lv > hi) return '\\'; if (lv >= lo) return 0; if (g_evB) { const char *t = f.GetTrackingControllerCallsign(); if (!t || (!hasSub(t, "_APP") && !hasSub(t, "_TWR") && !TmaCs(t))) return 0; } return '}';
}
static int EvPel(CFlightPlan &f) {                                      // PEL a mostrar em vez do CFL: coordenado, ou por coordenar e sem nivel autorizado, se entrar pelo teto ou pelo chao. 0 = fica o CFL
    const int st = f.GetState(), p = f.GetEntryCoordinationAltitude(); if (p <= 2) return 0; if (EvCo(st)) return p;
    return st == FLIGHT_PLAN_STATE_NOTIFIED && f.GetControllerAssignedData().GetClearedAltitude() <= 0 && EvTri(f, p, false) ? p : 0;
}
static void EvPut(CFlightPlan &f, char *s, bool ex) {                   // junta o triangulo a um nivel ja escrito ("250", "A40")
    const int a = s[0] == 'A' ? 1 : 0; if (!TgBell() || slen(s) != 3 || s[a] < '0' || s[a] > '9' || s[2] < '0' || s[2] > '9') return; const char c = EvTri(f, stoi(s + a) * 100, ex); if (c) { s[3] = c; s[4] = 0; }
}
// ---------- chegadas na stand
struct ArG { char cs[12]; DWORD still, seen, in; bool gone; };
static ArG g_ag[60];
static bool ArGone(const char *cs) { for (int i = 0; i < 60; i++) if (g_ag[i].cs[0] && scmp(g_ag[i].cs, cs) == 0) return g_ag[i].gone; return false; }
static double ArNear(double la, double lo) {                            // milhas ate ao meio da stand mais perto
    double b = 99; for (int i = 0; i < g_nStands; i++) { const StandPoly &s = g_stands[i]; if (s.n < 3) continue; double x = 0, y = 0; for (int k = 0; k < s.n; k++) { x += s.la[k]; y += s.lo[k]; } const double d = RtNm(la, lo, x / s.n, y / s.n); if (d < b) b = d; } return b;
}
static void ArTick(CPlugIn *pl) {                                       // 1 vez por segundo
    const DWORD now = GetTickCount(); const CPosition arp = P(ARP_LA, ARP_LO); bool ch = false;
    for (CRadarTarget rt = pl->RadarTargetSelectFirst(); rt.IsValid(); rt = pl->RadarTargetSelectNext(rt)) {
        CRadarTargetPositionData pos = rt.GetPosition(); if (!pos.IsValid()) continue; const CPosition ac = pos.GetPosition(); if (arp.DistanceTo(ac) > 3) continue; CFlightPlan fp = FpOf(pl, rt); if (!fp.IsValid() || !ieq(fp.GetFlightPlanData().GetDestination(), g_apt)) continue;
        const char *cs = fp.GetCallsign(); int k = -1, o = 0; for (int i = 0; i < 60; i++) { if (g_ag[i].cs[0] && scmp(g_ag[i].cs, cs) == 0) { k = i; break; } if (g_ag[o].cs[0] && (!g_ag[i].cs[0] || now - g_ag[i].seen > now - g_ag[o].seen)) o = i; }
        if (k < 0) { k = o; scpy(g_ag[k].cs, cs, 12); g_ag[k].still = g_ag[k].in = 0; g_ag[k].gone = false; } ArG &r = g_ag[k]; r.seen = now;
        const int gs = pos.GetReportedGS(); if (pos.GetPressureAltitude() - g_elev > 300 && gs > 40) { r.gone = false; r.still = r.in = 0; continue; }   // no ar
        if (r.gone) continue; const char *g = fp.GetGroundState(); if (!SqParks(ac, gs)) r.in = 0; else if (!r.in) r.in = Nz(now); if (gs >= 3) r.still = 0; else if (!r.still) r.still = Nz(now); const DWORD w = r.still ? now - r.still : 0;
        if ((g && ieq(g, "PARK")) || (r.in && now - r.in >= SQ_OUT) || (w > 20000 && ArNear(ac.m_Latitude, ac.m_Longitude) < 0.035) || w > 300000) { r.gone = true; ch = true; }   // na stand; ao lado dela (parou fora das riscas); ou parado ha 5 minutos noutro sitio
    }
    if (ch) RefreshAllLfr();
}

// ---------- hora prevista de descolagem (TTOT): o CTOT, se houver; depois do push ou do arranque, essa hora mais 10 min de rolagem; antes disso o EOBT mais os 10 min
static struct TtR { char cs[12]; int m; DWORD t; } g_tt[40];
static int TtOf(const char *cs, const char *ctot, int eobt, const char *st, int now) {
    if (ctot && ctot[0]) { const int c = stoi(ctot); return c / 100 * 60 + c % 100; } const bool taxi = ieq(st, "TAXI") || ieq(st, "LINE UP") || ieq(st, "TAKE OFF"), on = taxi || ieq(st, "PUSH") || ieq(st, "START UP"); int b = -1;
    if (on) {
        const DWORD t = GetTickCount(); int o = 0, k = -1; for (int i = 0; i < 40; i++) { if (g_tt[i].cs[0] && scmp(g_tt[i].cs, cs) == 0) { k = i; break; } if (g_tt[o].cs[0] && (!g_tt[i].cs[0] || t - g_tt[i].t > t - g_tt[o].t)) o = i; }
        if (k < 0) { k = o; scpy(g_tt[k].cs, cs, 12); g_tt[k].m = now; } g_tt[k].t = t; b = g_tt[k].m + 10;
    } else if (eobt >= 0 && eobt < 2400) b = eobt / 100 * 60 + eobt % 100 + 10;
    const int m = now + (taxi ? 3 : on ? 5 : 10); if (b < 0) return m % 1440; const int d = ((b - m) % 1440 + 1440) % 1440; return (d < 720 ? b : m) % 1440;
}
