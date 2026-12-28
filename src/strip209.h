    // ===================== v209: a RWY Sequence com o tamanho e as cores de antes (v164) e tudo o que as fitas novas fazem =====================
    // Medidas em pontos (janela de 300, fita a fita 26); Qk() poe no tamanho escolhido.
    // Acima da linha: no ar. Na linha RWY 10/28 (amarela = livre, vermelha = ocupada): a pista, que cresce com as fitas que la estao. Abaixo: no chao, com todas as partidas que ja tem plano de voo.
    // Botoes: stand, SID, RWY, CFL, squawk e CLR nas partidas; stand, V (visual) e L (autorizado a aterrar) nas chegadas; a casa da letra em todas.
    enum { SB_W = 300, SB_T = 13, SB_P = 26, SB_R = 13 };                 // janela, barra de titulo, de fita a fita, linha da pista
    int sqOff = 0, sqHid = 0;                                             // em baixo: quantas ja passaram para cima (roda do rato) e quantas nao se veem
    int SqRows(int sec) { const int a = SqAir(); return sec == 0 ? a : sec == 1 ? g_na - a : g_nb; }
    int SqA() { const int d = g_nb + SqRows(1) - g_sqB; if (d <= 0) return g_sqA; int m = SqRows(0); if (m < 1) m = 1; if (m > g_sqA) m = g_sqA; return g_sqA - d > m ? g_sqA - d : m; }   // com muitas no chao, a linha sobe
    int SqTop(int sec) {                                                  // y (em pontos): 0 topo do espaco das fitas no ar, 1 linha RWY, 2 fitas na pista, 3 fim da pista, 4 fitas no chao, 5 fundo da janela
        int y = SB_T + 2; if (sec == 0) return y; if (sec == 5) return y + g_sqA * SB_P + 7 + g_sqB * SB_P + 1; y += SqA() * SB_P + 1; if (sec == 1) return y; y += SB_R; if (sec == 2) return y; y += SqRows(1) * SB_P + (SqRows(1) ? 1 : 0); return sec == 3 ? y : y + 2;
    }
    int SqH() { const int h = Qk(SqTop(5)), n = Qk(SqTop(4) + 2 * SB_P); int m = sqLim - sy; if (m < n) m = n; return h < m ? h : m; }   // se houver qualquer coisa por baixo, acaba antes
    int SqW() { return Qk(SB_W); }
    int SqFits() { const int n = (SqH() - Qk(SqTop(4)) + 2) / Qk(SB_P); return n < 1 ? 1 : n; }                                         // quantas cabem em baixo
    void SeqDrop(const char *cs, int py_) {                               // largar: pela linha onde esta o rato
        int sd, ix; if (!SeqFind(cs, sd, ix)) return; SqScale(); const int y = (py_ - sy) * 100 / g_sqe, a = SqAir(), s0 = sd ? 2 : g_above[ix].rwy ? 1 : 0, i0 = s0 == 1 ? ix - a : ix; int sec, k;
        if (y < SqTop(1)) { sec = 0; k = (s0 ? a : a - 1) - (SqTop(1) - y) / SB_P; }                              // no ar: conta-se da linha para cima
        else { sec = y < SqTop(3) ? 1 : 2; const int t = SqTop(sec == 1 ? 2 : 4); k = (y < t ? 0 : (y - t + SB_P / 2) / SB_P) + (sec == 2 ? sqOff : 0); if (s0 == sec && k > i0) k--; }
        if (k < 0) k = 0; if (k > SqRows(sec)) k = SqRows(sec); if (s0 == sec && k == i0) return; SqGo(cs, sec, k); if (SeqFind(cs, sd, ix) && sd) for (int i = 0; i <= ix; i++) g_below[i].hand = true;   // daqui para cima fica por esta ordem
        SyMark(); RwTick(GetPlugIn(), true);
    }
    void RefreshSeqScreens();
    void SqGrip(HDC dc, int r, int b, const char *id) {                   // canto para puxar: muda o tamanho
        for (int i = 1; i <= 3; i++) Line(dc, r - 1 - i * 4, b - 2, r - 1, b - 2 - i * 4, RGB(70, 70, 76));
        AddScreenObject(13, id, mkrect(r - 16, b - 16, r, b), true, "Drag: bigger / smaller");
    }
    bool sqFit; int sqLim = 9999;                                         // por arrumar (gfit202.h); ate onde pode ir para baixo
    void SqMax() { RECT ra = GetRadarArea(); const int h = ra.bottom - ra.top - 8; if (h > 300) while (g_sk > 80 && SeqHeight() > h) g_sk--; }
    bool SqIn(POINT c) { return sOn && c.x >= sx && c.x < sx + SqW() && c.y >= sy && c.y < sy + SqH(); }
    bool SqWheel(POINT c, int d) {                                        // roda em cima das fitas, quando nao cabem todas: andar na lista
        if (!SqIn(c) || (!sqHid && !sqOff)) return false; const int mx = g_nb - SqFits(), o = sqOff; sqOff += d > 0 ? -1 : 1; if (sqOff > mx) sqOff = mx; if (sqOff < 0) sqOff = 0; if (sqOff != o) RequestRefresh(); return true;
    }
    static int SqSec(const char *cs) { int sd, ix; return !SeqFind(cs, sd, ix) ? 0 : sd ? 2 : g_above[ix].rwy ? 1 : 0; }
    static int SqQnh() { const char *m = MetGet(g_apt); for (; *m; m++) if (*m == ' ' && (m[1] == 'Q' || m[1] == 'A') && m[2] >= '0' && m[2] <= '9' && m[3] >= '0' && m[3] <= '9' && m[4] >= '0' && m[4] <= '9' && m[5] >= '0' && m[5] <= '9') return stoi(m + 2); return 0; }
    bool ArrEta(const char *cs, char *out) { return SqArrEta(GetPlugIn(), cs, out); }
    void SqObj(char k, const char *cs, const RECT &r, const char *tip) { char id[20] = "SQ?:"; id[2] = k; scpy(id + 4, cs, 12); AddScreenObject(14, id, r, false, tip); }
    static void SqDash(HDC dc, int x, int y1, int y2) { for (int y = y1; y < y2; y += 4) Line(dc, x, y, x, y + 2 < y2 ? y + 2 : y2, RGB(160, 160, 160)); }   // separador tracejado, como na fita de papel
    static void SqLv(char *o, int ft, int ta) { int f = (ft + 50) / 100; if (f > 999) f = 999; const bool a = ft <= ta; int k = 0; if (a) o[k++] = 'A'; o[k++] = (char)('0' + f / 100); o[k++] = (char)('0' + f / 10 % 10); o[k++] = (char)('0' + f % 10); o[k] = 0; }   // 360, 060, A040
    struct Sq { HDC dc; HFONT t, c, x, e; };                              // letras: botoes, indicativo, texto, letra da caixa
    void SqBtn(const Sq &q, const RECT &b, const char *n, bool on) {      // botao pequeno: verde = ligado
        Fill(q.dc, b, on ? RGB(60, 214, 74) : RGB(220, 220, 212)); Frame(q.dc, b, on ? RGB(20, 120, 40) : RGB(110, 110, 110)); SelectObject(q.dc, q.t); Text(q.dc, (b.left + b.right - TextW(q.dc, n) + 1) / 2, b.top + (b.bottom - b.top - Qk(10)) / 2, n, on ? RGB(0, 0, 0) : RGB(70, 70, 70)); SelectObject(q.dc, q.x);
    }
    // uma fita: calha azul (partida) ou amarela (chegada), papel claro, indicativo grande e colunas. Uma casa sem valor mostra o nome dela a cinzento
    void SqStrip(const Sq &q, const Strip &s, int x, int y, bool obj, bool al) {
        const COLORREF INK = RGB(30, 30, 30), DIM = RGB(150, 150, 150), RAIL = al ? RGB(245, 32, 8) : s.arr ? RGB(232, 196, 58) : RGB(46, 84, 170), CSC = s.arr ? RGB(150, 98, 0) : RGB(0, 18, 153); HDC dc = q.dc; const int W = Qk(SB_W), h = Qk(SB_P) - 2;
        CPlugIn *pl = GetPlugIn(); CFlightPlan fp = pl->FlightPlanSelect(s.cs); const bool ok = fp.IsValid(); CFlightPlanData fd = fp.GetFlightPlanData(); CFlightPlanControllerAssignedData ad = fp.GetControllerAssignedData();
        Fill(dc, mkrect(x + 2, y, x + W - 2, y + h), RAIL); Fill(dc, mkrect(x + Qk(8), y + 1, x + W - 3, y + h - 1), obj ? RGB(238, 238, 232) : RGB(255, 255, 255)); const int px = x + Qk(10), l1 = y + 1, l2 = y + Qk(12) - 1; const char *tip = "Drag: move  |  Click: select  |  Right-click: remove"; char id[16] = "S:"; scpy(id + 2, s.cs, 12);
        SelectObject(dc, q.c); Text(dc, px, l1 - 1, s.cs, CSC); SelectObject(dc, q.x);
        const int C[6] = { px + Qk(70), px + Qk(106), px + Qk(160), px + Qk(193), px + Qk(227), x + W - Qk(20) }, b1 = y + 2, b2 = y + h - 2; for (int c : C) SqDash(dc, c - 2, b1, b2); const auto put = [&](int c, int l, const char *v, const char *nm) { Text(dc, C[c] + 1, l ? l2 : l1, *v ? v : nm, *v ? INK : DIM); };
        char t[16]; if (ok) { scpy(t, fd.GetAircraftFPType(), 9); int k = slen(t); const char w = fd.GetAircraftWtc(); if (w > ' ' && k < 12) { t[k++] = '/'; t[k++] = w; t[k] = 0; } Text(dc, px, l2, t, INK); put(0, 0, s.arr ? fd.GetOrigin() : fd.GetDestination(), ""); } put(0, 1, s.stand, "ST");
        const bool dep = ok && !s.arr; if (ok) {
            const char *pt = fd.GetPlanType(); scpy(t, ProcName(s.arr ? fd.GetStarName() : fd.GetSidName()), 8); put(1, 0, t, pt && upc(pt[0]) == 'V' ? "VFR" : s.arr ? "STAR" : "SID"); scpy(t, "RWY ", 6); scpy(t + 4, s.arr ? fd.GetArrivalRwy() : fd.GetDepartureRwy(), 4); put(1, 1, t[4] ? t : "", "RWY");
            const int ta = TransAlt(), cf = ad.GetClearedAltitude(), rf = fd.GetFinalAltitude(); if (rf > 2 && dep) { SqLv(t, rf, 0); put(2, 0, t, ""); } if (cf > 2) { SqLv(t, cf, ta); put(2, dep ? 1 : 0, t, ""); } else if (dep) put(2, 1, "", "CFL"); else if (cf == 1) put(2, 0, "CA", "");   // CA = autorizado para a aproximacao
            const char *sq = ad.GetSquawk(); put(3, 0, sq && *sq && !ieq(sq, "0000") ? sq : "", "SSR"); { const int v = SqQnh(); if (v) { itos(v, t); if (v < 1000) { t[0] = '0'; itos(v, t + 1); } } else t[0] = 0; put(3, 1, t, "QNH"); }
            if (dep) put(4, 0, fd.GetEstimatedDepartureTime(), ""); else { const char *e = EtaOf(s.cs); if (*e) scpy(t, e, 6); else if (!ArrEta(s.cs, t)) t[0] = 0; put(4, 0, t, ""); }
        }
        // CLR nas partidas; V e L nas chegadas
        const int u = C[4]; const RECT bk = mkrect(u + Qk(1), l2 + 1, u + Qk(39), y + h - 1), bv = mkrect(u + Qk(1), l2 + 1, u + Qk(19), y + h - 1), bl = mkrect(u + Qk(21), l2 + 1, u + Qk(39), y + h - 1);
        if (dep) SqBtn(q, bk, "CLR", fp.GetClearenceFlag()); else if (s.arr) { SqBtn(q, bv, "V", (s.fl & 1) || (ok && ad.GetClearedAltitude() == 2)); SqBtn(q, bl, "L", (s.fl & 2) != 0); }
        // caixa para escrever uma letra (E, W, L...)
        const int bx = C[5]; const RECT w = mkrect(bx, y + 3, bx + Qk(15), y + h - 3); const bool ed = g_bxCs[0] && ieq(g_bxCs, s.cs); if (ed) Fill(dc, w, RGB(255, 236, 60)); Frame(dc, w, RGB(110, 110, 110)); if (ed && !s.box[0]) Line(dc, bx + Qk(15) / 2, y + 6, bx + Qk(15) / 2, y + h - 6, RGB(0, 0, 0));
        if (s.box[0]) { SelectObject(dc, q.e); Text(dc, bx + (Qk(15) - TextW(dc, s.box)) / 2, y + Qk(4), s.box, CSC); SelectObject(dc, q.x); }
        if (!obj) return; const auto grab = [&](int a, int b, int c, int d) { AddScreenObject(10, id, mkrect(a, b, c, d), true, tip); }; const auto cell = [&](int c, int l) { return mkrect(C[c] - 2, l ? l2 : y, C[c + 1] - 2, l ? y + h : l2); };
        grab(x + 2, y, C[0] - 2, y + h); grab(C[0] - 2, y, C[1] - 2, l2); grab(C[4] - 2, y, bx - 2, l2);
        if (dep) { SqObj('D', s.cs, cell(1, 0), "Click: SID"); SqObj('R', s.cs, cell(1, 1), "Click: runway"); grab(C[2] - 2, y, C[3] - 2, l2); SqObj('C', s.cs, cell(2, 1), "Click: cleared level"); SqObj('A', s.cs, cell(3, 0), "Click: squawk"); grab(C[3] - 2, l2, C[4] - 2, y + h); SqObj('K', s.cs, cell(4, 1), "Click: clearance given (yes / no)"); }
        else { grab(C[1] - 2, y, C[4] - 2, y + h); SqObj('V', s.cs, mkrect(C[4] - 2, l2, bl.left - 1, y + h), "Visual approach"); SqObj('L', s.cs, mkrect(bl.left - 1, l2, bx - 2, y + h), "Cleared to land"); }
        scpy(id, "T:", 4); scpy(id + 2, s.cs, 12); AddScreenObject(12, id, cell(0, 1), false, "Click: stand (AUTO / choose)"); scpy(id, "W:", 4); scpy(id + 2, s.cs, 12); AddScreenObject(11, id, mkrect(bx - 2, y, x + W - 2, y + h), false, "Click, then type a letter (E, W, L...)  |  Right-click: clear");
    }
    void DrawSeq(HDC dc) {
        SqScale(); const COLORREF BG = RGB(170, 170, 170), BRD = RGB(250, 250, 250), RED = RGB(220, 30, 30), YEL = RGB(250, 222, 48), WHT = RGB(255, 255, 255); const int x = sx, y = sy, W = SqW(), H = SqH(), dk = SaveDC(dc); IntersectClipRect(dc, x, y, x + W, y + H); SetBkMode(dc, TRANSPARENT);
        Sq q; q.dc = dc; q.t = Font(Qk(10), 700); q.c = Font(Qk(13), 700); q.x = Font(Qk(11), 400); q.e = Font(Qk(13), 700); HFONT fT = Font(Qk(10), 400); HGDIOBJ old = SelectObject(dc, fT);
        Fill(dc, mkrect(x, y, x + W, y + H), BG); TitleBar(dc, x, y, W, "RWY Sequence", "LFR_S_TITLE", "LFR_S_CLOSE", BRD, RGB(65, 65, 65), Qk(SB_T));
        const bool dr = g_dragCs[0] && g_dragScr == this, al = g_rwWho[0] != 0, bl = al && GetTickCount() / 500 % 2; const int a = SqAir(), A = SqA(), ly = y + Qk(SqTop(1)), ty = ly + (Qk(SB_R) - Qk(10)) / 2 - 1; char t[24];
        int hid = 0; for (int i = a - 1, r = 1; i >= 0; i--, r++) { if (r > A) { hid++; continue; } SqStrip(q, g_above[i], x, ly - r * Qk(SB_P) + 1, true, bl && ieq(g_above[i].cs, g_rwWho)); }   // no ar: a ultima da lista fica junto a linha
        // a linha da pista: amarela livre, vermelha ocupada; as fitas que estao na pista ficam dentro dela
        { scpy(t, "RWY ", 8); int k = 4; for (int i = 0; i < 2; i++) { if (i && g_rwN[1][0]) t[k++] = '/'; for (const char *r = g_rwN[i]; *r && *r != ' ' && k < 20; r++) t[k++] = *r; } t[k] = 0; const bool red = al ? bl : g_rwOcc; const COLORREF c = red ? WHT : RGB(40, 36, 20);
          const int y3 = y + Qk(SqTop(3)); Fill(dc, mkrect(x + 1, ly, x + W - 1, y3), red ? RED : YEL); SelectObject(dc, q.t); Text(dc, x + (W - TextW(dc, t)) / 2, ty, t, c); if (al) Text(dc, x + Qk(10), ty, g_rwWho, red ? WHT : RGB(170, 0, 0));
          if (hid) { t[0] = '+'; itos(hid, t + 1); Text(dc, x + W - Qk(60) - TextW(dc, t), ty, t, c); }           // no ar, as que nao cabem
          AddScreenObject(14, "SQB:", mkrect(x + 1, ly, x + W - 1, y3), false, al ? "Click: seen (stops the sound)" : "Drop a strip here: runway occupied"); }
        for (int i = a, r = 0; i < g_na; i++, r++) SqStrip(q, g_above[i], x, y + Qk(SqTop(2)) + r * Qk(SB_P) + 1, true, bl && ieq(g_above[i].cs, g_rwWho));
        const int fit = SqFits(), y4 = y + Qk(SqTop(4)); if (sqOff > g_nb - fit) sqOff = g_nb - fit; if (sqOff < 0) sqOff = 0; sqHid = g_nb - fit - sqOff; if (sqHid < 0) sqHid = 0; for (int j = sqOff, r = 0; j < g_nb && r < fit; j++, r++) SqStrip(q, g_below[j], x, y4 + r * Qk(SB_P), true, bl && ieq(g_below[j].cs, g_rwWho));
        if (sqHid || sqOff) { const bool red = al ? bl : g_rwOcc; const COLORREF c = red ? WHT : RGB(40, 36, 20); const int n = sqHid ? sqHid : sqOff, rx = x + W - Qk(10), cy = ly + Qk(SB_R) / 2, m = Qk(3); t[0] = '+'; itos(n, t + 1); SelectObject(dc, q.t); Text(dc, rx - Qk(9) - TextW(dc, t), ty, t, c); for (int i = 0; i <= m; i++) Line(dc, rx - i, sqHid ? cy + m - i : cy - m + i, rx + i + 1, sqHid ? cy + m - i : cy - m + i, c); }   // ha mais em baixo (ou em cima): roda do rato
        if (dr) { int sd, ix; if (SeqFind(g_dragCs, sd, ix)) SqStrip(q, sd ? g_below[ix] : g_above[ix], x, g_dragY - Qk(SB_P) / 2, false, false); }   // a copia que segue o rato
        Frame(dc, mkrect(x, y, x + W, y + H), BRD); SqGrip(dc, x + W, y + H, "LFR_S_SIZE"); SelectObject(dc, old); DeleteObject(fT); DeleteObject(q.t); DeleteObject(q.c); DeleteObject(q.x); DeleteObject(q.e); RestoreDC(dc, dk);
    }
    bool SqClick(const char *id, POINT Pt, RECT Area, int Button) {
        if (id[0] != 'S' || id[1] != 'Q' || !id[2] || id[3] != ':') return false; CPlugIn *pl = GetPlugIn(); const char *cs = id + 4;
        if (id[2] == 'B') { if (g_rwWho[0]) RwMute(); RefreshSeqScreens(); return true; }
        const bool ts = GetModuleHandleA("TopSky.dll") != 0, tp = ts && (id[2] == 'C' || id[2] == 'A');            // CFL e squawk: os menus da Departure List; sem o TopSky, os do EuroScope
        const int fn = id[2] == 'K' ? TAG_ITEM_FUNCTION_SET_CLEARED_FLAG : id[2] == 'D' ? TAG_ITEM_FUNCTION_ASSIGNED_SID : id[2] == 'R' ? TAG_ITEM_FUNCTION_ASSIGNED_RUNWAY : id[2] == 'C' ? (ts ? 109 : TAG_ITEM_FUNCTION_TEMP_ALTITUDE_POPUP) : id[2] == 'A' ? (ts ? 62 : TAG_ITEM_FUNCTION_SQUAWK_POPUP) : 0;
        if (fn) { CFlightPlan f = pl->FlightPlanSelect(cs); if (f.IsValid()) { pl->SetASELAircraft(f); RcPick(cs); StartTagFunction(cs, NULL, 0, "", tp ? "TopSky plugin" : NULL, fn, Pt, Area); } return true; }
        int sd, ix; if ((id[2] == 'V' || id[2] == 'L') && SeqFind(cs, sd, ix)) { Strip &s = sd ? g_below[ix] : g_above[ix]; s.fl ^= id[2] == 'V' ? 1 : 2; SyMark(); RwTick(pl, true); RefreshSeqScreens(); } return true;
    }
