    // ===================== v139: retangulo do CPDLC na etiqueta do radar (ver labels/cpdlc_state.h) =====================
    enum { CPW = 700, CPH = 420, CPTW = 160, CPTH = 24 };
    HDC cpDC; HBITMAP cpBmp; HGDIOBJ cpOld; DWORD *cpBits; unsigned char *cpL;
    void CpInit() { cpDC = 0; cpBmp = 0; cpOld = 0; cpBits = 0; cpL = 0; }
    void CpFree() { if (cpDC) { SelectObject(cpDC, cpOld); DeleteObject(cpBmp); DeleteDC(cpDC); } if (cpL) HeapFree(GetProcessHeap(), 0, cpL); CpInit(); }
    bool CpOpen(HDC dc) {
        if (cpDC) return true;
        LFR_BMI bi; char *z = (char *)&bi; for (unsigned i = 0; i < sizeof(bi); i++) z[i] = 0;
        bi.size = 40; bi.w = CPW; bi.h = -(CPH + CPTH); bi.planes = 1; bi.bits = 32;
        cpDC = CreateCompatibleDC(dc); if (!cpDC) return false;
        void *b = 0; cpBmp = CreateDIBSection(dc, &bi, 0, &b, 0, 0); cpBits = (DWORD *)b;
        cpL = (unsigned char *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, CPW * CPH);
        if (!cpBmp || !cpBits || !cpL) { if (cpBmp) DeleteObject(cpBmp); DeleteDC(cpDC); if (cpL) HeapFree(GetProcessHeap(), 0, cpL); CpInit(); return false; }
        cpOld = SelectObject(cpDC, cpBmp); return true;
    }
    static int CpLum(DWORD p) { return (int)(((p >> 16) & 255) * 77 + ((p >> 8) & 255) * 151 + (p & 255) * 28) >> 8; }
    void CpModel(CpTpl &t, const char *s, HFONT f) {       // o texto como a etiqueta o desenha, para comparar
        RECT r = mkrect(0, CPH, CPW, CPH + CPTH); HBRUSH k = CreateSolidBrush(0); FillRect(cpDC, &r, k); DeleteObject(k);
        HGDIOBJ of = SelectObject(cpDC, f); SetBkMode(cpDC, TRANSPARENT); SetTextColor(cpDC, RGB(255, 255, 255)); TextOutA(cpDC, 0, CPH, s, slen(s));
        SIZE z; GetTextExtentPoint32A(cpDC, s, slen(s), &z); SelectObject(cpDC, of); GdiFlush();
        static unsigned char a[CPTW * CPTH]; int w = z.cx > CPTW ? CPTW : z.cx, h = z.cy > CPTH ? CPTH : z.cy;
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) a[y * CPTW + x] = (unsigned char)CpLum(cpBits[(CPH + y) * CPW + x]);
        CpMake(t, a, CPTW, w, h);
    }
    static void CpDash(HDC dc, RECT r, COLORREF c) {
        int W = r.right - r.left - 1, H = r.bottom - r.top - 1, T = 2 * (W + H); HBRUSH b = CreateSolidBrush(c);
        for (int i = 0; i < T; i++) {
            if (i % 9 >= 6) continue;
            int x, y; if (i < W) { x = r.left + i; y = r.top; } else if (i < W + H) { x = r.left + W; y = r.top + i - W; }
            else if (i < 2 * W + H) { x = r.left + W - (i - W - H); y = r.top + H; } else { x = r.left; y = r.top + H - (i - 2 * W - H); }
            RECT q = mkrect(x, y, x + 1, y + 1); FillRect(dc, &q, b);
        }
        DeleteObject(b);
    }
    void CpDraw(HDC dc) {
        CPlugIn *pl = GetPlugIn(); RECT ra = GetRadarArea(); HFONT f = 0; static CpTpl t, br;
        for (int i = 0; i < 32; i++) {
            CpRec &r = g_cp[i]; if (!r.used) continue;
            int st = CpState(r.cs); if (st != 1 && st != 2) continue;
            CRadarTarget rt = pl->RadarTargetSelect(r.cs); if (!rt.IsValid() || !rt.GetPosition().IsValid()) continue;
            POINT p = ConvertCoordFromPositionToPixel(rt.GetPosition().GetPosition());
            if (p.x < ra.left || p.x > ra.right || p.y < ra.top || p.y > ra.bottom || !CpOpen(dc)) continue;
            if (!f) f = Font(15, 400);
            int x0 = p.x - CPW / 2, y0 = p.y - CPH / 2;
            { RECT q = mkrect(0, 0, CPW, CPH); HBRUSH k = CreateSolidBrush(0); FillRect(cpDC, &q, k); DeleteObject(k); }
            BitBlt(cpDC, 0, 0, CPW, CPH, dc, x0, y0, SRCCOPY); GdiFlush();
            for (int k = 0; k < CPW * CPH; k++) cpL[k] = (unsigned char)CpLum(cpBits[k]);
            CpModel(t, r.cs, f); int bx = 0, by = 0, s = -1000; DWORD now = GetTickCount();
            if (r.has) s = CpSearch(t, cpL, CPW, CPH, CPW / 2 + r.ox, CPH / 2 + r.oy, 12, bx, by);   // quase sempre no mesmo sitio
            const int nl_ = slen(r.cs); if (s >= 600 && !CpLetters(t, cpL, CPW, bx, by, nl_)) s = 0;
            if (s < 600) { if (r.miss && now - r.miss < 1500) continue; s = CpSearch(t, cpL, CPW, CPH, 0, 0, -1, bx, by); }
            if (s < 600 || !CpLetters(t, cpL, CPW, bx, by, nl_)) { r.miss = Nz(now); r.has = false; continue; }
            r.has = true; r.miss = 0; r.ox = bx - CPW / 2; r.oy = by - CPH / 2;
            // letras: do primeiro ao ultimo ponto aceso
            int lx = 9999, hx = 0, ly = 9999, hy = 0; long sr = 0, sg = 0, sb = 0; int nc = 0, top = 0;
            for (int k = 0; k < t.n; k++) {
                int x = bx + t.on[k][0], y = by + t.on[k][1]; if (x < lx) lx = x; if (x > hx) hx = x; if (y < ly) ly = y; if (y > hy) hy = y;
                int v = cpL[y * CPW + x]; if (v > top) top = v;
            }
            for (int k = 0; k < t.n; k++) { DWORD c = cpBits[(by + t.on[k][1]) * CPW + bx + t.on[k][0]]; if (CpLum(c) < top - 25) continue; sr += (c >> 16) & 255; sg += (c >> 8) & 255; sb += c & 255; nc++; }
            const int bl = y0 + by + (1858 * 15 + 1024) / 2048; RECT q = mkrect(x0 + bx - 3, bl - 13, x0 + bx + t.w + 3, bl + 2);
            if (st == 1) {
                int cw = t.w / slen(r.cs), hist[256], m = 0, ac = 0; DWORD fundo = 0;
                for (int k = 0; k < 256; k++) hist[k] = 0;
                for (int k = 0; k < t.m; k++) hist[cpL[(by + t.of[k][1]) * CPW + bx + t.of[k][0]]]++;
                while (m < 255 && (ac += hist[m]) * 2 < t.m) m++;
                for (int k = 0; k < t.m; k++) if (cpL[(by + t.of[k][1]) * CPW + bx + t.of[k][0]] == m) { fundo = cpBits[(by + t.of[k][1]) * CPW + bx + t.of[k][0]]; break; }
                for (int e = 0; e < 2; e++) {
                    CpModel(br, e ? "]" : "[", f); int gx = 0, gy = 0, cx = e ? bx + t.w : bx - cw;
                    if (cx < 1 || cx + cw + 1 >= CPW || CpSearch(br, cpL, CPW, CPH, cx, by, 1, gx, gy) < 450) continue;
                    int a0 = 99, a1 = 0, b0 = 99, b1 = 0; for (int k = 0; k < br.n; k++) { int x = br.on[k][0], y = br.on[k][1]; if (x < a0) a0 = x; if (x > a1) a1 = x; if (y < b0) b0 = y; if (y > b1) b1 = y; }
                    Fill(dc, mkrect(x0 + gx + a0 - 1, y0 + gy + b0 - 1, x0 + gx + a1 + 2, y0 + gy + b1 + 2), RGB((fundo >> 16) & 255, (fundo >> 8) & 255, fundo & 255));
                }
                Frame(dc, q, nc ? RGB(sr / nc, sg / nc, sb / nc) : RGB(220, 220, 220));
            } else CpDash(dc, q, RGB(220, 220, 220));
        }
        if (f) DeleteObject(f);
    }

    static int Mix(int v, int bg, int top, int to) { if (top - bg < 20) return v; int k = (v - bg) * 256 / (top - bg); if (k < 0) k = 0; if (k > 256) k = 256; return bg + (to - bg) * k / 256; }
    void VfPaint(HDC dc, const CpTpl &t, int bx, int by, int x0, int y0) {                  // muda a cor das letras, sem tocar no fundo
        int hist[256], m = 0, ac = 0, top = 0; DWORD f = 0, w = 0; for (int k = 0; k < 256; k++) hist[k] = 0;
        for (int k = 0; k < t.m; k++) hist[cpL[(by + t.of[k][1]) * CPW + bx + t.of[k][0]]]++;
        while (m < 255 && (ac += hist[m]) * 2 < t.m) m++;
        for (int k = 0; k < t.m; k++) { int q = (by + t.of[k][1]) * CPW + bx + t.of[k][0]; if (cpL[q] == m) { f = cpBits[q]; break; } }
        for (int k = 0; k < t.n; k++) { int q = (by + t.on[k][1]) * CPW + bx + t.on[k][0]; if (cpL[q] > top) { top = cpL[q]; w = cpBits[q]; } }
        if (bx < 1) bx = 1; const COLORREF c = VfrCol(); const int fr = (f >> 16) & 255, fg = (f >> 8) & 255, fb = f & 255, wr = (w >> 16) & 255, wg = (w >> 8) & 255, wb = w & 255;
        for (int y = by; y < by + t.h && y < CPH; y++) for (int x = bx - 1; x < bx + t.w && x < CPW; x++) {
            if (x < 0) continue; DWORD p = cpBits[y * CPW + x]; if (p == f || cpL[y * CPW + x] < m + 12) continue;
            cpBits[y * CPW + x] = ((DWORD)Mix((p >> 16) & 255, fr, wr, c & 255) << 16) | ((DWORD)Mix((p >> 8) & 255, fg, wg, (c >> 8) & 255) << 8) | (DWORD)Mix(p & 255, fb, wb, (c >> 16) & 255);
        }
        GdiFlush(); BitBlt(dc, x0 + bx - 1, y0 + by, t.w + 1, t.h, cpDC, bx - 1, by, SRCCOPY);
    }
    void VfDraw(HDC dc) {
        CPlugIn *pl = GetPlugIn(); RECT ra = GetRadarArea(); HFONT f = 0; static CpTpl t, l; static CpRec vf[16]; const DWORD now = GetTickCount();
        for (CRadarTarget rt = pl->RadarTargetSelectFirst(); rt.IsValid(); rt = pl->RadarTargetSelectNext(rt)) {
            CRadarTargetPositionData pos = rt.GetPosition(); if (!pos.IsValid()) continue; CFlightPlan fp = rt.GetCorrelatedFlightPlan(); if (!fp.IsValid()) continue;
            const int st = fp.GetState(); if (st != FLIGHT_PLAN_STATE_ASSUMED && st != FLIGHT_PLAN_STATE_TRANSFER_FROM_ME_INITIATED) continue;
            const char *pt = fp.GetFlightPlanData().GetPlanType(), *cs = fp.GetCallsign(); if (!pt || upc(pt[0]) != 'V' || pos.GetPressureAltitude() < 150) continue;
            POINT p = ConvertCoordFromPositionToPixel(pos.GetPosition()); if (!PtIn(p, ra, 0) || !CpOpen(dc)) continue;
            CpRec *r = 0; for (int i = 0; i < 16; i++) if (vf[i].used && scmp(vf[i].cs, cs) == 0) r = &vf[i];
            if (!r) { r = &vf[0]; for (int i = 0; i < 16; i++) if (!vf[i].used || now - vf[i].off > now - r->off) { r = &vf[i]; if (!r->used) break; } scpy(r->cs, cs, 12); r->used = true; r->has = false; r->miss = 0; r->ox = r->oy = 0; }
            r->off = now; const int x0 = p.x - CPW / 2, y0 = p.y - CPH / 2; if (!r->has && r->miss && now - r->miss < 1500) continue; if (!f) f = Font(15, 400);
            { RECT q = mkrect(0, 0, CPW, CPH); HBRUSH k = CreateSolidBrush(0); FillRect(cpDC, &q, k); DeleteObject(k); }
            BitBlt(cpDC, 0, 0, CPW, CPH, dc, x0, y0, SRCCOPY); GdiFlush(); for (int k = 0; k < CPW * CPH; k++) cpL[k] = (unsigned char)CpLum(cpBits[k]);
            CpModel(t, cs, f); int bx = 0, by = 0, s = -1000; const int nl_ = slen(cs);
            if (r->has) s = CpSearch(t, cpL, CPW, CPH, CPW / 2 + r->ox, CPH / 2 + r->oy, 12, bx, by); if (s >= 600 && !CpLetters(t, cpL, CPW, bx, by, nl_)) s = 0;
            if (s < 600) { if (r->miss && now - r->miss < 1500) continue; s = CpSearch(t, cpL, CPW, CPH, 0, 0, -1, bx, by); }
            if (s < 600 || !CpLetters(t, cpL, CPW, bx, by, nl_)) { r->miss = Nz(now); r->has = false; continue; }
            r->has = true; r->miss = 0; r->ox = bx - CPW / 2; r->oy = by - CPH / 2; char b[8]; AflTxt(pl, pos, b); CpModel(l, b, f); int ax = 0, ay = 0;
            const bool lv = CpSearch(l, cpL, CPW, CPH, bx, by + 15, 4, ax, ay) >= 600; VfPaint(dc, t, bx, by, x0, y0); if (lv) VfPaint(dc, l, ax, ay, x0, y0);
        }
        if (f) DeleteObject(f);
    }

    // ===================== v139: o radar de solo abre sempre com o mesmo zoom e no mesmo sitio =====================
    // Guarda-se o zoom (pixeis por milha) e a posicao que esta no ponto (960, 400) do ecra.
    int vwSt = 0, vwN = 0; double vwP = 0, vwLa = 0, vwLo = 0, vwP0 = 0, vwLa0 = 0, vwLo0 = 0; DWORD vwT = 0;
    static POINT VwRef() { POINT p; p.x = 960; p.y = 400; return p; }
    void VwDown(double ppn) {                              // v162: a estrada do lado do mar, por cima da C1, ficava tapada pela barra. So uma vez: depois manda o sitio onde o controlador puser o mapa
        int v = 0; JanGet(true, "LFR_V_d", v); if (v) return; RECT ra = GetRadarArea(), tb = GetToolbarArea(); if (ra.right - ra.left < 1200 || ra.bottom - ra.top < 700) return; JanSet(true, "LFR_V_d", 1);
        const int bar = (tb.bottom > ra.top ? tb.bottom : ra.top) + 20; POINT a = ConvertCoordFromPositionToPixel(P(37.01423, -7.96595));   // onde a estrada toca na pista
        int n = bar + 85 - a.y; if (n < 6 || n > 110 || a.x < ra.left || a.x > ra.right || ppn > 1600) return;   // ja se ve, ou o mapa esta noutro sitio
        POINT q = VwRef(); q.y -= n; CPosition c = ConvertCoordFromPixelToPosition(q); vwLa = c.m_Latitude; vwLo = c.m_Longitude; vwP = ppn; vwSt = 1; vwN = 0;
        if (apy > 300) { apy += n; ApSave(); } if (sy > 200 && sy + n + SeqHeight() < ra.bottom) { sy += n; SaveInt("LFR_S_y", sy); } if (ty > 200 && ty + n + SeqHeight() < ra.bottom) { ty += n; SaveInt("LFR_T_y", ty); } if (arY > 200 && arY + n + SeqHeight() < ra.bottom) { arY += n; SaveInt("LFR_AR_y", arY); }
        RequestRefresh();
    }
    void VwCheck() {
        if (zCal != 2 || zJustSet || g_panScr == this || vwSt == 3) return;
        double ppn = PixPerNm(); if (ppn <= 0) return;
        CPosition c = ConvertCoordFromPixelToPosition(VwRef());
        if (vwSt == 0) {                                   // ao abrir: ir buscar o que ficou guardado
            if (RtNm(c.m_Latitude, c.m_Longitude, ARP_LA, ARP_LO) > 6.0) { vwSt = 3; return; }   // radar de solo de outro aeroporto: nao mexer
            int z = 0, a = 0, o = 0; vwSt = 2;
            if (JanGet(true, "LFR_V_z", z) && JanGet(true, "LFR_V_la", a) && JanGet(true, "LFR_V_lo", o) && z > 200 && a > 30000000 && a < 45000000) { vwP = z / 10.0; vwLa = a / 1e6; vwLo = -o / 1e6; vwSt = 1; vwN = 0; } else VwDown(ppn);
        }
        if (vwSt == 1) {
            double k = vwP / ppn, dla = vwLa - c.m_Latitude, dlo = vwLo - c.m_Longitude, off = RtNm(vwLa, vwLo, c.m_Latitude, c.m_Longitude) * ppn;
            bool zoom = k > 1.004 || k < 0.996; if ((!zoom && off < 1.5) || ++vwN > 10) { vwSt = 2; vwP0 = ppn; vwLa0 = c.m_Latitude; vwLo0 = c.m_Longitude; vwT = 0; VwDown(ppn); return; }
            CPosition ld, ru; GetDisplayArea(&ld, &ru); double la = (ld.m_Latitude + ru.m_Latitude) / 2, lo = (ld.m_Longitude + ru.m_Longitude) / 2, q = (zoom ? 1.0 / k : 1.0) / zKal;
            if (zoom) dla = dlo = 0;
            SetDisplayArea(P(la + dla + (ld.m_Latitude - la) * q, lo + dlo + (ld.m_Longitude - lo) * q), P(la + dla + (ru.m_Latitude - la) * q, lo + dlo + (ru.m_Longitude - lo) * q));
            RequestRefresh(); return;
        }
        // guardar quando esta parado ha 2 s
        DWORD now = GetTickCount();
        if (vwP0 <= 0 || absd(ppn / vwP0 - 1) > 0.002 || RtNm(vwLa0, vwLo0, c.m_Latitude, c.m_Longitude) * ppn > 1.0) { vwP0 = ppn; vwLa0 = c.m_Latitude; vwLo0 = c.m_Longitude; vwT = Nz(now); return; }
        if (vwT && now - vwT > 2000) { vwT = 0; if (RtNm(c.m_Latitude, c.m_Longitude, ARP_LA, ARP_LO) > 6.0) return; JanSet(true, "LFR_V_z", (int)(ppn * 10 + 0.5)); JanSet(true, "LFR_V_la", (int)(c.m_Latitude * 1e6 + 0.5)); JanSet(true, "LFR_V_lo", (int)(-c.m_Longitude * 1e6 + 0.5)); }
    }
