    // ===================== v141: Message Window (ver windows/messages.h) =====================
    enum { G_LH = 14, G_EH = 19 };              // altura das linhas e da caixa de escrever
    bool gOn; int gx, gy, gw, gr, gSc, gSeq, gTot; RECT gRc;
    void MsgInit() { gOn = !ground && M(MD_MSG); gx = 0; gy = 9000; gw = 330; gr = 4; gSc = 0; gSeq = 0; gTot = 0; gRc = mkrect(0, 0, 0, 0); gTH = G_TH; gVK = 0; gVC[0] = 0; }
    void MsgLoad() {
        int a = gOn ? 1 : 0; LoadInt("LFR_G_on", a); gOn = a != 0 && M(MD_MSG); LoadInt("LFR_H_x", gx); LoadInt("LFR_H_y", gy);
        int w = gw, r = gr; LoadInt("LFR_H_w", w); LoadInt("LFR_H_r", r); if (w >= 240 && w <= 1400) gw = w; if (r >= 2 && r <= 40) gr = r;
    }
    // parte o texto em linhas que cabem em w; desenha as linhas de..ate (contadas a partir de 0); devolve quantas sao
    static int MsgWrap(HDC dc, const char *s, int w, int de, int ate, int x, int y, int lh, COLORREF c) {
        int n = 0;
        while (*s) {
            int len = slen(s), fit = 0; SIZE z; GetTextExtentExPointA(dc, s, len, w, &fit, 0, &z); if (fit < 1) fit = 1;
            int take = len; if (fit < len) { take = fit; while (take > 0 && s[take] != ' ') take--; if (take < 1) take = fit; }
            if (n >= de && n < ate) { SetTextColor(dc, c); TextOutA(dc, x, y + (n - de) * lh, s, take); }
            n++; s += take; while (*s == ' ') s++;
        }
        return n;
    }
    void MsgTo(char *o) {                                                // "TAP1943: " a frente do que se escreve, para se ver sempre para quem vai
        o[0] = 0; if (g_cmdTxt[0] == '.') return; if (g_cmdTxt[0] == '/') { scpy(o, "ATC: ", 8); return; } const char k = MsgWinOn() ? g_toK : 'F'; const char *c = k == 'A' ? "ATC" : k == 'P' ? g_toC : RcOf(); int n = 0; if (k == 'P') { o[n++] = 'P'; o[n++] = 'M'; o[n++] = ' '; } scpy(o + n, *c ? c : "ALL", 16); n = slen(o); o[n++] = ':'; o[n++] = ' '; o[n] = 0;
    }
    void DrawCmd(HDC dc) {                              // Message Window fechada: o que se escreve aparece em baixo, a esquerda
        RECT ra = GetRadarArea(); HFONT f = FontN(12, 400, "LPFR Sans"); HGDIOBJ old = SelectObject(dc, f); SetBkMode(dc, TRANSPARENT);
        char to[24]; MsgTo(to); const int tw = TextW(dc, to); const char *c = BarTail(dc, g_cmdTxt, 420); int w = TextW(dc, c) + tw; RECT q = mkrect(ra.left + 4, ra.bottom - 24, ra.left + 24 + (w < 160 ? 160 : w), ra.bottom - 4);
        Fill(dc, q, RGB(50, 56, 60)); Frame(dc, q, RGB(134, 140, 144)); Text(dc, q.left + 6, q.top + 3, to, RGB(255, 255, 255)); Text(dc, q.left + 6 + tw, q.top + 3, c, RGB(240, 225, 41)); Line(dc, q.left + 7 + w, q.top + 3, q.left + 7 + w, q.bottom - 3, RGB(240, 225, 41)); SelectObject(dc, old); DeleteObject(f);
    }
    // v148: separadores em cima (FREQ, ATC, uma por privada, INFO, +), so a conversa aberta por baixo e a caixa de escrever diz para quem vai
    enum { G_TH = 19 };
    int gTH; char gVK, gVC[16];
    const char *MsgLine(const MsgRec &m, int &nl) {                      // "NOME: texto"; nl = letras do nome
        static char b[MSG_T + 24]; scpy(b, m.bad ? "NOT SENT" : m.own ? "YOU" : m.kind == 'S' ? "SERVER" : m.kind == 'Y' ? "SYSTEM" : m.kind == 'B' ? "BROADCAST" : m.who, 16);
        nl = slen(b); b[nl++] = ':'; b[nl] = ' '; scpy(b + nl + 1, m.txt, MSG_T); return b;
    }
    void MsgTab1(HDC dc, int x, int y, int W, int &tx, int &ty, const char *nm, const char *id, char k, const char *c) {
        const bool on = g_toK == k && (k != 'P' || ieq(g_toC, c)), pv = k == 'P'; const int nu = k == '+' ? 0 : MsgNew(k, c); char t[28]; int j = 0; for (; nm[j] && j < 16; j++) t[j] = nm[j];
        if (nu) { t[j++] = ' '; t[j++] = '('; j += itos(nu > 99 ? 99 : nu, t + j); t[j++] = ')'; } t[j] = 0;
        const int w = TextW(dc, t) + 8 + (on && pv ? 14 : 0); if (tx + w > x + W - 4 && tx > x + 4) { tx = x + 4; ty += G_TH; }
        RECT r = mkrect(tx, ty, tx + w, ty + G_TH - 2); Fill(dc, r, on ? RGB(134, 140, 144) : RGB(58, 64, 68)); Frame(dc, r, on ? UiBev() : RGB(104, 110, 114));
        Text(dc, r.left + 4, r.top, t, nu ? RGB(240, 225, 41) : on ? RGB(255, 255, 255) : RGB(176, 182, 186));
        AddScreenObject(42, id, r, false, k == 'F' ? "Messages on the frequency" : k == 'A' ? "Messages between controllers" : k == 'I' ? "Server and system messages" : k == '+' ? "New private message" : "Private messages (right click = close)");
        if (on && pv) {                                                  // cruz para fechar a conversa
            const int cx = r.right - 12, cy = r.top + 5; Line(dc, cx, cy, cx + 7, cy + 7, RGB(255, 255, 255)); Line(dc, cx, cy + 6, cx + 7, cy - 1, RGB(255, 255, 255));
            AddScreenObject(42, "LFR_G_PX", mkrect(cx - 3, r.top, r.right, r.bottom), false, "Close this conversation");
        }
        tx += w + 2;
    }
    void MsgTabs(HDC dc, int x, int y, int W) {                          // desenha e deixa a altura em gTH
        int tx = x + 4, ty = y; char id[16];
        MsgTab1(dc, x, y, W, tx, ty, "FREQ", "LFR_G_TF", 'F', ""); MsgTab1(dc, x, y, W, tx, ty, "ATC", "LFR_G_TA", 'A', "");
        for (int i = 0; i < g_ptN; i++) { scpy(id, "LGP:", 6); itos(i, id + 4); MsgTab1(dc, x, y, W, tx, ty, g_pt[i], id, 'P', g_pt[i]); }
        MsgTab1(dc, x, y, W, tx, ty, "INFO", "LFR_G_TI", 'I', ""); MsgTab1(dc, x, y, W, tx, ty, "+", "LFR_G_TN", '+', "");
        gTH = ty - y + G_TH;
    }
    int MsgTabsH(HDC dc, int W) {                                        // altura dos separadores, sem desenhar
        int tx = 4, n = 1; const int N = g_ptN + 4;
        for (int i = 0; i < N; i++) {
            const char *nm = i == 0 ? "FREQ" : i == 1 ? "ATC" : i == N - 2 ? "INFO" : i == N - 1 ? "+" : g_pt[i - 2]; const char k = i == 0 ? 'F' : i == 1 ? 'A' : i == N - 2 ? 'I' : i == N - 1 ? '+' : 'P'; int nu = k == '+' ? 0 : MsgNew(k, nm), j = 0; char t[28];
            for (; nm[j] && j < 16; j++) t[j] = nm[j]; if (nu) { t[j++] = ' '; t[j++] = '('; j += itos(nu > 99 ? 99 : nu, t + j); t[j++] = ')'; } t[j] = 0;
            const int w = TextW(dc, t) + 8 + (k == 'P' && g_toK == 'P' && ieq(g_toC, nm) ? 14 : 0); if (tx + w > W - 4 && tx > 4) { tx = 4; n++; } tx += w + 2;
        }
        return n * G_TH;
    }
    void MsgHint(char *d) {                                              // para quem vai o que se escrever
        int k = 0; char f[12] = ""; CController me = GetPlugIn()->ControllerMyself(); double q = me.IsValid() ? me.GetPrimaryFrequency() : 0;
        if (q > 100 && q < 199) { int z = (int)(q * 1000 + 0.5); k = itos(z / 1000, f); f[k++] = '.'; z %= 1000; f[k] = (char)('0' + z / 100); f[k + 1] = (char)('0' + z / 10 % 10); f[k + 2] = (char)('0' + z % 10); f[k + 3] = 0; }
        if (g_toK == 'F' || g_toK == 'I') {
            const char *rc = RcOf(); scpy(d, "To ", 8); k = 3; scpy(d + k, *rc ? rc : "everybody", 14);
            k = slen(d); scpy(d + k, " on ", 8); k += 4; scpy(d + k, f[0] ? f : "the frequency", 16);
        }
        else if (g_toK == 'A') scpy(d, "To all controllers", 32);
        else { scpy(d, "Private to ", 16); scpy(d + 11, g_toC, 16); }
    }
    void DrawMsg(HDC dc) {
        const COLORREF TXT = RGB(210, 210, 210), DIM = RGB(150, 156, 159), HDR = RGB(176, 182, 186), NEW = RGB(240, 225, 41), WHO = RGB(120, 200, 255), BAD = RGB(255, 120, 100);
        const int TB = UI_TB + 2, LH = G_LH, XM = 42, EH = G_EH;
        HFONT f = FontN(12, 400, "LPFR Sans"); HGDIOBJ old = SelectObject(dc, f); SetBkMode(dc, TRANSPARENT);
        const int W = gw; gTH = MsgTabsH(dc, W); const int H = TB + 3 + gTH + 3 + gr * LH + 6 + EH + 4;
        int x = gx, y = gy; UiClamp(x, y, W, H); gRc = mkrect(x, y, x + W, y + H);
        UiWin(dc, x, y, W, H, RGB(74, 80, 85)); AddScreenObject(40, "LFR_G_BG", gRc, false, "");
        UiTitle(dc, x, y, W, "Message Window", "LFR_G_TITLE", "LFR_G_CLOSE", true); Fill(dc, mkrect(x, y + UI_TB, x + 2, y + TB + 1 + gTH), UiBev()); SelectObject(dc, f); SetBkMode(dc, TRANSPARENT);
        MsgTabs(dc, x, y + TB + 3, W);
        const int yS = y + TB + 1 + gTH, yT = yS + 3, yB = yT + gr * LH, xs = x + W - 5 - UI_SB, mw = xs - 6 - (x + XM);
        UiSunk(dc, x + 3, yS, xs - 1, yB + 4);
        if (gVK != g_toK || !ieq(gVC, g_toC)) { gVK = g_toK; scpy(gVC, g_toC, 16); gSc = 0; gSeq = g_msgSeq; }   // mudou de conversa: comeca na mais recente
        gTot = 0; int n0; for (int i = 0; i < g_msgC; i++) { MsgRec *m = MsgAt(i); if (!MsgIn(*m, g_toK, g_toC)) continue; if (m->lw != mw) { m->ln = (short)MsgWrap(dc, MsgLine(*m, n0), mw, 0, 0, 0, 0, LH, 0); m->lw = (short)mw; } gTot += m->ln; }
        if (gSeq != g_msgSeq) { if (gSc && g_msgC) { int d = g_msgSeq - gSeq; for (int i = g_msgC - d; i < g_msgC; i++) if (i >= 0 && MsgIn(*MsgAt(i), g_toK, g_toC)) gSc += MsgAt(i)->ln; } gSeq = g_msgSeq; }   // a ler as antigas: nao salta
        int mx = gTot > gr ? gTot - gr : 0; if (gSc > mx) gSc = mx; if (gSc < 0) gSc = 0;
        int first = mx - gSc, acc = 0;
        if (!gTot) Text(dc, x + 8, yT, g_toK == 'P' ? "No messages yet" : "No messages", RGB(120, 126, 129));
        for (int i = 0; i < g_msgC; i++) {
            MsgRec *m = MsgAt(i); if (!MsgIn(*m, g_toK, g_toC)) continue; int a = acc, b = acc + m->ln; acc = b; if (b <= first || a >= first + gr) continue;
            int de = first > a ? first - a : 0, ate = b > first + gr ? m->ln - (b - first - gr) : m->ln, yy = yT + (a + de - first) * LH, nl = 0; const char *s = MsgLine(*m, nl);
            MsgWrap(dc, s, mw, de, ate, x + XM, yy, LH, m->bad ? BAD : m->unread ? NEW : m->own ? DIM : TXT);
            if (de == 0) {
                char h[8]; Pad(m->hm / 60, 2, h); Pad(m->hm % 60, 2, h + 2); h[4] = 0; Text(dc, x + 8, yy, h, HDR);
                if (!m->unread && !m->own && !m->bad) { SetTextColor(dc, WHO); TextOutA(dc, x + XM, yy, s, nl); }   // quem falou, a azul
            }
            char id[16]; scpy(id, "LGM:", 6); itos(g_msgSeq - (g_msgC - 1 - i), id + 4);
            AddScreenObject(41, id, mkrect(x + 5, yy, xs - 3, yy + (ate - de) * LH), false, m->kind == 'F' && !m->own ? "Select this aircraft and reply" : "");
        }
        MsgBar(dc, xs, yS, yB + 4, first);
        // caixa de escrever: diz sempre para quem vai
        const int ey = yB + 7; SelectObject(dc, f); SetBkMode(dc, TRANSPARENT);
        const bool fq = g_toK == 'F' || g_toK == 'I'; const int aw = fq ? 34 : 0; RECT eb = mkrect(x + 4, ey, x + W - 16 - aw, ey + EH); Fill(dc, eb, RGB(50, 56, 60)); Frame(dc, eb, RGB(134, 140, 144)); g_msgEd = eb;
        if (fq) {                                                        // ALL: para todos; clicar num aviao volta a ser para ele
            const RECT b = mkrect(eb.right + 2, ey, eb.right + aw, ey + EH); const bool on = !*RcOf(); Fill(dc, b, on ? RGB(134, 140, 144) : RGB(58, 64, 68)); Frame(dc, b, on ? UiBev() : RGB(104, 110, 114)); Text(dc, (b.left + b.right - TextW(dc, "ALL")) / 2, ey + 2, "ALL", on ? RGB(255, 255, 255) : RGB(176, 182, 186)); AddScreenObject(42, "LFR_G_ALL", b, false, "Write to everybody on the frequency");
        }
        if (g_cmdTxt[0]) { char to[24]; MsgTo(to); const int tw = TextW(dc, to); Text(dc, g_msgEd.left + 6, ey + 2, to, RGB(255, 255, 255)); const char *c = BarTail(dc, g_cmdTxt, g_msgEd.right - g_msgEd.left - 16 - tw); Text(dc, g_msgEd.left + 6 + tw, ey + 2, c, RGB(240, 225, 41)); int cw = TextW(dc, c) + tw; Line(dc, g_msgEd.left + 7 + cw, ey + 3, g_msgEd.left + 7 + cw, ey + EH - 3, RGB(240, 225, 41)); }   // linha de comandos
        else {                                                           // o indicativo a branco; a caixa de escrever abre a seguir a ele
            char d[64]; MsgHint(d); int k = slen(d); scpy(d + k, ": ", 4); const int X0 = g_msgEd.left + 6; Text(dc, X0, ey + 2, d, RGB(150, 156, 159)); const int dw = TextW(dc, d); const char *rc = fq ? RcOf() : g_toK == 'P' ? g_toC : "";
            if (*rc) Text(dc, X0 + TextW(dc, fq ? "To " : "Private to "), ey + 2, rc, RGB(255, 255, 255)); Text(dc, X0 + dw, ey + 2, "write here", RGB(120, 126, 129)); if (dw < g_msgEd.right - g_msgEd.left - 90) g_msgEd.left += dw + 4;
        }
        AddScreenObject(42, "LFR_G_ED", eb, false, "Write and press Enter");
        for (int i = 0; i < 3; i++) Line(dc, x + W - 4 - i * 4, y + H - 3, x + W - 2, y + H - 5 - i * 4, UiBev());
        AddScreenObject(43, "LFR_G_SIZE", mkrect(x + W - 14, y + H - 14, x + W, y + H), true, "Resize");
        SelectObject(dc, old); DeleteObject(f);
    }
    void MsgBar(HDC dc, int L, int T, int B, int first) {
        if (gTot > gr) UiScroll(dc, L, T, B, 9, first, gr, gTot); else { Fill(dc, mkrect(L, T, L + UI_SB, B), RGB(97, 97, 97)); UiSunk(dc, L, T, L + UI_SB, B); }
    }
    bool MsgOver(POINT c) { return gOn && c.x >= gRc.left && c.x < gRc.right && c.y >= gRc.top && c.y < gRc.bottom; }
    bool MsgWheel(POINT c, int d) {
        if (!MsgOver(c)) return false;
        gSc += d > 0 ? 3 : -3; if (gSc > gTot - gr) gSc = gTot - gr; if (gSc < 0) gSc = 0; RequestRefresh(); return true;
    }
    bool MsgMove(const char *id, POINT Pt, RECT Area, bool Released) {
        if (ieq(id, "LFR_G_TITLE")) { gx = Area.left; gy = Area.top; if (Released) { if (gx < 0) gx = 0; if (gy < 0) gy = 0; SaveInt("LFR_H_x", gx); SaveInt("LFR_H_y", gy); } }
        else if (ieq(id, "LFR_G_SIZE")) {
            int w = Area.right - gRc.left, r = (Area.bottom - gRc.top - (UI_TB + 2 + 6 + gTH + 6 + G_EH + 4) + G_LH / 2) / G_LH; gx = gRc.left; gy = gRc.top;
            gw = w < 240 ? 240 : w > 1400 ? 1400 : w; gr = r < 2 ? 2 : r > 40 ? 40 : r;
            if (Released) { SaveInt("LFR_H_w", gw); SaveInt("LFR_H_r", gr); SaveInt("LFR_H_x", gx); SaveInt("LFR_H_y", gy); }
        }
        else return false;
        RequestRefresh(); return true;
    }
    void MsgToList() {                                 // "+": privada nova (o aviao selecionado, quem falou na frequencia ou no ATC, ou escrever o indicativo)
        CPlugIn *pl = GetPlugIn(); pl->OpenPopupList(g_msgEd, "Private to", 1); char seen[8][16]; int n = 0;
        CFlightPlan as = pl->FlightPlanSelectASEL(); if (as.IsValid() && as.GetCallsign() && as.GetCallsign()[0]) { scpy(seen[n++], as.GetCallsign(), 16); pl->AddPopupListElement(seen[0], "", 7122, false, POPUP_ELEMENT_NO_CHECKBOX, false, false); }
        for (int i = g_msgC - 1; i >= 0 && n < 8; i--) {
            MsgRec *m = MsgAt(i); if (m->own || (m->kind != 'F' && m->kind != 'A' && m->kind != 'P')) continue; bool dup = !m->who[0]; for (int j = 0; j < n; j++) if (ieq(seen[j], m->who)) dup = true; if (dup) continue;
            scpy(seen[n++], m->who, 16); pl->AddPopupListElement(m->who, "", 7122, false, POPUP_ELEMENT_NO_CHECKBOX, false, false);
        }
        pl->AddPopupListElement("Other...", "", 7123, false, POPUP_ELEMENT_NO_CHECKBOX, false, true);
    }
    bool MsgClick(const char *id, int Button) {
        if (id[0] == 'L' && id[1] == 'W' && id[3] == '9') {
            int st = id[2] == 'U' ? 1 : id[2] == 'D' ? -1 : id[2] == 'u' ? gr - 1 : id[2] == 'd' ? 1 - gr : 0;
            gSc += st; if (gSc > gTot - gr) gSc = gTot - gr; if (gSc < 0) gSc = 0;
        }
        else if (ieq(id, "LFR_G_BG") || ieq(id, "LFR_G_TITLE") || ieq(id, "LFR_G_SIZE")) MsgRead(g_toK, g_toC);
        else if (ieq(id, "LFR_G_CLOSE")) { gOn = false; SaveInt("LFR_G_on", 0); }
        else if (ieq(id, "LFR_G_TF")) MsgOpen('F', "");
        else if (ieq(id, "LFR_G_TA")) MsgOpen('A', "");
        else if (ieq(id, "LFR_G_TI")) MsgOpen('I', "");
        else if (ieq(id, "LFR_G_TN")) MsgToList();
        else if (ieq(id, "LFR_G_PX")) MsgClose(g_toC);
        else if (istarts(id, "LGP:")) { int i = stoi(id + 4); if (i >= 0 && i < g_ptN) { if (Button == BUTTON_RIGHT) MsgClose(g_pt[i]); else MsgOpen('P', g_pt[i]); } }
        else if (ieq(id, "LFR_G_ALL")) { RcSet(""); MsgOpen('F', ""); }
        else if (ieq(id, "LFR_G_ED")) { MsgRead(g_toK, g_toC); MsgPop(GetPlugIn()); }
        else if (istarts(id, "LGM:")) {
            MsgRec *m = MsgAt(g_msgC - 1 - (g_msgSeq - stoi(id + 4))); MsgRead(g_toK, g_toC);
            if (m && Button == BUTTON_LEFT && m->kind == 'F' && !m->own) {   // responder a este aviao
                RcSet(m->who); RcSel(m->who); RequestRefresh(); MsgPop(GetPlugIn());
            }
        }
        else return false;
        RequestRefresh(); return true;
    }
