    // ===================== DEP / ARR List do radar de solo (.LFRARR), como no ecra real =====================
    // v196: faixa azul CALLSIGN | TTOT com as partidas; faixa azul CALLSIGN com as chegadas; uma barra de deslocar em cada parte. Com a altura das outras; arrasta-se pela barra
    int arX, arY, arO[2];                                            // sitio; linhas saltadas em cada parte
    void ArSpot(int &x, int &y) { if (arX < 0 || arY < 0) { x = tx - 6 - AR_W; y = ty; } else { x = arX; y = arY; } UiInside(x, y, AR_W, SeqHeight()); }
    void ArTri(HDC dc, int x, int y, int d, COLORREF c) { for (int i = 0; i < 4; i++) { const int yy = d < 0 ? y + i : y + 3 - i; Line(dc, x - i, yy, x + i + 1, yy, c); } }
    void ArBar(HDC dc, int p, int x0, int xR, int y, int yB, int n, int fit) {   // barra de deslocar: calha clara, setas e, se houver mais linhas do que cabem, o cursor
        const COLORREF TR = RGB(208, 210, 214), LO = RGB(176, 178, 184), HI = RGB(236, 238, 240), INK = RGB(120, 123, 130); const int m = (x0 + xR) / 2, q = Sk(11), a = y + q, b = yB - q; Fill(dc, mkrect(x0, y, xR, yB), TR);
        if (n > fit && b - a > 12) { const int L = b - a; int h = L * fit / n; if (h < 8) h = 8; const int z = a + (L - h) * arO[p] / (n - fit); Fill(dc, mkrect(x0 + 1, z, xR - 1, z + h), HI); Line(dc, xR - 1, z, xR - 1, z + h, LO); }
        Line(dc, x0, y, x0, yB, LO); Line(dc, xR - 1, y, xR - 1, yB, HI); ArTri(dc, m, y + (q - 4) / 2, -1, INK); ArTri(dc, m, b + (q - 4) / 2, 1, INK);
        char id[8] = "LARU0"; id[4] = (char)('0' + p); AddScreenObject(36, id, mkrect(x0, y, xR, a), false, ""); id[3] = 'D'; AddScreenObject(36, id, mkrect(x0, b, xR, yB), false, "");
    }
    int ArFit(int p, int n, int h, int R) { const int fit = h / R; int &o = arO[p]; if (o > n - fit) o = n - fit; if (o < 0) o = 0; return fit; }
    static void ArHm(const char *e, char *t) { int k = 0; if (e[0] && e[1] && e[2] && e[3]) { t[k++] = e[0]; t[k++] = e[1]; t[k++] = ':'; t[k++] = e[2]; t[k++] = e[3]; } t[k] = 0; }
    // uma parte da DEP / ARR List: p = 0 partidas (duas colunas), 1 chegadas (uma)
    void ArPart(HDC dc, int p, int x, int xs, int xB, int xR, int y, int yB, const ArrRow *r, int n, HFONT fH, HFONT fR) {
        const COLORREF BLU = RGB(30, 32, 196), WHT = RGB(255, 255, 255), ROW = RGB(182, 185, 195), INK = RGB(34, 38, 176), EDG = RGB(176, 178, 184), LIT = RGB(232, 234, 240); const int BH = Sk(19), R = Sk(16), top = y + BH + 1, fit = ArFit(p, n, yB - top, R);
        SIZE z; SelectObject(dc, fH); GetTextExtentPoint32A(dc, "A", 1, &z); Fill(dc, mkrect(x, y, xB, y + BH), BLU); const int c1 = p ? (x + xB) / 2 : (x + xs) / 2, c2 = (xs + 2 + xB) / 2;
        Text(dc, c1 - TextW(dc, "CALLSIGN") / 2, y + (BH - z.cy) / 2, "CALLSIGN", WHT); if (!p) { Fill(dc, mkrect(xs, y, xs + 2, y + BH), LIT); Text(dc, c2 - TextW(dc, "TTOT") / 2, y + (BH - z.cy) / 2, "TTOT", WHT); } Line(dc, x, y + BH, xB, y + BH, LIT);
        SelectObject(dc, fR); GetTextExtentPoint32A(dc, "A", 1, &z); int yy = top;
        for (int i = arO[p]; i < n && i < arO[p] + fit; i++, yy += R) {
            const ArrRow &w = r[i]; const int ry = yy + (R - z.cy) / 2; char t[8]; Fill(dc, mkrect(x, yy, xB, yy + R), ROW); Text(dc, c1 - TextW(dc, w.cs) / 2, ry, w.cs, INK); if (!p) { ArHm(w.eta, t); Text(dc, c2 - TextW(dc, t) / 2, ry, t, INK); }
            char id[20] = "LAR:"; scpy(id + 4, w.cs, 12); AddScreenObject(35, id, mkrect(x, yy, xB, yy + R), false, "");
        }
        Line(dc, x, y + BH, x, yB, EDG); Line(dc, x, yB, xB, yB, LIT); ArBar(dc, p, xB + Sk(2), xR, y, yB, n, fit);
    }
    void ArDraw(HDC dc, const ArrRow *g, int ng, const ArrRow *a, int na) {
        const COLORREF BG = RGB(198, 200, 204), BAR = RGB(252, 252, 252), TTL = RGB(70, 70, 76), WHT = RGB(250, 250, 252), INK = RGB(25, 25, 30), FLD = RGB(170, 173, 182), LO = RGB(140, 143, 152);
        int x, y; ArSpot(x, y); const int W = AR_W, H = SeqHeight(), TB = SQ_TB; HFONT fT = Font(Sk(10), 400), fH = Font(Sk(13), 700), fR = Font(Sk(13), 400); HGDIOBJ old = SelectObject(dc, fT); SetBkMode(dc, TRANSPARENT);
        Fill(dc, mkrect(x, y, x + W, y + H), BG); TitleBar(dc, x, y, W, "DEP / ARR List", "LFR_A_TITLE", "LFR_A_CLOSE", BAR, TTL, TB);
        const int xL = x + W * 5 / 100, xB = x + W * 89 / 100, xs = x + W * 55 / 100, xR = x + W - Sk(4), y1 = y + TB + Sk(4), y2 = y + H * 58 / 100, yF = y + H - Sk(24);
        ArPart(dc, 0, xL, xs, xB, xR, y1, y2 - Sk(5), g, ng, fH, fR); ArPart(dc, 1, xL, xs, xB, xR, y2, yF - Sk(4), a, na, fH, fR);
        SelectObject(dc, fT); SIZE z; GetTextExtentPoint32A(dc, "A", 1, &z); const RECT f = mkrect(x + W * 38 / 100, yF + 1, x + W * 66 / 100, y + H - Sk(5)); char t[8]; itos(ng + na, t); Text(dc, xL, (f.top + f.bottom - z.cy) / 2, "TOTAL", INK);
        Fill(dc, f, FLD); Frame(dc, f, LO); SelectObject(dc, fR); GetTextExtentPoint32A(dc, "A", 1, &z); Text(dc, (f.left + f.right - TextW(dc, t)) / 2, (f.top + f.bottom - z.cy) / 2, t, INK);
        Frame(dc, mkrect(x, y, x + W, y + H), WHT); Line(dc, x + 1, y, x + 1, y + H, WHT); Line(dc, x + W - 2, y, x + W - 2, y + H, WHT); SelectObject(dc, old); DeleteObject(fT); DeleteObject(fH); DeleteObject(fR);
    }
    bool ArClick(const char *id) {                                   // clicar num voo da lista: seleciona-o; nas setas: desce / sobe
        if (!istarts(id, "LAR")) return false;
        if (id[3] != ':') { const int p = id[4] - '0'; if (p >= 0 && p < 2) arO[p] += id[3] == 'D' ? 1 : -1; RequestRefresh(); return true; }
        CFlightPlan fp = GetPlugIn()->FlightPlanSelect(id + 4); if (fp.IsValid()) GetPlugIn()->SetASELAircraft(fp); RequestRefresh(); return true;
    }
