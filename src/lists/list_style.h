    // altura da barra de titulo (15 px, letra de 11), linha dos menus (palavras a 16 px umas das outras), cabecalho e caixa do indicativo.
    // Os menus funcionam como no COOPANS/TopSky: View = cabecalho e colunas, Font = 3 letras, a palavra a seguir = ordem (mostra a que esta escolhida).
    static const char *LMenu(int li) { return li == LW_UNC ? "VFSRCQ" : li == LW_SEC ? "VFSAER" : li == LW_ETW ? "VFSL" : li == LW_LOST ? "VFA" : "VFSR"; }
    static int LVis(int li) { return li == LW_UNC ? 15 : li == LW_SEC ? 20 : 10; }      // linhas de cada pagina
    static const short *LSlot(int li) {                                 // inicio de cada coluna (e fim da ultima), em pixeis com a letra normal
        static const short T[] = { 0, 108, 141, 183, 198, 222, 264, 306, 375, 417, 468 }, U[] = { 0, 90, 132, 174, 216, 258, 309, 424, 496 },
                           S[] = { 0, 91, 139, 193, 262, 331, 364, 433, 475, 544, 586, 655, 697, 730, 835, 907 }, E[] = { 0, 91, 139, 193, 262, 304, 361, 394, 436, 478, 529 }, G[] = { 0, 90, 132, 174, 216, 255 };
        return li == LW_TML ? T : li == LW_UNC ? U : li == LW_SEC ? S : li == LW_ETW ? E : li == LW_GDL ? G : 0;
    }
    static int LRed(int li) {                                           // colunas que o "Reduced" tira
        return li == LW_DEP ? 1 << 1 | 1 << 3 | 1 << 10 : li == LW_UNC ? 1 << 3 | 1 << 5 | 1 << 6 : li == LW_TML ? 1 << 3 | 1 << 4 | 1 << 6 | 1 << 9 :
               li == LW_SEC ? 1 << 6 | 1 << 9 | 1 << 10 | 1 << 11 | 1 << 12 | 1 << 13 | 1 << 14 : li == LW_GDL ? 1 << 2 : 0;
    }
    static const char *LSort(int li, int i) {                           // ordens de cada lista (a primeira e a normal)
        static const char *const D[] = { "TIME", "C/S", "SID", "STS" }, *const U[] = { "C/S", "ASSR", "ADEP", "ADES" }, *const T[] = { "ETO", "C/S", "AFL", "STAR" },
                                 *const S[] = { "ETN/PEL", "COPN", "C/S", "CFL" }, *const E[] = { "COPN/ETN/PEL", "ADEP", "SID", "C/S" }, *const G[] = { "TIME", "C/S", "ADEP", "ADES" };
        if (i < 0 || i > 3) return 0; return li == LW_DEP ? D[i] : li == LW_UNC ? U[i] : li == LW_TML ? T[i] : li == LW_SEC ? S[i] : li == LW_ETW ? E[i] : li == LW_GDL ? G[i] : 0;
    }
    static int LSortCol(int li, int i) {                                // coluna por que se ordena (-1 = a ordem normal da lista)
        static const signed char K[6][4] = { { -1, 0, 5, 9 }, { -1, 1, 2, 4 }, { -1, 0, 1, 7 }, { -1, 3, 0, 5 }, { -1, 8, 3, 0 }, { -1, 0, 1, 2 } };
        const int r = li == LW_DEP ? 0 : li == LW_UNC ? 1 : li == LW_TML ? 2 : li == LW_SEC ? 3 : li == LW_ETW ? 4 : li == LW_GDL ? 5 : -1; return r < 0 || i < 0 || i > 3 ? -1 : K[r][i];
    }
    int g_reen, g_load; char fndCs[12]; DWORD fndAt;                    // RE-ENTRY(n), LOAD (n), Search
    void LstInit() { g_reen = g_load = 0; fndCs[0] = 0; fndAt = 0; for (int i = 0; i < LW_N; i++) { lw[i].sort = lw[i].flt = lw[i].mask = 0; lw[i].red = i == LW_UNC; } }
    bool LHid(int li, int c) { return c && ((lw[li].mask | (lw[li].red ? LRed(li) : 0)) >> c & 1); }
    // palavra do menu e se esta "ligada" (azul, como o S000-315 quando ha um filtro)
    const char *LWord(int li, char k, char *b, bool &on) {
        on = false; const LWin &w = lw[li];
        if (k == 'V') return "View"; if (k == 'F') return "Font"; if (k == 'R') { on = w.red && li != LW_UNC; return "Reduced"; }
        if (k == 'S') { on = w.sort > 0; return LSort(li, w.sort) ? LSort(li, w.sort) : ""; }
        if (k == 'A') { on = w.flt > 0; return li == LW_LOST ? (w.flt ? "All FLTs" : "ADES Filter") : w.flt == 1 ? "ASSU Flts" : w.flt == 2 ? "COORD Flts" : "ALL Flts"; }
        if (k == 'E') { on = w.flt == 3; scpy(b, "RE-ENTRY(", 12); int n = slen(b); n += itos(g_reen, b + n); scpy(b + n, ")", 2); return b; }
        if (k == 'L') { on = w.flt == 1; scpy(b, "LOAD (", 8); int n = slen(b); n += itos(g_load, b + n); scpy(b + n, ")", 2); return b; }
        if (k == 'C') { on = w.flt > 0; return w.flt == 1 ? "CIV" : w.flt == 2 ? "MIL" : "CIV/MIL"; }
        if (k == 'Q') { on = fndCs[0] != 0; return "Search"; } return "";
    }
    static const char *ColName(int li, int c, const char *h) { return li == LW_DEP && c == 8 ? "CLR" : h; }
    bool ListMenu(int li, char k, RECT Area) {                          // clique numa palavra do menu
        CPlugIn *pl = GetPlugIn(); LWin &w = lw[li]; g_s2Scr = this; g_lstMenu = li;
        if (k == 'V') {
            pl->OpenPopupList(Area, "View", 1); pl->AddPopupListElement("Header", "", 7160, false, w.hdr ? POPUP_ELEMENT_CHECKED : POPUP_ELEMENT_UNCHECKED, false, false);
            pl->AddPopupListElement("Default", "", 7160, false, POPUP_ELEMENT_NO_CHECKBOX, false, false); int nc; const LCol *cl = Cols(li, nc);
            for (int c = 1; c < nc; c++) pl->AddPopupListElement(ColName(li, c, cl[c].h), "", 7160, false, LHid(li, c) ? POPUP_ELEMENT_UNCHECKED : POPUP_ELEMENT_CHECKED, false, false);
        } else if (k == 'F') {
            pl->OpenPopupList(Area, "Font", 1); static const char *const N[] = { "Small", "Medium", "Large" }; for (int i = 0; i < 3; i++) pl->AddPopupListElement(N[i], "", 7161, w.font == i, POPUP_ELEMENT_NO_CHECKBOX, false, false);
        } else if (k == 'S') {
            pl->OpenPopupList(Area, "Sort", 1); for (int i = 0; LSort(li, i); i++) pl->AddPopupListElement(LSort(li, i), "", 7162, w.sort == i, POPUP_ELEMENT_NO_CHECKBOX, false, false);
        } else if (k == 'A') {
            pl->OpenPopupList(Area, "Filter", 1); static const char *const N[] = { "ALL Flts", "ASSU Flts", "COORD Flts" }, *const L[] = { "ADES Filter", "All FLTs" };
            for (int i = 0; i < (li == LW_LOST ? 2 : 3); i++) pl->AddPopupListElement(li == LW_LOST ? L[i] : N[i], "", 7163, w.flt == i, POPUP_ELEMENT_NO_CHECKBOX, false, false);
        } else if (k == 'C') {
            pl->OpenPopupList(Area, "Filter", 1); static const char *const N[] = { "CIV/MIL", "CIV", "MIL" }; for (int i = 0; i < 3; i++) pl->AddPopupListElement(N[i], "", 7163, w.flt == i, POPUP_ELEMENT_NO_CHECKBOX, false, false);
        } else if (k == 'Q') { if (fndCs[0]) fndCs[0] = 0; else pl->OpenPopupEdit(Area, 7164, ""); }
        else if (k == 'R') { w.red = !w.red; SaveWin(li); }
        else if (k == 'E') { w.flt = w.flt == 3 ? 0 : 3; lsc[li] = 0; SaveWin(li); }
        else if (k == 'L') { w.flt = w.flt ? 0 : 1; lsc[li] = 0; SaveWin(li); }
        else return false;
        RequestRefresh(); return true;
    }
    void ListFn(int id, const char *s) {                                // escolha num dos menus
        const int li = g_lstMenu; if (li < 0 || li >= LW_N) return; LWin &w = lw[li];
        if (id == 7160) {
            if (ieq(s, "Header")) w.hdr = !w.hdr; else if (ieq(s, "Default")) { w.mask = 0; w.hdr = true; w.red = li == LW_UNC; }
            else { int nc; const LCol *cl = Cols(li, nc); for (int c = 1; c < nc; c++) if (ieq(ColName(li, c, cl[c].h), s)) {
                const bool h = LHid(li, c); if (w.red) { w.mask |= LRed(li); w.red = false; } if (h) w.mask &= ~(1 << c); else w.mask |= 1 << c; break; } }
        }
        else if (id == 7161) w.font = ieq(s, "Large") ? 2 : ieq(s, "Medium") ? 1 : 0;
        else if (id == 7162) { for (int i = 0; LSort(li, i); i++) if (ieq(LSort(li, i), s)) { w.sort = i; break; } }
        else if (id == 7163) { w.flt = ieq(s, "ASSU Flts") || ieq(s, "All FLTs") || ieq(s, "CIV") ? 1 : ieq(s, "COORD Flts") || ieq(s, "MIL") ? 2 : 0; if (li != LW_LOST && ieq(s, "ALL Flts")) w.flt = 0; lsc[li] = 0; }
        else if (id == 7164) { int k = 0; for (; *s && k < 11; s++) if (*s != ' ') fndCs[k++] = upc(*s); fndCs[k] = 0; fndAt = GetTickCount(); RequestRefresh(); return; }
        SaveWin(li); RequestRefresh();
    }
    static void SortBy(LRow *r, int n, int c) {                         // por uma coluna; vazios no fim
        for (int i = 1; i < n; i++) for (int j = i; j > 0; j--) {
            const char *a = r[j - 1].t[c], *b = r[j].t[c]; const int q = !*a && *b ? 1 : *a && !*b ? -1 : scmp(a, b); if (q < 0 || (!q && scmp(r[j - 1].cs, r[j].cs) <= 0)) break; LRow t = r[j]; r[j] = r[j - 1]; r[j - 1] = t; }
    }
    // STAR e pista: brancas (cor da linha) quando o controlador ja as deu, verdes enquanto sao so as propostas
    static void RtAsg(CFlightPlanData &fd, bool &star, bool &rwy) {
        star = rwy = false; const char *s = fd.GetRoute(); if (!s) return; const char *e = s + slen(s); while (e > s && e[-1] == ' ') e--; const char *b = e; while (b > s && b[-1] != ' ') b--;
        const char *q = b; while (q < e && *q != '/') q++; if (q >= e || q[1] < '0' || q[1] > '9') return; rwy = true; star = !(q - b == 4 && upc(b[0]) == 'L' && upc(b[1]) == 'P' && upc(b[2]) == 'F' && upc(b[3]) == 'R');
    }
    static void UnitName(const char *c, char *o) {
        if (TmaCs(c)) { scpy(o, "FRTMA", 6); return; } o[0] = 0; const int n = slen(c); if (n < 6 || c[4] != '_') return; int u = n - 1; while (u > 4 && c[u] != '_') u--; int k = 0; o[k++] = upc(c[2]); o[k++] = upc(c[3]); for (int i = u + 1; i < n && k < 5; i++) o[k++] = upc(c[i]); o[k] = 0;
    }
    static unsigned char CsBox(const char *cs, const char *eq) {
        const int s = CpState(cs); return s == 1 ? CF_FRAME : s == 2 ? CF_DASH | CF_RED : HasCpdlc(eq) ? CF_DASH : 0;
    }
    static bool IsMil(CFlightPlan &fp) {                                // militar: OAT, voo de estado ou indicativo das forcas aereas
        CFlightPlanData fd = fp.GetFlightPlanData(); const char *r = fd.GetRemarks(); if (r && (hasSub(r, "RMK/OAT") || hasSub(r, "STS/STATE") || hasSub(r, "STS/MIL"))) return true;
        static const char *const C[] = { "FAP", "AFP", "AME", "GAF", "RRR", "CNV", "RCH", "NATO", "MMF", "IAM", "BAF", "NAF", "CFC", "CTM", "FAF", "HAF", "SVF", "DAF", "PLF", "ASCOT", "TITAN", "ZORRO", "PUMA", "SKUA" };
        const char *cs = fp.GetCallsign(); for (int i = 0; i < (int)(sizeof(C) / sizeof(C[0])); i++) if (istarts(cs, C[i])) return true; return false;
    }
    // ja foi meu? (RE-ENTRY: ja assumido, entregue a outro e com nova entrada no setor)
    static bool WasMine(const char *cs, bool now) {
        static char m[60][12]; static int n = 0, p = 0; for (int i = 0; i < n; i++) if (ieq(m[i], cs)) return true;
        if (now) { scpy(m[p], cs, 12); p = (p + 1) % 60; if (n < 60) n++; } return false;
    }
    // -------------------------------------------------------------- desenho de uma lista
    void DrawList(HDC dc, int li, const char *title, LRow *rows, int nr) {
        int nc; const LCol *cols = Cols(li, nc); const short *sl = LSlot(li); const int LV = LVis(li);
        const COLORREF BG = RGB(74, 80, 85), HDR = RGB(210, 210, 210), MENU = RGB(200, 200, 200), GRN = RGB(15, 185, 15), BLU = RGB(0, 165, 219);
        static const int FL[3] = { 14, 20, 25 }, FM[3] = { 14, 18, 18 }, AR[3] = { 18, 26, 32 }, AM[3] = { 25, 32, 32 }, AH[3] = { 12, 17, 21 }, BX[3] = { 10, 13, 16 }, CP[3] = { 9, 11, 15 }, CM[3] = { 10, 13, 13 };
        const int fi = lw[li].font < 0 || lw[li].font > 2 ? 0 : lw[li].font, RH = AR[fi], MH = AM[fi], HH = lw[li].hdr ? AH[fi] : 0, bs = BX[fi];
        SetBkMode(dc, TRANSPARENT);
        HFONT fM = FontN(FM[fi], 400, "LPFR Sans"), fR = FontList(FL[fi]); HGDIOBJ old = SelectObject(dc, fR);
        SIZE z; GetTextExtentPoint32A(dc, "0", 1, &z); const int cw = z.cx, aR = (1597 * FL[fi] + 1024) / 2048, aM = (2246 * FM[fi] + 1024) / 2048;   // do cimo da celula a linha de base
        if (lw[li].sort > 0) { const int c = LSortCol(li, lw[li].sort); if (c >= 0) SortBy(rows, nr, c); }
        lnr[li] = nr; lvs[li] = LV; if (lsc[li] > nr - LV) lsc[li] = nr - LV; if (lsc[li] < 0) lsc[li] = 0;
        if (li == LW_UNC && fndCs[0] && fndAt) { fndAt = 0; int k = -1; for (int r = 0; r < nr && k < 0; r++) if (istarts(rows[r].cs, fndCs) || hasSub(rows[r].cs, fndCs)) k = r; if (k >= 0) { lsc[li] = k > nr - LV ? (nr > LV ? nr - LV : 0) : k; } else fndCs[0] = 0; }
        const int first = lsc[li], vis = nr > LV ? LV : nr, sb = nr > LV ? UI_SB + 2 : 0, pad = 9, gp = 6 * cw / 9;
        // colunas: posicoes fixas nas listas medidas; nas outras, a largura do que la esta
        int cx[LMAXC], w[LMAXC], e = 0; bool hid[LMAXC];
        for (int c = 0; c < nc; c++) {
            hid[c] = LHid(li, c); cx[c] = e; w[c] = 0; if (hid[c]) continue;
            if (sl) { e += (sl[c + 1] - sl[c]) * cw / 9; w[c] = (sl[c + 1] - sl[c] - (c + 1 < nc ? 6 : 0)) * cw / 9; continue; }
            w[c] = TextW(dc, cols[c].h); if (w[c] < cw) w[c] = cw;
            for (int r = 0; r < nr; r++) { const int t = (rows[r].f[c] & (CF_BOX | CF_CHECK)) ? bs : TextW(dc, rows[r].t[c]); if (t > w[c]) w[c] = t; }
            if (li == LW_DEP && c == 9 && w[c] < cw * 8) w[c] = cw * 8;   // STS: cabe "START UP" / "TAKE OFF" inteiro
            if (li == LW_DEP && c == 0 && w[c] < cw * 7) w[c] = cw * 7;
            e += w[c] + gp;
        }
        if (!sl) e -= gp;
        int W = pad + e + 9 + sb; char ti[80]; { scpy(ti, title, 60); int k = slen(ti), pg = nr ? (nr + LV - 1) / LV : 0, at = nr ? (first + LV >= nr ? pg : first / LV + 1) : 0; ti[k++] = '('; k += itos(nr, ti + k); ti[k++] = ')'; ti[k++] = ' '; k += itos(at, ti + k); ti[k++] = '/'; k += itos(pg, ti + k); ti[k] = 0; }
        const char *mn = LMenu(li); SelectObject(dc, fM); int mx = pad; for (const char *q = mn; *q; q++) { char b[24]; bool on; mx += TextW(dc, LWord(li, *q, b, on)) + (q[1] ? 16 : pad); } if (W < mx) W = mx;
        { HFONT fT = FontN(11, 400, "LPFR Sans"); SelectObject(dc, fT); const int tw = TextW(dc, ti) + 40; if (W < tw) W = tw; SelectObject(dc, fM); DeleteObject(fT); }
        const int TB = UI_TB + 2, n1 = vis ? vis : 1, H = TB + MH + HH + 1 + n1 * RH + 9;
        int x = lw[li].x, y = lw[li].y; UiClamp(x, y, W, H); char id[40];
        UiWin(dc, x, y, W, H, BG);
        { char a[8] = "LWT0", b[8] = "LWX0"; a[3] = b[3] = (char)('0' + li); UiTitle(dc, x, y, W, ti, a, b, true); }
        Fill(dc, mkrect(x, y + UI_TB, x + 2, y + TB + MH), UiBev());        // a risca clara continua a esquerda dos menus
        for (int q = 0, px_ = x + pad; mn[q]; q++) {                          // menus
            char b[24]; bool on; const char *t = LWord(li, mn[q], b, on); const int tw = TextW(dc, t), bl = y + TB + 11 + (CM[fi] + 1) / 2;
            Text(dc, px_, bl - aM, t, on ? BLU : MENU); char o[8] = "LWV0"; o[2] = mn[q]; o[3] = (char)('0' + li);
            static const char *const HP[] = { "Header and fields", "Font", "Sort", "Reduced list", "Filter", "Flights entering the sector again", "Load factor", "Civil / military", "Search callsign" }; int h = 0; for (const char *K = "VFSRAELCQ"; K[h] && K[h] != mn[q]; h++) {}
            AddScreenObject(31, o, mkrect(px_ - 4, y + TB, px_ + tw + 4, y + TB + MH - 2), false, HP[h]); px_ += tw + 16;
        }
        SelectObject(dc, fR); int yy = y + TB + MH; for (int c = 0; c < nc; c++) cx[c] += x + pad;
        if (HH) {
            Line(dc, x + 3, yy, x + W - 5, yy, UiDrk());
            for (int c = 0; c < nc; c++) {
                if (hid[c]) continue; int ox = 0; const int hw = TextW(dc, cols[c].h);
                if (li == LW_DEP && c == 9) ox = (w[c] - hw) / 2;                                                              // STS centrado na coluna
                if ((li == LW_TML && (c == 5 || c == 6)) || ((li == LW_SEC || li == LW_ETW) && (c == 1 || c == 2)) || (li == LW_SEC && c == 9) || (li == LW_UNC && c == 3) || (li == LW_GDL && c == 4)) ox = (4 * cw - hw) / 2;   // horas, PEL e DEP
                if (li == LW_UNC && c == 6) ox = 42 * cw / 9 - hw / 2;
                Text(dc, cx[c] + ox, yy + 1 + CP[fi] - aR, cols[c].h, HDR);
            }
        }
        yy += HH; { const int R = x + W - 5 - sb, B = yy + 1 + n1 * RH + 4; UiSunk(dc, x + 3, yy, R, B); if (sb) UiScroll(dc, R + 2, yy, B, li, first, vis, nr); }
        yy += 1; const int fh = RH - 2;                                       // caixa do indicativo: 16 px em 18
        for (int v = 0; v < vis; v++, yy += RH) {
            const int r = first + v, ty = yy + fh / 2 + (CP[fi] + 1) / 2 - aR; if (li == LW_UNC && fndCs[0] && (istarts(rows[r].cs, fndCs) || hasSub(rows[r].cs, fndCs))) Fill(dc, mkrect(x + 5, yy, x + W - 9 - sb, yy + fh), RGB(16, 100, 132));
            for (int c = 0; c < nc; c++) {
                if (hid[c]) continue; const char *s = rows[r].t[c]; const COLORREF col = rows[r].c[c]; const unsigned char f = rows[r].f[c];
                if (f & (CF_BOX | CF_CHECK)) {
                    const int by = yy + (fh - bs) / 2; const RECT b = mkrect(cx[c], by, cx[c] + bs, by + bs); Frame(dc, b, col); if (s[0] == '1') Fill(dc, mkrect(b.left + 3, b.top + 3, b.right - 3, b.bottom - 3), col);
                } else if (f & CF_GREENBOX) Fill(dc, mkrect(cx[c] - 4, yy + 2, cx[c] + 66 * cw / 9, yy + fh + 1), GRN);
                else {
                    const int tw = TextW(dc, s), ox = li == LW_DEP && c == 9 ? (w[c] - tw) / 2 : li == LW_UNC && c == 6 ? 42 * cw / 9 - tw / 2 : li == LW_GDL && c == 4 ? (4 * cw - tw) / 2 : 0; if ((li == LW_DEP && c == 5) || (li == LW_SEC && c == 6) || (li == LW_ETW && c == 3)) TextFit(dc, cx[c], ty, s, col, w[c]); else Text(dc, cx[c] + ox, ty, s, col);
                    if (f & (CF_UP | CF_DN)) {                                // seta cheia a seguir ao nivel de entrada
                        const int ax = cx[c] + tw + cw / 2, a = cw / 2, t = ty + aR - CP[fi]; POINT p[3]; const bool up = (f & CF_UP) != 0; p[0].x = ax - a; p[1].x = ax + a; p[2].x = ax; p[0].y = p[1].y = up ? t + CP[fi] - 1 : t; p[2].y = up ? t : t + CP[fi] - 1;
                        HBRUSH br = CreateSolidBrush(col); HPEN pn = CreatePen(PS_SOLID, 1, col); HGDIOBJ ob = SelectObject(dc, br), op = SelectObject(dc, pn); Polygon(dc, p, 3); SelectObject(dc, ob); SelectObject(dc, op); DeleteObject(br); DeleteObject(pn);
                    }
                    const RECT q = mkrect(cx[c] - 3, yy, cx[c] + 87 * cw / 9, yy + fh); if (f & CF_FRAME) Frame(dc, q, col); else if (f & CF_DASH) DashBox(dc, q.left, q.top, q.right, q.bottom, f & CF_RED ? RGB(168, 92, 84) : col);
                }
                if (c == 0 || cols[c].lf || cols[c].rf || (li == LW_DEP && c == 3)) {
                    id[0] = 'L'; id[1] = 'C'; id[2] = (char)('0' + li); id[3] = ':'; id[4] = (char)('0' + c / 10); id[5] = (char)('0' + c % 10); id[6] = ':'; scpy(id + 7, rows[r].cs, 12);   // LC<lista>:<coluna>:<indicativo>
                    AddScreenObject(32, id, mkrect(cx[c] - 2, yy, cx[c] + w[c] + 3, yy + RH), false, "");
                }
            }
        }
        SelectObject(dc, old); DeleteObject(fM); DeleteObject(fR);
    }
