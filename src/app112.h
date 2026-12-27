    // Faz o mesmo que a janela APP do Ground Radar (costa, CTR, pista a vermelho, avioes, etiquetas), mas:
    //  - etiquetas e simbolos SEMPRE a preto (assumidos ou nao, chegadas e partidas);
    //  - so a STAND das chegadas a Faro aparece a branco.
    // Arrasta-se pela barra de cima; o canto de baixo a direita muda o tamanho; a roda do rato faz zoom;
    // arrastar o mapa mexe a vista; clicar numa etiqueta muda-a de lado. .LFRAPP liga/desliga.
    bool apOn; int apx, apy, apw, aph; double apS, apCla, apClo;
    bool apPan; double apPla, apPlo;
    struct ApLbl { char cs[12]; int ox, oy; bool set, drag; int px, py, lx, ly, oL, oT, bx, by, bL, bT, lh, sx; DWORD seen; };   // lh = altura da linha, sx = onde comeca a stand (0 = sem stand)
    ApLbl apL[40]; int apNl;
    enum { AP_TB = 12 };
    void ApInit() {
        apOn = true; apx = 110; apy = 600; apw = 1100; aph = 380; apS = 30.0;
        apCla = 37.0 + 0.0 / 60 + 45.0 / 3600; apClo = -(7.0 + 57.0 / 60 + 0.0 / 3600);
        apPan = false; apNl = 0;
    }
    void ApLoad() {
        int on = apOn ? 1 : 0; LoadInt("LFR_AP_on", on); apOn = on != 0;
        LoadInt("LFR_AP_x", apx); LoadInt("LFR_AP_y", apy); LoadInt("LFR_AP_w", apw); LoadInt("LFR_AP_h", aph);
        int s = (int)(apS * 10 + 0.5); LoadInt("LFR_AP_s", s); if (s >= 10 && s <= 1000) apS = s / 10.0;
        int la = -1, lo = -1; LoadInt("LFR_AP_la", la); LoadInt("LFR_AP_lo", lo);   // micrograus (lo = oeste)
        if (la > 30000000 && la < 45000000 && lo > 0 && lo < 20000000) { apCla = la / 1e6; apClo = -lo / 1e6; }
        if (apw < 200) apw = 200; if (aph < 120) aph = 120;
    }
    void ApSave() {
        SaveInt("LFR_AP_on", apOn ? 1 : 0); SaveInt("LFR_AP_x", apx); SaveInt("LFR_AP_y", apy);
        SaveInt("LFR_AP_w", apw); SaveInt("LFR_AP_h", aph); SaveInt("LFR_AP_s", (int)(apS * 10 + 0.5));
        SaveInt("LFR_AP_la", (int)(apCla * 1e6 + 0.5)); SaveInt("LFR_AP_lo", (int)(-apClo * 1e6 + 0.5));
    }
    int ApH() { RECT ra = GetRadarArea(); const int h = ra.bottom - 3 - apy; return ra.bottom - ra.top < 400 || h < 120 || aph <= h ? aph : h; }   // v162: nao passa do fundo do ecra
    double ApCos() { return sind(90.0 - apCla); }
    RECT ApMap() { return mkrect(apx, apy + AP_TB, apx + apw, apy + ApH()); }
    POINT ApXY(double la, double lo) {
        RECT m = ApMap(); double k = 60.0 * apS; POINT p;
        p.x = (m.left + m.right) / 2 + (int)((lo - apClo) * ApCos() * k + (lo >= apClo ? 0.5 : -0.5));
        p.y = (m.top + m.bottom) / 2 - (int)((la - apCla) * k + (la >= apCla ? 0.5 : -0.5));
        return p;
    }
    void ApGeo(POINT p, double &la, double &lo) {
        RECT m = ApMap(); double k = 60.0 * apS;
        lo = apClo + (p.x - (m.left + m.right) / 2) / (ApCos() * k);
        la = apCla - (p.y - (m.top + m.bottom) / 2) / k;
    }
    bool ApInside(POINT c) { return apOn && ground && c.x >= apx && c.x < apx + apw && c.y >= apy + AP_TB && c.y < apy + ApH(); }
    void ApZoom(POINT c, int n) {   // roda do rato: zoom a volta do ponto do rato
        double la, lo; ApGeo(c, la, lo);
        double f = 1.0; if (n > 0) for (int i = 0; i < n && i < 6; i++) f *= 1.15; else for (int i = 0; i < -n && i < 6; i++) f /= 1.15;
        double s = apS * f; if (s < 1.0) s = 1.0; if (s > 100.0) s = 100.0;
        double k0 = 60.0 * apS, k1 = 60.0 * s;
        RECT m = ApMap(); int ox = c.x - (m.left + m.right) / 2, oy = c.y - (m.top + m.bottom) / 2;
        apS = s; apClo = lo - ox / (ApCos() * k1); apCla = la + oy / k1; (void)k0;
        ApSave(); RequestRefresh();
    }
    ApLbl *ApLblGet(const char *cs, bool make) {   // posicao da etiqueta de cada aviao (arrastada pelo controlador)
        int old = 0;
        for (int i = 0; i < apNl; i++) { if (ieq(apL[i].cs, cs)) return &apL[i]; if (apL[i].seen < apL[old].seen) old = i; }
        if (!make) return 0;
        int i = apNl < 40 ? apNl++ : old;
        scpy(apL[i].cs, cs, 12); apL[i].set = false; apL[i].drag = false; apL[i].seen = GetTickCount();
        return &apL[i];
    }
    static void ApPoly(HDC dc, const int *pts, const unsigned short *st, int n, CLfrScreen *s) {
        static POINT buf[512];
        for (int i = 0; i < n; i++) {
            int a = st[i], b = st[i + 1];
            while (a < b - 1) {
                int k = 0;
                for (int j = a; j < b && k < 512; j++, k++) buf[k] = s->ApXY(pts[2 * j] / 1e6, pts[2 * j + 1] / 1e6);
                Polyline(dc, buf, k);
                a += k - 1; if (k < 2) break;
            }
        }
    }
    void DrawApp(HDC dc) {
        CPlugIn *pl = GetPlugIn();
        const COLORREF BG = RGB(150, 147, 158), TBAR = RGB(250, 250, 250), TTXT = RGB(65, 65, 65), BRD = RGB(250, 250, 250),
                       COAST = RGB(184, 184, 187), CTR = RGB(128, 128, 134), RWY = RGB(205, 82, 78),
                       INK = RGB(0, 0, 0), STAND = RGB(255, 255, 255);
        RECT m = ApMap();
        // barra de cima (arrastar), zoom e fechar
        Fill(dc, mkrect(apx, apy, apx + apw, apy + AP_TB), TBAR);
        HFONT fT = Font(10, 700), fL = Font(12, 400);
        HGDIOBJ of = SelectObject(dc, fT); SetBkMode(dc, TRANSPARENT);
        Text(dc, apx + 4, apy, "APP", TTXT);
        int bx = apx + apw - 3 * 14 - 2;
        Text(dc, bx + 3, apy - 1, "-", TTXT); Text(dc, bx + 17, apy - 1, "+", TTXT);
        Line(dc, bx + 31, apy + 3, bx + 37, apy + 9, TTXT); Line(dc, bx + 37, apy + 3, bx + 31, apy + 9, TTXT);
        // mapa (so dentro da janela)
        Fill(dc, m, BG);
        SaveDC(dc); IntersectClipRect(dc, m.left, m.top, m.right, m.bottom);
        HPEN pC = CreatePen(PS_SOLID, 1, CTR), pK = CreatePen(PS_SOLID, 1, COAST), pR = CreatePen(PS_SOLID, 2, RWY),
             pI = CreatePen(PS_SOLID, 1, INK);
        HGDIOBJ op = SelectObject(dc, pC);
        ApPoly(dc, APT_P, APT_S, APT_N, this);
        SelectObject(dc, pK); ApPoly(dc, APC_P, APC_S, APC_N, this);
        SelectObject(dc, pR);
        { POINT a = ApXY(THR10_LA, THR10_LO), b = ApXY(THR28_LA, THR28_LO); MoveToEx(dc, a.x, a.y, 0); LineTo(dc, b.x, b.y); }
        // avioes
        SelectObject(dc, pI); SelectObject(dc, fL);
        HBRUSH bI = CreateSolidBrush(INK); HGDIOBJ ob = SelectObject(dc, bI);
        SIZE z; GetTextExtentPoint32A(dc, "0", 1, &z); int LH = z.cy, CW = z.cx;
        for (CRadarTarget rt = pl->RadarTargetSelectFirst(); rt.IsValid(); rt = pl->RadarTargetSelectNext(rt)) {
            CRadarTargetPositionData pos = rt.GetPosition();
            if (!pos.IsValid()) continue;
            int alt = pos.GetPressureAltitude(), gs = pos.GetReportedGS();
            if (alt > 24000) continue;                            // filtro de altitude (como o do GR)
            if (gs < 40 && alt < 3000) continue;                  // no chao: so no radar de solo
            POINT p = ApXY(pos.GetPosition().m_Latitude, pos.GetPosition().m_Longitude);
            if (p.x < m.left - 200 || p.x > m.right + 200 || p.y < m.top - 200 || p.y > m.bottom + 200) continue;
            // pontos de historico (5) e linha de previsao (2 min)
            CRadarTargetPositionData pr = pos;
            for (int h = 0; h < 5; h++) {
                pr = rt.GetPreviousPosition(pr); if (!pr.IsValid()) break;
                POINT q = ApXY(pr.GetPosition().m_Latitude, pr.GetPosition().m_Longitude);
                Fill(dc, mkrect(q.x, q.y, q.x + 1, q.y + 1), INK);
            }
            double trk = TrkOf(rt);
            if (gs > 0) {
                double d = gs * 2.0 / 60.0 * apS;                  // 2 minutos (nm) em pixeis (apS = pixeis por nm)
                int ex = p.x + (int)(sind(trk) * d), ey = p.y - (int)(sind(trk + 90.0) * d);
                MoveToEx(dc, p.x, p.y, 0); LineTo(dc, ex, ey);
                int mx = p.x + (int)(sind(trk) * d / 2), my = p.y - (int)(sind(trk + 90.0) * d / 2);
                Fill(dc, mkrect(mx - 1, my - 1, mx + 2, my + 2), INK);
            }
            // simbolo: o quadradinho da janela APP do Ground Radar (como antes)
            Frame(dc, mkrect(p.x - 3, p.y - 3, p.x + 4, p.y + 4), INK);
            // etiqueta: C/S + stand (branca) / nivel, seta, CFL / velocidade - tudo preto
            CFlightPlan fp = FpOf(pl, rt);
            char l1[16], st[8] = "", l2[24], l3[8], b[8];
            const char *cs = fp.IsValid() ? fp.GetCallsign() : rt.GetCallsign();
            scpy(l1, cs, 12);
            if (fp.IsValid() && ieq(fp.GetFlightPlanData().GetDestination(), g_apt)) {
                scpy(st, ApStand(cs), 8);
            }
            int k = 0;
            if (alt < 4000) { l2[k++] = 'A'; Pad((alt + 50) / 100 < 0 ? 0 : (alt + 50) / 100, 3, b); }
            else { int fl = pos.GetFlightLevel(); Pad((fl + 50) / 100 > 999 ? 999 : (fl + 50) / 100, 3, b); }
            for (char *q = b; *q; q++) l2[k++] = *q;
            l2[k] = 0; int vsAt = k;
            int vs = rt.GetVerticalSpeed();
            l2[k++] = ' '; l2[k] = 0;
            if (fp.IsValid()) {
                int cfl = fp.GetControllerAssignedData().GetClearedAltitude(); if (cfl <= 0) cfl = fp.GetClearedAltitude();
                if (cfl == 1) { l2[k++] = 'C'; l2[k++] = 'A'; }
                else if (cfl == 2) { l2[k++] = 'V'; l2[k++] = 'A'; }
                else if (cfl > 2 && (cfl - alt > 300 || alt - cfl > 300)) { Pad(cfl / 100 > 999 ? 999 : cfl / 100, 3, b); for (char *q = b; *q; q++) l2[k++] = *q; }
                l2[k] = 0;
            }
            Pad(gs > 999 ? 999 : gs, 3, l3);
            if (l3[0] == '0') { int s0 = l3[1] == '0' ? 2 : 1; scpy(l3, l3 + s0, 8); }
            int w1 = TextW(dc, l1) + (st[0] ? CW + TextW(dc, st) : 0), w2 = TextW(dc, l2) + CW, w3 = TextW(dc, l3);
            int LW = w1; if (w2 > LW) LW = w2; if (w3 > LW) LW = w3;
            int LHt = 3 * LH;
            ApLbl *lb = ApLblGet(cs, true);
            int lx = lb->set ? p.x + lb->ox : p.x + 16, ly = lb->set ? p.y + lb->oy : p.y - 10 - LHt;
            lb->px = p.x; lb->py = p.y; lb->lx = lx; lb->ly = ly; lb->seen = GetTickCount(); lb->lh = LH; lb->sx = st[0] ? lx + TextW(dc, l1) + CW / 2 : 0;
            bool left = lx + LW / 2 < p.x;
            int ax = left ? lx + LW + 1 : lx - 1, ay = ly + LH / 2;   // a linha liga ao meio da 1.a linha
            { int sx0 = p.x + (left ? -3 : 3), sy0 = p.y + (ay > p.y ? 3 : -3);
              MoveToEx(dc, sx0, sy0, 0); LineTo(dc, ax, ay); }
            Text(dc, lx, ly, l1, INK);
            if (st[0]) Text(dc, lx + TextW(dc, l1) + CW, ly, st, STAND);
            Text(dc, lx, ly + LH, l2, INK);
            if (vs > 300 || vs < -300) {                         // seta de subida/descida a seguir ao nivel
                char t[8]; scpy(t, l2, 8); t[vsAt] = 0;
                int vx = lx + TextW(dc, t) + CW / 2, vy = ly + LH + LH / 2;
                if (vs > 0) { MoveToEx(dc, vx, vy + 4, 0); LineTo(dc, vx, vy - 4); LineTo(dc, vx - 3, vy - 1); MoveToEx(dc, vx, vy - 4, 0); LineTo(dc, vx + 3, vy - 1); }
                else { MoveToEx(dc, vx, vy - 4, 0); LineTo(dc, vx, vy + 4); LineTo(dc, vx - 3, vy + 1); MoveToEx(dc, vx, vy + 4, 0); LineTo(dc, vx + 3, vy + 1); }
            }
            Text(dc, lx, ly + 2 * LH, l3, INK);
            if (lx < m.right && lx + LW > m.left && ly < m.bottom && ly + LHt > m.top) {
                char id[20] = "APL:"; scpy(id + 4, cs, 14);
                RECT r = mkrect(lx, ly, lx + LW, ly + LHt);
                if (r.left < m.left) r.left = m.left; if (r.top < m.top) r.top = m.top;
                if (r.right > m.right) r.right = m.right; if (r.bottom > m.bottom) r.bottom = m.bottom;
                lb->oL = r.left; lb->oT = r.top;
                AddScreenObject(7, id, r, true, st[0] ? "Callsign: assume, transfer...  |  Stand: change it  |  Drag: move label" : "Callsign: assume, transfer...  |  Drag: move label");
            }
        }
        SelectObject(dc, ob); DeleteObject(bI);
        SelectObject(dc, op); DeleteObject(pC); DeleteObject(pK); DeleteObject(pR); DeleteObject(pI);
        RestoreDC(dc, -1);
        const int AH = ApH(); Frame(dc, mkrect(apx, apy, apx + apw, apy + AH), BRD);
        // canto para mudar o tamanho
        Line(dc, apx + apw - 8, apy + AH - 2, apx + apw - 2, apy + AH - 8, TTXT);
        Line(dc, apx + apw - 5, apy + AH - 2, apx + apw - 2, apy + AH - 5, TTXT);
        SelectObject(dc, of); DeleteObject(fT); DeleteObject(fL);
    }
    void ApObjects() {   // objetos da janela (o mapa primeiro, para as etiquetas e botoes ficarem por cima)
        RECT m = ApMap();
        AddScreenObject(7, "APW_MAP", m, true, "Drag: move map / wheel: zoom");
        int bx = apx + apw - 3 * 14 - 2;
        AddScreenObject(7, "APW_TB", mkrect(apx, apy, bx - 2, apy + AP_TB), true, "Drag window");
        AddScreenObject(7, "APW_ZO", mkrect(bx, apy, bx + 13, apy + AP_TB), false, "Zoom out");
        AddScreenObject(7, "APW_ZI", mkrect(bx + 14, apy, bx + 27, apy + AP_TB), false, "Zoom in");
        AddScreenObject(7, "APW_X", mkrect(bx + 28, apy, bx + 41, apy + AP_TB), false, "Close (.LFRAPP)");
        AddScreenObject(7, "APW_RS", mkrect(apx + apw - 10, apy + ApH() - 10, apx + apw, apy + ApH()), true, "Resize");
    }
    bool ApMove(const char *id, RECT Area, bool Released) {
        if (istarts(id, "APL:")) {   // arrastar a etiqueta
            ApLbl *lb = ApLblGet(id + 4, false);
            if (lb) {
                if (!lb->drag) { lb->drag = true; lb->bx = lb->lx; lb->by = lb->ly; lb->bL = lb->oL; lb->bT = lb->oT; }
                lb->ox = lb->bx + (Area.left - lb->bL) - lb->px; lb->oy = lb->by + (Area.top - lb->bT) - lb->py; lb->set = true;
                if (Released) lb->drag = false;
            }
            RequestRefresh(); return true;
        }
        if (ieq(id, "APW_TB")) { apx = Area.left; apy = Area.top; }
        else if (ieq(id, "APW_RS")) {
            apw = Area.right - apx; aph = Area.bottom - apy;
            if (apw < 200) apw = 200; if (aph < 120) aph = 120;
        }
        else if (ieq(id, "APW_MAP")) {
            if (!apPan) { apPan = true; apPla = apCla; apPlo = apClo; }
            double k = 60.0 * apS;
            apClo = apPlo - (Area.left - apx) / (ApCos() * k);
            apCla = apPla + (Area.top - (apy + AP_TB)) / k;
            if (Released) apPan = false;
        }
        else return false;
        if (Released) ApSave();
        RequestRefresh(); return true;
    }
    // v203: clicar no indicativo = menu do voo; na stand = escolher outra; no resto da etiqueta = so seleciona
    bool ApLabel(const char *id, POINT Pt) {
        if (!istarts(id, "APL:")) return false; ApLbl *lb = ApLblGet(id + 4, false); CPlugIn *pl = GetPlugIn(); CFlightPlan fp = pl->FlightPlanSelect(id + 4); if (!lb || !fp.IsValid()) return true;
        pl->SetASELAircraft(fp); RcPick(id + 4); RequestRefresh(); if (Pt.y >= lb->ly + lb->lh + 1) return true; scpy(g_apCs, id + 4, 12); g_apScr = this; g_apPt = Pt; const RECT a = mkrect(lb->sx && Pt.x >= lb->sx ? lb->sx : lb->lx, lb->ly, lb->lx + 60, lb->ly + lb->lh);
        if (lb->sx && Pt.x >= lb->sx) { int sd, ix; const bool au = SeqFind(g_apCs, sd, ix) ? !(sd ? g_below[ix] : g_above[ix]).standManual : false; StandMenu(pl, a, g_apCs, ApStand(g_apCs), au, 7212); } else ApMenu(pl, a); return true;
    }
    bool ApClick(const char *id) {
        if (ieq(id, "APW_X")) { apOn = false; ApSave(); }
        else if (ieq(id, "APW_ZI") || ieq(id, "APW_ZO")) {
            POINT c; RECT m = ApMap(); c.x = (m.left + m.right) / 2; c.y = (m.top + m.bottom) / 2;
            ApZoom(c, ieq(id, "APW_ZI") ? 2 : -2); return true;
        }
        else return false;
        RequestRefresh(); return true;
    }
