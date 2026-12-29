    // ===================== Secondary Situation Display (o segundo mapa, igual ao radar) =====================
    // Barra de titulo: arrasta. Mapa: arrastar move, roda faz zoom. Canto de baixo a direita: tamanho.
    // RRx: circulos de distancia a Faro (desligado, 25, 50). Sxxx-yyy: niveis a mostrar. Shortcut: vistas guardadas.
    bool s2On; int s2x, s2y, s2w, s2h, s2Lo, s2Hi, s2RR; double s2S, s2La, s2Lo_, s2C; bool s2Pan; double s2PLa, s2PLo;
    HDC s2DC; HBITMAP s2Bmp; HGDIOBJ s2Old; int s2BW, s2BH, s2BRev; double s2BS, s2BLa, s2BLo, s2BC;      // fundo ja desenhado (mapas e restricoes)
    enum { S2_MB = 26 };
    void S2Init() { s2On = false; s2x = 1080; s2y = 60; s2w = 430; s2h = 780; s2Lo = 0; s2Hi = 315; s2RR = 0; s2C = 0; s2S = 2.1; s2La = 39.55; s2Lo_ = -8.25; s2Pan = false; s2PLa = s2PLo = 0; s2DC = 0; s2Bmp = 0; s2Old = 0; s2BW = s2BH = 0; s2BRev = -1; s2BS = s2BLa = s2BLo = s2BC = 0; }
    void S2Free() { if (s2DC) { SelectObject(s2DC, s2Old); DeleteObject(s2Bmp); DeleteDC(s2DC); } s2DC = 0; s2Bmp = 0; s2BW = s2BH = 0; }
    void S2Load() {
        int on = MA() ? 0 : 1; LoadInt("LFR_2_on", on); s2On = on != 0 && !ground && M(MD_S2); LoadInt("LFR_2_x", s2x); LoadInt("LFR_2_y", s2y); LoadInt("LFR_2_w", s2w); LoadInt("LFR_2_h", s2h);
        if (s2w < 220 || s2w > 1900) s2w = 430; if (s2h < 160 || s2h > 1060) s2h = 780;
        int s = -1, a = -1, o = -1, r = 0, l = 0, h = 315; LoadInt("LFR_2_s", s); LoadInt("LFR_2_la", a); LoadInt("LFR_2_lo", o); LoadInt("LFR_2_rr", r); LoadInt("LFR_2_fl", l); LoadInt("LFR_2_fh", h);
        if (s >= 5 && s <= 4000) s2S = s / 10.0; if (a > 30000000 && a < 45000000 && o > 0 && o < 20000000) { s2La = a / 1e6; s2Lo_ = -o / 1e6; }
        if (r == 0 || r == 25 || r == 50) s2RR = r; if (l >= 0 && h <= 999 && l <= h) { s2Lo = l; s2Hi = h; }
    }
    void S2Save() {
        SaveInt("LFR_2_on", s2On ? 1 : 0); SaveInt("LFR_2_x", s2x < 0 ? 0 : s2x); SaveInt("LFR_2_y", s2y < 0 ? 0 : s2y); SaveInt("LFR_2_w", s2w); SaveInt("LFR_2_h", s2h);
        SaveInt("LFR_2_s", (int)(s2S * 10 + 0.5)); SaveInt("LFR_2_la", (int)(s2La * 1e6 + 0.5)); SaveInt("LFR_2_lo", (int)(-s2Lo_ * 1e6 + 0.5));
        SaveInt("LFR_2_rr", s2RR); SaveInt("LFR_2_fl", s2Lo); SaveInt("LFR_2_fh", s2Hi);
    }
    RECT S2Map() { return mkrect(s2x + 3, s2y + UI_TB + S2_MB, s2x + s2w - 3, s2y + s2h - 3); }
    // largura de um grau de longitude em relacao a um de latitude: a mesma do radar grande (o EuroScope usa sempre a da latitude do ficheiro do sector), para os dois terem a mesma forma
    double S2Cos() { return s2C > 0.5 && s2C < 1 ? s2C : sind(90.0 - s2La); }
    void S2Form() {
        CPosition p; p.m_Latitude = 39.5; p.m_Longitude = -13; const POINT a = ConvertCoordFromPositionToPixel(p); p.m_Longitude = -3; const POINT b = ConvertCoordFromPositionToPixel(p); p.m_Longitude = -8; p.m_Latitude = 44.5; const POINT c = ConvertCoordFromPositionToPixel(p); p.m_Latitude = 34.5; const POINT e = ConvertCoordFromPositionToPixel(p);
        const double x = b.x - a.x, y = e.y - c.y; if (x < 250 || y < 250) return; const double r = x / y; if (r > 0.6 && r < 1 && (r > s2C + 0.004 || r < s2C - 0.004)) s2C = r;
    }
    POINT S2XY(double la, double lo) {
        RECT m = S2Map(); double k = 60.0 * s2S, dx = (lo - s2Lo_) * S2Cos() * k, dy = (la - s2La) * k; if (dx > 20000) dx = 20000; if (dx < -20000) dx = -20000; if (dy > 20000) dy = 20000; if (dy < -20000) dy = -20000;
        POINT p; p.x = (m.left + m.right) / 2 + (int)(dx + (dx >= 0 ? 0.5 : -0.5)); p.y = (m.top + m.bottom) / 2 - (int)(dy + (dy >= 0 ? 0.5 : -0.5)); return p;
    }
    void S2LL(POINT p, double &la, double &lo) { const RECT m = S2Map(); const double k = 60.0 * s2S; lo = s2Lo_ + (p.x - (m.left + m.right) / 2) / (S2Cos() * k); la = s2La - (p.y - (m.top + m.bottom) / 2) / k; }
    void S2View(double la, double lo, double span) { RECT m = S2Map(); s2La = la; s2Lo_ = lo; s2S = (m.bottom - m.top) / span; S2Save(); }   // span = altura do mapa em NM
    bool S2In(POINT c) { return s2On && c.x >= s2x && c.x < s2x + s2w && c.y >= s2y && c.y < s2y + s2h; }
    bool S2Wheel(POINT c, int d) {
        if (!S2In(c)) return false;
        RECT m = S2Map(); double k0 = 60.0 * s2S; int ox = c.x - (m.left + m.right) / 2, oy = c.y - (m.top + m.bottom) / 2;
        double lo = s2Lo_ + ox / (S2Cos() * k0), la = s2La - oy / k0; int n = d / 120; if (!n) n = d > 0 ? 1 : -1; if (n > 6) n = 6; if (n < -6) n = -6;
        double s = s2S; for (; n > 0; n--) s *= 1.15; for (; n < 0; n++) s /= 1.15; if (s < 0.5) s = 0.5; if (s > 400) s = 400;
        s2S = s; double k1 = 60.0 * s; s2La = la + oy / k1; s2Lo_ = lo - ox / (S2Cos() * k1); S2Save(); RequestRefresh(); return true;
    }
    bool S2Lev(const Trf &r) { if (r.gs < 50 && r.alt < 3000) return false; int f = (r.fl + 50) / 100; return ieq(r.dst, g_apt) || (f >= s2Lo && f <= s2Hi); }
    // ---- fundo: os mapas do TopSky ligados ao entrar e as restricoes ativas, com as mesmas cores (ver map/topsky_map.h)
    static bool S2Out(POINT a, POINT b, int w, int h) { return (a.x < 0 && b.x < 0) || (a.x > w && b.x > w) || (a.y < 0 && b.y < 0) || (a.y > h && b.y > h); }
    POINT S2B(double la, double lo) { RECT m = S2Map(); POINT p = S2XY(la, lo); p.x -= m.left; p.y -= m.top; return p; }
    void S2Poly(HDC d, int p0, int n, COLORREF c, int w, int h) {
        static POINT q[700]; if (n > 700) n = 700; if (n < 3) return; int x0 = 99999, x1 = -99999, y0 = 99999, y1 = -99999;
        for (int i = 0; i < n; i++) { q[i] = S2B(g_tmP[p0 + i][0], g_tmP[p0 + i][1]); if (q[i].x < x0) x0 = q[i].x; if (q[i].x > x1) x1 = q[i].x; if (q[i].y < y0) y0 = q[i].y; if (q[i].y > y1) y1 = q[i].y; }
        if (x1 < 0 || x0 > w || y1 < 0 || y0 > h) return;
        HBRUSH b = CreateSolidBrush(c); HPEN pn = CreatePen(PS_SOLID, 1, c); HGDIOBJ ob = SelectObject(d, b), op = SelectObject(d, pn); Polygon(d, q, n); SelectObject(d, op); SelectObject(d, ob); DeleteObject(pn); DeleteObject(b);
    }
    // zona cheia como no radar grande: um ponto sim, um ponto nao (92,90,91), por cima dos mapas e das linhas das zonas desenhadas antes
    void S2Dots(HDC d, HBRUSH br, const POINT *q, int n) {
        const COLORREF t0 = SetTextColor(d, 0), b0 = SetBkColor(d, RGB(255, 255, 255)); HGDIOBJ ob = SelectObject(d, br), op = SelectObject(d, GetStockObject(8)); const int r0 = SetROP2(d, 9);   // 9 = E, 15 = OU, 8 = sem linha
        Polygon(d, q, n); SetTextColor(d, RGB(92, 90, 91)); SetBkColor(d, 0); SetROP2(d, 15); Polygon(d, q, n);
        SetROP2(d, r0); SelectObject(d, op); SelectObject(d, ob); SetTextColor(d, t0); SetBkColor(d, b0);
    }
    void S2Sym(HDC d, int s, POINT p, COLORREF c) {
        const TmSym &y = g_tmS[s]; int cx = p.x, cy = p.y;
        for (int i = 0; i < y.nop; i++) {
            const signed char *o = g_tmO[y.op0 + i];
            if (o[0] == 1) { cx = p.x + o[1]; cy = p.y + o[2]; } else if (o[0] == 2) { Line(d, cx, cy, p.x + o[1], p.y + o[2], c); cx = p.x + o[1]; cy = p.y + o[2]; }
            else if (o[0] == 3) Fill(d, mkrect(p.x + o[1], p.y + o[2], p.x + o[1] + 1, p.y + o[2] + 1), c);
            else if (o[0] == 5) { int r = o[3]; HPEN pn = CreatePen(PS_SOLID, 1, c); HGDIOBJ op = SelectObject(d, pn), ob = SelectObject(d, GetStockObject(NULL_BRUSH)); Ellipse(d, p.x + o[1] - r, p.y + o[2] - r, p.x + o[1] + r + 1, p.y + o[2] + r + 1); SelectObject(d, ob); SelectObject(d, op); DeleteObject(pn); }
            else if (o[0] > 40) { POINT q[4]; int n = o[0] - 40; if (n > 4) n = 4; for (int k = 0; k < n; k++) { q[k].x = p.x + o[1 + 2 * k]; q[k].y = p.y + o[2 + 2 * k]; } HBRUSH b = CreateSolidBrush(c); HPEN pn = CreatePen(PS_SOLID, 1, c); HGDIOBJ ob = SelectObject(d, b), op = SelectObject(d, pn); Polygon(d, q, n); SelectObject(d, op); SelectObject(d, ob); DeleteObject(pn); DeleteObject(b); }
        }
    }
    void S2Items(HDC d, int w, int h, bool top) {        // top: mapas por cima das zonas
        HPEN pn = 0; HGDIOBJ op = 0; COLORREF pc = 0; int ps = -1, pw = 0; POINT cur; cur.x = cur.y = -99999; HFONT f = FontN(14, 400, "LPFR Sans"); HGDIOBJ of = SelectObject(d, f);
        for (int i = 0; i < g_nTm; i++) {
            const TmIt &t = g_tm[i]; if (t.k == 5 || t.k == 4 || (t.map >= 0 && g_tmM[t.map].top) != top || (t.map >= 0 && !g_tmM[t.map].on) || (t.z > 0 && s2S < t.z) || (t.z < 0 && s2S > -t.z) || t.st == 9) continue;
            if (t.k == 1) {
                POINT a = S2B(t.a, t.o), b = S2B(t.a2, t.o2); if ((a.x == b.x && a.y == b.y) || S2Out(a, b, w, h)) continue;
                if (!pn || pc != t.c || ps != t.st || pw != t.w) { HPEN n = CreatePen(t.st, t.w, t.c); HGDIOBJ o = SelectObject(d, n); if (pn) DeleteObject(pn); else op = o; pn = n; pc = t.c; ps = t.st; pw = t.w; cur.x = -99999; }
                if (a.x != cur.x || a.y != cur.y) MoveToEx(d, a.x, a.y, 0); LineTo(d, b.x, b.y); cur = b; continue;
            }
            POINT p = S2B(t.a, t.o); if (p.x < -60 || p.x > w + 60 || p.y < -20 || p.y > h + 20) continue;
            if (t.k == 2) { S2Sym(d, t.tx, p, t.c); cur.x = -99999; if (pn) SelectObject(d, pn); }
            else if (t.k == 3 && g_tmTxt) {
                char s[44]; int k = 0; const char *q = g_tmTxt + t.tx; for (; k < t.n && k < 43; k++) s[k] = q[k]; s[k] = 0; int ox = 0, oy = 0; q += t.n; if (*q == ':') { q++; ox = TrfInt(q); while (*q && *q != ':' && *q != '\n' && *q != '\r') q++; if (*q == ':') oy = TrfInt(q + 1); }
                SIZE z; GetTextExtentPoint32A(d, s, k, &z); Text(d, p.x + ox - z.cx / 2, p.y + oy - z.cy / 2, s, t.c);
            }
        }
        if (pn) { SelectObject(d, op); DeleteObject(pn); } SelectObject(d, of); DeleteObject(f);
    }
    void S2Zones(HDC d, int w, int h) {                  // restricoes pela ordem do ficheiro, como o TopSky: enche e depois faz o contorno, uma a uma
        static const unsigned short bits[8] = { 0x55, 0xaa, 0x55, 0xaa, 0x55, 0xaa, 0x55, 0xaa }; HBITMAP bm = CreateBitmap(8, 8, 1, 1, bits); HBRUSH br = bm ? CreatePatternBrush(bm) : 0; static POINT q[700];
        for (int i = 0; i < g_nTa; i++) {
            const TaArea &a = g_ta[i]; if ((!a.act && !a.pre) || a.np < 3 || a.np > 699) continue; int x0 = 99999, x1 = -99999, y0 = 99999, y1 = -99999;
            for (int j = 0; j < a.np; j++) { q[j] = S2B(g_tmP[a.p0 + j][0], g_tmP[a.p0 + j][1]); if (q[j].x < x0) x0 = q[j].x; if (q[j].x > x1) x1 = q[j].x; if (q[j].y < y0) y0 = q[j].y; if (q[j].y > y1) y1 = q[j].y; } if (x1 < 0 || x0 > w || y1 < 0 || y0 > h) continue;
            if (a.act && a.fill && br) S2Dots(d, br, q, a.np);
            HPEN pn = CreatePen(PS_SOLID, 1, TaCol(a)); HGDIOBJ op = SelectObject(d, pn); POINT p = q[0]; MoveToEx(d, p.x, p.y, 0);
            for (int j = 1; j <= a.np; j++) { const POINT b = q[j % a.np]; if (!S2Out(p, b, w, h)) { MoveToEx(d, p.x, p.y, 0); LineTo(d, b.x, b.y); } p = b; }
            SelectObject(d, op); DeleteObject(pn);
        }
        if (br) DeleteObject(br); if (bm) DeleteObject(bm);
    }
    void S2Areas(HDC d, int w, int h) {                  // niveis das restricoes (cima, tres riscas, baixo)
        const int fh = ZnPx(s2S), as = (2779 * fh + 1024) / 2048, b1 = -(4 * fh + 7) / 14 - as, b2 = b1 + (10 * fh + 7) / 14, b3 = b1 + (25 * fh + 7) / 14;   // crescem e encolhem com o zoom
        HFONT f = FontN(fh, 400, g_znOk ? "LPFR Zonas" : "LPFR Areas"); HGDIOBJ of = SelectObject(d, f);                 // b1, b2, b3: numero de cima, riscas e numero de baixo, medidos no radar grande (TopSky)
        for (int i = 0; i < g_nTa; i++) {
            const TaArea &a = g_ta[i]; if ((!a.act && !a.pre) || a.np < 3 || a.la > 900) continue; POINT p = S2B(a.la, a.lo); if (p.x < -20 || p.x > w + 20 || p.y < -20 || p.y > h + 20) continue;
            int x0 = 99999, x1 = -99999; for (int j = 0; j < a.np; j++) { int x = S2B(g_tmP[a.p0 + j][0], g_tmP[a.p0 + j][1]).x; if (x < x0) x0 = x; if (x > x1) x1 = x; } if (x1 - x0 < fh * 2 && s2S < 4) continue;   // pequena demais num zoom muito afastado
            const COLORREF c = a.act ? TmCol("Active_Text_Map") : TmCol("Preactive_Map"); char t[8]; Pad(a.hi1 > 999 ? 999 : a.hi1, 3, t); const int x = p.x - TextW(d, t) / 2; Text(d, x, p.y + b1, t, c); Text(d, x, p.y + b2, "---", c);
            if (a.lo1 > 0) { Pad(a.lo1, 3, t); Text(d, x, p.y + b3, t, c); }
        }
        SelectObject(d, of); DeleteObject(f);
    }
    void S2Base(HDC dc, const RECT &m) {
        const int w = m.right - m.left, h = m.bottom - m.top; if (w < 1 || h < 1) return;
        if (!s2DC || w != s2BW || h != s2BH) { S2Free(); s2DC = CreateCompatibleDC(dc); if (!s2DC) return; s2Bmp = CreateCompatibleBitmap(dc, w, h); if (!s2Bmp) { DeleteDC(s2DC); s2DC = 0; return; } s2Old = SelectObject(s2DC, s2Bmp); s2BW = w; s2BH = h; s2BRev = -1; }
        if (s2BRev != g_tmRev || s2BS != s2S || s2BLa != s2La || s2BLo != s2Lo_ || s2BC != s2C) {
            s2BRev = g_tmRev; s2BC = s2C; s2BS = s2S; s2BLa = s2La; s2BLo = s2Lo_; HDC d = s2DC; SetBkMode(d, TRANSPARENT); Fill(d, mkrect(0, 0, w, h), RGB(54, 58, 61));
            if (g_tm && g_tmP) {
                // v170: sem o setor desta posicao a mais escuro: no segundo radar o fundo e todo igual
                for (int i = 0; i < g_nTm; i++) { const TmIt &t = g_tm[i]; if (t.k == 4 && (t.map < 0 || g_tmM[t.map].on) && s2S >= t.z) S2Poly(d, t.tx, t.n, t.c, w, h); }
                S2Items(d, w, h, false); S2Zones(d, w, h); S2Items(d, w, h, true); S2Areas(d, w, h);   // a mesma ordem do radar grande: mapas, zonas, mapas de cima, niveis
            }
        }
        BitBlt(dc, m.left, m.top, w, h, s2DC, 0, 0, SRCCOPY);
    }
    void DrawS2(HDC dc) {
        CPlugIn *pl = GetPlugIn(); TmLoad(pl); TmTick(pl); S2Form(); UiClamp(s2x, s2y, s2w, s2h); g_s2RcScr = this; g_s2Rc = mkrect(s2x, s2y, s2x + s2w, s2y + s2h); g_nTfH2 = 0;
        const COLORREF MENU = RGB(200, 200, 200), BLU = RGB(0, 165, 219);
        UiWin(dc, s2x, s2y, s2w, s2h, RGB(74, 80, 85)); AddScreenObject(50, "S2_BG", mkrect(s2x, s2y, s2x + s2w, s2y + s2h), false, "");
        UiTitle(dc, s2x, s2y, s2w, "Secondary Situation Display #1", "S2_TITLE", "S2_X");
        HFONT fM = FontN(14, 400, "LPFR Sans"), fL = Font(15, 400); HGDIOBJ old = SelectObject(dc, fM); SetBkMode(dc, TRANSPARENT);
        const int my = s2y + UI_TB + 3; char t[24]; int mx = s2x + 32;
        if (s2RR) { scpy(t, "RR", 4); itos(s2RR, t + 2); } else scpy(t, "RROff", 8); Text(dc, mx, my, t, s2RR ? BLU : MENU); int w = TextW(dc, t); AddScreenObject(51, "S2_RR", mkrect(mx - 3, my, mx + w + 3, my + 17), false, "Range rings"); mx += w + 14;
        t[0] = 'S'; Pad(s2Lo, 3, t + 1); t[4] = '-'; Pad(s2Hi, 3, t + 5); Text(dc, mx, my, t, BLU); w = TextW(dc, t); AddScreenObject(51, "S2_FL", mkrect(mx - 3, my, mx + w + 3, my + 17), false, "Altitude filter"); mx += w + 14;
        Text(dc, mx, my, "Shortcut...", MENU); w = TextW(dc, "Shortcut..."); AddScreenObject(51, "S2_SC", mkrect(mx - 3, my, mx + w + 3, my + 17), false, "Views");
        RECT m = S2Map(); AddScreenObject(51, "S2_MAP", m, true, ""); SaveDC(dc); IntersectClipRect(dc, m.left, m.top, m.right, m.bottom); S2Base(dc, m);
        if (s2RR) { POINT a = S2XY(ARP_LA, ARP_LO); HPEN pr = CreatePen(PS_SOLID, 1, RGB(131, 131, 133)); HGDIOBJ op = SelectObject(dc, pr), ob = SelectObject(dc, GetStockObject(NULL_BRUSH));
              for (int i = 1; i <= 8; i++) { int r = (int)(i * s2RR * s2S + 0.5); if (r < 20000) Ellipse(dc, a.x - r, a.y - r, a.x + r + 1, a.y + r + 1); } SelectObject(dc, ob); SelectObject(dc, op); DeleteObject(pr); }
        SelectObject(dc, fL); AcBegin(dc, 1, m); DrawRoutes(dc, 1); DrawNearRoutes(dc, 1); SelectObject(dc, fL); static AcX ax;
        for (CRadarTarget rt = pl->RadarTargetSelectFirst(); rt.IsValid(); rt = pl->RadarTargetSelectNext(rt)) {   // os que o EuroScope tem
            CRadarTargetPositionData pos = rt.GetPosition(); if (!pos.IsValid()) continue; int gs = pos.GetReportedGS(), alt = pos.GetPressureAltitude(); if ((gs < 50 && alt < 3000) || (alt < 3000 && !pos.GetRadarFlags())) continue;   // no chao nao ha nada, como no radar grande (la sao as zonas HOLE do .ese)
            CPosition ac = pos.GetPosition(); POINT p = S2XY(ac.m_Latitude, ac.m_Longitude); if (!PtIn(p, m, 4) || GndAt(ac.m_Latitude, ac.m_Longitude, alt)) continue;
            if (!pos.GetTransponderC()) { HPEN pn = CreatePen(PS_SOLID, 2, RGB(135, 128, 118)); HGDIOBJ op = SelectObject(dc, pn), ob = SelectObject(dc, GetStockObject(NULL_BRUSH)); Ellipse(dc, p.x - 6, p.y - 6, p.x + 7, p.y + 7); SelectObject(dc, ob); SelectObject(dc, op); DeleteObject(pn); continue; }   // transponder desligado: so a bola
            CFlightPlan fp = FpOf(pl, rt); int fl = (pos.GetFlightLevel() + 50) / 100; AcEs(rt, fp, ax); if (!ax.full && (fl < s2Lo || fl > s2Hi)) continue;
            double tr = TrkOf(rt), d = gs / 60.0 * s2S; POINT v1, v2; v1.x = p.x + (int)(sind(tr) * d); v1.y = p.y - (int)(sind(tr + 90.0) * d); v2.x = p.x + (int)(sind(tr) * 2 * d); v2.y = p.y - (int)(sind(tr + 90.0) * 2 * d);
            POINT h[5]; int nh = 0; CRadarTargetPositionData q = pos; for (; nh < 5; nh++) { q = rt.GetPreviousPosition(q); if (!q.IsValid()) break; CPosition b = q.GetPosition(); h[nh] = S2XY(b.m_Latitude, b.m_Longitude); }
            AcDraw(dc, ax, p, v1, v2, h, nh);
        }
        if (g_netOn) AcFarAll(dc, 1);                                                 // fora do alcance: dados da rede
        DrawHover(dc, 1); RestoreDC(dc, -1); Frame(dc, m, RGB(50, 56, 60));
        for (int i = 0; i < 3; i++) Line(dc, s2x + s2w - 4 - i * 4, s2y + s2h - 3, s2x + s2w - 2, s2y + s2h - 5 - i * 4, UiBev());
        AddScreenObject(53, "S2_SIZE", mkrect(s2x + s2w - 14, s2y + s2h - 14, s2x + s2w, s2y + s2h), true, "Resize");
        SelectObject(dc, old); DeleteObject(fM); DeleteObject(fL);
    }
    bool S2Move(const char *id, RECT Area, bool Released) {
        if (ieq(id, "S2_TITLE")) { s2x = Area.left; s2y = Area.top; }
        else if (ieq(id, "S2_SIZE")) { s2w = Area.right - s2x; s2h = Area.bottom - s2y; if (s2w < 220) s2w = 220; if (s2w > 1900) s2w = 1900; if (s2h < 160) s2h = 160; if (s2h > 1060) s2h = 1060; }
        else if (ieq(id, "S2_MAP")) {
            if (!s2Pan) { s2Pan = true; s2PLa = s2La; s2PLo = s2Lo_; }
            RECT m = S2Map(); double k = 60.0 * s2S; s2Lo_ = s2PLo - (Area.left - m.left) / (S2Cos() * k); s2La = s2PLa + (Area.top - m.top) / k; if (Released) s2Pan = false;
        }
        else return false;
        if (Released) S2Save(); RequestRefresh(); return true;
    }
    bool S2Click(const char *id, RECT Area, int Button) {
        CPlugIn *pl = GetPlugIn();
        if (ieq(id, "S2_X")) { s2On = false; g_s2RcScr = 0; S2Save(); }
        else if (ieq(id, "S2_RR")) { s2RR = s2RR == 0 ? 50 : s2RR == 50 ? 25 : 0; S2Save(); }
        else if (ieq(id, "S2_FL")) { char t[12]; Pad(s2Lo, 3, t); t[3] = '-'; Pad(s2Hi, 3, t + 4); g_s2Scr = this; pl->OpenPopupEdit(Area, 7131, t); }
        else if (ieq(id, "S2_SC")) {
            g_s2Scr = this; pl->OpenPopupList(Area, "Views", 1); static const char *const V[] = { "PORTUGAL", "FARO", "LISBOA", "PORTO", "MADEIRA" };
            for (int i = 0; i < 5; i++) pl->AddPopupListElement(V[i], "", 7132, false, POPUP_ELEMENT_NO_CHECKBOX, false, false);
        }
        else if (!istarts(id, "S2_")) return false;
        RequestRefresh(); return true;
    }
    void S2Fn(int id, const char *s) {
        if (id == 7131) { int a = stoi(s), b = -1; while (*s == ' ') s++; while (*s >= '0' && *s <= '9') s++; while (*s == ' ' || *s == '-') s++; b = stoi(s); if (a >= 0 && b >= a && b <= 999) { s2Lo = a; s2Hi = b; S2Save(); } }
        else if (ieq(s, "PORTUGAL")) S2View(39.55, -8.25, 360); else if (ieq(s, "FARO")) S2View(37.05, -7.97, 110); else if (ieq(s, "AIRPORT")) S2View(ARP_LA, ARP_LO, 110); else if (ieq(s, "LISBOA")) S2View(38.77, -9.13, 110);
        else if (ieq(s, "PORTO")) S2View(41.24, -8.68, 110); else if (ieq(s, "MADEIRA")) S2View(32.9, -16.6, 160);
        RequestRefresh();
    }

    // ===================== v142: Sector List e ETWR List =====================
    int BuildSec(LRow *r, int max) {                    // voos controlados no ar: a entrar no setor, assumidos ou em transferencia
        CPlugIn *pl = GetPlugIn(); int n = 0; const COLORREF WHT = RGB(220, 220, 220), G = RGB(15, 185, 15), LGR = RGB(150, 215, 150); const int flt = lw[LW_SEC].flt; g_reen = 0;
        LFR_SYSTEMTIME stm; GetSystemTime(&stm); int nowM = stm.wHour * 60 + stm.wMinute;
        for (CFlightPlan fp = pl->FlightPlanSelectFirst(); fp.IsValid() && n < max; fp = pl->FlightPlanSelectNext(fp)) {
            int st = fp.GetState(); if (st != FLIGHT_PLAN_STATE_COORDINATED && st != FLIGHT_PLAN_STATE_TRANSFER_TO_ME_INITIATED && st != FLIGHT_PLAN_STATE_ASSUMED && st != FLIGHT_PLAN_STATE_TRANSFER_FROM_ME_INITIATED) continue;
            const bool mine = st == FLIGHT_PLAN_STATE_ASSUMED || st == FLIGHT_PLAN_STATE_TRANSFER_FROM_ME_INITIATED; CFlightPlanData fd = fp.GetFlightPlanData(); const char *pt = fd.GetPlanType(); if (!mine && pt && upc(pt[0]) == 'V') continue;
            CRadarTarget rt = RtOf(pl, fp); if (!rt.IsValid() || !rt.GetPosition().IsValid() || (rt.GetPosition().GetReportedGS() < 60 && rt.GetPosition().GetPressureAltitude() < 2000)) continue;   // ja descolados
            const bool re = WasMine(fp.GetCallsign(), mine) && !mine; if (re) g_reen++; if ((flt == 1 && !mine) || (flt == 2 && mine) || (flt == 3 && !re)) continue;
            LRow &w = r[n]; RowClear(w); scpy(w.cs, fp.GetCallsign(), 12); const COLORREF c = mine ? WHT : LGR; char b[24]; CFlightPlanControllerAssignedData ad = fp.GetControllerAssignedData(); const bool arr = ieq(fd.GetDestination(), g_apt);
            Cell(w, 0, w.cs, c, CsBox(w.cs, fd.GetAircraftInfo())); int mi = fp.GetSectorEntryMinutes(); int ta = pl->GetTransitionAltitude(); if (ta <= 0) ta = 4000;
            if (!mine) {                                                                                 // ETN, nivel de entrada (seta: ainda a subir ou a descer para ele) e ponto
                if (mi >= 0) { HHMM(nowM + mi, b); Cell(w, 1, b, c); } const int pe = fp.GetEntryCoordinationAltitude(), al = rt.GetPosition().GetPressureAltitude(); Lvl(pe, b); Cell(w, 2, b, c, pe > 2 ? pe > al + 300 ? CF_UP : pe < al - 300 ? CF_DN : 0 : 0); Cell(w, 3, fp.GetEntryCoordinationPointName(), c);
            }
            Cell(w, 4, fd.GetAircraftFPType(), c); { int l = ad.GetClearedAltitude(); if (l > 2 && l <= ta) { b[0] = 'A'; Pad((l + 50) / 100, 2, b + 1); } else Lvl(l, b); } Cell(w, 5, b, c);
            { char q[12] = ""; if (ieq(fd.GetOrigin(), g_apt) || SdOn(w.cs)) SdTxt(pl, fp, false, q); Cell(w, 6, q, c); } Cell(w, 7, fd.GetDestination(), c); Cell(w, 8, AcSI(pl, fp), mine ? G : WHT);
            { CFlightPlanExtractedRoute er = fp.GetExtractedRoute(); int np = er.GetPointsNumber(), m = np > 0 ? er.GetPointDistanceInMinutes(np - 1) : -1; if (m >= 0) { HHMM(nowM + m, b); Cell(w, 9, b, c); } }
            if (arr) { bool as, ar; RtAsg(fd, as, ar); const char *s = ProcName(fd.GetStarName()); if (s && s[0]) Cell(w, 10, s, as ? c : G); else Cell(w, 10, "", G, CF_GREENBOX); Cell(w, 11, fd.GetArrivalRwy(), ar ? c : G); }
            Text2(ad.GetScratchPadString(), b); Cell(w, 14, b, c); w.key = mine ? 0 : 1 + (mi < 0 ? 999 : mi); n++;
        }
        SortRows(r, n); return n;
    }
    int BuildEtw(LRow *r, int max) {                    // partidas dos aeroportos com torre, ainda no chao; com LOAD ligado, tudo o que vai entrar no setor (Load Factor List)
        CPlugIn *pl = GetPlugIn(); int n = 0; const COLORREF G = RGB(15, 185, 15), LGR = RGB(150, 215, 150), DIM = RGB(111, 153, 110); g_load = 0;
        LFR_SYSTEMTIME stm; GetSystemTime(&stm); const int nowM = stm.wHour * 60 + stm.wMinute;
        for (CFlightPlan fp = pl->FlightPlanSelectFirst(); fp.IsValid(); fp = pl->FlightPlanSelectNext(fp)) {
            CFlightPlanData fd = fp.GetFlightPlanData(); const char *o = fd.GetOrigin(), *pt = fd.GetPlanType(); if (pt && upc(pt[0]) == 'V') continue; const int st = fp.GetState(); const bool co = st == FLIGHT_PLAN_STATE_COORDINATED || st == FLIGHT_PLAN_STATE_TRANSFER_TO_ME_INITIATED || st == FLIGHT_PLAN_STATE_ASSUMED;
            CRadarTarget rt = RtOf(pl, fp); if (!rt.IsValid() || !rt.GetPosition().IsValid()) continue; const bool gnd = rt.GetPosition().GetReportedGS() <= 60 && rt.GetPosition().GetPressureAltitude() <= 2500 && fp.GetDistanceFromOrigin() <= 8.0;
            const int mi = fp.GetSectorEntryMinutes(); const bool ld = (st == FLIGHT_PLAN_STATE_NOTIFIED || (gnd && st == FLIGHT_PLAN_STATE_COORDINATED)) && mi <= 240; if (ld) g_load++;
            const bool tw = gnd && (ieq(o, g_apt) || ((ieq(o, "LPPT") || ieq(o, "LPPR") || ieq(o, "LPMA") || ieq(o, "LPCS")) && ieq(fd.GetDestination(), g_apt)));   // as de fora, so se vierem para Faro
            if (!(lw[LW_ETW].flt ? ld : tw) || n >= max) continue;
            LRow &w = r[n]; RowClear(w); scpy(w.cs, fp.GetCallsign(), 12); char b[24]; const COLORREF c = co ? LGR : DIM; char sid[12]; SdTxt(pl, fp, false, sid); const char *sq = fp.GetControllerAssignedData().GetSquawk(); int e;
            { char ct[8]; int t = CtotText(w.cs, ct) ? stoi(ct) : -1; if (t >= 0) e = t / 100 * 60 + t % 100; else { t = stoi(fd.GetEstimatedDepartureTime()); e = t < 0 ? nowM : t / 100 * 60 + t % 100 + 10; } if (!gnd && mi >= 0) e = nowM + mi; else { int d = (e - nowM + 2160) % 1440 - 720; if (d < 0) e = nowM; } e %= 1440; }
            Cell(w, 0, w.cs, c); HHMM(e, b); Cell(w, 1, b, c); { int l = fp.GetEntryCoordinationAltitude(); if (l <= 2) l = fd.GetFinalAltitude(); Lvl(l, b); Cell(w, 2, b, c, l > 2 && l > rt.GetPosition().GetPressureAltitude() + 300 ? CF_UP : 0); }
            Cell(w, 3, sid, fp.GetClearenceFlag() ? c : G); Cell(w, 4, fd.GetDepartureRwy(), c); Cell(w, 5, fd.GetAircraftFPType(), c); Lvl(fd.GetFinalAltitude(), b); Cell(w, 6, b, c);
            Cell(w, 7, sq, sq && sq[0] && rt.GetPosition().GetTransponderC() && !ieq(sq, rt.GetPosition().GetSquawk()) ? G : c); Cell(w, 8, o, c); Cell(w, 9, fd.GetDestination(), c);
            const int d = (e - nowM + 2160) % 1440; w.key = (sid && sid[0] ? (upc(sid[0]) * 256 + upc(sid[1])) : 65535) * 1440 + d; n++;                      // COPN, ETN, PEL
        }
        SortRows(r, n); return n;
    }

    // ===================== v226: Global Departure List =====================
    // LPPM para LPCS); as de Faro, Lisboa, Porto, Madeira e Cascais estao na ETWR List. A coluna DEP e a do TopSky: EST abre a Departure Coordination Window, depois DEP (saiu) e ABT (anular).
    static bool GdlTwr(CPlugIn *pl, const char *o) {                     // aerodromo com torre: as partidas dele nao entram aqui
        static const char *const S[] = { "LPPT", "LPPR", "LPFR", "LPMA", "LPCS" }; for (const char *q : S) if (ieq(o, q)) return true;
        static char on[48][5]; static int n = 0; static DWORD at = 0; const DWORD now = GetTickCount();
        if (!at || now - at > 5000) { at = Nz(now); n = 0; for (CController c = pl->ControllerSelectFirst(); c.IsValid() && n < 48; c = pl->ControllerSelectNext(c)) { const char *k = c.GetCallsign(); const int l = slen(k); if (l > 7 && k[4] == '_' && (ieq(k + l - 4, "_TWR") || ieq(k + l - 4, "_GND") || ieq(k + l - 4, "_DEL"))) scpy(on[n++], k, 5); } }
        for (int i = 0; i < n; i++) if (ieq(on[i], o)) return true; return false;
    }
    int BuildGdl(LRow *r, int max) {
        CPlugIn *pl = GetPlugIn(); int n = 0; const COLORREF GRY = RGB(135, 128, 118), WHT = RGB(220, 220, 220); LFR_SYSTEMTIME stm; GetSystemTime(&stm); const int nowM = stm.wHour * 60 + stm.wMinute;
        CController me = pl->ControllerMyself(); const char *mc = me.IsValid() ? me.GetCallsign() : ""; const bool ctr = mc && (hasSub(mc, "_CTR") || hasSub(mc, "_FSS")); const CPosition arp = P(ARP_LA, ARP_LO);
        for (CFlightPlan fp = pl->FlightPlanSelectFirst(); fp.IsValid() && n < max; fp = pl->FlightPlanSelectNext(fp)) {
            CFlightPlanData fd = fp.GetFlightPlanData(); const char *o = fd.GetOrigin(); if (slen(o) != 4 || ieq(o, g_apt) || fp.GetFPState() == FLIGHT_PLAN_STATE_TERMINATED) continue;
            CRadarTarget rt = RtOf(pl, fp); if (!rt.IsValid() || !rt.GetPosition().IsValid() || rt.GetPosition().GetReportedGS() > 60 || rt.GetPosition().GetPressureAltitude() > 2500 || fp.GetDistanceFromOrigin() > 8.0) continue;   // ainda no chao
            if (ctr ? upc(o[0]) != upc(g_apt[0]) || upc(o[1]) != upc(g_apt[1]) : arp.DistanceTo(rt.GetPosition().GetPosition()) > 60.0) continue;   // CTR: todo o pais; APP e torre: 60 NM
            if (GdlTwr(pl, o)) continue;
            LRow &w = r[n]; RowClear(w); scpy(w.cs, fp.GetCallsign(), 12); const COLORREF c = fp.GetTrackingControllerIsMe() ? WHT : GRY; const char *g = fp.GetGroundState();
            Cell(w, 0, w.cs, c); Cell(w, 1, o, c); Cell(w, 2, fd.GetDestination(), c); Cell(w, 3, fp.GetControllerAssignedData().GetSquawk(), c); Cell(w, 4, g && ieq(g, "DEPA") ? "ABT" : fp.GetClearenceFlag() ? "DEP" : "EST", c);
            const int t = stoi(fd.GetEstimatedDepartureTime()), e = t < 0 ? nowM : t / 100 * 60 + t % 100; w.key = (e - nowM + 2160) % 1440; n++;
        }
        SortRows(r, n); return n;
    }

    // ===================== v142: "Shortcut..." na barra de cima: abrir e fechar as janelas do LPPC Tools =====================
    static const char *ScName(int i) {
        static const char *const N[] = { "Departure List", "Uncontrolled List", "Traffic Management List", "Lost List", "Clock Window", "Extended Label", "Sensor Status", "Sector List", "ETWR List", "Global Departure List",
                                         "2nd Radar", "Message Window", "Active Positions", "METAR / TAF", "NOTAMs" };
        return i >= 0 && i < 15 ? N[i] : 0;
    }
    bool ScOn(int i) { return i < LW_N ? lw[i].on : i == LW_N ? s2On : i == LW_N + 1 ? gOn : i == LW_N + 2 ? pOn : i == LW_N + 3 ? mOn : nOn; }
    void ScToggle(int i) {
        if (!(i < LW_N ? WOn(i) : M(i == LW_N ? MD_S2 : i == LW_N + 1 ? MD_MSG : i == LW_N + 2 ? MD_POS : i == LW_N + 3 ? MD_MET : MD_NOT))) return;   // so as janelas das partes que estao ligadas
        if (i < LW_N) { lw[i].on = !lw[i].on; if (i == LW_EXT) g_extAuto = lw[i].on; SaveWin(i); }
        else if (i == LW_N) { s2On = !s2On; if (!s2On) g_s2RcScr = 0; S2Save(); } else if (i == LW_N + 1) { gOn = !gOn; SaveInt("LFR_G_on", gOn ? 1 : 0); } else if (i == LW_N + 2) { pOn = !pOn; SaveInt("LFR_P_on", pOn ? 1 : 0); }
        else if (i == LW_N + 3) MetToggle(); else nOn = !nOn;
        RequestRefresh();
    }
    void S2Home() { if (!g_faro) { s2La = ARP_LA; s2Lo_ = ARP_LO; if (s2S < 3) s2S = 5; } }   // v199: fora de Faro o segundo radar abre em cima do aeroporto
    void MetAlone(HDC dc) {                                             // so a parte do METAR: a barra dele, no mesmo sitio
        RECT ra = GetRadarArea(); if (ra.right < 900) return; RECT tb = GetToolbarArea(); const int y = tb.bottom > ra.top ? tb.bottom : ra.top; HFONT f = FontN(14, 400, "LPFR Sans"); HGDIOBJ o = SelectObject(dc, f); SetBkMode(dc, TRANSPARENT); DrawMetBar(dc, 750, y); SelectObject(dc, o); DeleteObject(f);
    }
    void DrawShortcut(HDC dc) {
        RECT ra = GetRadarArea(); if (ra.right < 900) return; RECT tb = GetToolbarArea(); int y = (tb.bottom > ra.top ? tb.bottom : ra.top);
        HFONT f = FontN(14, 400, "LPFR Sans"); HGDIOBJ o = SelectObject(dc, f); SetBkMode(dc, TRANSPARENT); const int x = 616; int w = TextW(dc, "Shortcut...");
        Text(dc, x, y, "Shortcut...", RGB(210, 210, 210)); AddScreenObject(54, "LFR_SHC", mkrect(x - 4, y - 2, x + w + 4, y + 18), false, "Open / close windows");
        const int vx = x + w + 26, vw = TextW(dc, "Vector"); g_teBt = mkrect(vx - 6, y - 2, vx + vw + 6, y + 18); const bool on = g_teScr == this ? g_teSt == 1 || g_teArm : false; if (on) Fill(dc, mkrect(vx - 5, y, vx + vw + 5, y + 17), RGB(0, 165, 219));   // v186
        Text(dc, vx, y, "Vector", RGB(210, 210, 210)); AddScreenObject(54, "LFR_VEC", g_teBt, false, "Heading vector for the selected aircraft"); DrawMetBar(dc, vx + vw + 26, y); SelectObject(dc, o); DeleteObject(f);
    }
    bool ScClick(const char *id, RECT Area) {
        if (ieq(id, "LFR_VEC")) { TeButton(this); return true; }
        if (!ieq(id, "LFR_SHC")) return false; CPlugIn *pl = GetPlugIn(); g_s2Scr = this; pl->OpenPopupList(Area, "Windows", 1);
        for (int i = 0; ScName(i); i++) pl->AddPopupListElement(ScName(i), "", 7130, false, ScOn(i) ? POPUP_ELEMENT_CHECKED : POPUP_ELEMENT_UNCHECKED, false, false);
        return true;
    }
    void ScFn(int id, const char *s) { if (id >= 7160) { ListFn(id, s); return; } if (id == 7130) { for (int i = 0; ScName(i); i++) if (ieq(ScName(i), s)) { ScToggle(i); return; } } else S2Fn(id, s); }
