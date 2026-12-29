    // ===================== v143: avioes desenhados pelo plugin (fora do alcance e no segundo radar), iguais aos do TopSky =====================
    static int LabY(int s, int py, int H) { int v = s >> 1; return v == 0 ? py - 16 : (v == 1 ? py - 12 - H : py + 12); }   // ao lado, por cima, por baixo
    static COLORREF VfrCol() { return RGB(62, 192, 228); }
    static COLORREF AcCol(int st, bool inf) {                           // cores do TopSky (COOPANS); inf = "Informed" (roxo)
        return st == FLIGHT_PLAN_STATE_ASSUMED || st == FLIGHT_PLAN_STATE_TRANSFER_FROM_ME_INITIATED ? RGB(220, 220, 220) :
               st == FLIGHT_PLAN_STATE_COORDINATED || st == FLIGHT_PLAN_STATE_TRANSFER_TO_ME_INITIATED ? RGB(150, 215, 150) :
               st == FLIGHT_PLAN_STATE_NOTIFIED ? RGB(111, 153, 110) : st == FLIGHT_PLAN_STATE_REDUNDANT ? RGB(185, 140, 89) : inf ? RGB(175, 124, 174) : RGB(135, 128, 118);
    }
    static bool AcInf(const char *ades, const char *rte) { return (ieq(ades, "LPPT") || ieq(ades, "LPCS")) && hasSub(rte ? rte : "", "VATZI"); }
    static const char *AcSI(CPlugIn *pl, CFlightPlan &fp) {             // SI: a seguir a mim, ou quem o tem agora
        const char *nx = fp.GetTrackingControllerIsMe() ? fp.GetCoordinatedNextController() : fp.GetTrackingControllerCallsign();
        if (!nx || !nx[0]) return ""; CController c = pl->ControllerSelect(nx); if (!c.IsValid()) return ""; const char *id = c.GetPositionId(); return id ? id : "";
    }
    static void AcClear(AcX &a) { char *z = (char *)&a; for (unsigned i = 0; i < sizeof(a); i++) z[i] = 0; }
    static void AcFin(AcX &a, bool inf) {
        a.mine = a.st == FLIGHT_PLAN_STATE_ASSUMED || a.st == FLIGHT_PLAN_STATE_TRANSFER_FROM_ME_INITIATED; a.c = AcCol(a.st, inf);
        a.full = a.es ? a.st != FLIGHT_PLAN_STATE_NON_CONCERNED && a.st != FLIGHT_PLAN_STATE_REDUNDANT : a.st != FLIGHT_PLAN_STATE_NON_CONCERNED || inf; a.cc = a.vfr ? VfrCol() : a.c; a.csi = a.mine ? RGB(150, 215, 150) : a.c;
    }
    static void Lv(char *o, int alt, int ta) {                          // A40 ate a altitude de transicao, 100 acima
        if (alt <= 0) { o[0] = 0; return; } int f = (alt + 50) / 100; if (alt <= ta) { o[0] = 'A'; Pad(f, 2, o + 1); } else Pad(f > 999 ? 999 : f, 3, o);
    }
    void AcInst(AcX &a, double la, double lo, int alt, int fl, const char *dst) { IsTxt(a.gs, alt, a.ias, a.mch); if (a.gs >= 40) QTxt(a.q, la, lo, alt, fl, dst); else a.q[0] = 0; }   // velocidade indicada (dezenas), Mach e pressao: ver core/aircraft_speed.h
    int TransAlt() { int ta = GetPlugIn()->GetTransitionAltitude(); return ta > 0 ? ta : 4000; }
    void AcFar(const Trf &r, DWORD t, AcX &a) {                         // dados da rede
        AcClear(a); CPlugIn *pl = GetPlugIn(); const int ta = TransAlt(); double la, lo;
        scpy(a.cs, r.cs, 12); scpy(a.ty, r.ty, 6); a.wtc = r.wtc; scpy(a.sq, r.asq[0] && scmp(r.asq, "0000") != 0 ? r.asq : r.sq, 6); scpy(a.ades, r.dst, 5);
        if (r.alt <= ta) { a.afl[0] = 'A'; int v = (r.alt + 50) / 100; Pad(v < 0 ? 0 : v, 2, a.afl + 1); } else { int v = (r.fl + 50) / 100; Pad(v < 0 ? 0 : v > 999 ? 999 : v, 3, a.afl); }
        scpy(a.tsq, r.sq, 6); a.vs = r.vs; a.gs = r.gs; a.hdg = r.hdg; AcInst(a, r.f[0].la, r.f[0].lo, r.alt, r.fl, r.dst); { int v = (absi(r.rate) + 50) / 100; Pad(v > 99 ? 99 : v, 2, a.rate); } a.vfr = upc(r.rul) == 'V';
        if (TrfPos(r, t, la, lo)) { CPosition p = P(la, lo); double d = p.DirectionTo(P(la + r.vla * 600, lo + r.vlo * 600)); a.trk = (int)(d + 0.5) % 360; } else a.trk = r.hdg;
        if (r.rfl > 0) { int f = (r.rfl + 50) / 100; Pad(f > 999 ? 999 : f, 3, a.rfl); } Lv(a.cfl, r.rfl, ta);
        const bool faro = ieq(r.dst, g_apt), inf = AcInf(r.dst, r.rte); int eta = faro ? TrfEta(r, 1000) : -1;
        a.st = !faro ? FLIGHT_PLAN_STATE_NON_CONCERNED : eta >= 0 && eta <= 20 ? FLIGHT_PLAN_STATE_COORDINATED : FLIGHT_PLAN_STATE_NOTIFIED;   // para Faro: verde claro a menos de 15 min, escuro antes
        CFlightPlan fp = pl->FlightPlanSelect(r.cs);
        if (fp.IsValid()) { scpy(a.si, AcSI(pl, fp), 8); int c = fp.GetControllerAssignedData().GetClearedAltitude(); if (c > 2) Lv(a.cfl, c, ta); if (fp.GetTrackingControllerIsMe()) a.st = FLIGHT_PLAN_STATE_ASSUMED; a.cp = CpState(r.cs); }
        a.sa = StOn(r.cs); a.ms = StMs(r.cs); AcFin(a, inf);
        if (a.full || scmp(g_hvCs, r.cs) == 0) { RtCache *c = RtGet(r, 2); if (c && c->st == 3 && TrfPos(r, t, la, lo)) { int x = DtNext(*c, r, la, lo); if (x < c->n && !ieq(c->p[x].n, r.dst)) scpy(a.npt, c->p[x].n, 12); } }
    }
    static int absi(int v) { return v < 0 ? -v : v; }
    void AcEs(CRadarTarget &rt, CFlightPlan &fp, AcX &a) {              // dados do EuroScope
        AcClear(a); a.es = true; CPlugIn *pl = GetPlugIn(); CRadarTargetPositionData pos = rt.GetPosition(); const int ta = TransAlt(); char b[12];
        scpy(a.cs, fp.IsValid() ? fp.GetCallsign() : rt.GetCallsign(), 12); AflTxt(pl, pos, a.afl); int vs = rt.GetVerticalSpeed(); a.vs = vs > 300 ? 1 : vs < -300 ? -1 : 0; { int v = (absi(vs) + 50) / 100; int q = 0; if (a.vs) a.rate[q++] = a.vs > 0 ? 'C' : 'D'; Pad(v > 99 ? 99 : a.vs ? v : 0, 2, a.rate + q); }
        a.gs = pos.GetReportedGS(); a.trk = (int)(TrkOf(rt) + 0.5) % 360; a.hdg = pos.GetReportedHeading(); scpy(a.sq, pos.GetSquawk(), 6); scpy(a.tsq, a.sq, 6); { const CPosition pp = pos.GetPosition(); AcInst(a, pp.m_Latitude, pp.m_Longitude, pos.GetPressureAltitude(), pos.GetFlightLevel(), fp.IsValid() ? fp.GetFlightPlanData().GetDestination() : ""); }
        if (!fp.IsValid()) { AcFin(a, false); return; }
        CFlightPlanData fd = fp.GetFlightPlanData(); CFlightPlanControllerAssignedData ad = fp.GetControllerAssignedData(); const char *pt = fd.GetPlanType();
        a.st = fp.GetState(); a.vfr = pt && upc(pt[0]) == 'V'; scpy(a.ty, fd.GetAircraftFPType(), 8); a.wtc = fd.GetAircraftWtc(); if (ad.GetSquawk() && ad.GetSquawk()[0]) scpy(a.sq, ad.GetSquawk(), 6); scpy(a.ades, fd.GetDestination(), 6);
        const int rfl = fp.GetFinalAltitude(), c = ad.GetClearedAltitude(); if (rfl > 0) { int f = (rfl + 50) / 100; Pad(f > 999 ? 999 : f, 3, a.rfl); }
        { const int pe = EvPel(fp); if (pe) Lv(a.cfl, pe, ta); else if (c == 1 || c == 2) scpy(a.cfl, "CA", 4); else Lv(a.cfl, c > 2 ? c : rfl, ta); EvPut(fp, a.cfl, false); }   // v196: PEL e triangulo
        const int nk = NptOf(fp, a.npt);                               // routes/directs.h
        { int h = ad.GetAssignedHeading(); if (SdOn(a.cs)) scpy(a.ahdg, "RWY HDG", 12); else if (h <= 0 && nk != 1 && nk != 2 && (*SdAft(a.cs, false) || *SdAft(a.cs, true))) { const char *g = SdAft(a.cs, false); scpy(a.ahdg, *g ? g : SdAft(a.cs, true), 12); } else if (nk == 2 || (nk == 1 && (h <= 0 || VcDir(a.cs)))) scpy(a.ahdg, a.npt, 12); else if (h > 0) Pad(h, 3, a.ahdg);   // AHDG: a proa dada ou o ponto do direto
          int s = ad.GetAssignedSpeed(), m = ad.GetAssignedMach(); if (s > 0) Pad((s + 5) / 10 > 99 ? 99 : (s + 5) / 10, 2, a.asp); else if (m > 0) { a.asp[0] = 'M'; itos(m, b); scpy(a.asp + 1, b, 5); } int q = ad.GetAssignedRate(); if (q > 0) { itos((q + 50) / 100, b); scpy(a.arc, b, 6); } }
        Lv(a.xfl, fp.GetExitCoordinationAltitude(), ta); EvPut(fp, a.xfl, true); scpy(a.copx, fp.GetExitCoordinationPointName(), 12); scpy(a.copn, fp.GetEntryCoordinationPointName(), 12); scpy(a.si, AcSI(pl, fp), 8); a.cp = CpState(a.cs); a.sa = StOn(a.cs); a.ms = StMs(a.cs); AcFin(a, AcInf(a.ades, fd.GetRoute()));
    }
    static int LbW(const char *s, int CW) { int w = 0; for (; *s; s++) w += *s == ' ' ? 7 * CW / 9 : *s == '^' || *s == '|' || *s == '}' || *s == '\\' ? 15 * CW / 9 : *s == '{' ? 14 * CW / 9 : CW; return w; }
    static void LbText(HDC dc, int x, int y, const char *s, COLORREF c, int CW) {
        char t[64]; while (*s) { if (*s == ' ' || *s == '~') { x += *s == ' ' ? 7 * CW / 9 : CW; s++; continue; } int k = 0; while (*s && *s != ' ' && *s != '~' && k < 63) t[k++] = *s++; t[k] = 0; Text(dc, x, y, t, c); x += LbW(t, CW); }
    }
    static bool LvSame(const char *a, const char *b) {                  // ja esta no nivel autorizado (ate 200 ft de diferenca)
        const bool p = a[0] == 'A', q = b[0] == 'A'; if (p != q) return false; const char *x = p ? a + 1 : a, *y = q ? b + 1 : b; if (x[0] < '0' || x[0] > '9' || y[0] < '0' || y[0] > '9') return false; const int d = stoi(x) - stoi(y); return d <= 2 && d >= -2;
    }
    // etiqueta: C/S SI ATYP | AFL seta CFL Nxxx NPT | velocidade e pressao (v162). Os que nao me dizem respeito: C/S SI | AFL seta CFL | velocidade e pressao
    int AcLabel(HDC dc, const AcX &a, int x, int y, bool draw, int &W) {
        const int CW = g_ax.CW, LH = g_ax.LH, GP = 7 * CW / 9; int k = 0, w = slen(a.cs) * CW; char s[64], b[8]; W = 0; if (draw) Text(dc, x, y, a.cs, a.cc);
        if (draw && a.sa && g_rdOk) Text(dc, x, y - LH, "`", g_stC); if (draw && a.ms) Text(dc, a.sa ? x + 21 * CW / 9 : x, y - LH, "MSAW", g_stM);   // v187: linha dos avisos, por cima do indicativo
        if (draw && (a.cp == 1 || a.cp == 2)) { const int bl = y + g_ax.AS; RECT q = mkrect(x - 3, bl - 13, x + w + 3, bl + 2); if (a.cp == 1) Frame(dc, q, a.cc); else CpDash(dc, q, RGB(220, 220, 220)); }
        if (a.si[0] && (a.full || a.es)) { if (draw) Text(dc, x + w + GP, y, a.si, a.csi); w += GP + CW * slen(a.si); } if (a.full && a.ty[0]) { if (draw) Text(dc, x + w + GP, y, a.ty, a.c); w += GP + CW * slen(a.ty); }
        W = w; const bool cf = a.cfl[0] && (a.full || a.es) && !LvSame(a.cfl, a.afl);
        // 2.a linha. Nivelado e sem outro nivel dado: fica o campo da seta vazio; CA = autorizado para aproximacao, mais a direita
        if (a.vs) k = Cat(s, k, a.vs > 0 ? " ^" : " |", 60); else if (!cf) k = Cat(s, k, " ~", 60); if (cf) { k = Cat(s, k, ieq(a.cfl, "CA") ? " ~ " : " ", 60); k = Cat(s, k, a.cfl, 60); }
        if (a.full || !a.es) { k = Cat(s, k, " N", 60); Pad(a.gs > 999 ? 999 : a.gs < 0 ? 0 : a.gs, 3, b); k = Cat(s, k, b, 60); } if (a.full) { k = Cat(s, k, " ", 60); k = Cat(s, k, a.npt[0] ? a.npt : "NPT", 60); }
        w = slen(a.afl) * CW; if (draw) { Text(dc, x, y + LH, a.afl, a.cc); LbText(dc, x + w, y + LH, s, a.c, CW); } w += LbW(s, CW); if (w > W) W = w;
        if (a.gs < 40 || (a.es && !a.full && a.st == FLIGHT_PLAN_STATE_NON_CONCERNED) || (!a.es && !a.full)) return 2 * LH;
        int ln = 2; if (a.ahdg[0] || a.asp[0] || a.arc[0]) {           // v185: o que esta dado (proa ou direto, velocidade, razao): so quando ha, como na etiqueta do radar
            k = 0; s[0] = 0; const char *f[3] = { a.ahdg, a.asp, a.arc }; for (int i = 0; i < 3; i++) if (f[i][0]) { if (k) k = Cat(s, k, " ", 60); k = Cat(s, k, f[i], 60); }
            if (draw) LbText(dc, x, y + ln * LH, s, a.c, CW); w = LbW(s, CW); if (w > W) W = w; ln++;
        }
        k = Cat(s, 0, a.ias, 60); if (a.q[0]) { k = Cat(s, k, " ", 60); Cat(s, k, a.q, 60); } if (draw) LbText(dc, x, y + ln * LH, s, a.c, CW); w = LbW(s, CW); if (w > W) W = w; return (ln + 1) * LH;
    }
    void AcDraw(HDC dc, const AcX &a, POINT p, POINT v1, POINT v2, const POINT *h, int nh) {
        AxCtx &k = g_ax; const COLORREF WHT = RGB(220, 220, 220), BLU = RGB(0, 165, 219);
        const COLORREF lc = g_hvCs[0] && scmp(g_hvCs, a.cs) == 0 ? BLU : a.c, sc = a.sa ? g_stC : lc;
        for (int i = nh; i >= 1; i--) { int w = i <= 1 ? 4 : (i <= 3 ? 3 : 2); Fill(dc, mkrect(h[i - 1].x - w / 2, h[i - 1].y - w / 2, h[i - 1].x - w / 2 + w, h[i - 1].y - w / 2 + w), sc); }   // rasto
        if (a.sa) Line(dc, p.x, p.y, v1.x, v1.y, sc); else { Line(dc, p.x, p.y, v1.x, v1.y, WHT); Line(dc, v1.x, v1.y, v2.x, v2.y, BLU); }       // vetor de 2 min (o 2.o minuto a azul)
        { HPEN pn = CreatePen(PS_SOLID, 1, sc); HGDIOBJ op = SelectObject(dc, pn), ob = SelectObject(dc, GetStockObject(NULL_BRUSH)); Ellipse(dc, p.x - 5, p.y - 5, p.x + 6, p.y + 6); Ellipse(dc, p.x - 6, p.y - 6, p.x + 7, p.y + 7); SelectObject(dc, ob); SelectObject(dc, op); DeleteObject(pn); }
        LabPos &l = LabGet(k.m, a.cs); int W, H = AcLabel(dc, a, 0, 0, false, W); int bx = 0, by = 0, best = -1; const int LH = k.LH;
        if (l.mv) { best = l.slot; bx = p.x + l.ox; by = p.y + l.oy; }                    // arrastada: fica onde o controlador a pos
        for (int t = 0; t < 7 && best < 0; t++) {                                         // 1.o o sitio de antes, depois os outros
            int s = t == 0 ? l.slot : t - 1, x = (s & 1) ? p.x - 20 - W : p.x + 20, y = LabY(s, p.y, H); bool hit = false;
            for (int j = 0; j < k.nu && !hit; j++) hit = x < k.used[j].right && x + W > k.used[j].left && y < k.used[j].bottom && y + H > k.used[j].top;
            if (!hit) { best = s; bx = x; by = y; }
        }
        if (best < 0) { best = l.slot; bx = (best & 1) ? p.x - 20 - W : p.x + 20; by = LabY(best, p.y, H); }
        l.slot = best; if (k.nu < 200) k.used[k.nu++] = mkrect(bx, by, bx + W, by + H);
        int ex = (best & 1) ? bx + W + 2 : bx - 2, ey = by + LH / 2 + ((best >> 1) == 1 ? H - LH : 0), oy = ey < p.y - 9 ? -5 : (ey > p.y + 9 ? 5 : -2);
        if (a.sa) { POINT q; q.x = bx + slen(a.cs) * k.CW / 2; q.y = by + LH / 2; StLine(dc, p, q, mkrect(bx, by - LH, bx + W, by + H - 1)); }
        else if (l.mv) {
            ex = bx + W / 2 < p.x ? bx + W + 2 : bx - 2; ey = by + LH / 2; if (p.x > bx && p.x < bx + W) { ex = p.x; ey = by > p.y ? by - 1 : by + H; }
            double vx = ex - p.x, vy = ey - p.y, vl = TrfSqrt(vx * vx + vy * vy); if (vl > 9) Line(dc, p.x + (int)(vx * 7 / vl), p.y + (int)(vy * 7 / vl), ex, ey, lc);
        } else Line(dc, p.x + ((best & 1) ? -5 : 5), p.y + oy, ex, ey, lc);
        {   // clicavel e de arrastar, como as outras: LTS/LTF no radar, L2S/L2F no segundo radar
            char id[20] = "LTS:"; if (k.m) id[1] = '2'; scpy(id + 4, a.cs, 12); RECT s = mkrect(p.x - 8, p.y - 8, p.x + 9, p.y + 9), q = mkrect(bx - 2, by, bx + W + 2, by + H); RECT so = s, qo = q;
            if (k.m) { if (AcClip(so)) AddScreenObject(34, id, so, false, ""); id[2] = 'F'; if (AcClip(qo)) AddScreenObject(34, id, qo, true, ""); }
            else { AddScreenObject(34, id, s, false, ""); id[2] = 'F'; AddScreenObject(34, id, q, true, ""); }
            AxHit(k.m, k.m ? so : s, p, a.cs); AxHit(k.m, k.m ? qo : q, p, a.cs);
        }
        AcLabel(dc, a, bx, by, true, W); if (a.sa) StBox(dc, mkrect(bx, by - LH, bx + W, by + H - 1));
    }
    static RECT StFr(const RECT &r) { return mkrect(r.left - 8, r.top - 5, r.right + 9, r.bottom + 8); }
    static void StBox(HDC dc, const RECT &r) { Frame(dc, StFr(r), g_stC); }
    static void StLine(HDC dc, POINT p, POINT q, const RECT &r) {        // v188: do simbolo a moldura, a vermelho
        POINT o; if (!StEdge(p, q, StFr(r), o)) return; const double x = o.x - p.x, y = o.y - p.y, l = TrfSqrt(x * x + y * y); if (l > 9) Line(dc, p.x + (int)(x * 7 / l), p.y + (int)(y * 7 / l), o.x, o.y, g_stC);
    }
    void StDraw(HDC dc) {                                              // v187: moldura do alerta STCA nas etiquetas que o EuroScope acabou de desenhar neste ecra
        const DWORD d = g_stDn; g_stDn = g_stSq; if (ground) return; for (int i = 0; i < STN; i++) { const StR &e = g_st[i]; if (e.t && (int)(e.sq - d) > 0 && StOn(e.cs)) { StBox(dc, e.r); if (e.lq == e.sq) StLine(dc, e.c0, e.c1, e.r); } }
    }
    static bool AcClip(RECT &r) { const RECT &m = g_ax.ra; if (r.left < m.left) r.left = m.left; if (r.top < m.top) r.top = m.top; if (r.right > m.right) r.right = m.right; if (r.bottom > m.bottom) r.bottom = m.bottom; if (r.right <= r.left || r.bottom <= r.top) { r.right = r.left; r.bottom = r.top; return false; } return true; }
    void AcBegin(HDC dc, int m, RECT ra) { SIZE z; GetTextExtentPoint32A(dc, "A", 1, &z); g_ax.m = m; g_ax.ra = ra; g_ax.LH = 17; g_ax.AS = (1858 * 15 + 1024) / 2048; g_ax.CW = z.cx; g_ax.nu = 0; }   // com a letra das etiquetas ja escolhida
    POINT AcXY(int m, double la, double lo) { return m ? S2XY(la, lo) : ConvertCoordFromPositionToPixel(P(la, lo)); }
    static bool PtIn(POINT p, const RECT &r, int d) { return p.x >= r.left + d && p.x <= r.right - d && p.y >= r.top + d && p.y <= r.bottom - d; }
    void AcFarAll(HDC dc, int m) {                                      // os que o EuroScope nao tem
        CPlugIn *pl = GetPlugIn(); const DWORD now = GetTickCount(), tq = now - now % 5000; static AcX a;      // anda de 5 em 5 s, como o radar
        for (int i = 0; i < g_nTrf; i++) {
            Trf &r = g_trf[i]; double la, lo; if (now - r.f[0].t >= 90000 || (m ? !S2Lev(r) : !TrfShow(r, now)) || !TrfPos(r, tq, la, lo) || GndAt(la, lo, r.alt)) continue;
            POINT p = AcXY(m, la, lo); if (!PtIn(p, g_ax.ra, 4) || pl->RadarTargetSelect(r.cs).IsValid()) continue;
            AcFar(r, tq, a); POINT h[5]; int nh = 0; for (int k = 1; k <= 5; k++) { double x, o; if (!TrfPos(r, tq - k * 5000, x, o)) break; h[nh++] = AcXY(m, x, o); }
            AcDraw(dc, a, p, AcXY(m, la + r.vla * 60, lo + r.vlo * 60), AcXY(m, la + r.vla * 120, lo + r.vlo * 120), h, nh);
        }
    }
    void AcVfr(HDC dc) {                                                // v195: VFR que o EuroScope tem mas o TopSky nao esta a mostrar
        if (!g_ttP) return; CPlugIn *pl = GetPlugIn(); static AcX a; const RECT ra = GetRadarArea(); HFONT fL = 0; HGDIOBJ of = 0;
        for (CRadarTarget rt = pl->RadarTargetSelectFirst(); rt.IsValid(); rt = pl->RadarTargetSelectNext(rt)) {
            CRadarTargetPositionData pos = rt.GetPosition(); if (!pos.IsValid() || pos.GetReportedGS() < 40 || !pos.GetTransponderC()) continue; CFlightPlan fp = FpOf(pl, rt); if (!fp.IsValid() || !VfIs(fp)) continue;
            const CPosition ac = pos.GetPosition(); const POINT p = AcXY(0, ac.m_Latitude, ac.m_Longitude); const bool on = PtIn(p, ra, 40) && !GndAt(ac.m_Latitude, ac.m_Longitude, pos.GetPressureAltitude()); if (!VsLost(fp.GetCallsign(), on)) continue;
            if (!fL) { fL = Font(15, 400); of = SelectObject(dc, fL); SetBkMode(dc, TRANSPARENT); AcBegin(dc, 0, ra); } AcEs(rt, fp, a); const double tr = TrkOf(rt), d = pos.GetReportedGS() / 3600.0; double la, lo; VcGo(ac, tr, d, la, lo); const double vla = (la - ac.m_Latitude) * 60, vlo = (lo - ac.m_Longitude) * 60;
            POINT h[5]; int nh = 0; CRadarTargetPositionData q = pos; for (; nh < 5; nh++) { q = rt.GetPreviousPosition(q); if (!q.IsValid()) break; const CPosition b = q.GetPosition(); h[nh] = AcXY(0, b.m_Latitude, b.m_Longitude); }
            AcDraw(dc, a, p, AcXY(0, ac.m_Latitude + vla, ac.m_Longitude + vlo), AcXY(0, ac.m_Latitude + 2 * vla, ac.m_Longitude + 2 * vlo), h, nh);
        }
        if (fL) { SelectObject(dc, of); DeleteObject(fL); }
    }
    void DrawTraffic(HDC dc) {
        CPlugIn *pl = GetPlugIn(); int ct = pl->GetConnectionType(); g_nTfH = 0; g_tfHScr = this; RtTick(); AcVfr(dc);
        if (g_trfHi <= 0 || !g_nTrf || (ct != CONNECTION_TYPE_DIRECT && ct != CONNECTION_TYPE_VIA_PROXY)) return;
        HFONT fL = Font(15, 400); HGDIOBJ of = SelectObject(dc, fL); SetBkMode(dc, TRANSPARENT); AcBegin(dc, 0, GetRadarArea());
        DrawRoutes(dc, 0); SelectObject(dc, fL); AcFarAll(dc, 0);
        SelectObject(dc, of); DeleteObject(fL);
    }

    // ===================== rota ate ao destino com as horas nos pontos (clicar no tipo de aeronave, na caixa preta) =====================
    void DrawRoutes(HDC dc, int m) {
        const DWORD now = GetTickCount(), tq = now - now % 5000;
        for (int i = 0; i < RT_N; i++) {
            RtCache &c = g_rt[i]; if (!c.show || !c.st) continue; Trf *r = TrfFind(c.cs); if (!r) { if (c.st == 3) c.show = false; continue; }
            if (GetPlugIn()->RadarTargetSelect(c.cs).IsValid() && GetPlugIn()->FlightPlanSelect(c.cs).IsValid()) { NrAdd(c.cs); c.show = false; continue; }   // o EuroScope passou a te-lo: continua com a rota do EuroScope
            DrawFarRoute(dc, m, c, *r, tq);
        }
    }
    // (verde-agua claro); em cada ponto a hora HH:MM a verde, na letra das etiquetas, centrada no ponto. Muito juntos: so uma (aproximar o zoom mostra as outras)
    struct RtLb { POINT p[80]; int n; };
    static COLORREF RtWht() { return RGB(220, 220, 220); }
    static COLORREF RtLin() { return RGB(170, 231, 197); }
    static COLORREF RtHor() { return RGB(41, 245, 41); }
    void RtLeg(HDC dc, POINT a, POINT b, bool) { Line(dc, a.x, a.y, b.x, b.y, RtLin()); }
    void RtLabel(HDC dc, RtLb &l, POINT b, int min, bool must) {
        if (min < 0 || !PtIn(b, g_ax.ra, 0)) return;
        if (!must) for (int i = 0; i < l.n; i++) { int dx = l.p[i].x - b.x, dy = l.p[i].y - b.y; if (dx < 0) dx = -dx; if (dy < 0) dy = -dy; if (dx < 48 && dy < 13) return; }
        if (l.n < 80) l.p[l.n++] = b; char t[8]; HHMM(min % 1440, t); t[5] = 0; t[4] = t[3]; t[3] = t[2]; t[2] = ':'; Text(dc, b.x - TextW(dc, t) / 2, b.y - 3, t, RtHor());
    }
    static void RtDash(HDC dc, POINT a, POINT b) {                         // tracejado: volta a rota suposta
        const int dx = b.x - a.x, dy = b.y - a.y; const double l = TrfSqrt((double)dx * dx + (double)dy * dy); if (l < 1 || l > 20000) return;
        for (double s = 0; s < l; s += 9) { const double e = s + 5 < l ? s + 5 : l; Line(dc, a.x + (int)(dx * s / l), a.y + (int)(dy * s / l), a.x + (int)(dx * e / l), a.y + (int)(dy * e / l), RtLin()); }
    }
    void DrawTj(HDC dc, int m, CFlightPlan &fp, CRadarTarget &rt, bool full, int now, const CPosition *ve = 0) {   // full = a rota toda; senao so o vetor e a volta a rota
        static TjP T[TJ_MAX]; const int n = TjBuild(GetPlugIn(), fp, rt, T, TJ_MAX, ve); const CPosition ac = rt.GetPosition().GetPosition(); POINT a = AcXY(m, ac.m_Latitude, ac.m_Longitude); static RtLb l; l.n = 0;
        if (n < 1) { if (full) Text(dc, a.x - 32, a.y + 10, "NO ROUTE", RtWht()); return; } bool dash = false;
        for (int i = 0; i < n; i++) {
            const TjP &p = T[i]; const POINT b = AcXY(m, p.la, p.lo); if (dash || p.k == 5) RtDash(dc, a, b); else RtLeg(dc, a, b, i == 0); dash = p.k == 4; a = b;
            POINT q = b; if (p.k == 5) q.y += 5; RtLabel(dc, l, q, p.min >= 0 ? now + p.min : -1, i + 1 == n || p.k); if (p.k == 5 && p.n[0] && PtIn(b, g_ax.ra, 0)) Text(dc, b.x - TextW(dc, p.n) / 2, b.y - 18, p.n, RtHor()); if (!full && (p.k == 2 || p.k == 3 || p.k == 5)) break;
        }
    }
    // v185: o voo do vetor que esta a ser esticado. Com a rota dele a vista, em vez dela desenha-se ja como vai ficar (antes as horas novas caiam em cima das antigas)
    CPosition TeLL(int f, POINT p) { if (!f) return ConvertCoordFromPixelToPosition(p); double la, lo; S2LL(p, la, lo); return P(la, lo); }
    bool PvOn(int m, const char *&cs) {
        CPosition e; const DWORD n = GetTickCount(); if (g_teSt == 2 && g_teM && !g_teErr[0]) for (int i = 0; i < g_nVc; i++) if (scmp(g_vc[i].cs, g_teCs) == 0) { g_teSt = 0; break; }   // o EuroScope ja tem a proa: passa a ser a rota normal
        if (!m && g_vdCs[0] && g_vdScr == this && VdSeen()) { if (n - g_vdAt > 90000) { g_vdCs[0] = 0; return false; } cs = g_vdCs; e = ConvertCoordFromPixelToPosition(g_vdPt); }
        else if (g_teSt && g_teScr == this && g_teF == m && n - g_teAt <= 60000) { cs = g_teCs; if (g_teSt == 2) return true; e = TeLL(m, g_tePt); } else return false;
        CFlightPlan fp = GetPlugIn()->FlightPlanSelect(cs); CRadarTarget rt = GetPlugIn()->RadarTargetSelect(cs); if (!fp.IsValid() || (cs == g_vdCs && !MineFp(fp)) || !rt.IsValid() || !rt.GetPosition().IsValid()) return false; return rt.GetPosition().GetPosition().DistanceTo(e) >= 0.4;
    }
    void PvRest(HDC dc, int m, int now, const char *cs, CFlightPlan &fp, CRadarTarget &rt, POINT p, const CPosition &e) {   // da ponta ao ponto onde volta a rota (tracejado) e, com a rota a vista, o resto
        static TjP T[TJ_MAX]; const int n = TjBuild(GetPlugIn(), fp, rt, T, TJ_MAX, &e); if (n < 2) return; static RtLb l; l.n = 0; POINT b = AcXY(m, T[1].la, T[1].lo); RtDash(dc, p, b); RtLabel(dc, l, b, T[1].min >= 0 ? now + T[1].min : -1, true);
        bool in = false; for (int i = 0; i < g_nNr && !in; i++) in = scmp(g_nr[i], cs) == 0; if (!in) return; for (int i = 2; i < n; i++) { const POINT a = b; b = AcXY(m, T[i].la, T[i].lo); RtLeg(dc, a, b, false); RtLabel(dc, l, b, T[i].min >= 0 ? now + T[i].min : -1, i + 1 == n); }
    }
    void DrawVd(HDC dc, int now) {                                        // vetor do TopSky a ser esticado: ja mostra a que ponto da rota vai ligar
        CFlightPlan fp = GetPlugIn()->FlightPlanSelect(g_vdCs); CRadarTarget rt = GetPlugIn()->RadarTargetSelect(g_vdCs); PvRest(dc, 0, now, g_vdCs, fp, rt, g_vdPt, ConvertCoordFromPixelToPosition(g_vdPt));
    }
    void TePoint(int m, POINT c, char *o) {                                // ponto da rota debaixo do rato (com Alt nao conta)
        o[0] = 0; if (GetKeyState(0x12) & 0x8000) return; CFlightPlan fp = GetPlugIn()->FlightPlanSelect(g_teCs); CRadarTarget rt = GetPlugIn()->RadarTargetSelect(g_teCs); static TjP T[TJ_MAX]; const int n = TjBuild(GetPlugIn(), fp, rt, T, TJ_MAX, 0, true); int b = 82;
        for (int i = 0; i < n; i++) { const POINT p = AcXY(m, T[i].la, T[i].lo); const int dx = p.x - c.x, dy = p.y - c.y; if (dx > 9 || dx < -9 || dy > 9 || dy < -9 || dx * dx + dy * dy >= b) continue; b = dx * dx + dy * dy; scpy(o, T[i].n, 12); }
    }
    void DrawTe(HDC dc, int m, int now) {                                 // o vetor que se estica com o rato
        if (g_teScr != this || g_teF != m) return; if (GetTickCount() - g_teAt > 60000) { g_teSt = 0; return; } CPlugIn *pl = GetPlugIn(); CFlightPlan fp = pl->FlightPlanSelect(g_teCs); CRadarTarget rt = pl->RadarTargetSelect(g_teCs); if (!fp.IsValid() || !rt.IsValid() || !rt.GetPosition().IsValid()) { g_teSt = 0; return; }
        const CPosition a = rt.GetPosition().GetPosition(), e = g_teSt == 1 ? TeLL(m, g_tePt) : P(g_teLa, g_teLo); const POINT pa = AcXY(m, a.m_Latitude, a.m_Longitude), pb = g_teSt == 1 ? g_tePt : AcXY(m, g_teLa, g_teLo); const COLORREF C = RGB(170, 232, 197);
        if (g_teSt == 2) { DrawTj(dc, m, fp, rt, true, now, &e); if (g_teM && !g_teErr[0] && GetTickCount() - g_teAt > 4000) scpy(g_teErr, "Heading not assigned", 60); if (g_teErr[0]) Text(dc, pb.x + 12, pb.y - 17, g_teErr, RGB(240, 225, 41)); return; }
        const double d = a.DistanceTo(e); if (d < 0.3) return; Line(dc, pa.x, pa.y, pb.x, pb.y, C); char t[40]; int k = 3; TePoint(m, g_tePt, g_teNm); if (g_teNm[0]) k = Cat(t, 0, g_teNm, 30); else { Pad(VcHdg(a, e), 3, t); t[k++] = (char)0xB0; }   // proa, ou o nome do ponto: direto
        t[k++] = ' '; t[k++] = '('; k += itos((int)(d < 100 ? d + 0.05 : d + 0.5), t + k); if (d < 100) { t[k++] = '.'; t[k++] = (char)('0' + (int)((d + 0.05) * 10) % 10); } t[k++] = ')'; t[k] = 0; if (!g_teM) Cat(t, k, " TEST", 38);
        HFONT f = FontN(12, 400, "Lucida Sans Unicode"); HGDIOBJ o = SelectObject(dc, f); const int w = TextW(dc, t), rt_ = m ? S2Map().right : GetRadarArea().right; Text(dc, pb.x + 12 + w > rt_ ? pb.x - 12 - w : pb.x + 12, pb.y - 18, t, C); SelectObject(dc, o); DeleteObject(f);
        PvRest(dc, m, now, g_teCs, fp, rt, pb, e);
    }
    void DrawNearRoutes(HDC dc, int m) {                                 // rota do proprio EuroScope: do aviao ate ao destino
        if (!g_nNr && !g_nVc && !g_vdCs[0] && !g_teSt) return; CPlugIn *pl = GetPlugIn(); if (!m) AcBegin(dc, 0, GetRadarArea());
        HFONT f = Font(15, 400); HGDIOBJ of = SelectObject(dc, f); SetBkMode(dc, TRANSPARENT);
        LFR_SYSTEMTIME st; GetSystemTime(&st); const int now = st.wHour * 60 + st.wMinute + (st.wSecond >= 30 ? 1 : 0); const char *pv = ""; const bool po = PvOn(m, pv);
        for (int i = 0; i < g_nNr; i++) {
            if (po && scmp(g_nr[i], pv) == 0) continue;
            CFlightPlan fp = pl->FlightPlanSelect(g_nr[i]); CRadarTarget rt = pl->RadarTargetSelect(g_nr[i]);
            if (!fp.IsValid()) { NrDel(i--); continue; }
            if (!rt.IsValid() || !rt.GetPosition().IsValid()) { Trf *r = TrfFind(g_nr[i]); if (r) { RtCache *c = RtGet(*r, 1); if (c) { c->show = true; NrDel(i--); } } continue; }   // saiu do alcance: continua com os dados da rede
            DrawTj(dc, m, fp, rt, true, now);
        }
        for (int i = 0; i < g_nVc; i++) {                                // voos assumidos com proa: o vetor e a volta a rota aparecem sozinhos
            char cs[12]; scpy(cs, g_vc[i].cs, 12); bool in = false; for (int k = 0; k < g_nNr && !in; k++) in = scmp(g_nr[k], cs) == 0; if (in || DtPt(cs)[0] || (po && scmp(cs, pv) == 0)) continue;
            CFlightPlan fp = pl->FlightPlanSelect(cs); CRadarTarget rt = pl->RadarTargetSelect(cs); if (fp.IsValid() && MineFp(fp) && fp.GetControllerAssignedData().GetAssignedHeading() > 0) DrawTj(dc, m, fp, rt, false, now);
        }
        if (po && pv == g_vdCs) DrawVd(dc, now); if (g_teSt) DrawTe(dc, m, now);
        SelectObject(dc, of); DeleteObject(f);
    }
    void DrawFarRoute(HDC dc, int m, RtCache &c, const Trf &r, DWORD tq) {
        double la, lo; RtGet(r, 0); if (c.st != 3 || !TrfPos(r, tq, la, lo)) return;
        HFONT f = Font(15, 400); HGDIOBJ of = SelectObject(dc, f); SetBkMode(dc, TRANSPARENT);
        LFR_SYSTEMTIME st; GetSystemTime(&st); double sec = st.wHour * 3600 + st.wMinute * 60 + st.wSecond, d = 0; POINT a = AcXY(m, la, lo); static RtLb l; l.n = 0;
        const int k1 = DtNext(c, r, la, lo); if (k1 >= c.n) Text(dc, a.x - 32, a.y + 10, "NO ROUTE", RtWht()); for (int k = k1; k < c.n; k++) {
            POINT b = AcXY(m, c.p[k].la, c.p[k].lo); RtLeg(dc, a, b, k == k1); a = b; d += RtNm(la, lo, c.p[k].la, c.p[k].lo); la = c.p[k].la; lo = c.p[k].lo;
            RtLabel(dc, l, b, r.gs >= 60 ? (int)((sec + d / r.gs * 3600.0) / 60.0 + 0.5) : -1, k + 1 == c.n);
        }
        SelectObject(dc, of); DeleteObject(f);
    }
    // clicar: seleciona e abre a janela Extended Label (igual com qualquer botao)
    bool FarClick(const char *cs, int) {
        Trf *r = TrfFind(cs); if (!r) return false;
        scpy(g_extCs, cs, 12); g_extFar = true; g_clkTick = 0;
        if (g_extAuto) for (int i = 0; i < 24; i++) if (g_screens[i] && !g_screens[i]->ground) g_screens[i]->lw[LW_EXT].on = true;
        RtGet(*r, 1); RtTick(); RefreshAllLfr(); return true;
    }
    bool AcClick(const char *id, int Button) {                          // LT?: / L2?: + indicativo
        if (id[0] != 'L' || (id[1] != 'T' && id[1] != '2') || (id[2] != 'S' && id[2] != 'F' && id[2] != 'Y') || id[3] != ':') return false; const char *cs = id + 4;
        const bool ty = id[2] == 'Y' || (g_hvCs[0] && scmp(g_hvCs, cs) == 0 && InR(g_clkPt, g_hvTy) && GetTickCount() - g_clkTick < 3000);   // pelo sitio do clique: a etiqueta por baixo as vezes ficava com ele
        if (ty) {                                             // tipo de aeronave: mostra a rota; outra vez: tira
            if (GetPlugIn()->RadarTargetSelect(cs).IsValid() && GetPlugIn()->FlightPlanSelect(cs).IsValid()) { NrToggle(cs); RefreshAllLfr(); return true; }
            Trf *r = TrfFind(cs); RtCache *c = r ? RtGet(*r, 1) : 0; if (c) { c->show = !c->show; RtTick(); RefreshAllLfr(); } return true;
        }
        if (id[1] == '2' && GetPlugIn()->RadarTargetSelect(cs).IsValid()) {
            CFlightPlan fp = GetPlugIn()->FlightPlanSelect(cs); if (!fp.IsValid()) return true; GetPlugIn()->SetASELAircraft(fp); RcPick(cs); scpy(g_extCs, cs, 12); g_extFar = false; if (g_extAuto) lw[LW_EXT].on = true; RefreshAllLfr(); return true;
        }
        FarClick(cs, Button); return true;
    }
    bool AcMove(const char *id, RECT Area, bool Released) {             // arrastar a etiqueta (largada sem mexer = clique)
        if (id[0] != 'L' || (id[1] != 'T' && id[1] != '2') || id[2] != 'F' || id[3] != ':') return false;
        static bool moved = false; const char *cs = id + 4; const int m = id[1] == '2'; const TfHit *H = m ? g_tfH2 : g_tfH; const int n = m ? g_nTfH2 : g_nTfH;
        for (int i = 0; i + 1 < n; i += 2) if (scmp(H[i].cs, cs) == 0) {
            const TfHit &h = H[i + 1]; int dx = Area.left - h.r.left, dy = Area.top - h.r.top; const bool still = dx < 3 && dx > -3 && dy < 3 && dy > -3;   // [i] = simbolo, [i + 1] = etiqueta
            if (!still) moved = true;
            if (Released) { if (!moved) AcClick(id, BUTTON_LEFT); bool q = moved; moved = false; if (!q) return true; }
            LabPos &l = LabGet(m, cs); if (still && !l.mv) return true;
            l.mv = true; l.ox = Area.left + 2 - h.p.x; l.oy = Area.top - h.p.y; g_hvCs[0] = 0; RequestRefresh(); return true;
        }
        return true;
    }
    // C/S SI ATYP W ASSR | AFL CFL Nxxx NPT ADES RFL | XFL Txxx AHDG ASP ARC COPX LPF OFL | DSFL Hxxx DIAS razao DMACH (sem valor: o nome do campo)
    void DrawHover(HDC dc, int m) {
        if (!g_hvCs[0] || g_hvM != m || (m ? g_s2RcScr != this || !s2On : g_tfHScr != this)) return;
        const TfHit *H = m ? g_tfH2 : g_tfH; const int n = m ? g_nTfH2 : g_nTfH; int h = -1; for (int i = 0; i + 1 < n; i += 2) if (scmp(H[i].cs, g_hvCs) == 0) { h = i + 1; break; }
        if (h < 0 || H[h].r.right <= H[h].r.left) { g_hvCs[0] = 0; return; }
        static AcX a; CPlugIn *pl = GetPlugIn(); CRadarTarget rt = pl->RadarTargetSelect(g_hvCs); const DWORD now = GetTickCount();
        if (rt.IsValid() && rt.GetPosition().IsValid()) { CFlightPlan fp = FpOf(pl, rt); AcEs(rt, fp, a); } else { Trf *r = TrfFind(g_hvCs); if (!r) { g_hvCs[0] = 0; return; } AcFar(*r, now - now % 5000, a); }
        char L[4][64], b[8], w1[2] = { a.wtc ? a.wtc : 'M', 0 }; int k, tx;
        k = Cat(L[0], 0, a.cs, 60); k = Cat(L[0], k, " ", 60); k = Cat(L[0], k, a.si[0] ? a.si : "SI", 60); k = Cat(L[0], k, " ", 60); tx = k; k = Cat(L[0], k, a.ty[0] ? a.ty : "ATYP", 60); const int tn = k - tx; k = Cat(L[0], k, " ", 60); k = Cat(L[0], k, w1, 60); k = Cat(L[0], k, " ", 60); Cat(L[0], k, a.sq[0] ? a.sq : "ASSR", 60);
        k = Cat(L[1], 0, a.afl, 60); k = Cat(L[1], k, a.vs > 0 ? " ^ " : a.vs < 0 ? " | " : " ~ ", 60); k = Cat(L[1], k, a.cfl[0] ? a.cfl : "CFL", 60); k = Cat(L[1], k, " N", 60); Pad(a.gs > 999 ? 999 : a.gs < 0 ? 0 : a.gs, 3, b); k = Cat(L[1], k, b, 60);
        k = Cat(L[1], k, " ", 60); k = Cat(L[1], k, a.npt[0] ? a.npt : "NPT", 60); k = Cat(L[1], k, " ", 60); k = Cat(L[1], k, a.ades[0] ? a.ades : "ADES", 60); k = Cat(L[1], k, " ", 60); Cat(L[1], k, a.rfl[0] ? a.rfl : "RFL", 60);
        k = Cat(L[2], 0, a.xfl[0] ? a.xfl : "XFL", 60); k = Cat(L[2], k, " T", 60); Pad(a.trk ? a.trk : 360, 3, b); k = Cat(L[2], k, b, 60); k = Cat(L[2], k, " ", 60); k = Cat(L[2], k, a.ahdg[0] ? a.ahdg : "AHDG", 60); k = Cat(L[2], k, " ", 60); k = Cat(L[2], k, a.asp[0] ? a.asp : "ASP", 60);
        k = Cat(L[2], k, " ", 60); k = Cat(L[2], k, a.arc[0] ? a.arc : "ARC", 60); k = Cat(L[2], k, " ", 60); k = Cat(L[2], k, a.copn[0] ? a.copn : "COPN", 60); k = Cat(L[2], k, " ", 60); Cat(L[2], k, Cpx3(a), 60);
        k = Cat(L[3], 0, "DSFL H", 60); Pad(a.hdg ? a.hdg : 360, 3, b); k = Cat(L[3], k, b, 60); k = Cat(L[3], k, " ", 60); k = Cat(L[3], k, a.ias, 60); k = Cat(L[3], k, " ", 60);   // DSFL H200 25 D18 M46 Q1013
        k = Cat(L[3], k, a.vs > 0 && a.rate[0] != 'C' ? "C" : a.vs < 0 && a.rate[0] != 'D' ? "D" : "", 60); k = Cat(L[3], k, a.vs ? a.rate : "00", 60); k = Cat(L[3], k, " ", 60); Cat(L[3], k, a.mch, 60);
        HFONT f = Font(15, 400); HGDIOBJ o = SelectObject(dc, f); SetBkMode(dc, TRANSPARENT); const int LH = 17; const RECT l = H[h].r; SIZE z; GetTextExtentPoint32A(dc, "A", 1, &z); const int CW = z.cx;
        int W = 0; for (int i = 0; i < 4; i++) { int q = LbW(L[i], CW); if (q > W) W = q; } W += 14; const int Hh = 4 * LH + 8; int x = l.left - 9, y = l.top - 4;   // v198: 9 px a esquerda e 5 a direita do texto
        if (m) { const RECT q = S2Map(); if (x + W > q.right) x = q.right - W; if (y + Hh > q.bottom) y = q.bottom - Hh; if (x < q.left) x = q.left; if (y < q.top) y = q.top; } else UiClamp(x, y, W, Hh);
        g_hvBox = mkrect(x, y, x + W, y + Hh); Fill(dc, g_hvBox, RGB(36, 41, 45));
        char id[20] = "LTS:"; if (m) id[1] = '2'; scpy(id + 4, a.cs, 12); AddScreenObject(34, id, g_hvBox, false, ""); id[2] = 'F'; AddScreenObject(34, id, l, true, "");
        if (TrfFind(a.cs) || (rt.IsValid() && pl->FlightPlanSelect(a.cs).IsValid())) { id[2] = 'Y'; { char tp[64]; scpy(tp, L[0], tx + 1); const int tq = x + 9 + LbW(tp, CW); g_hvTy = mkrect(tq - 2, y + 2, tq + tn * CW + 2, y + 4 + LH); } AddScreenObject(35, id, g_hvTy, false, "Route"); } else g_hvTy = mkrect(0, 0, 0, 0);
        for (int i = 0; i < 4; i++) LbText(dc, x + 9, y + 4 + i * LH, L[i], a.c, CW);
        if (a.cc != a.c) { Text(dc, x + 9, y + 4, a.cs, a.cc); Text(dc, x + 9, y + 4 + LH, a.afl, a.cc); }
        if (a.si[0] && a.csi != a.c) Text(dc, x + 9 + slen(a.cs) * CW + 7 * CW / 9, y + 4, a.si, a.csi);
        if (a.sa) Frame(dc, g_hvBox, g_stC);
        SelectObject(dc, o); DeleteObject(f);
    }
    // as 3 letras do ponto por onde sai do setor (TOS, ADO); quem aterra dentro dele leva as do destino (LPF)
    static const char *Cpx3(const AcX &a) { static char o[4]; const char *p = a.copx[0] ? a.copx : upc(a.ades[0]) == g_apt[0] && upc(a.ades[1]) == g_apt[1] ? a.ades : a.npt; if (!*p) return "XPT"; scpy(o, p, 4); return o; }
    // a direita: codigos, indicativo e quem o tem. O que nao se sabe fica com o nome do campo, como la.
    void ExtHead(const AcX &a, char L[][96], char R[3][28], const char *who) {
        char b[8]; int k; const bool on = a.afl[0] != 0;
        k = Cat(L[1], 0, on ? a.afl : "AFL"); k = Cat(L[1], k, a.vs > 0 ? " ^ " : a.vs < 0 ? " | " : " ~ "); k = Cat(L[1], k, a.cfl[0] ? a.cfl : "CFL");
        if (on) { k = Cat(L[1], k, " T"); Pad(a.trk ? a.trk : 360, 3, b); k = Cat(L[1], k, b); k = Cat(L[1], k, " N"); Pad(a.gs > 999 ? 999 : a.gs < 0 ? 0 : a.gs, 3, b); k = Cat(L[1], k, b); }
        k = Cat(L[1], k, " "); k = Cat(L[1], k, a.npt[0] ? a.npt : "NPT"); k = Cat(L[1], k, " "); k = Cat(L[1], k, a.ades[0] ? a.ades : "ADES"); k = Cat(L[1], k, " "); Cat(L[1], k, a.rfl[0] ? a.rfl : "RFL");
        k = Cat(L[2], 0, a.xfl[0] ? a.xfl : "XFL"); k = Cat(L[2], k, " "); k = Cat(L[2], k, a.ahdg[0] ? a.ahdg : "AHDG"); k = Cat(L[2], k, " "); k = Cat(L[2], k, a.asp[0] ? a.asp : "ASP"); k = Cat(L[2], k, " ");
        k = Cat(L[2], k, a.arc[0] ? a.arc : "ARC"); k = Cat(L[2], k, " "); k = Cat(L[2], k, a.copn[0] ? a.copn : "COPN"); k = Cat(L[2], k, " "); const char *c3 = Cpx3(a); k = Cat(L[2], k, c3);
        if (!istarts(a.ades, c3)) { k = Cat(L[2], k, " "); Cat(L[2], k, a.xfl[0] ? a.xfl : a.rfl[0] ? a.rfl : "OFL"); }   // nivel de saida
        if (on) {
            k = Cat(L[3], 0, "DSFL H"); Pad(a.hdg ? a.hdg : 360, 3, b); k = Cat(L[3], k, b); k = Cat(L[3], k, " "); k = Cat(L[3], k, a.gs < 40 ? "DIAS" : a.ias); k = Cat(L[3], k, " ");
            k = Cat(L[3], k, a.vs > 0 && a.rate[0] != 'C' ? "C" : a.vs < 0 && a.rate[0] != 'D' ? "D" : ""); k = Cat(L[3], k, a.vs ? a.rate : "00"); k = Cat(L[3], k, " "); k = Cat(L[3], k, a.mch[1] >= '4' ? a.mch : "DMACH"); k = Cat(L[3], k, " "); Cat(L[3], k, a.q[0] ? a.q : "DBPS");
        } else Cat(L[3], 0, "DSFL DHDG DIAS DRC DMACH DBPS");
        k = Cat(R[0], 0, a.sq[0] ? a.sq : "ASSR", 26); k = Cat(R[0], k, " ", 26); k = Cat(R[0], k, a.tsq[0] ? a.tsq : "TSSR", 26); Cat(R[0], k, " PSSR", 26);
        k = Cat(R[1], 0, a.cs, 26); Cat(R[1], k, " CODE", 26); // STATE do manual do TopSky: ASSU e quem o tem; TRAN a ser entregue; sem ninguem: NOTI, COOR, REDU ou FREE (VFR)
        const char *st = a.st == FLIGHT_PLAN_STATE_TRANSFER_FROM_ME_INITIATED || a.st == FLIGHT_PLAN_STATE_TRANSFER_TO_ME_INITIATED ? "TRAN" : who && *who ? "ASSU" : a.st == FLIGHT_PLAN_STATE_REDUNDANT ? "REDU" : a.vfr ? "FREE" : a.st == FLIGHT_PLAN_STATE_COORDINATED ? "COOR" : a.st == FLIGHT_PLAN_STATE_NOTIFIED ? "NOTI" : a.es ? "FREE" : "STATE";
        k = Cat(R[2], 0, st, 26); if (who && *who) { k = Cat(R[2], k, " ", 26); Cat(R[2], k, who, 26); }
    }
