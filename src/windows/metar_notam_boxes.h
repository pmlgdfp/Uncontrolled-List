    // ===================== v116: caixa METAR/TAF e caixa NOTAMS (estilo das janelas do TopSky) =====================
    int metBx, metBy, metW; bool mOn, nbOn, nOn; int mx, my, nbx, nby, nx, ny, nPage, nAp, nShow;
    void BoxInit() {
        // METAR/TAF e NOTAMS no ecra do radar (APP), nao no radar de solo
        mOn = false; metBx = 720; metBy = 40; metW = 0; nbOn = !ground && M(MD_NOT); nOn = false; mx = 10; my = 300; nbx = g_std ? 820 : 1400; nby = 3; nx = 300; ny = 60; nPage = nAp = nShow = 0;
    }
    void BoxLoad() {
        int b = nbOn ? 1 : 0; LoadInt("LFR_NB_on", b); nbOn = b != 0 && M(MD_NOT);
        LoadInt("LFR_NB_x", nbx); LoadInt("LFR_NB_y", nby);
        LoadInt("LFR_N_x", nx); LoadInt("LFR_N_y", ny);
    }
    // escreve texto com quebra de linha por palavras; devolve linhas usadas
    int Wrap(HDC dc, int x, int y, int w, const char *s, COLORREF c, int maxL, int lh, bool draw = true) {
        char line[200]; int nl = 0, k = 0;
        while (*s && nl < maxL) {
            while (*s == ' ') s++;
            const char *e = s; while (*e && *e != ' ') e++;
            char word[120]; int wl = (int)(e - s); if (wl > 119) wl = 119;
            for (int i = 0; i < wl; i++) word[i] = s[i]; word[wl] = 0;
            char tryl[200]; int t = 0;
            for (int i = 0; i < k && t < 190; i++) tryl[t++] = line[i];
            if (k && t < 190) tryl[t++] = ' ';
            for (int i = 0; i < wl && t < 198; i++) tryl[t++] = word[i];
            tryl[t] = 0;
            if (k && TextW(dc, tryl) > w) {                       // nao cabe: escreve a linha e comeca outra
                line[k] = 0; if (draw) Text(dc, x, y + nl * lh, line, c); nl++; k = 0;
                if (nl >= maxL) break;
                continue;
            }
            for (int i = 0; i < t && i < 199; i++) line[i] = tryl[i]; k = t;
            s = e;
        }
        if (k && nl < maxL) { line[k] = 0; if (draw) Text(dc, x, y + nl * lh, line, c); nl++; }
        return nl;
    }
    // v152: o METAR deixa de ter janela no ecra. O METAR todo e a letra do ATIS ficam numa linha na barra de cima (como o QNH na barra do radar de solo);
    // clicar ai abre por baixo o METAR e o TAF completos, outra vez fecha. Nunca abre sozinho.
    void MetToggle() { mOn = !mOn; mx = metBx - 8; my = metBy + 20; g_metNewAt = 0; }
    void DrawMetBar(HDC dc, int x, int y) {
        const char *m = MetGet(g_metSel); static char last[400] = "", lastA[4] = ""; const DWORD now = GetTickCount(); metBx = x; metBy = y;
        if (*m && scmp(last, m) != 0) { if (last[0]) g_metNewAt = Nz(now); scpy(last, m, 400); }   // METAR novo: amarelo durante 1 minuto, ou ate se clicar
        if (g_atis[0] && scmp(lastA, g_atis) != 0) { if (lastA[0]) g_metNewAt = Nz(now); scpy(lastA, g_atis, 4); }   // letra nova: a mesma coisa
        if (g_metNewAt && now - g_metNewAt > 60000) g_metNewAt = 0;
        char t[460]; int k = Cat(t, 0, g_metSel, 90); k = Cat(t, k, " INFO ", 90); k = Cat(t, k, g_atis[0] ? g_atis : "-", 90); k = Cat(t, k, "  ", 90);   // a letra logo a seguir ao aeroporto: assim nunca fica cortada
        if (*m) { if (istarts(m, "METAR ")) m += 6; if (istarts(m, g_metSel)) { m += 4; while (*m == ' ') m++; } } k = Cat(t, k, *m ? m : "---", 440);
        RECT ra = GetRadarArea(); int mw = (s2On && s2y < y + 18 && s2x > x + 200 ? s2x : ra.right) - x - 14; if (TextW(dc, t) > mw) { while (k > 8 && TextW(dc, t) > mw - 14) t[--k] = 0; Cat(t, k, "...", 455); }   // nao cabe: clicar mostra o resto
        const int w = metW = TextW(dc, t); if (mOn) Fill(dc, mkrect(x - 5, y, x + w + 5, y + 17), RGB(0, 165, 219));
        Text(dc, x, y, t, g_metNewAt && !mOn ? RGB(240, 225, 41) : RGB(210, 210, 210)); { int wa = 0; if (ieq(g_metSel, g_apt) || AtOf(g_metSel)) { char c[24]; int j = 0; while (j < 20 && t[j] && !(t[j] == ' ' && t[j + 1] == ' ')) { c[j] = t[j]; j++; } c[j] = 0; wa = TextW(dc, c) + 4; AddScreenObject(54, "LFR_M_AT", mkrect(x - 6, y - 2, x + wa, y + 18), false, "ATIS"); } AddScreenObject(54, "LFR_M_BAR", mkrect(x + (wa ? wa : -6), y - 2, x + w + 6, y + 18), false, "METAR / TAF"); }
    }
    // v160: letra do ATIS de Faro na barra cinzenta do radar de solo, a seguir a NORMAL / LVP, com o desenho do QNH: letra nova = amarelo ate se clicar
    void DrawAtisBar(HDC dc) {
        RECT ra = GetRadarArea(); if (ra.right < 900) return; RECT tb = GetToolbarArea(); const int y = tb.bottom > ra.top ? tb.bottom : ra.top;
        HFONT f1 = Font(10, 400), f2 = FontN(14, 400, "Tahoma"); HGDIOBJ o = SelectObject(dc, f1); SetBkMode(dc, TRANSPARENT);
        GrRead(); const char *v = g_atisFr[0] ? g_atisFr : "-"; int x = 383 + 25 * g_grN; const int xa = x - 3;   // v227: a seguir aos botoes dos avisos do Ground Radar, quando os ha
         Text(dc, x, y + 4, "ATIS:", RGB(255, 255, 255)); x += TextW(dc, "ATIS:") + 4;
        SelectObject(dc, f2); const int w = TextW(dc, v), W = 22; const COLORREF bg = g_atisFrNew ? RGB(221, 225, 0) : RGB(198, 200, 199);
        Fill(dc, mkrect(x + 1, y + 3, x + W - 1, y + 18), bg); Fill(dc, mkrect(x, y + 4, x + W, y + 17), bg);
        Text(dc, x + (W - w) / 2, y + 1, v, g_atisFrNew ? RGB(0, 0, 0) : RGB(255, 255, 255));
        Line(dc, x + W + 12, y + 2, x + W + 12, y + 18, RGB(106, 106, 106)); Line(dc, x + W + 13, y + 2, x + W + 13, y + 18, RGB(236, 236, 236));
        AddScreenObject(54, "LFR_ATISG", mkrect(xa, y + 1, x + W + 4, y + 19), false, "ATIS information in use");
        // v161: o METAR completo de Faro a seguir, ate a data e hora. METAR novo = amarelo durante 1 minuto ou ate se clicar; clicar = METAR e TAF por baixo
        const char *m = MetGet(g_apt); static char last[400] = ""; static DWORD nw = 0; const DWORD now = GetTickCount(); const int x0 = x + W + 24, lim = ra.right - 214;
        if (*m && scmp(last, m) != 0) { if (last[0]) nw = Nz(now); scpy(last, m, 400); } if (g_gmAck) { nw = 0; g_gmAck = false; } if (nw && now - nw > 60000) nw = 0; g_gmNew = nw != 0;
        char t[460]; int k = 0; if (istarts(m, "METAR ")) m += 6; if (!istarts(m, g_apt)) { k = Cat(t, 0, g_apt, 90); k = Cat(t, k, " ", 90); } k = Cat(t, k, *m ? m : "---", 440);
        if (TextW(dc, t) > lim - x0) { while (k > 4 && TextW(dc, t) > lim - x0 - 14) t[--k] = 0; Cat(t, k, "...", 455); }
        const int mw = TextW(dc, t); if (nw) { Fill(dc, mkrect(x0 - 3, y + 3, x0 + mw + 5, y + 18), RGB(221, 225, 0)); }
        Text(dc, x0, y + 1, t, nw ? RGB(0, 0, 0) : RGB(255, 255, 255)); metBx = x0; metBy = y + 4;
        Line(dc, x0 + mw + 14, y + 2, x0 + mw + 14, y + 18, RGB(106, 106, 106)); Line(dc, x0 + mw + 15, y + 2, x0 + mw + 15, y + 18, RGB(236, 236, 236));
        AddScreenObject(54, "LFR_METG", mkrect(x0 - 4, y + 1, x0 + mw + 6, y + 19), false, "METAR / TAF"); SelectObject(dc, o); DeleteObject(f1); DeleteObject(f2);
    }
    void DrawMet(HDC dc) {
        const COLORREF HDR = RGB(176, 182, 186), TXT = RGB(210, 210, 210);
        const int W = 430, TB = UI_TB, LH = 17, XT = 62;
        HFONT fR = FontN(14, 400, "LPFR Sans");
        HGDIOBJ old = SelectObject(dc, fR); SetBkMode(dc, TRANSPARENT);
        const char *met = MetGet(g_metSel);
        int lm = Wrap(dc, 0, 0, W - XT - 12, *met ? met : "-", TXT, 4, LH, false);
        int lt = Wrap(dc, 0, 0, W - XT - 12, g_taf[0] ? g_taf : "-", TXT, 7, LH, false);
        int H = TB + 5 + (lm + lt) * LH + 18;
        int x = mx, y = my; UiClamp(x, y, W, H);
        UiWin(dc, x, y, W, H, RGB(74, 80, 85));
        char t[32]; scpy(t, "MET ", 8); scpy(t + 4, g_metSel, 6);
        if (g_atis[0]) { int k = slen(t); scpy(t + k, "  ATIS ", 8); k = slen(t); scpy(t + k, g_atis, 4); }
        UiTitle(dc, x, y, W, t, "LFR_M_TITLE", "LFR_M_CLOSE");
        UiSunk(dc, x + 3, y + TB + 1, x + W - 5, y + H - 5);
        int yy = y + TB + 4;
        AddScreenObject(3, "LFR_M_ST", mkrect(x + 6, yy, x + XT - 4, yy + LH), false, "Next station");   // no titulo tapava o meio da barra e nao deixava arrastar
        Text(dc, x + 9, yy, "METAR", HDR); Wrap(dc, x + XT, yy, W - XT - 12, *met ? met : "-", TXT, 4, LH); yy += lm * LH + 4;
        Line(dc, x + 6, yy - 1, x + W - 10, yy - 1, UiDrk());
        Text(dc, x + 9, yy, "TAF", HDR); Wrap(dc, x + XT, yy, W - XT - 12, g_taf[0] ? g_taf : "-", TXT, 7, LH);
        SelectObject(dc, old); DeleteObject(fR);
    }
    void DrawNotamBtn(HDC dc) {
        const COLORREF BG = RGB(97, 97, 97), TXT = RGB(220, 220, 220), GRIP = RGB(150, 152, 156);
        HFONT f = FontN(14, 400, "LPFR Sans"); HGDIOBJ old = SelectObject(dc, f); SetBkMode(dc, TRANSPARENT);
        char t[24]; scpy(t, "NOTAMS", 8);
        if (const int c = NotCnt(0)) { int k = slen(t); t[k++] = ' '; k += itos(c, t + k); t[k] = 0; }
        int w = TextW(dc, t) + 18, h = 21; if (metW && nby < metBy + 18 && nby + h > metBy && nbx < metBx + metW + 8 && nbx + w > metBx - 8) nbx = metBx + metW + 14;   // v205: nunca por cima do METAR da barra
        Fill(dc, mkrect(nbx, nby, nbx + w, nby + h), nOn ? RGB(120, 124, 128) : BG);
        for (int i = 0; i < 3; i++) Fill(dc, mkrect(nbx + 2, nby + 5 + i * 4, nbx + 5, nby + 7 + i * 4), GRIP);
        Text(dc, nbx + 10, nby + 1, t, TXT);
        AddScreenObject(4, "LFR_NB_GRIP", mkrect(nbx, nby, nbx + 7, nby + h), true, "Drag");
        AddScreenObject(4, "LFR_NB", mkrect(nbx + 7, nby, nbx + w, nby + h), false, "NOTAMs");
        SelectObject(dc, old); DeleteObject(f);
    }
    static int NotCnt(int a) { int n = 0; for (int i = 0; i < g_nNot; i++) if (ieq(g_not[i].ap, NAP[a])) n++; return n; }
    void DrawNotams(HDC dc) {                                          // v188: botao por aerodromo (so os que tem), validade e texto todo
        const COLORREF SQ = RGB(220, 220, 220), ID = RGB(220, 220, 220), TXT = RGB(200, 203, 204), DIM = RGB(160, 166, 170); const int W = 700, H = 500, TB = UI_TB, LH = 17, BW = 68;
        HFONT fR = FontN(14, 400, "LPFR Sans"); HGDIOBJ old = SelectObject(dc, fR); SetBkMode(dc, TRANSPARENT); int x = nx, y = ny; UiClamp(x, y, W, H); UiWin(dc, x, y, W, H, RGB(74, 80, 85));
        if (nAp < 0 || nAp >= NAPN || (nAp && !NotCnt(nAp))) nAp = 0; const int n = NotCnt(nAp); char t[60]; int k = Cat(t, 0, "NOTAMS ", 50); k = Cat(t, k, NAP[nAp], 50); k = Cat(t, k, " (", 50); k += itos(n, t + k); Cat(t, k, ")", 50); UiTitle(dc, x, y, W, t, "LFR_N_TITLE", "LFR_N_CLOSE");
        Text(dc, x + 24, y - 3, "<", SQ); Text(dc, x + 46, y - 3, ">", SQ); AddScreenObject(5, "LFR_N_UP", mkrect(x + 18, y, x + 38, y + UI_TB), false, "Previous"); AddScreenObject(5, "LFR_N_DN", mkrect(x + 40, y, x + 60, y + UI_TB), false, "Next");
        int bx = x + 6, by = y + TB + 4; for (int a = 0; a < NAPN; a++) {
            const int c = NotCnt(a); if (a && !c) continue; if (bx + BW > x + W - 6) { bx = x + 6; by += 21; } const RECT r = mkrect(bx, by, bx + BW - 3, by + 18); Fill(dc, r, a == nAp ? RGB(0, 120, 160) : RGB(97, 97, 97)); Line(dc, r.left, r.top, r.right, r.top, UiBev()); Line(dc, r.left, r.top, r.left, r.bottom, UiBev()); Line(dc, r.left, r.bottom, r.right + 1, r.bottom, UiDrk()); Line(dc, r.right, r.top, r.right, r.bottom, UiDrk());
            k = Cat(t, 0, NAP[a], 20); k = Cat(t, k, " ", 20); k += itos(c, t + k); t[k] = 0; Text(dc, bx + (BW - 3 - TextW(dc, t)) / 2, by, t, a == nAp ? RGB(255, 255, 255) : SQ); char id[10] = "LFR_NA00"; id[6] = (char)('0' + a / 10); id[7] = (char)('0' + a % 10); AddScreenObject(5, id, r, false, NAP[a]); bx += BW;
        }
        const int top = by + 23, bottom = y + H - 25; UiSunk(dc, x + 3, top, x + W - 5, y + H - 22); if (nPage >= n) nPage = n ? n - 1 : 0; int yy = top + 4, at = 0; nShow = 0; if (!n) Text(dc, x + 9, yy, g_nNot || g_notOff ? "NIL" : "Loading...", TXT);
        for (int i = 0; i < g_nNot && yy + 2 * LH <= bottom; i++) {
            const NotamRec &r = g_not[i]; if (!ieq(r.ap, NAP[nAp]) || at++ < nPage) continue; const int room = (bottom - yy) / LH, nl = Wrap(dc, 0, 0, W - 232, r.txt, TXT, 60, LH, false); if (nl > room && nShow) break;   // so se corta um que nao caiba sozinho
            Text(dc, x + 9, yy, r.id, ID); Text(dc, x + 90, yy, r.fr, DIM); Text(dc, x + 90, yy + LH, r.to, DIM); Wrap(dc, x + 216, yy, W - 232, r.txt, TXT, room, LH); yy += (nl < 2 ? 2 : nl) * LH + 5; Line(dc, x + 6, yy - 3, x + W - 10, yy - 3, RGB(96, 102, 107)); nShow++;
        }
        k = Cat(t, 0, g_notOff ? "NOTAM service not available. Last list: " : "Updated ", 58); Cat(t, k, g_notWhen[0] ? g_notWhen : "-", 58); Text(dc, x + 9, y + H - 20, t, g_notOff ? RGB(240, 225, 41) : DIM); if (n) { k = itos(nPage + 1, t); k = Cat(t, k, "-", 50); k += itos(nPage + nShow, t + k); k = Cat(t, k, " of ", 50); k += itos(n, t + k); t[k] = 0; Text(dc, x + W - 12 - TextW(dc, t), y + H - 20, t, DIM); }
        SelectObject(dc, old); DeleteObject(fR);
    }
    void DrawBoxes(HDC dc) {
        if (mOn) DrawMet(dc);
        if (nbOn) DrawNotamBtn(dc);
        if (nOn) DrawNotams(dc);
        if (atOn) DrawAtis(dc);
    }
    bool BoxMove(const char *id, RECT Area, bool Released) {
        if (ieq(id, "LFR_M_TITLE")) { mx = Area.left; my = Area.top; }
        else if (ieq(id, "LFR_NB_GRIP")) { nbx = Area.left; nby = Area.top; if (Released) { SaveInt("LFR_NB_x", nbx); SaveInt("LFR_NB_y", nby); } }
        else if (ieq(id, "LFR_AT_TITLE")) { atx = Area.left; aty = Area.top; if (Released) { SaveInt("LFR_AT_x", atx); SaveInt("LFR_AT_y", aty); } }
        else if (ieq(id, "LFR_N_TITLE")) { nx = Area.left; ny = Area.top; if (Released) { SaveInt("LFR_N_x", nx); SaveInt("LFR_N_y", ny); } }
        else return false;
        RequestRefresh(); return true;
    }
    bool BoxClick(const char *id) {
        if (ieq(id, "LFR_M_CLOSE")) mOn = false;
        else if (ieq(id, "LFR_M_BAR")) MetToggle();
        else if (ieq(id, "LFR_ATISG") || ieq(id, "LFR_M_AT")) { g_atisFrNew = false; atOn = !atOn; const AtP *q = AtOf(id[4] == 'M' ? g_metSel : g_apt); if (atOn && q) g_atW = (int)(q - g_atP); }
        else if (ieq(id, "LFR_METG")) { if (g_gmNew) g_gmAck = true; else MetToggle(); }
        else if (ieq(id, "LFR_M_ST")) {   // proxima estacao com METAR recebido (as do .QD / ATIS)
            int cur = -1;
            for (int i = 0; i < 12; i++) if (g_met[i].used && ieq(g_met[i].st, g_metSel)) cur = i;
            for (int j = 1; j <= 12; j++) { int i = (cur + j + 12) % 12; if (g_met[i].used) { scpy(g_metSel, g_met[i].st, 5); break; } }
            g_taf[0] = 0; g_tafOnce = false; g_atis[0] = 0; g_atisOnce = false; g_metOnce = false;
        }
        else if (ieq(id, "LFR_NB")) nOn = !nOn;
        else if (ieq(id, "LFR_N_CLOSE")) nOn = false;
        else if (ieq(id, "LFR_N_UP")) { nPage -= nShow > 1 ? nShow : 1; if (nPage < 0) nPage = 0; }
        else if (ieq(id, "LFR_N_DN")) { const int d = nShow > 1 ? nShow : 1; if (nPage + d < NotCnt(nAp)) nPage += d; }
        else if (istarts(id, "LFR_NA")) { nAp = stoi(id + 6); nPage = 0; }
        else return false;
        RequestRefresh(); return true;
    }
