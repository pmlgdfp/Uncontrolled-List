    // Departure List, Uncontrolled List, Traffic Management List, Lost List, Clock Window e Extended Label.
    // So aparecem no ecra TopSky (nunca no radar de solo). Cada janela arrasta-se pela barra de titulo.
    enum { LW_DEP = 0, LW_UNC, LW_TML, LW_LOST, LW_CLK, LW_EXT, LW_SEN, LW_SEC, LW_ETW, LW_GDL, LW_N };
    struct LWin { bool on; int x, y, font; bool hdr; int sort, flt, mask; bool red; };   // sort, flt, mask, red: escolhas dos menus (lists/list_style.h)
    LWin lw[LW_N]; static bool WOn(int i) { return i < LW_GDL ? M(1 << i) : X(MX_GDL); }   // a parte desta janela esta ligada? (bits 0 a 8; a Global Departure List e do segundo grupo)
    struct LCol { const char *h; const char *ip; int it; const char *lp; int lf; const char *rp; int rf; };
    enum { LMAXC = 15, CF_BOX = 1, CF_FRAME = 2, CF_GREENBOX = 4, CF_CHECK = 8, CF_DASH = 16, CF_UP = 32, CF_DN = 64, CF_RED = 128 };
    struct LRow { char cs[12]; char t[LMAXC][24]; COLORREF c[LMAXC]; unsigned char f[LMAXC]; int key; };

    void InitWins() {
        // Sensor Status: x negativo = encostada a direita do ecra
        static const int dx[LW_N] = { 0, 0, 1440, 700, 1300, 520, -250, 400, 400, 0 }, dy[LW_N] = { 46, 330, 206, 60, 25, 620, 330, 48, 300, 300 };
        for (int i = 0; i < 10; i++) { lsc[i] = 0; lnr[i] = 0; lvs[i] = 10; } LstInit();
        for (int i = 0; i < LW_N; i++) { lw[i].on = !ground && (MA() ? i != LW_LOST && (i < LW_SEC || i == LW_GDL) : WOn(i) && (i != LW_GDL || !M(MD_DEP))); lw[i].x = dx[i]; lw[i].y = dy[i]; lw[i].font = 0; lw[i].hdr = true; }
    }
    static void WKey(char *b, int i, const char *suf) { scpy(b, "LFR_W", 16); b[5] = (char)('0' + i); b[6] = '_'; scpy(b + 7, suf, 8); }
    void LoadWins() {
        char k[24];
        for (int i = 0; i < LW_N; i++) {
            int on = lw[i].on ? 1 : 0, h = lw[i].hdr ? 1 : 0;
            WKey(k, i, "on"); LoadInt(k, on); WKey(k, i, "x"); LoadInt(k, lw[i].x); WKey(k, i, "y"); LoadInt(k, lw[i].y);
            WKey(k, i, "z"); LoadInt(k, lw[i].font); WKey(k, i, "h"); LoadInt(k, h);
            lw[i].on = on != 0 && !ground && WOn(i); lw[i].hdr = h != 0; if (lw[i].font < 0 || lw[i].font > 2) lw[i].font = 0;
            int r = lw[i].red ? 1 : 0; WKey(k, i, "s"); LoadInt(k, lw[i].sort); WKey(k, i, "a"); LoadInt(k, lw[i].flt); WKey(k, i, "m"); LoadInt(k, lw[i].mask); WKey(k, i, "r"); LoadInt(k, r); lw[i].red = r != 0;
            if (lw[i].sort < 0 || lw[i].sort > 3) lw[i].sort = 0; if (lw[i].flt < 0 || lw[i].flt > 3) lw[i].flt = 0;
        }
        LoadInt("LFR_SEN_m", senMask);
        TmlOpen();
    }
    // v138: a Traffic Management List fica como foi deixada (aberta ou fechada); so abre sozinha se ainda nao houver nada gravado
    void TmlOpen() { int v = 0; if (!ground && M(MD_TML) && !JanGet(false, "LFR_W2_on", v)) lw[LW_TML].on = true; }
    void SaveWin(int i) {
        char k[24];
        WKey(k, i, "on"); SaveInt(k, lw[i].on ? 1 : 0); WKey(k, i, "x"); SaveInt(k, lw[i].x); WKey(k, i, "y"); SaveInt(k, lw[i].y);
        WKey(k, i, "z"); SaveInt(k, lw[i].font); WKey(k, i, "h"); SaveInt(k, lw[i].hdr ? 1 : 0);
        WKey(k, i, "s"); SaveInt(k, lw[i].sort); WKey(k, i, "a"); SaveInt(k, lw[i].flt); WKey(k, i, "m"); SaveInt(k, lw[i].mask); WKey(k, i, "r"); SaveInt(k, lw[i].red ? 1 : 0);
    }

    // -------------------------------------------------------------- colunas de cada lista
    // (mesmas funcoes de clique das listas do EuroScope/TopSky: abrir menus, SID, squawk, CFL...)
    const LCol *Cols(int li, int &nc) {
#define TS "TopSky plugin"
#define GR "Ground Radar plugin"
#define RM "Runway Manager"
        static const LCol dep[] = {
            { "C/S", TS, 10021, TS, 6, TS, 39 }, { "CTOT", RM, 5, 0, 0, 0, 0 }, { "ATYPE", TS, 10028, 0, 0, 0, 0 },
            { "STD", GR, 1, 0, 0, 0, 0 }, { "ADES", TS, 10008, TS, 1001, TS, 39 }, { "SID", TS, 10011, 0, 17, TS, 155 },
            { "ASSR", TS, 10041, TS, 62, TS, 62 }, { "CFL", TS, 10049, TS, 109, TS, 109 }, { "", 0, 58, 0, 27, 0, 0 },
            { "STS", GR, 3, GR, 13, GR, 13 }, { "TEXT2", TS, 10059, TS, 2, TS, 2 } };
        static const LCol unc[] = {
            { "C/S", TS, 10021, TS, 6, 0, 0 }, { "ASSR", TS, 10041, TS, 62, TS, 81 }, { "ADEP", TS, 10007, 0, 0, 0, 0 }, { "ATD", TS, 10055, TS, 93, TS, 98 },
            { "ADES", TS, 10008, TS, 1001, TS, 7 }, { "LFUNC", 0, 0, 0, 0, 0, 0 }, { "OP_TEXT", TS, 10058, TS, 11, 0, 0 }, { "TEXT2", TS, 10059, TS, 2, 0, 0 } };
        static const LCol tml[] = {
            { "C/S", TS, 10021, TS, 6, 0, 0 }, { "AFL", TS, 10013, TS, 22, TS, 151 }, { "ATYP", TS, 10028, TS, 24, 0, 0 },
            { "W", TS, 10032, TS, 104, 0, 0 }, { "SQ", TS, 10109, 0, 0, 0, 0 }, { "ETO", TS, 10078, 0, 0, 0, 0 },
            { "EAT", TS, 10132, TS, 164, 0, 0 }, { "STAR", TS, 10012, 0, 18, TS, 124 }, { "ARWY", TS, 10010, 0, 19, 0, 0 },
            { "HOLD", TS, 10096, TS, 120, 0, 0 } };
        static const LCol lost[] = {
            { "C/S", TS, 10021, TS, 6, 0, 0 }, { "Lost", 0, 0, 0, 0, 0, 0 }, { "Why", 0, 0, 0, 0, 0, 0 }, { "POS", 0, 0, 0, 0, 0, 0 },
            { "ASSR", TS, 10041, TS, 62, 0, 0 }, { "FPASD", 0, 0, 0, 0, 0, 0 }, { "Mbr", 0, 0, 0, 0, 0, 0 }, { "C", 0, 0, 0, -1, 0, 0 } };
        static const LCol sec[] = {
            { "C/S", TS, 10021, TS, 6, 0, 0 }, { "ETN", 0, 0, 0, 0, 0, 0 }, { "PEL", TS, 10001, TS, 68, TS, 110 }, { "COPN", TS, 10004, TS, 45, TS, 99 }, { "ATYP", TS, 10028, TS, 24, 0, 0 },
            { "CFL", TS, 10002, TS, 12, TS, 110 }, { "SID", TS, 10011, 0, 17, TS, 123 }, { "ADES", TS, 10008, TS, 1001, TS, 7 }, { "SI", TS, 10014, TS, 100, TS, 7 }, { "ETA", 0, 0, 0, 0, 0, 0 },
            { "STAR", TS, 10012, 0, 18, TS, 124 }, { "ARWY", TS, 10010, 0, 19, 0, 0 }, { "SQ", TS, 10109, 0, 0, 0, 0 }, { "OP_TEXT", TS, 10058, TS, 11, 0, 0 }, { "TEXT2", TS, 10059, TS, 2, 0, 0 } };
        static const LCol etw[] = {
            { "C/S", TS, 10021, TS, 6, 0, 0 }, { "ETN", 0, 0, 0, 0, 0, 0 }, { "PEL", TS, 10001, TS, 68, TS, 110 }, { "SID", TS, 10011, 0, 17, TS, 123 }, { "DRWY", TS, 10009, 0, 19, 0, 0 },
            { "ATYP", TS, 10028, 0, 0, 0, 0 }, { "RFL", TS, 10006, TS, 59, TS, 84 }, { "ASSR", TS, 10041, TS, 62, TS, 81 }, { "ADEP", TS, 10007, 0, 0, 0, 0 }, { "ADES", TS, 10008, TS, 1001, TS, 7 } };
        static const LCol gdl[] = {   // v226: Global Departure List (segundo ecra do APP de Faro, em baixo a esquerda)
            { "C/S", TS, 10021, TS, 6, 0, 0 }, { "ADEP", TS, 10007, 0, 0, 0, 0 }, { "ADES", TS, 10008, TS, 1001, TS, 7 }, { "ASSR", TS, 10041, TS, 62, TS, 81 }, { "DEP", TS, 10066, TS, 101, TS, 93 } };
#undef TS
#undef GR
#undef RM
        switch (li) {
        case LW_EXT:
        case LW_DEP: nc = sizeof(dep) / sizeof(dep[0]); return dep;
        case LW_UNC: nc = sizeof(unc) / sizeof(unc[0]); return unc;
        case LW_TML: nc = sizeof(tml) / sizeof(tml[0]); return tml;
        case LW_SEC: nc = sizeof(sec) / sizeof(sec[0]); return sec;
        case LW_ETW: nc = sizeof(etw) / sizeof(etw[0]); return etw;
        case LW_GDL: nc = sizeof(gdl) / sizeof(gdl[0]); return gdl;
        default: nc = sizeof(lost) / sizeof(lost[0]); return lost;
        }
    }
    static void RowClear(LRow &r) { r.cs[0] = 0; r.key = 0; for (int c = 0; c < LMAXC; c++) { r.t[c][0] = 0; r.c[c] = 0; r.f[c] = 0; } }
    static void Cell(LRow &r, int c, const char *s, COLORREF col, unsigned char fl = 0) { scpy(r.t[c], s ? s : "", 24); r.c[c] = col; r.f[c] = fl; }
    static void Lvl(int alt, char *o) {   // nivel com 3 algarismos (060), ou ILS/VA
        o[0] = 0;
        if (alt == 1) { scpy(o, "ILS", 4); return; }
        if (alt == 2) { scpy(o, "VA", 4); return; }
        if (alt <= 0) return;
        int f = (alt + 50) / 100; if (f > 999) f = 999; Pad(f, 3, o);
    }
    static void Text2(const char *sp, char *o) {   // OP-TEXT2 (scratch pad), como o TopSky: mais de 10 letras = 9 + ">"
        o[0] = 0;
        if (!sp || !sp[0] || SpHid(sp)) return;
        while (*sp == '*') sp++;             // o * que o plugin poe a frente (ver a funcao 7116) nao se mostra
        int n = slen(sp);
        if (n > 10) { scpy(o, sp, 10); o[9] = '>'; o[10] = 0; } else scpy(o, sp, 12);
    }
    static void SortRows(LRow *r, int n) {
        for (int i = 1; i < n; i++)
            for (int j = i; j > 0 && (r[j - 1].key > r[j].key || (r[j - 1].key == r[j].key && scmp(r[j - 1].cs, r[j].cs) > 0)); j--) { LRow t = r[j]; r[j] = r[j - 1]; r[j - 1] = t; }
    }

    // -------------------------------------------------------------- dados das listas
    int BuildDep(LRow *r, int max) {
        CPlugIn *pl = GetPlugIn(); int n = 0;
        const COLORREF G = RGB(150, 215, 150);
        CPosition arp = P(ARP_LA, ARP_LO);
        for (CFlightPlan fp = pl->FlightPlanSelectFirst(); fp.IsValid() && n < max; fp = pl->FlightPlanSelectNext(fp)) {
            CFlightPlanData fd = fp.GetFlightPlanData();
            if (!ieq(fd.GetOrigin(), g_apt)) continue;
            CRadarTarget rt = pl->RadarTargetSelect(fp.GetCallsign());
            if (!rt.IsValid() || !rt.GetPosition().IsValid()) continue;
            CRadarTargetPositionData pos = rt.GetPosition();
            if (arp.DistanceTo(pos.GetPosition()) > 8.0 || pos.GetPressureAltitude() - g_elev > 1500) continue;
            CFlightPlanControllerAssignedData ad = fp.GetControllerAssignedData();
            LRow &w = r[n]; RowClear(w); scpy(w.cs, fp.GetCallsign(), 12);
            char b[24];
            Cell(w, 0, w.cs, G); { char ct[8]; CtotText(w.cs, ct); int lf = CtotLeft(w.cs); Cell(w, 1, ct, (lf <= 5 && lf >= 0) ? RGB(255, 170, 60) : (lf < 0 ? RGB(255, 90, 80) : G)); } Cell(w, 2, fd.GetAircraftFPType(), G);
            const char *st = ""; int sd, ix;
            {   // stand onde esta parado (memorizada para depois do push), a escrita a mao, ou a da fita
                DepStand *ds = DepStandGet(w.cs, false);
                if (!(ds && ds->man) && pos.GetReportedGS() < 3 && pos.GetPressureAltitude() - g_elev < 300) {
                    const char *at = StandAt(pos.GetPosition());
                    if (*at) { if (!ds) ds = DepStandGet(w.cs, true); scpy(ds->st, at, 8); }
                }
                if (ds && ds->st[0]) st = ds->st;
                else if (SeqFind(w.cs, sd, ix)) { Strip &s = sd ? g_below[ix] : g_above[ix]; if (s.stand[0]) st = s.stand; }
            }
            Cell(w, 3, st, G); Cell(w, 4, fd.GetDestination(), G); { char q[12]; SdTxt(pl, fp, false, q); Cell(w, 5, q, G); }
            Cell(w, 6, ad.GetSquawk(), G); Lvl(ad.GetClearedAltitude(), b); Cell(w, 7, b, G);
            Cell(w, 8, fp.GetClearenceFlag() ? "1" : "0", G, CF_BOX);
            Cell(w, 9, GsText(fp), G); Text2(ad.GetScratchPadString(), b); Cell(w, 10, b, G);
            int e = stoi(fd.GetEstimatedDepartureTime()); w.key = e < 0 ? 9999 : e;
            n++;
        }
        SortRows(r, n); return n;
    }
    int BuildUnc(LRow *r, int max) {
        CPlugIn *pl = GetPlugIn(); int n = 0;
        const COLORREF GRY = RGB(135, 128, 118), WHT = RGB(220, 220, 220), CYA = RGB(110, 226, 232), G = RGB(15, 185, 15); const int flt = lw[LW_UNC].flt;
        for (CFlightPlan fp = pl->FlightPlanSelectFirst(); fp.IsValid() && n < max; fp = pl->FlightPlanSelectNext(fp)) {
            CFlightPlanData fd = fp.GetFlightPlanData();
            const char *pt = fd.GetPlanType();
            if (!pt || upc(pt[0]) != 'V') continue;                                   // so VFR
            int stt = fp.GetState();
            if (stt == FLIGHT_PLAN_STATE_ASSUMED) continue;                           // nao assumidos
            CRadarTarget rt = pl->RadarTargetSelect(fp.GetCallsign());
            if (!rt.IsValid() || !rt.GetPosition().IsValid()) continue;
            CPosition ac = rt.GetPosition().GetPosition();
            if (!InVfrArea(ac.m_Latitude, ac.m_Longitude)) continue;
            if (flt == 1 || flt == 2) { const bool m = IsMil(fp); if (m != (flt == 2)) continue; }
            LRow &w = r[n]; RowClear(w); scpy(w.cs, fp.GetCallsign(), 12); char un[8]; UnitName(fp.GetTrackingControllerCallsign(), un);
            const bool co = stt == FLIGHT_PLAN_STATE_TRANSFER_TO_ME_INITIATED || stt == FLIGHT_PLAN_STATE_COORDINATED; const COLORREF tx = co || un[0] || stt == FLIGHT_PLAN_STATE_NOTIFIED ? WHT : GRY;
            const char *sq = fp.GetControllerAssignedData().GetSquawk(), *at = fd.GetActualDepartureTime(); char b[24];
            Cell(w, 0, w.cs, co ? CYA : tx); Cell(w, 1, sq, sq && sq[0] && rt.GetPosition().GetTransponderC() && !ieq(sq, rt.GetPosition().GetSquawk()) ? G : tx);
            Cell(w, 2, fd.GetOrigin(), tx); Cell(w, 3, at && at[0] && !ieq(at, "0000") && !ieq(at, "0") ? at : "", tx); Cell(w, 4, fd.GetDestination(), tx); Cell(w, 5, un, tx);
            Text2(fp.GetControllerAssignedData().GetScratchPadString(), b); Cell(w, 7, b, tx);
            n++;
        }
        SortRows(r, n); return n;
    }
    // equipamento CPDLC no plano de voo (J1 a J7 no campo 10a: "A320/M-SDE3FGHIJ1RWXY/LB1")
    // nivel do aviao como na etiqueta: altitude (A38) ate a altitude de transicao, nivel de voo (043) acima dela.
    // No EuroScope GetPressureAltitude() e a altitude verdadeira (QNH) e GetFlightLevel() o nivel de voo (1013).
    static void AflTxt(CPlugIn *pl, CRadarTargetPositionData &pos, char *b) {
        int ta = pl->GetTransitionAltitude(); if (ta <= 0) ta = 4000;
        int alt = pos.GetPressureAltitude(), v = (alt + 50) / 100;
        if (alt <= ta) { b[0] = 'A'; Pad(v < 0 ? 0 : v, 2, b + 1); return; }
        v = (pos.GetFlightLevel() + 50) / 100; Pad(v < 0 ? 0 : (v > 999 ? 999 : v), 3, b);
    }
    static bool CpdlcFl(CFlightPlan &fp) { CFlightPlanControllerAssignedData ad = fp.GetControllerAssignedData(); return CpdlcOn(ad); }
    static bool CpdlcOn(CFlightPlanControllerAssignedData &ad) {   // CPDLC ligado: o TopSky guarda "/cpdlc/" nas anotacoes da ficha do voo
        for (int i = 0; i < 9; i++) { const char *s = ad.GetFlightStripAnnotation(i); if (s && hasSub(s, "/cpdlc/")) return true; }
        return false;
    }
    static bool HasCpdlc(const char *s) {
        for (; s && *s; s++) if (*s == 'J' && s[1] >= '1' && s[1] <= '7') return true;
        return false;
    }
    int BuildTml(LRow *r, int max) {
        CPlugIn *pl = GetPlugIn(); int n = 0;
        const COLORREF WHT = RGB(220, 220, 220), G = RGB(15, 185, 15), LGR = RGB(150, 215, 150), DIM = RGB(111, 153, 110);   // meus, propostas, coordenados, avisados
        LFR_SYSTEMTIME stm; GetSystemTime(&stm); int nowM = stm.wHour * 60 + stm.wMinute;
        for (CFlightPlan fp = pl->FlightPlanSelectFirst(); fp.IsValid() && n < max; fp = pl->FlightPlanSelectNext(fp)) {
            CFlightPlanData fd = fp.GetFlightPlanData();
            if (!ieq(fd.GetDestination(), g_apt)) continue;
            CRadarTarget rt = pl->RadarTargetSelect(fp.GetCallsign());
            if (!rt.IsValid() || !rt.GetPosition().IsValid()) continue;
            CRadarTargetPositionData pos = rt.GetPosition();
            int alt = pos.GetPressureAltitude();
            if (alt - g_elev < 300 && pos.GetReportedGS() < 80) continue;          // ja no chao
            CFlightPlanExtractedRoute er = fp.GetExtractedRoute();
            int np = er.GetPointsNumber(), mins = -1;
            for (int i = 0; i < np; i++) {                                              // ETO sobre FR928 / FR910
                const char *nm = er.GetPointName(i);
                if (nm && (ieq(nm, "FR928") || ieq(nm, "FR910"))) { int m = er.GetPointDistanceInMinutes(i); if (m >= 0) { mins = m; break; } }
            }
            if (mins < 0 && np > 0) mins = er.GetPointDistanceInMinutes(np - 1);       // senao, ETA
            if (mins < 0 || mins > 60) continue;
            int stt = fp.GetState();
            bool mine = fp.GetTrackingControllerIsMe();
            const unsigned char fr = CsBox(fp.GetCallsign(), fd.GetAircraftInfo());
            const COLORREF tx = mine ? WHT : stt == FLIGHT_PLAN_STATE_TRANSFER_TO_ME_INITIATED || stt == FLIGHT_PLAN_STATE_COORDINATED ? LGR : DIM; bool as, ar; RtAsg(fd, as, ar);
            LRow &w = r[n]; RowClear(w); scpy(w.cs, fp.GetCallsign(), 12);
            char b[24], wt[2] = { fd.GetAircraftWtc(), 0 };
            Cell(w, 0, w.cs, tx, fr);
            AflTxt(pl, pos, b); Cell(w, 1, b, tx);
            Cell(w, 2, fd.GetAircraftFPType(), tx); Cell(w, 3, wt, tx); Cell(w, 4, "", tx);
            HHMM(nowM + mins, b); Cell(w, 5, b, tx); Cell(w, 6, "", tx);
            const char *star = ProcName(fd.GetStarName());
            if (star && star[0]) Cell(w, 7, star, as ? tx : G); else Cell(w, 7, "", G, CF_GREENBOX);
            Cell(w, 8, fd.GetArrivalRwy(), ar ? tx : G); Cell(w, 9, "HOLD", tx);
            w.key = mins; n++;
        }
        for (int i = 0; i < g_nTrf && n < max; i++) {                                    // ainda fora do alcance (dados da rede)
            const Trf &t = g_trf[i]; int m = TrfEta(t, 60); if (m < 0 || pl->RadarTargetSelect(t.cs).IsValid()) continue;
            LRow &w = r[n]; RowClear(w); scpy(w.cs, t.cs, 12); char b[24]; Cell(w, 0, w.cs, DIM);
            Pad(t.fl < 0 ? 0 : (t.fl + 50) / 100, 3, b); Cell(w, 1, b, DIM); Cell(w, 2, t.ty, DIM);
            for (int c = 3; c < 10; c++) Cell(w, c, "", DIM);
            HHMM(nowM + m, b); Cell(w, 5, b, DIM); w.key = m; n++;
        }
        SortRows(r, n); return n;
    }
    int BuildLost(LRow *r, int max) {
        int n = 0; const COLORREF WHT = RGB(220, 220, 220);
        for (int i = 0; i < 40 && n < max; i++) {
            LostRec &q = g_lost[i];
            if (!q.used || !q.lost) continue;
            if (!lw[LW_LOST].flt) { CFlightPlan fp = GetPlugIn()->FlightPlanSelect(q.cs); if (fp.IsValid() && ieq(fp.GetFlightPlanData().GetDestination(), g_apt) && P(ARP_LA, ARP_LO).DistanceTo(P(q.la, q.lo)) < 8.0) continue; }   // ADES Filter
            LRow &w = r[n]; RowClear(w); scpy(w.cs, q.cs, 12);
            char b[24]; LostPos(q.la, q.lo, b);
            Cell(w, 0, q.cs, WHT); Cell(w, 1, q.t, WHT); Cell(w, 2, q.why, WHT); Cell(w, 3, b, WHT); Cell(w, 4, q.sq, WHT);
            Cell(w, 5, "", WHT); Cell(w, 6, "", WHT); Cell(w, 7, q.chk ? "1" : "0", WHT, CF_CHECK);
            w.key = -(int)(q.lostAt / 1000); n++;   // mais recente primeiro
        }
        SortRows(r, n); return n;
    }

    void Text2Edit(const char *cs, RECT Area) {                         // TEXT2: nas listas, e na Extended Label a primeira linha e o OP_TEXT2
        CPlugIn *pl = GetPlugIn(); CFlightPlan fp = pl->FlightPlanSelect(cs); if (!fp.IsValid()) return;
        pl->SetASELAircraft(fp); RcPick(cs); scpy(g_txtEditCs, cs, 12); scpy(g_extCs, cs, 12); g_extFar = false;
        const char *sp = fp.GetControllerAssignedData().GetScratchPadString();
        if (!sp || SpHid(sp)) sp = "";
        while (*sp == '*') sp++;
        pl->OpenPopupEdit(Area, 7116, sp); RequestRefresh();
    }
    void ListCellClick(const char *id, POINT Pt, RECT Area, int Button) {
        int li = id[2] - '0', c = (id[4] - '0') * 10 + (id[5] - '0');
        const char *cs = id + 7;
        int nc; const LCol *cols = Cols(li, nc);
        if (c < 0 || c >= nc) return;
        const LCol &k = cols[c];
        if (li == LW_DEP && c == 3) {   // STD: escolher / escrever a stand da partida
            CPlugIn *pl = GetPlugIn(); scpy(g_depEditCs, cs, 12);
            DepStand *ds = DepStandGet(cs, false);
            pl->OpenPopupList(Area, "Stand", 2);
            int idx[200]; int nn = 0;
            for (int i = 0; i < g_nStands && nn < 200; i++) idx[nn++] = i;
            for (int i = 1; i < nn; i++)
                for (int j = i; j > 0 && standCmp(g_stands[idx[j - 1]].name, g_stands[idx[j]].name) > 0; j--) { int t = idx[j]; idx[j] = idx[j - 1]; idx[j - 1] = t; }
            for (int i = 0; i < nn; i++) {
                const char *nm = g_stands[idx[i]].name; const char *who = StandBusy(pl, nm, cs);
                pl->AddPopupListElement(nm, who, 7111, ds && ieq(nm, ds->st), POPUP_ELEMENT_NO_CHECKBOX, false, false);
            }
            pl->AddPopupListElement("AUTO", "", 7112, !(ds && ds->man), POPUP_ELEMENT_NO_CHECKBOX, false, true);
            pl->AddPopupListElement("Write...", "", 7113, false, POPUP_ELEMENT_NO_CHECKBOX, false, true);
            return;
        }
        if ((li == LW_DEP && c == 10) || (li == LW_UNC && c == 7) || (li == LW_SEC && c == 14)) {   // TEXT2: escrever diretamente, sem ser preciso o *
            Text2Edit(cs, Area); return;
        }
        if (k.lf == -1) {   // Lost List: indicador de verificacao local (C)
            LostRec *q = LostFind(cs, false); if (q) q->chk = !q->chk; RequestRefresh(); return;
        }
        CPlugIn *pl = GetPlugIn();
        CFlightPlan fp = pl->FlightPlanSelect(cs);
        if (!pl->RadarTargetSelect(cs).IsValid() && FarClick(cs, Button)) return;   // v137: ainda fora do alcance
        if (fp.IsValid()) { pl->SetASELAircraft(fp); RcPick(cs); if (li != LW_EXT) { scpy(g_extCs, cs, 12); g_extFar = false; if (c == 0 && g_extAuto) lw[LW_EXT].on = true; } }   // v182: a Extended Label passa para este voo mesmo que ele ja estivesse selecionado
        if (Button != BUTTON_RIGHT && k.lf == TAG_ITEM_FUNCTION_ASSIGNED_SID && fp.IsValid() && SdHas(pl, fp)) { SdOpen(cs, Pt, Area, true); RequestRefresh(); return; }   // SID: a mesma lista das calhas, com RWY HDG
        const char *fpl = Button == BUTTON_RIGHT ? k.rp : k.lp; int fn = Button == BUTTON_RIGHT ? k.rf : k.lf;
        if (fn > 0) StartTagFunction(cs, k.ip, k.it, "", fpl, fn, Pt, Area);
        RequestRefresh();
    }

    void DrawLists(HDC dc) {
        static LRow rows[60]; int n;
        if (lw[LW_DEP].on) { n = BuildDep(rows, 60); DrawList(dc, LW_DEP, "Departure List", rows, n); }
        if (lw[LW_UNC].on) { n = BuildUnc(rows, 60); DrawList(dc, LW_UNC, "Uncontrolled List ", rows, n); }
        if (lw[LW_TML].on) { n = BuildTml(rows, 60); DrawList(dc, LW_TML, g_faro ? "FR928 Traffic Management List" : "Traffic Management List", rows, n); }
        if (M(MD_LOST) && (lw[LW_LOST].on || LostCount() > 0)) { n = BuildLost(rows, 40); if (n || lw[LW_LOST].on) DrawList(dc, LW_LOST, "LOST LIST ", rows, n); }   // abre sozinha quando ha voos perdidos (como no TopSky)
        if (lw[LW_SEC].on) { n = BuildSec(rows, 60); DrawList(dc, LW_SEC, "Sector List ", rows, n); }
        if (lw[LW_ETW].on) { n = BuildEtw(rows, 60); DrawList(dc, LW_ETW, "ETWR List ", rows, n); }
        if (lw[LW_GDL].on) { n = BuildGdl(rows, 60); DrawList(dc, LW_GDL, "Global Departure List", rows, n); }
        if (lw[LW_CLK].on) DrawClock(dc);
        if (lw[LW_SEN].on) DrawSensor(dc);
        DrawExtLabel(dc);
    }

    // Radares (R), WAM (W) e ADS-B (A) com o estado no ARTAS. Os botoes RADAR / WAM / ADS-B mostram ou escondem
    // cada tipo. v125: o estado e calculado com os dados que chegam aqui (VATSIM): um sensor esta "Operational"
    // quando, na zona que cobre, chegaram posicoes de avioes nos ultimos 15 s; sem dados ou sem ligacao = "Unknown".
    // Zonas aproximadas: S = sul (abaixo de 38N18'), C = centro, N = norte (acima de 40N18'), M = Madeira.
    int senMask = 7, senUnk = 0;
    int senCnt[16], senAge[16];
    void SensorUpdate() {
        enum { S = 1, C = 2, N = 4, M = 8 };
        static const unsigned char ZN[16] = { S | C, C, C | N, S, S | C, S | C | N, C | N, M, N, C, M, S, N, N, C | N, S | C | N | M };
        int zc[4] = { 0, 0, 0, 0 }, za[4] = { 999, 999, 999, 999 }; SnLoad(); int sc[16], sa[16]; for (int i = 0; i < 16; i++) { sc[i] = 0; sa[i] = 999; }
        CPlugIn *pl = GetPlugIn();
        bool con = pl->GetConnectionType() != CONNECTION_TYPE_NO;
        if (con)
            for (CRadarTarget rt = pl->RadarTargetSelectFirst(); rt.IsValid(); rt = pl->RadarTargetSelectNext(rt)) {
                CRadarTargetPositionData pos = rt.GetPosition(); if (!pos.IsValid()) continue;
                int age = pos.GetReceivedTime(); if (age < 0 || age > 15) continue;
                CPosition p = pos.GetPosition(); double la = p.m_Latitude, lo = p.m_Longitude;
                for (int i = 0; i < g_snC; i++) if (RtNm(la, lo, g_snP[i][0], g_snP[i][1]) <= g_snP[i][2]) { sc[i]++; if (age < sa[i]) sa[i] = age; }
                int z = -1;
                if (la > 29.0 && la < 34.5 && lo > -19.5 && lo < -14.5) z = 3;
                else if (la > 35.5 && la < 43.0 && lo > -11.5 && lo < -5.5) z = la < 38.3 ? 0 : la < 40.3 ? 1 : 2;
                if (z < 0) continue;
                zc[z]++; if (age < za[z]) za[z] = age;
            }
        senUnk = 0;
        for (int i = 0; i < 16; i++) {
            senCnt[i] = 0; senAge[i] = 999;
            if (g_snC > 0) { senCnt[i] = sc[i]; senAge[i] = sa[i]; }
            else for (int z = 0; z < 4; z++) if (ZN[i] & (1 << z)) { senCnt[i] += zc[z]; if (za[z] < senAge[i]) senAge[i] = za[z]; }
            if (!con || senCnt[i] == 0) senUnk |= 1 << i;
        }
    }
    void DrawSensor(HDC dc) {
        SensorUpdate();
        static const char *const NM0[] = { "MSSR_FOI", "MSSR_ASP", "MSSR_CBL", "MSSR_FAR", "MSSR_LIS", "MSSR_MTJ", "MSSR_PRT",
                                          "MSSR_PST", "MSSR_VAL", "LISW", "MADW", "MFAW", "NORR", "NORT", "VISW", "ADSBI" };
        const char *NM[16]; const int NS = g_snC > 0 ? g_snC : 16; for (int i = 0; i < 16; i++) NM[i] = g_snC > 0 ? (i < NS ? g_snN[i] : "") : NM0[i]; const char *const TY = g_snC > 0 ? g_snT : "RRRRRRRRRWWWWWWA";
        static const char *const BT[] = { "RADAR", "WAM", "ADS-B" };
        const COLORREF BG = RGB(74, 80, 85), HDR = RGB(210, 210, 210), TXT = RGB(210, 210, 210), BTN = RGB(61, 121, 148), YEL = RGB(240, 225, 41);
        static const int FL[3] = { 14, 18, 20 }, FM[3] = { 14, 18, 18 }, AR[3] = { 18, 26, 30 }, AB[3] = { 21, 30, 30 };
        const int fi = lw[LW_SEN].font < 0 || lw[LW_SEN].font > 2 ? 0 : lw[LW_SEN].font, RH = AR[fi], BH = AB[fi];
        SetBkMode(dc, TRANSPARENT);
        HFONT fB = FontN(FM[fi], 400, "LPFR Sans"),
              fR = CreateFontA(-FL[fi], 0, 0, 0, 400, 0, 0, 0, ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, "LPFR Type");
        HGDIOBJ old = SelectObject(dc, fR);
        SIZE z; GetTextExtentPoint32A(dc, "0", 1, &z); int cw = z.cx, lh = z.cy;
        const int pad = 9, TB = UI_TB;
        int W = 332 * cw / 9;
        int n = 0; for (int i = 0; i < NS; i++) { int b = TY[i] == 'R' ? 1 : TY[i] == 'W' ? 2 : 4; if (senMask & b) n++; }
        const int HH = lw[LW_SEN].hdr ? lh + 1 : 4;
        int H = TB + 3 + BH + 4 + HH + 1 + n * RH + 4 + 5;
        int x = lw[LW_SEN].x, y = lw[LW_SEN].y;
        if (x < 0) { RECT ra = GetRadarArea(); x = ra.right - W - 4; }
        UiClamp(x, y, W, H);
        UiWin(dc, x, y, W, H, BG);
        UiTitle(dc, x, y, W, "Sensor Status", "LWT6", "LWX6");
        int by = y + TB + 3, bx = x + pad;
        Text(dc, bx, by + (BH - lh) / 2, "Show :", TXT); bx += 62 * cw / 9;
        SelectObject(dc, fB);
        SIZE zb; GetTextExtentPoint32A(dc, "A", 1, &zb);
        for (int b = 0; b < 3; b++) {
            int bw = 59 * cw / 9; RECT r = mkrect(bx, by, bx + bw, by + BH);
            bool on = (senMask >> b) & 1;
            Fill(dc, r, on ? BTN : RGB(97, 97, 97));
            Fill(dc, mkrect(r.left, r.top, r.right, r.top + 2), UiBev()); Fill(dc, mkrect(r.left, r.top, r.left + 2, r.bottom), UiBev());
            Line(dc, r.right - 1, r.top + 1, r.right - 1, r.bottom, UiDrk()); Line(dc, r.left + 1, r.bottom - 1, r.right, r.bottom - 1, UiDrk());
            Text(dc, bx + (bw - TextW(dc, BT[b])) / 2 + 1, by + (BH - zb.cy) / 2, BT[b], TXT);
            char id[8] = "LSB0"; id[3] = (char)('0' + b);
            AddScreenObject(33, id, r, false, on ? "Hide this sensor type" : "Show this sensor type");
            bx += bw + 4;
        }
        SelectObject(dc, fR);
        int yy = by + BH + 4;
        const int cT = x + pad + 2, cN = cT + 43 * cw / 9, cS = cT + 138 * cw / 9;
        if (lw[LW_SEN].hdr) { Text(dc, cT, yy, "Type", HDR); Text(dc, cN, yy, "Name", HDR); Text(dc, cS, yy, "ARTAS", HDR); }
        yy += HH;
        UiSunk(dc, x + 3, yy, x + W - 5, yy + 1 + n * RH + 4);
        yy += 1;
        for (int i = 0; i < NS; i++) {
            int b = TY[i] == 'R' ? 1 : TY[i] == 'W' ? 2 : 4; if (!(senMask & b)) continue;
            char t[2] = { TY[i], 0 }; const int ty = yy + (RH - lh) / 2;
            bool unk = (senUnk >> i) & 1;
            Text(dc, cT, ty, t, TXT); Text(dc, cN, ty, NM[i], TXT); Text(dc, cS, ty, unk ? "Unknown" : "Operational", unk ? YEL : TXT);
            char id[8] = "LSS00"; id[3] = (char)('0' + i / 10); id[4] = (char)('0' + i % 10);
            char tip[64]; int k = 0; char nb[12];
            if (unk) { scpy(tip, "No position data in this coverage", 64); }
            else {
                itos(senCnt[i], nb); for (char *q = nb; *q; q++) tip[k++] = *q;
                const char *s1 = " tracks, last update "; for (; *s1; s1++) tip[k++] = *s1;
                itos(senAge[i], nb); for (char *q = nb; *q; q++) tip[k++] = *q;
                tip[k++] = ' '; tip[k++] = 's'; tip[k] = 0;
            }
            AddScreenObject(33, id, mkrect(cS - 2, yy, cS + cw * 11 + 2, yy + RH), false, tip);
            yy += RH;
        }
        SelectObject(dc, old); DeleteObject(fB); DeleteObject(fR);
    }
    bool SensorClick(const char *id) {
        if (id[0] != 'L' || id[1] != 'S') return false;
        if (id[2] == 'B' && id[3] >= '0' && id[3] <= '2' && !id[4]) { senMask ^= 1 << (id[3] - '0'); SaveInt("LFR_SEN_m", senMask); }
        else if (id[2] == 'S' && id[3] >= '0' && id[3] <= '9' && id[4] >= '0' && id[4] <= '9' && !id[5]) {
            (void)id;   // v125: o estado ja nao se muda a mao (vem dos dados recebidos)
        } else return false;
        RequestRefresh(); return true;
    }

    void DrawClock(HDC dc) {
        LFR_SYSTEMTIME st; GetSystemTime(&st); char t[6]; HHMM(st.wHour * 60 + st.wMinute, t);
        // mesmas cores das outras janelas (listas e Active Positions)
        const COLORREF BODY = RGB(74, 80, 85), DIG = RGB(226, 228, 232);
        const int W = 130, TB = UI_TB, BH = 66;
        int x = lw[LW_CLK].x, y = lw[LW_CLK].y;
        SetBkMode(dc, TRANSPARENT);
        HFONT fT = FontN(14, 400, "LPFR Sans"), fD = CreateFontA(-27, 14, 0, 0, 400, 0, 0, 0, 0, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, "Lucida Console");   // algarismos do Lucida Typewriter (1 com base)
        HGDIOBJ old = SelectObject(dc, fT);
        UiWin(dc, x, y, W, TB + BH, BODY);
        UiTitle(dc, x, y, W, "Clock Window", "LWT4", "LWX4");
        SelectObject(dc, fD);
        SIZE z; GetTextExtentPoint32A(dc, t, 4, &z);
        Text(dc, x + (W - z.cx) / 2 - 7, y + TB + (BH - z.cy) / 2, t, DIG);
        SelectObject(dc, old); DeleteObject(fT); DeleteObject(fD);
    }

    // -------------------------------------------------------------- Extended Label (toda a informacao do voo selecionado)
    static int WrapAdd(char L[][96], int &nl, int maxl, const char *s) {
        int n = 0; while (s && *s && nl < maxl) { int q = 0; while (q < 55 && s[q]) { L[nl][q] = (unsigned char)s[q] < 32 ? ' ' : s[q]; q++; } L[nl++][q] = 0; s += q; n++; } return n;
    }
    static int Cat(char *d, int k, const char *s, int max = 95) { for (; s && *s && k < max; s++) d[k++] = *s; d[k] = 0; return k; }
    void DrawExtLabel(HDC dc) {
        if (!M(MD_EXT)) return;
        CPlugIn *pl = GetPlugIn();
        CFlightPlan fp = pl->FlightPlanSelectASEL();
        if (fp.IsValid() && !ieq(fp.GetCallsign(), g_aselCs)) {   // novo aviao selecionado: abre a janela
            scpy(g_aselCs, fp.GetCallsign(), 12); scpy(g_extCs, g_aselCs, 12); g_extFar = false;
            if (g_extAuto) for (int i = 0; i < 24; i++) if (g_screens[i] && !g_screens[i]->ground) g_screens[i]->lw[LW_EXT].on = true;
        }
        if (g_clkTick && fp.IsValid()) {   // v132: clicar outra vez no mesmo aviao volta a abrir a janela que se fechou no X
            if ((!lw[LW_EXT].on || g_extFar) && g_extAuto && GetTickCount() - g_clkTick < 1500) {
                CRadarTarget ct = RtOf(pl, fp);
                if (ct.IsValid() && ct.GetPosition().IsValid()) {
                    POINT q = ConvertCoordFromPositionToPixel(ct.GetPosition().GetPosition());
                    int ax = q.x - g_clkPt.x, ay = q.y - g_clkPt.y; if (ax < 0) ax = -ax; if (ay < 0) ay = -ay;
                    if (g_extFar ? (ax <= 110 && ay <= 45) : (ax <= 180 && ay <= 80)) { scpy(g_extCs, g_aselCs, 12); g_extFar = false; lw[LW_EXT].on = true; }   // no simbolo ou na etiqueta
                }
            }
            g_clkTick = 0;
        }
        if (!lw[LW_EXT].on || !g_extCs[0]) return;
        const Trf *far_ = g_extFar ? TrfFind(g_extCs) : 0;       // v137: fora do alcance, com o plano de voo da rede
        if (far_ && pl->RadarTargetSelect(g_extCs).IsValid()) { far_ = 0; g_extFar = false; }
        fp = pl->FlightPlanSelect(g_extCs);
        if (!fp.IsValid() && !far_) return;
        // Linhas (px entre cada uma): cabecalho 17, 17, 17; companhia 19; ADEP EOBT ADES EET 17; rota 17; observacoes 18; OP_TEXT 18; OP_TEXT2 e OCM 19.
        static char L[24][96]; char R[3][28] = { "", "", "" }, t2[40] = "", ln1[64], who[8] = ""; for (int i = 0; i < 24; i++) L[i][0] = 0; int nr = 0, nm = 0, nl = 6, k; bool nx_ = false; char sec[12] = "", ty[10] = "", wt[2] = { 0, 0 };
        static AcX ax; if (far_) AcFar(*far_, GetTickCount(), ax); else { CRadarTarget r2 = RtOf(pl, fp); if (r2.IsValid() && r2.GetPosition().IsValid()) AcEs(r2, fp, ax); else {
            AcClear(ax); scpy(ax.cs, g_extCs, 12); ax.st = fp.GetState(); scpy(ax.ades, fp.GetFlightPlanData().GetDestination(), 6); { const char *q = fp.GetControllerAssignedData().GetSquawk(); if (q) scpy(ax.sq, q, 6); }
            const int t0 = TransAlt(), c0 = fp.GetControllerAssignedData().GetClearedAltitude(), f0 = fp.GetFinalAltitude(); if (c0 > 2) Lv(ax.cfl, c0, t0); if (f0 > 0) { int f = (f0 + 50) / 100; Pad(f > 999 ? 999 : f, 3, ax.rfl); } AcFin(ax, false); } }
        if (far_) {
            const Trf &r = *far_; scpy(ty, r.ty, 6); wt[0] = r.wtc; ExtHead(ax, L, R, ""); scpy(L[4], AirTel(r.cs), 56);
            if (r.dep[0] || r.rte[0]) { k = Cat(L[5], 0, r.dep); k = Cat(L[5], k, " "); k = Cat(L[5], k, r.eobt); k = Cat(L[5], k, " "); k = Cat(L[5], k, r.dst); k = Cat(L[5], k, " "); Cat(L[5], k, r.eet); nr = WrapAdd(L, nl, 14, r.rte); nm = WrapAdd(L, nl, 22, r.rmk); }
        } else {
            CFlightPlanData fd = fp.GetFlightPlanData(); CFlightPlanControllerAssignedData ad = fp.GetControllerAssignedData(); char b[24];
            { const char *nx = fp.GetCoordinatedNextController(); if (nx && nx[0]) { CController c = pl->ControllerSelect(nx); if (c.IsValid()) { scpy(sec, c.GetPositionId(), 8); nx_ = true; } } }   // setor seguinte, a verde
            { const char *q = fp.GetTrackingControllerId(); if (q) scpy(who, q, 8); }   // quem o tem
            scpy(ty, fd.GetAircraftFPType(), 10); wt[0] = fd.GetAircraftWtc(); ExtHead(ax, L, R, who); scpy(L[4], AirTel(g_extCs), 56);   // nome de radio da companhia (STAR SHIP)
            k = Cat(L[5], 0, fd.GetOrigin()); k = Cat(L[5], k, " "); k = Cat(L[5], k, fd.GetEstimatedDepartureTime()); k = Cat(L[5], k, " "); k = Cat(L[5], k, fd.GetDestination());
            { const char *h = fd.GetEnrouteHours(), *m = fd.GetEnrouteMinutes(); int hh = stoi(h), mm = stoi(m); if (hh >= 0 || mm >= 0) { k = Cat(L[5], k, " "); Pad(hh < 0 ? 0 : hh, 2, b); k = Cat(L[5], k, b); Pad(mm < 0 ? 0 : mm, 2, b); Cat(L[5], k, b); } }
            static char rt_[1100]; int q = 0; const char *ro = fd.GetRoute(); while (ro && *ro == ' ') ro++;      // a rota comeca pela velocidade e nivel (N0411F340)
            if (ro && !((upc(ro[0]) == 'N' || upc(ro[0]) == 'K' || upc(ro[0]) == 'M') && ro[1] >= '0' && ro[1] <= '9') && fd.GetTrueAirspeed() > 0 && fp.GetFinalAltitude() > 0) {
                q = Cat(rt_, q, "N", 1090); Pad(fd.GetTrueAirspeed() > 9999 ? 9999 : fd.GetTrueAirspeed(), 4, b); q = Cat(rt_, q, b, 1090); q = Cat(rt_, q, fp.GetFinalAltitude() > TransAlt() ? "F" : "A", 1090); Pad((fp.GetFinalAltitude() + 50) / 100, 3, b); q = Cat(rt_, q, b, 1090); q = Cat(rt_, q, " ", 1090); }
            Cat(rt_, q, ro, 1090); nr = WrapAdd(L, nl, 14, rt_); nm = WrapAdd(L, nl, 22, fd.GetRemarks());
            const char *sp = ad.GetScratchPadString(); if (sp && !SpHid(sp)) { while (*sp == '*') sp++; scpy(t2, sp, 40); }
        }
        const COLORREF BODY = RGB(36, 41, 45), TXT = RGB(220, 220, 220), GRN = RGB(150, 215, 150), BAR = RGB(97, 97, 97); const bool vf = ax.cc != ax.c; const COLORREF CSC = ax.mine && !vf ? TXT : ax.cc;   // indicativo da cor que o voo tem no mapa
        SetBkMode(dc, TRANSPARENT); HFONT fR = Font(15, 400); HGDIOBJ old = SelectObject(dc, fR); const int CW = TextW(dc, "0"), AS = (1858 * 15 + 1024) / 2048;
        const int W = 504, up = t2[0] ? 17 : 0; int y_[27], n = 0, v = 34 + up; for (int i = 0; i < 6; i++) { y_[n++] = v; v += i == 3 ? 19 : 17; }   // y_: linha das letras
        for (int i = 0; i < nr; i++) { y_[n++] = v; v += 17; } for (int i = 0; i < nm; i++) { v += i ? 18 : 1; y_[n++] = v; } if (nm) v += 18; const int yo = v, H = v + 19 + 19 + 3;
        int x = lw[LW_EXT].x, y = lw[LW_EXT].y; UiClamp(x, y, W, H);
        Fill(dc, mkrect(x, y, x + W, y + H), BODY); Frame(dc, mkrect(x, y, x + W, y + H), BAR); Fill(dc, mkrect(x, y, x + W, y + 19), BAR);
        Fill(dc, mkrect(x + 5, y + 6, x + 13, y + 14), RGB(255, 255, 255)); Fill(dc, mkrect(x + W - 12, y + 6, x + W - 4, y + 14), RGB(255, 255, 255));
        { HFONT fT = FontN(12, 400, "LPFR Sans"); SelectObject(dc, fT); Text(dc, x + (W - TextW(dc, "Extended Label")) / 2, y + 3, "Extended Label", RGB(255, 255, 255)); SelectObject(dc, fR); DeleteObject(fT); }
        AddScreenObject(1, "LWT5", mkrect(x, y, x + W - 18, y + 19), true, "Drag window"); AddScreenObject(2, "LWX5", mkrect(x + W - 18, y, x + W, y + 19), false, "Close");
        const int xx = x + 4, dy = y - AS; char tid[20] = "LXT:"; scpy(tid + 4, g_extCs, 12);
        if (t2[0]) { Text(dc, xx, dy + 34, t2, TXT); if (!far_) AddScreenObject(32, tid, mkrect(x + 2, y + 20, x + W - 2, y + 37), false, "Write TEXT2"); }
        {
            const int cw_ = TextW(dc, g_extCs), bl = y + y_[0]; Text(dc, xx, bl - AS, g_extCs, CSC);
            { const int cs_ = CpState(g_extCs); const RECT q_ = mkrect(xx - 3, bl - 13, xx + cw_ + 3, bl + 2); if (cs_ == 1) Frame(dc, q_, CSC); else if (cs_ == 2) CpDash(dc, q_, TXT); }   // ligado: retangulo; a desligar: tracejado a piscar
            char id[24] = "LC5:00:"; scpy(id + 7, g_extCs, 12); if (!far_) AddScreenObject(32, id, mkrect(xx, bl - 13, xx + cw_ + 3, bl + 3), false, "Callsign menu");
            const bool noSi = !nx_ && !ax.si[0]; if (!nx_) scpy(sec, noSi ? "SI" : ax.si, 8); int px_ = xx + cw_ + 7; Text(dc, px_, bl - AS, sec, noSi ? TXT : nx_ ? GRN : ax.csi); px_ += TextW(dc, sec);
            k = Cat(ln1, 0, " n ", 60); k = Cat(ln1, k, ty[0] ? ty : "ATYP", 60); k = Cat(ln1, k, " ", 60); Cat(ln1, k, wt[0] ? wt : "WTC", 60); LbText(dc, px_, bl - AS, ln1, TXT, CW); L[0][0] = 0;
            const int e0 = px_ + LbW(ln1, CW) + 7 - xx; LbText(dc, xx + (e0 > 300 ? e0 : 300), bl - AS, R[0], TXT, CW);
        }
        for (int i = 1; i < 6; i++) {
            const int yy = dy + y_[i]; if (i == 4) { Text(dc, xx, yy, L[4], TXT); continue; } LbText(dc, xx, yy, L[i], TXT, CW);
            if (i == 1 && vf && ax.afl[0]) Text(dc, xx, yy, ax.afl, CSC);
            if (i == 1 || i == 2) { const int e = LbW(L[i], CW) + 7; LbText(dc, xx + (e > 300 ? e : 300), yy, R[i], TXT, CW); }
            if (i == 2 && !far_) { const int a0 = xx + LbW(ax.xfl[0] ? ax.xfl : "XFL", CW) + 7; char aid[20] = "LXA:"; scpy(aid + 4, g_extCs, 12); AddScreenObject(32, aid, mkrect(a0 - 2, yy, a0 + LbW(ax.ahdg[0] ? ax.ahdg : "AHDG", CW) + 2, yy + 17), false, "Heading vector"); }
        }
        for (int i = 6; i < n; i++) Text(dc, xx, dy + y_[i], L[i], TXT);
        Text(dc, xx, dy + yo, "OP_TEXT", TXT); Text(dc, xx, dy + yo + 19, t2[0] ? t2 : "OP_TEXT2", TXT); Text(dc, xx, dy + yo + 38, "OCM", TXT); if (!far_) AddScreenObject(32, tid, mkrect(x + 2, y + yo + 5, x + W - 2, y + yo + 23), false, "Write TEXT2");   // v205: escreve-se no OP_TEXT2
        SelectObject(dc, old); DeleteObject(fR);
    }
