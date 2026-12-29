    // ===================== RWY Sequence como era: uma linha vermelha, em cima as chegadas (e as partidas que se arrastam para la), em baixo as partidas que ja fizeram push =====================
    // Medidas em pontos (janela de 264, de fita a fita 26); Qk() poe no tamanho escolhido.
    enum { SB_W = 264, SB_T = 13, SB_P = 26, SB_R = 14 };                 // janela, barra de titulo, de fita a fita, a vermelha (metade da altura das outras)
    int sqOff = 0, sqHid = 0;                                             // em baixo: quantas ja passaram para cima (roda do rato) e quantas nao se veem
    int SqA() { const int d = g_nb - g_sqB; if (d <= 0) return g_na <= g_sqA ? g_sqA : g_na < g_sqA - d ? g_na : g_sqA - d; const int m = g_na < 1 ? 1 : g_na > g_sqA ? g_sqA : g_na; return g_sqA - d > m ? g_sqA - d : m; }   // fitas acima da linha; quando as de baixo nao cabem, a linha sobe; quando as de cima nao cabem e em baixo ha lugar, desce
    int SqTop(int) { return SB_T + 2 + SqA() * SB_P + SB_R; }              // onde comecam as de baixo, em pontos
    int SqRed() { return sy + Qk(SB_T) + 2 + SqA() * Qk(SB_P); }          // a calha vermelha: metade da altura das outras
    int SqBelowTop() { return SqRed() + Qk(SB_R); }
    int SqH() { const int p = Qk(SB_P), h = Qk(SB_T) + 3 + (g_sqA + g_sqB) * p + Qk(SB_R), n = SqBelowTop() - sy + 2 * p + 1; int m = sqLim - sy; if (m < n) m = n; return h < m ? h : m; }   // se houver qualquer coisa por baixo, acaba antes
    int SqW() { return Qk(SB_W); }
    int SqFits() { const int n = (SqH() - (SqBelowTop() - sy)) / Qk(SB_P); return n < 1 ? 1 : n; }                                      // quantas cabem em baixo
    int SqGoes(int sd, int y) {                                          // largar aqui uma calha que esta em cima (0) ou em baixo (1): para onde vai; -1 = fica onde estava
        const int to = y < SqRed() + Qk(SB_R) / 2 && (g_may & AR_UP) ? 0 : 1; if (y < SqRed() + Qk(SB_R) / 2 && to && !sd) return -1;   // quem nao tem a pista nao poe nada acima da vermelha
        return sd == to ? (g_may & (to ? AR_LO : AR_UP) ? to : -1) : to ? (g_may & AR_DN ? 1 : -1) : 0;
    }
    void SeqDrop(const char *cs, int py_) {                               // largar: pela linha onde esta o rato
        int sd, ix; if (!SeqFind(cs, sd, ix)) return; SqScale(); const int red = SqRed(), low = SqBelowTop(), p = Qk(SB_P); const int go = SqGoes(sd, py_); if (go < 0) return; Strip s = SeqTake(sd, ix);
        if (!go) {
            int k = (red - py_) / p; if (k < 0) k = 0; CRadarTarget r = GetPlugIn()->RadarTargetSelect(cs); if (sd || !s.arr) s.rwy = SqStill(r); SqPutAt(g_na - k, s);   // v228: fica mesmo onde se largou (para tras de uma chegada tambem)
        } else { int k = (py_ - low) / p; if (k < 0) k = 0; s.rwy = s.seen = false; SeqPut(1, k + sqOff, s); }
        int s2, i2; if (SeqFind(cs, s2, i2) && (s2 != sd || i2 != ix)) SyMark(); if (!go) SqUpAll(GetPlugIn(), cs, sd != 0); else if (!s.arr && go != sd) SqSay(GetPlugIn(), cs, false);   // v227: LINE UP ou TAXI; v228: ou a espera da chegada
    }
    void RefreshSeqScreens();
    void SqGrip(HDC dc, int r, int b, const char *id) {                   // canto para puxar: muda o tamanho
        for (int i = 1; i <= 3; i++) Line(dc, r - 1 - i * 4, b - 2, r - 1, b - 2 - i * 4, RGB(70, 70, 76));
        AddScreenObject(13, id, mkrect(r - 16, b - 16, r, b), true, "Drag: bigger / smaller");
    }
    bool sqFit; int sqLim = 9999;                                         // por arrumar (tower/window_fit.h); ate onde pode ir para baixo
    void SqMax() { RECT ra = GetRadarArea(); const int h = ra.bottom - ra.top - 8; if (h > 300) while (g_sk > 80 && SeqHeight() > h) g_sk--; }
    bool SqIn(POINT c) { return sOn && c.x >= sx && c.x < sx + SqW() && c.y >= sy && c.y < sy + SqH(); }
    bool SqWheel(POINT c, int d) {                                        // roda em cima das fitas, quando nao cabem todas: andar na lista
        if (!SqIn(c) || (!sqHid && !sqOff)) return false; const int mx = g_nb - SqFits(), o = sqOff; sqOff += d > 0 ? -1 : 1; if (sqOff > mx) sqOff = mx; if (sqOff < 0) sqOff = 0; if (sqOff != o) RequestRefresh(); return true;
    }
    bool ArrEta(const char *cs, char *out) { return SqArrEta(GetPlugIn(), cs, out); }
    static void SqDash(HDC dc, int x, int y1, int y2) { for (int y = y1; y < y2; y += 4) Line(dc, x, y, x, y + 2 < y2 ? y + 2 : y2, RGB(160, 160, 160)); }   // separador tracejado, como na fita de papel
    void SeqRow(HDC dc, const Strip &s, int x, int y, bool drag, HFONT fCs, HFONT fTx, HFONT fEw, bool pk = false, int side = 0) {   // pk = na DEP Sequence; side = por cima (0) ou por baixo (1) da vermelha
        const COLORREF INK = RGB(30, 30, 30), CSC = s.arr ? RGB(150, 98, 0) : RGB(0, 18, 153); const int W = Qk(SB_W), h = Qk(SB_P) - 2, b1 = y + 2, b2 = y + h - 2;
        CFlightPlan fp = GetPlugIn()->FlightPlanSelect(s.cs); const bool ok = fp.IsValid(); CFlightPlanData fd = fp.GetFlightPlanData(); CFlightPlanControllerAssignedData ad = fp.GetControllerAssignedData();
        Fill(dc, mkrect(x + 2, y, x + W - 2, y + h), s.arr ? RGB(232, 196, 58) : RGB(46, 84, 170));                     // calha
        Fill(dc, mkrect(x + Qk(8), y + 1, x + W - 3, y + h - 1), drag ? RGB(255, 255, 255) : RGB(238, 238, 232));      // papel
        const int px = x + Qk(10), l1 = y + 1, l2 = y + Qk(12) - 1;
        // 1: indicativo e tipo
        SelectObject(dc, fCs); Text(dc, px, l1 - 1, s.cs, CSC); SelectObject(dc, fTx);
        char t[16]; scpy(t, ok ? fd.GetAircraftFPType() : "", 9); int k = slen(t); const char w = ok ? fd.GetAircraftWtc() : 0; if (w && k < 12) { t[k++] = '/'; t[k++] = w; t[k] = 0; } Text(dc, px, l2, t, INK);
        // 2: destino (partida) ou origem (chegada), stand
        const int c2 = px + Qk(70); SqDash(dc, c2 - 2, b1, b2); Text(dc, c2 + 1, l1, ok ? (s.arr ? fd.GetOrigin() : fd.GetDestination()) : "", INK); Text(dc, c2 + 1, l2, s.stand, INK);
        char id[20] = "T:"; scpy(id + 2, s.cs, 12); const bool es = !pk && (s.arr || SqEdit(side)), ds = !pk && !s.arr && SqEdit(side); if (es) AddScreenObject(12, id, mkrect(c2 - 2, l2, c2 + Qk(36) - 2, y + h), SqGrab(side), "Click: stand (AUTO / choose)");
        // 3: SID ou STAR, pista
        const int c3 = c2 + Qk(36); SqDash(dc, c3 - 2, b1, b2); t[0] = 0; if (ok) SdTxt(GetPlugIn(), fp, s.arr, t, true); TextFit(dc, c3 + 1, l1, t, INK, Qk(54) - 3); const bool vf = ok && VfIs(fp), dv = ds || (!pk && s.arr && vf && SqEdit(side)); const char *ts = vf ? "Click: circuit, point or text" : "Click: SID, RWY HDG, heading, direct or edit route";
        scpy(t, "RWY ", 6); scpy(t + 4, ok ? (s.arr ? fd.GetArrivalRwy() : fd.GetDepartureRwy()) : "", 4); if (t[4]) Text(dc, c3 + 1, l2, t, INK);
        // 4: nivel (RFL na partida, CFL na chegada; 1 e 2 querem dizer autorizado a aproximacao), squawk
        const int c4 = c3 + Qk(54); SqDash(dc, c4 - 2, b1, b2); t[0] = 0; const int alt = ok ? (s.arr ? ad.GetClearedAltitude() : fd.GetFinalAltitude()) : 0;
        if (alt > 2) { const int f = (alt + 50) / 100; t[0] = (char)('0' + f / 100 % 10); t[1] = (char)('0' + f / 10 % 10); t[2] = (char)('0' + f % 10); t[3] = 0; } Text(dc, c4 + 1, l1, t, INK); Text(dc, c4 + 1, l2, ok ? ad.GetSquawk() : "", INK);
        // 5: EOBT (partida) ou ETA (chegada). v221: com CTOT, aparece ele em vez do EOBT, com a cor da hora (CtotHue, tower/slots.h)
        const int c5 = c4 + Qk(33), rr = x + W - Qk(22); SqDash(dc, c5 - 2, b1, b2); char ct[8] = "C"; const bool hc = ok && !s.arr && CtotText(s.cs, ct + 1);
        if (hc) {
            static const COLORREF F[4] = { 0, RGB(60, 214, 74), RGB(255, 206, 40), RGB(226, 64, 48) }, B[4] = { 0, RGB(20, 120, 40), RGB(150, 104, 0), RGB(120, 20, 10) }; const int u = CtotHue(s.cs, pk);
            const RECT k = mkrect(c5 + 1, y + 1, rr - 1, l2 + 1); Fill(dc, k, F[u]); Frame(dc, k, B[u]); HFONT fK = Font(Qk(10), 700); SelectObject(dc, fK); Text(dc, (k.left + k.right - TextW(dc, ct) + 1) / 2, k.top + (k.bottom - k.top - Qk(10)) / 2, ct, u == 3 ? RGB(255, 255, 255) : RGB(0, 0, 0)); SelectObject(dc, fTx); DeleteObject(fK);
        } else if (ok && !s.arr) Text(dc, c5 + 1, l1, fd.GetEstimatedDepartureTime(), INK); else if (ok && ArrEta(s.cs, t)) Text(dc, c5 + 1, l1, t, INK);
        static char tc[120]; if (hc) { scpy(tc, "CTOT, take-off time.  EOBT ", 40); scpy(tc + slen(tc), fd.GetEstimatedDepartureTime(), 6); scpy(tc + slen(tc), pk ? "  |  Yellow: too early to push  |  Green: push now  |  Red: running out" : "  |  Yellow: too early  |  Green: on time  |  Red: running out", 80); }
         static char tr[130]; scpy(tr, "Click: flight plan  |  ", 40); if (ok) { const char *q = fd.GetRoute(); const int j = slen(tr); scpy(tr + j, q ? q : "", 100); if (q && slen(q) > 99) scpy(tr + j + 96, "...", 4); }   // o plano de voo e a rota
        id[0] = 'S'; const bool mine = pk ? (g_may & AR_PK) != 0 : SqGrab(side); const char *tip = SqTip(side);
        if (pk) {                                                         // SID, pista, squawk e CLR: clicar abre o mesmo menu da Departure List
            const RECT k = mkrect(c5 + 1, l2 + 1, rr - 1, y + h - 1); const bool on = ok && fp.GetClearenceFlag(); Fill(dc, k, on ? RGB(60, 214, 74) : RGB(220, 220, 212)); Frame(dc, k, on ? RGB(20, 120, 40) : RGB(110, 110, 110)); HFONT fK = Font(Qk(10), 700); SelectObject(dc, fK); Text(dc, (k.left + k.right - TextW(dc, "CLR") + 1) / 2, k.top + (k.bottom - k.top - Qk(10)) / 2, "CLR", on ? RGB(0, 0, 0) : RGB(70, 70, 70)); SelectObject(dc, fTx); DeleteObject(fK);
            scpy(id, "PKS:", 6); scpy(id + 4, s.cs, 12); tip = mine ? "Drag: move, or drop on RWY Sequence = push  |  Right-click: remove" : SqTip(1); AddScreenObject(10, id, mkrect(x + 2, y, c2 - 2, l2), mine, tip); AddScreenObject(10, id, mkrect(c2 - 2, l2, c3 - 2, y + h), mine, tip); AddScreenObject(10, id, mkrect(c4 - 2, y, hc ? c5 - 2 : rr, l2), mine, tip); if (hc) AddScreenObject(10, id, mkrect(c5 - 2, y, rr, l2), mine, tc);
            const auto cell = [&](char k, int a, int t, int b, int e, const char *n) { id[2] = k; AddScreenObject(14, id, mkrect(a, t, b, e), mine, mine ? n : tip); }; cell('D', c3 - 2, y, c4 - 2, l2, ts); id[2] = 'F'; AddScreenObject(14, id, mkrect(x + 2, l2, c2 - 2, y + h), mine, tr); AddScreenObject(14, id, mkrect(c2 - 2, y, c3 - 2, l2), mine, tr); cell('R', c3 - 2, l2, c4 - 2, y + h, "Click: runway"); cell('A', c4 - 2, l2, c5 - 2, y + h, "Click: squawk"); cell('K', c5 - 2, l2, rr, y + h, "Click: clearance given");
        } else { AddScreenObject(10, id, mkrect(x + 2, y, c2 - 2, l2), mine, tip); AddScreenObject(10, id, mkrect(c3 - 2, dv ? l2 : y, dv ? c4 - 2 : hc ? c5 - 2 : rr, y + h), mine, tip); if (dv) AddScreenObject(10, id, mkrect(c4 - 2, y, hc ? c5 - 2 : rr, y + h), mine, tip); if (hc) AddScreenObject(10, id, mkrect(c5 - 2, y, rr, y + h), mine, tc); if (!es) AddScreenObject(10, id, mkrect(c2 - 2, l2, c3 - 2, y + h), mine, tip);
            scpy(id, "SQF:", 6); scpy(id + 4, s.cs, 12); AddScreenObject(14, id, mkrect(x + 2, l2, c2 - 2, y + h), mine, tr); AddScreenObject(14, id, mkrect(c2 - 2, y, c3 - 2, l2), mine, tr); if (dv) { id[2] = 'D'; AddScreenObject(14, id, mkrect(c3 - 2, y, c4 - 2, l2), mine, ts); } }
        if (s.arr && !pk && g_sqVL) {                                     // chegada: V (visual) e L (autorizada a aterrar), com .LFRVL
            HFONT fK = Font(Qk(10), 700); SelectObject(dc, fK); for (int i = 0; i < 2; i++) { const RECT k = mkrect(c5 + Qk(i ? 20 : 1), l2 + 1, c5 + Qk(i ? 37 : 18), y + h - 1); const bool on = i ? SqLnd(s) : (s.fl & 1) || (ok && ad.GetClearedAltitude() == 2); const char *n = i ? "L" : "V"; Fill(dc, k, on ? RGB(60, 214, 74) : RGB(220, 220, 212)); Frame(dc, k, on ? RGB(20, 120, 40) : RGB(110, 110, 110)); Text(dc, (k.left + k.right - TextW(dc, n) + 1) / 2, k.top + (k.bottom - k.top - Qk(10)) / 2, n, on ? RGB(0, 0, 0) : RGB(70, 70, 70));
                scpy(id, i ? "SQL:" : "SQV:", 6); scpy(id + 4, s.cs, 12); AddScreenObject(14, id, mkrect(c5 + (i ? Qk(19) : -2), l2, i ? rr : c5 + Qk(19), y + h), false, i ? "Cleared to land" : "Visual approach"); } SelectObject(dc, fTx); DeleteObject(fK);
        }
        int bh = -1; if (!s.arr && !pk && !side && ok) for (int i = 0; i < g_na; i++) if (&s == &g_above[i]) bh = SqBhOf(GetPlugIn(), i, false);
        if (bh >= 0) {                                                    // v228: line up behind: a espera de que a chegada passe
            const RECT k = mkrect(c5 + 1, l2 + 1, rr - 1, y + h - 1); Fill(dc, k, RGB(255, 206, 40)); Frame(dc, k, RGB(150, 104, 0)); HFONT fK = Font(Qk(10), 700); SelectObject(dc, fK); const int w = TextW(dc, "BEHIND"), mw = k.right - k.left - 2; TextFit(dc, w < mw ? (k.left + k.right - w + 1) / 2 : k.left + 1, k.top + (k.bottom - k.top - Qk(10)) / 2, "BEHIND", RGB(0, 0, 0), mw); SelectObject(dc, fTx); DeleteObject(fK);
            static char tb[90]; scpy(tb, "Line up behind ", 20); scpy(tb + slen(tb), g_above[bh].cs, 12); scpy(tb + slen(tb), g_above[bh].arr ? ": LINE UP by itself once it has landed and passed" : ": LINE UP by itself once it is taking off", 60); id[0] = 'S'; id[1] = ':'; scpy(id + 2, s.cs, 12); AddScreenObject(10, id, mkrect(c5 - 2, l2, rr, y + h), mine, tb);
        }
        if (!s.arr && !pk && !side && bh < 0 && SqTof()) {                          // v227: partida por cima da vermelha: T/O = autorizada a descolar (estado TAKE OFF)
            const RECT k = mkrect(c5 + 1, l2 + 1, rr - 1, y + h - 1); const bool on = ok && SqTk(fp); Fill(dc, k, on ? RGB(60, 214, 74) : RGB(220, 220, 212)); Frame(dc, k, on ? RGB(20, 120, 40) : RGB(110, 110, 110)); HFONT fK = Font(Qk(10), 700); SelectObject(dc, fK); Text(dc, (k.left + k.right - TextW(dc, "T/O") + 1) / 2, k.top + (k.bottom - k.top - Qk(10)) / 2, "T/O", on ? RGB(0, 0, 0) : RGB(70, 70, 70)); SelectObject(dc, fTx); DeleteObject(fK);
            scpy(id, "SQT:", 6); scpy(id + 4, s.cs, 12); AddScreenObject(14, id, mkrect(c5 - 2, l2, rr, y + h), mine, SqEdit(side) ? "Click: cleared for take-off" : tip);
        }
        // caixa para escrever uma letra (E, W, L...)
        const int bx = x + W - Qk(20); SqDash(dc, bx - 2, b1, b2); const RECT b = mkrect(bx, y + 3, bx + Qk(15), y + h - 3); const bool ed = g_bxCs[0] && ieq(g_bxCs, s.cs);
        if (ed) Fill(dc, b, RGB(255, 236, 60)); Frame(dc, b, RGB(110, 110, 110)); if (ed && !s.box[0]) Line(dc, bx + Qk(15) / 2, y + 6, bx + Qk(15) / 2, y + h - 6, RGB(0, 0, 0));
        if (s.box[0]) { SelectObject(dc, fEw); Text(dc, bx + (Qk(15) - TextW(dc, s.box)) / 2, y + Qk(4), s.box, CSC); SelectObject(dc, fTx); }
        scpy(id, "W:", 4); scpy(id + 2, s.cs, 12); AddScreenObject(11, id, mkrect(bx - 1, y, x + W - 2, y + h), false, (pk ? mine : SqEdit(side)) ? "Click, then type a letter (E, W, L...)  |  Right-click: clear" : tip);
    }
    void DrawSeq(HDC dc) {
        SqScale(); const COLORREF BRD = RGB(250, 250, 250); const int x = sx, y = sy, W = SqW(), H = SqH(), p = Qk(SB_P), red = SqRed(), belowTop = SqBelowTop(), A = SqA(); SetBkMode(dc, TRANSPARENT);
        HFONT fT = Font(Qk(10), 400), fCs = Font(Qk(13), 700), fTx = Font(Qk(11), 400), fEw = Font(Qk(13), 700); HGDIOBJ old = SelectObject(dc, fT); const bool dr = g_dragCs[0] && g_dragScr == this;
        Fill(dc, mkrect(x, y, x + W, y + H), RGB(170, 170, 170)); TitleBar(dc, x, y, W, "RWY Sequence", "LFR_S_TITLE", "LFR_S_CLOSE", BRD, RGB(65, 65, 65), Qk(SB_T));
        Fill(dc, mkrect(x + 2, red, x + W - 2, red + Qk(SB_R) - 2), RGB(220, 30, 30));                                         // a pista: uma calha toda vermelha
        for (int i = g_na - 1, r = 0; i >= 0; i--, r++) {                 // acima: o ultimo da lista fica junto a linha
            if (r >= A) break;
            SeqRow(dc, g_above[i], x, red - (r + 1) * p, dr && ieq(g_above[i].cs, g_dragCs), fCs, fTx, fEw);
        }
        const int fit = SqFits(); if (sqOff > g_nb - fit) sqOff = g_nb - fit; if (sqOff < 0) sqOff = 0; sqHid = g_nb - fit - sqOff; if (sqHid < 0) sqHid = 0;
        for (int j = sqOff, r = 0; j < g_nb && r < fit; j++, r++) SeqRow(dc, g_below[j], x, belowTop + r * p, dr && ieq(g_below[j].cs, g_dragCs), fCs, fTx, fEw, false, 1);
        { const int n = sqHid + sqOff + (g_na > A ? g_na - A : 0); if (n) { char t[8] = "+"; itos(n, t + 1); SelectObject(dc, fT); const int w = TextW(dc, t), tx1 = x + W - Qk(16) - w; Text(dc, tx1, y + (Qk(SB_T) - Qk(10)) / 2, t, RGB(200, 30, 30)); if (sqHid || sqOff) AddScreenObject(14, "SQP:", mkrect(tx1 - 4, y, x + W - Qk(14), y + Qk(SB_T)), false, "Click: next strips"); } }   // quantas nao se veem
        if (dr && (PkFind(g_dragCs) < 0 || SqIn(POINT{ g_dragX, g_dragY }))) {   // onde a fita vai ficar
            int yy = g_dragY, s1, i1; const bool pk = PkFind(g_dragCs) >= 0; const int go = pk ? (g_may & AR_LO ? 1 : -1) : SeqFind(g_dragCs, s1, i1) ? SqGoes(s1, yy) : -1; if (go == 1 && yy < belowTop) yy = belowTop; if (go < 0) yy = -9000; else if (!go) { int k = (red - yy) / p; if (k > g_na) k = g_na; if (k < 0) k = 0; yy = red - (k ? k * p : 0) - 1; } else { int k = (yy - belowTop) / p; if (k < 0) k = 0; yy = belowTop + k * p - 1; }
            if (yy > -5000) Fill(dc, mkrect(x + 2, yy - 1, x + W - 2, yy + 1), RGB(255, 255, 255));
        }
        Frame(dc, mkrect(x, y, x + W, y + H), BRD); SqGrip(dc, x + W, y + H, "LFR_S_SIZE"); SelectObject(dc, old); DeleteObject(fT); DeleteObject(fCs); DeleteObject(fTx); DeleteObject(fEw);
    }
    void SdOpen(const char *cs, POINT Pt, RECT Area, bool sid) {           // SID (lista) ou destino (plano de voo) de uma calha
        CPlugIn *pl = GetPlugIn(); CFlightPlan f = pl->FlightPlanSelect(cs); if (!f.IsValid()) return; pl->SetASELAircraft(f); RcPick(cs); scpy(g_apCs, cs, 12); g_apScr = this; g_apPt = Pt; if (sid) SdMenu(pl, Area, cs); else ApFpl();
    }
    void SqKill(const char *cs) {                                         // tirar a fita
        int sd, ix; if (!SeqFind(cs, sd, ix) || !SqEdit(sd)) return; char c[12]; scpy(c, cs, 12); CFlightPlan f = GetPlugIn()->FlightPlanSelect(c); SeqTake(sd, ix); DoDismiss(c, f.IsValid() ? f.GetGroundState() : "", true); SyMark();
    }
    bool SqClick(const char *id, POINT Pt, RECT Area, int Button) {
        if (id[0] != 'S' || id[1] != 'Q' || !id[2] || id[3] != ':') return false; int sd, ix;
        if (id[2] == 'D' || id[2] == 'F') { if (Button == BUTTON_RIGHT) SqKill(id + 4); else SdOpen(id + 4, Pt, Area, id[2] == 'D'); return true; }
        if (id[2] == 'T') { if (SeqFind(id + 4, sd, ix) && !sd && SqEdit(0)) { SqTo(GetPlugIn(), id + 4); RefreshSeqScreens(); } return true; }
        if (id[2] == 'P') { sqOff = sqHid ? sqOff + SqFits() : 0; RequestRefresh(); }                       // "+4": mostra as seguintes; no fim, volta ao principio
        else if (SeqFind(id + 4, sd, ix) && SqEdit(sd)) { Strip &s = sd ? g_below[ix] : g_above[ix]; if (id[2] == 'V') s.fl ^= 1; else if (SqLnd(s)) { s.fl &= ~2; if (s.box[0] == 'L') s.box[0] = 0; } else s.fl |= 2; SyMark(); RefreshSeqScreens(); }
        return true;
    }
