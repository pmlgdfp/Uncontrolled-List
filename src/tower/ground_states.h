// ======================================================================
//  v227: os avisos de pista do Ground Radar (RWY INCURSION, NO TOF CLR, CONFLICT) com as calhas
//   . O Ground Radar so sabe quem esta autorizado pelo estado no chao (TAXI, LINE UP, TAKE OFF). As calhas passam a dize-lo: a partida que se arrasta para cima da vermelha fica LINE UP,
//     a que volta para baixo fica TAXI, e o botao T/O da calha por cima da vermelha poe TAKE OFF (outro clique volta a LINE UP). Ao contrario ja era assim: LINE UP no menu sobe a calha.
//   . Quem pode mudar o estado e quem tem o voo assumido (ou quem arrastou, se ninguem o tem). Quando a calha muda no ecra de outro, o PC de quem tem o voo poe o estado.
//   . O botao T/O so aparece onde o Ground Radar tem o aviso CBM ligado (GRpluginSettings.txt / Local, System_CBM), ou com .LFRVL.
// ======================================================================
static int g_grN = 0; static bool g_grC = false;                         // quantos botoes de avisos tem a barra do Ground Radar (cada um ocupa 25 px a seguir a NORMAL / LVP); o CBM esta ligado?
static void GrRead() {
    static char ap[5] = ""; static DWORD at = 0; const DWORD now = GetTickCount(); if (at && ieq(ap, g_apt) && now - at < 60000) return; scpy(ap, g_apt, 5); at = Nz(now);
    static const char *const F[] = { "LPPC\\Plugins\\GroundRadar\\GRpluginSettings.txt", "LPPC\\Plugins\\GroundRadar\\GRpluginSettingsLocal.txt" };
    static const char *const K[] = { "System_APM=", "System_APW=", "System_RIM=", "System_CBM=", "System_ICM=", "System_OSM=", "System_RVM=", "System_ECM=", "System_RUM=" }; int v[9]; for (int &x : v) x = 1; bool any = false;
    for (int ps = 0; ps < 2; ps++) for (const char *f : F) {              // primeiro o que vale para todos, depois o do aeroporto; em cada vez, o ficheiro da vACC e a seguir o Local
        DWORD n = 0; char *b = RtRead(f, n); if (!b) continue; any = true; bool in = !ps;
        for (const char *p = b; *p;) {
            while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++; if (!*p) break;
            if (*p == '[') { char a[5] = ""; for (int i = 0; i < 4 && p[1 + i] && p[1 + i] != ']'; i++) { a[i] = p[1 + i]; a[i + 1] = 0; } in = ps && ieq(a, g_apt); }
            else if (in) for (int i = 0; i < 9; i++) if (istarts(p, K[i])) v[i] = p[11] == '-' ? -1 : stoi(p + 11);
            while (*p && *p != '\n') p++;
        }
        RtFree(b);
    }
    g_grN = 0; for (int x : v) if (any && x >= 0) g_grN++; g_grC = any && v[3] >= 0;
}
static bool SqTof() { GrRead(); return g_grC || g_sqVL; }
static bool SqSay(CPlugIn *pl, const char *cs, bool up) {                 // a calha desta partida passou para cima (LINE UP) ou para baixo (TAXI)
    CFlightPlan f = pl->FlightPlanSelect(cs); CRadarTarget r = pl->RadarTargetSelect(cs); if (!f.IsValid() || !SqStill(r)) return false; const bool on = SqGs(f) == 2; return up == on || GsSay(pl, cs, up ? "LINEUP" : "TAXI");
}
struct SqWas { char cs[12]; char sd; bool me; DWORD t; }; static SqWas g_sqW[2 * SQ_N];
static void SqKeys(CPlugIn *pl);
static void SqSync(CPlugIn *pl) {                                        // 1 vez por segundo: calhas que mudaram de lado (tambem no ecra de outro), de voos que sao meus
    SqKeys(pl); const DWORD now = GetTickCount(); for (SqWas &w : g_sqW) if (w.cs[0] && now - w.t > 8000) w.cs[0] = 0;
    for (int sd = 0; sd < 2; sd++) for (int i = 0; i < (sd ? g_nb : g_na); i++) {
        const Strip &s = sd ? g_below[i] : g_above[i]; if (s.arr) continue; SqWas *w = 0, *f = 0; for (SqWas &q : g_sqW) { if (q.cs[0] && ieq(q.cs, s.cs)) { w = &q; break; } if (!q.cs[0] && !f) f = &q; }
        if (!w) { if (!f) continue; w = f; scpy(w->cs, s.cs, 12); w->sd = (char)sd; w->me = false; } w->t = now; if (w->sd == sd) continue; if (!sd && SqBhOf(pl, i, false) >= 0) continue; w->sd = (char)sd; const bool me = w->me; w->me = false;   // v228: line up behind: so fica LINE UP quando a chegada passar
        CFlightPlan fp = pl->FlightPlanSelect(s.cs); if (fp.IsValid() && (me || fp.GetTrackingControllerIsMe())) SqSay(pl, s.cs, !sd);
    }
}
static bool SqTk(CFlightPlan &f);
static void SqUp(CPlugIn *pl, const char *cs, bool from) {                // largou-se esta partida por cima da vermelha (from = vinha de baixo): LINE UP, ou a espera da chegada que vai a frente
    int sd, ix; if (!SeqFind(cs, sd, ix) || sd) return; CRadarTarget r = pl->RadarTargetSelect(cs); CFlightPlan f = pl->FlightPlanSelect(cs); const bool bh = SqBhOf(pl, ix, true) >= 0 && !SqOnRw(r) && !SqTk(f); if (!bh) { if (from) SqSay(pl, cs, true); return; }
    SqWas *w = 0; for (SqWas &q : g_sqW) if (q.cs[0] && ieq(q.cs, cs)) w = &q; if (!w) for (SqWas &q : g_sqW) if (!q.cs[0]) { w = &q; scpy(q.cs, cs, 12); break; } if (!w) return; w->t = GetTickCount(); w->sd = 1; w->me = true; if (SqGs(f) == 2) SqSay(pl, cs, false);
}
static void SqUpAll(CPlugIn *pl, const char *cs, bool from) {             // largou-se esta calha por cima da vermelha: uma partida ve de quem fica atras; uma chegada, quem ficou atras dela (as outras nao mudam)
    int sd, ix; if (!SeqFind(cs, sd, ix) || sd) return; if (!g_above[ix].arr) { SqUp(pl, cs, from); return; }
    static char c[SQ_N][12]; int n = 0; for (int i = 0; i < ix; i++) if (!g_above[i].arr) scpy(c[n++], g_above[i].cs, 12); for (int i = 0; i < n; i++) SqUp(pl, c[i], false);
}
// descolagem dada (T/O) num voo que outro controlador tem: segue a chave S<voo> = 1 (core/shared_values.h) e e o PC dele que poe TAKE OFF; vazia = anulada
static bool SqTk(CFlightPlan &f) { return ieq(GsText(f), "TAKE OFF") || *KvGet(KvCs('S', f.GetCallsign())) != 0; }
static void SqTo(CPlugIn *pl, const char *cs) {                           // botao T/O
    CFlightPlan f = pl->FlightPlanSelect(cs); if (!f.IsValid()) return; const bool on = SqTk(f); char k[14]; scpy(k, KvCs('S', cs), 14); if (GsSay(pl, cs, on ? "LINEUP" : "DEPA")) { if (KvFind(k)) KvSet(k, ""); } else KvSet(k, on ? "" : "1");
}
static void SqGot(const char *cs) {                                       // chegou "anulada"
    CPlugIn *pl = g_msgPl; if (!pl) return; CFlightPlan f = pl->FlightPlanSelect(cs); CRadarTarget r = pl->RadarTargetSelect(cs); if (f.IsValid() && f.GetTrackingControllerIsMe() && SqStill(r) && ieq(GsText(f), "TAKE OFF")) GsSay(pl, cs, "LINEUP");
}
static void SqKeys(CPlugIn *pl) {                                        // 1 vez por segundo: as que chegaram
    for (KvR &r : g_kv) if (r.k[0] == 'S' && r.k[1] && r.v[0]) {
        int sd, ix; const char *cs = r.k + 1; CFlightPlan f = pl->FlightPlanSelect(cs); CRadarTarget t = pl->RadarTargetSelect(cs); const bool ok = f.IsValid() && SeqFind(cs, sd, ix) && !sd && SqStill(t);
        if (!ok || ieq(GsText(f), "TAKE OFF") || (f.GetTrackingControllerIsMe() && GsSay(pl, cs, "DEPA"))) { r.v[0] = 0; r.send = false; }   // ja esta, ou ja saiu daqui
    }
}
