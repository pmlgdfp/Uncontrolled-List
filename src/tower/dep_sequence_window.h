    // ===================== DEP Sequence: a janela (tower/dep_sequence.h tem as regras). As calhas sao as mesmas da RWY Sequence, com o CLR por baixo da hora =====================
    bool kOn = false, pkTmp = false; int kx = 9000, ky = 0, pkOffs = 0, pkHid = 0;   // pkTmp = o ecra ainda era pequeno demais para lhe escolher o sitio
    int PkRows() { return g_pkR; }
    int PkH() { return Qk(SB_T) + 2 + g_pkR * Qk(SB_P) + 4; }
    bool PkIn(int x, int y) { return kOn && x >= kx && x < kx + SqW() && y >= ky && y < ky + PkH(); }
    int PkLine() { const int c = PkClr() - pkOffs; return ky + Qk(SB_T) + 2 + (c < 0 ? 0 : c > g_pkR ? g_pkR : c) * Qk(SB_P); }          // onde acabam as que ja tem autorizacao
    int PkRow(int y) { const int l = PkLine(), p = Qk(SB_P); return y < l ? pkOffs + (y - ky - Qk(SB_T) - 2 + p / 2) / p : (y - l - 3 + p / 2) / p + (PkClr() > pkOffs ? PkClr() : pkOffs); }
    void PkDrag(const char *cs, POINT Pt, bool rel) {                     // arrastar: na propria janela muda a ordem; em cima da RWY Sequence, faz push
        scpy(g_dragCs, cs, 12); g_dragX = Pt.x; g_dragY = Pt.y; g_dragScr = this; if (!rel) return; const int i = PkFind(cs); g_dragCs[0] = 0; g_dragScr = 0; if (i < 0) return; CPlugIn *pl = GetPlugIn();
        if (!(g_may & AR_PK)) {} else if (SqIn(Pt)) {
            if (!(g_may & AR_LO)) { RefreshAllLfr(); return; }
            Strip s; scpy(s.cs, cs, 12); scpy(s.box, g_pk[i].box, 4); scpy(s.stand, g_pk[i].stand, 8); s.still = s.pos = s.hold = GetTickCount(); s.act = true; if (!GsSay(pl, s.cs, "PUSH")) return; int sd, ix; if (SeqFind(s.cs, sd, ix)) return;
            Undismiss(s.cs); int k = (Pt.y - SqBelowTop()) / Qk(SB_P) + sqOff; if (Pt.y < SqBelowTop()) k = 0; PkDel(PkFind(s.cs)); SeqPut(1, k, s); SyMark();
        } else if (PkIn(Pt.x, Pt.y)) PkMove(i, PkRow(Pt.y));
        RefreshAllLfr();
    }
    void PkPlace() {                                                      // da primeira vez: ao lado da RWY Sequence, sem tapar nada; se nao couber, com menos linhas
        RECT ra = GetRadarArea(); if (ra.right - ra.left < 900 || ra.bottom - ra.top < 500) { if (!pkTmp) { pkTmp = true; const int x = sOn ? sx - SqW() - 6 : ra.left + 4; kx = x < ra.left ? ra.left : x; ky = sOn ? sy : GwTop(); g_pkR = 6; } return; }
        const POINT a = ConvertCoordFromPositionToPixel(P(THR10_LA, THR10_LO)), b = ConvertCoordFromPositionToPixel(P(THR28_LA, THR28_LO)); const DWORD now = Nz(GetTickCount());
        if (!gvAt || a.x != gvA.x || a.y != gvA.y || b.x != gvB.x || b.y != gvB.y) { gvA = a; gvB = b; gvAt = now; } if (now - gvAt < 1500) { RequestRefresh(); return; }
        GmScan(); GrWins(); gwN = 0; int ux, uy, x, y; ArSpot(ux, uy); if (tOn) GwPut(tx, ty, TM_W, SeqHeight()); if (aOn) GwPut(ux, uy, AR_W, SeqHeight()); if (sOn) GwPut(sx, sy, SqW(), SqH()); if (slOn) GwPut(slx, sly, 306, 240); if (pOn) GwPut(px, py, 170, 60);
        const int w = SqW(), ax = (sOn ? sx : tOn ? tx : ra.right) - w - 6, ay = sOn ? sy : tOn ? ty : GwTop(); bool f = false;
        if (sOn) for (int n = 12; n >= 5 && !f; n--) { g_pkR = n; const int h = PkH(); for (int d = 0; d <= 450 && !f; d += 2) for (int q = 0; q < 4 && !f; q++) { const int X = q & 2 ? sx + w + 5 : sx - w - 5, Y = q & 1 ? sy + d : sy - d; if (GwFree(X, Y, w, h)) { x = X; y = Y; f = true; } } }   // encostada a ela, com o maximo de linhas
        for (int ps = 0; ps < 2 && !f; ps++) for (g_pkR = 12; g_pkR >= 5; g_pkR--) { f = GwFind(w, PkH(), ax, ay, x, y) && (ps || (x > ax ? x - ax : ax - x) + (y > ay ? y - ay : ay - y) <= 450); if (f) break; }
        if (!f) { g_pkR = 6; x = ax; y = ay; } pkTmp = false; kx = x < ra.left ? ra.left : x; ky = y; SaveInt("LFR_K_x", kx); SaveInt("LFR_K_y", ky); SaveInt("LFR_K_n", g_pkR); RequestRefresh();
    }
    void PkApart() {                                                      // depois de mudar o tamanho: as janelas afastam-se, para nao se taparem
        const int w = SqW(), p = Qk(SB_P), hs = Qk(SB_T) + 3 + (g_sqA + g_sqB) * p + Qk(SB_R), hk = PkH(), ht = SeqHeight(); const auto ov = [](int a, int ha, int b, int hb) { return a < b + hb && b < a + ha; };
        if (sOn && tOn && ov(sy, hs, ty, ht)) { if (sx < tx && sx + w + 5 > tx) sx = tx - w - 5; else if (sx >= tx && tx + TM_W + 5 > sx) sx = tx + TM_W + 5; }
        if (kOn && kx < 9000 && tOn && ov(ky, hk, ty, ht)) { if (kx < tx && kx + w + 5 > tx) kx = tx - w - 5; else if (kx >= tx && tx + TM_W + 5 > kx) kx = tx + TM_W + 5; }
        if (kOn && kx < 9000 && sOn && ov(ky, hk, sy, hs)) { if (kx < sx && kx + w + 5 > sx) kx = sx - w - 5; else if (kx >= sx && sx + w + 5 > kx) kx = sx + w + 5; }
        if (sx < 0) sx = 0; if (kx < 0) kx = 0; SaveInt("LFR_S_x", sx); if (kOn && kx < 9000) SaveInt("LFR_K_x", kx);
    }
    void PkSize(RECT Area, bool rel) {                                    // puxar o canto: para o lado, o tamanho (das duas); para baixo, quantas calhas cabem
        const int k = (Area.right - kx) * 100 / SB_W; g_sqk = g_sqe = k < 70 ? 70 : k > 220 ? 220 : k; const int n = (Area.bottom - ky - Qk(SB_T) - 6 + Qk(SB_P) / 2) / Qk(SB_P); g_pkR = n < 3 ? 3 : n > 30 ? 30 : n; if (rel) { SaveInt("LFR_S_qk", g_sqk); SaveInt("LFR_K_n", g_pkR); PkApart(); } RefreshAllLfr();
    }
    void DrawPark(HDC dc) {
        const COLORREF BRD = RGB(250, 250, 250); const int x = kx, y = ky, W = SqW(), H = PkH(), p = Qk(SB_P), nc = PkClr(); SetBkMode(dc, TRANSPARENT);
        HFONT fT = Font(Qk(10), 400), fCs = Font(Qk(13), 700), fTx = Font(Qk(11), 400), fEw = Font(Qk(13), 700); HGDIOBJ old = SelectObject(dc, fT);
        Fill(dc, mkrect(x, y, x + W, y + H), RGB(170, 170, 170)); TitleBar(dc, x, y, W, "DEP Sequence", "LFR_K_TITLE", "LFR_K_CLOSE", BRD, RGB(65, 65, 65), Qk(SB_T));
        if (pkOffs > g_npk - g_pkR) pkOffs = g_npk - g_pkR; if (pkOffs < 0) pkOffs = 0; pkHid = g_npk - g_pkR - pkOffs; if (pkHid < 0) pkHid = 0; const bool dr = g_dragCs[0] && PkFind(g_dragCs) >= 0;
        for (int i = pkOffs, r = 0; i < g_npk && r < g_pkR; i++, r++) {
            Strip s; const Park &k = g_pk[i]; scpy(s.cs, k.cs, 12); scpy(s.box, k.box, 4); scpy(s.stand, k.stand, 8); SeqRow(dc, s, x, y + Qk(SB_T) + 2 + r * p + (i >= nc ? 3 : 0), dr && ieq(k.cs, g_dragCs), fCs, fTx, fEw, true);
        }
        if (nc && nc < g_npk) { const int l = PkLine(); Fill(dc, mkrect(x + 1, l, x + W - 1, l + 2), RGB(60, 60, 64)); }                              // separa as que ja tem autorizacao das outras
        if (pkHid + pkOffs) { char t[8] = "+"; itos(pkHid + pkOffs, t + 1); SelectObject(dc, fT); const int w = TextW(dc, t), x1 = x + W - Qk(16) - w; Text(dc, x1, y + (Qk(SB_T) - Qk(10)) / 2, t, RGB(200, 30, 30)); AddScreenObject(14, "PKP:", mkrect(x1 - 4, y, x + W - Qk(14), y + Qk(SB_T)), false, "Click: next strips"); }
        if (dr && PkIn(g_dragX, g_dragY)) { int k = PkRow(g_dragY); const int yy = k >= nc && g_dragY >= PkLine() ? PkLine() + 3 + (k - (nc > pkOffs ? nc : pkOffs)) * p - 1 : y + Qk(SB_T) + 2 + (k - pkOffs) * p - 1; Fill(dc, mkrect(x + 2, yy - 1, x + W - 2, yy + 1), RGB(255, 255, 255)); }   // onde a calha vai ficar
        Frame(dc, mkrect(x, y, x + W, y + H), BRD); SqGrip(dc, x + W, y + H, "LFR_K_SIZE"); SelectObject(dc, old); DeleteObject(fT); DeleteObject(fCs); DeleteObject(fTx); DeleteObject(fEw);
    }
    bool PkClick(const char *id, POINT Pt, RECT Area, int Button) {
        if (id[0] != 'P' || id[1] != 'K' || !id[2] || id[3] != ':') return false; CPlugIn *pl = GetPlugIn(); const char *cs = id + 4; if (id[2] == 'P') { pkOffs = pkHid ? pkOffs + g_pkR : 0; RequestRefresh(); return true; }
        if (id[2] == 'S' && Button == BUTTON_RIGHT) { if (g_may & AR_PK) { PkHide(cs); PkMark(); RefreshAllLfr(); } return true; } if (id[2] != 'S' && !(g_may & AR_PK)) return true; CFlightPlan f = pl->FlightPlanSelect(cs); if (!f.IsValid()) return true; pl->SetASELAircraft(f); RcPick(cs); const bool ts = GetModuleHandleA("TopSky.dll") != 0 && id[2] == 'A';
        const int fn = id[2] == 'K' ? TAG_ITEM_FUNCTION_SET_CLEARED_FLAG : id[2] == 'D' ? TAG_ITEM_FUNCTION_ASSIGNED_SID : id[2] == 'R' ? TAG_ITEM_FUNCTION_ASSIGNED_RUNWAY : id[2] == 'A' ? (ts ? 62 : TAG_ITEM_FUNCTION_SQUAWK_POPUP) : 0; if (fn) StartTagFunction(cs, NULL, 0, "", ts ? "TopSky plugin" : NULL, fn, Pt, Area); return true;
    }
