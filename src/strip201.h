    // Tudo em pontos do ecra real (fita de 728 x 52); Qk() poe no tamanho escolhido. Letras: font_sq.h
    enum { SB_W = 740, SB_T = 16, SB_P = 53, SB_X = 6 };                  // janela, barra de titulo, de fita a fita, margem
    static COLORREF CqBg() { return RGB(202, 196, 225); } static COLORREF CqInk() { return RGB(25, 20, 35); } static COLORREF CqDk() { return RGB(120, 112, 150); } static COLORREF CqLt() { return RGB(235, 230, 250); }
    int SqRows(int sec) { const int a = SqAir(); return sec == 0 ? a : sec == 1 ? g_na - a : g_nb; }
    int SqTop(int sec) {                                                  // y (em pontos) onde comeca cada parte: 0 fitas no ar, 1 barra da pista, 2 fitas da pista, 3 titulo On Ground, 4 fitas no chao, 5 fim
        int y = SB_T + 4 + 26; if (sec == 0) return y; y += SqRows(0) * SB_P + 1; if (sec == 1) return y; y += 26; if (sec == 2) return y; y += SqRows(1) * SB_P; if (sec == 3) return y; y += 26; if (sec == 4) return y; return y + g_nb * SB_P + 8;
    }
    int SqMaxH() { const int h = sqLim - sy; return h < Qk(160) ? Qk(160) : h; }
    int SqH() { const int h = Qk(SqTop(5)), m = SqMaxH(); return h < m ? h : m; }
    int SqW() { return Qk(SB_W); }
    void SeqDrop(const char *cs, int py_) {                               // largar: pela linha onde esta o rato
        int sd, ix; if (!SeqFind(cs, sd, ix)) return; const bool r0 = !sd && g_above[ix].rwy; SqScale(); const int y = (py_ - sy) * 100 / g_sqe; int sec, k;
        if (y < SqTop(1)) { sec = 0; k = (y - SqTop(0) + SB_P / 2) / SB_P; } else if (y < SqTop(3)) { sec = 1; k = y < SqTop(2) ? 0 : (y - SqTop(2) + SB_P / 2) / SB_P; } else { sec = 2; k = (y - SqTop(4) + SB_P / 2) / SB_P; } if (k < 0) k = 0;
        const int s0 = sd ? 2 : r0 ? 1 : 0, i0 = s0 == 1 ? ix - SqAir() : ix; if (s0 == sec && k > i0) k--; if (k > SqRows(sec)) k = SqRows(sec); if (s0 == sec && k == i0) return; SqGo(cs, sec, k); SyMark(); RwTick(GetPlugIn(), true);
    }
    void RefreshSeqScreens();
    void SqGrip(HDC dc, int r, int b, const char *id) {                   // canto para puxar: muda o tamanho
        for (int i = 1; i <= 3; i++) Line(dc, r - 1 - i * 4, b - 2, r - 1, b - 2 - i * 4, RGB(70, 70, 76));
        AddScreenObject(13, id, mkrect(r - 16, b - 16, r, b), true, "Drag: bigger / smaller");
    }
    bool sqFit; int sqLim = 9999;                                         // por arrumar (gfit202.h); ate onde podem ir para baixo
    void SqMax() { RECT ra = GetRadarArea(); const int h = ra.bottom - ra.top - 8; if (h > 300) while (g_sk > 80 && SeqHeight() > h) g_sk--; }
    struct Sq { HDC dc; int x, y; HFONT s, m, b; };                       // onde se desenha a fita, e as tres letras
    static RECT QR(const Sq &q, int u, int v, int w, int h) { return mkrect(q.x + Qk(u), q.y + Qk(v), q.x + Qk(u + w), q.y + Qk(v + h)); }
    static void QF(const Sq &q, int u, int v, int w, int h, COLORREF c) { RECT r = QR(q, u, v, w, h); if (r.right <= r.left) r.right = r.left + 1; if (r.bottom <= r.top) r.bottom = r.top + 1; Fill(q.dc, r, c); }
    static void QT(const Sq &q, HFONT f, int u, int v, const char *t, COLORREF c) { if (!t || !*t) return; SelectObject(q.dc, f); Text(q.dc, q.x + Qk(u), q.y + Qk(v), t, c); }
    static void QC(const Sq &q, HFONT f, int u, int w, int v, const char *t, COLORREF c) { if (!t || !*t) return; SelectObject(q.dc, f); Text(q.dc, q.x + (Qk(u) + Qk(u + w) - TextW(q.dc, t)) / 2, q.y + Qk(v), t, c); }   // ao meio
    static void QE(const Sq &q, HFONT f, int u, int v, const char *t, COLORREF c) { if (!t || !*t) return; SelectObject(q.dc, f); Text(q.dc, q.x + Qk(u) - TextW(q.dc, t), q.y + Qk(v), t, c); }                  // encostado a direita
    // quadrado: o nome (RW, ST, QNH...) enquanto nao ha valor; depois o valor. Se nao couber, as letras juntam-se
    static void QB(const Sq &q, int u, int v, int w, const char *t, COLORREF c, int fill = -1) {
        const RECT r = QR(q, u, v, w, 13); if (fill >= 0) Fill(q.dc, r, (COLORREF)fill); Frame(q.dc, r, c); SelectObject(q.dc, q.s); int e = 0; while (e > -3 && TextW(q.dc, t) > r.right - r.left - 2) SetTextCharacterExtra(q.dc, --e);
        const int tw = TextW(q.dc, t); Text(q.dc, (r.left + r.right - tw + 1) / 2, q.y + Qk(v + 3), t, c); if (e) SetTextCharacterExtra(q.dc, 0);
    }
    static void QArrow(const Sq &q, int u, int v, bool up, COLORREF c) {  // seta de 12 x 12
        static const char *const R[12] = { ".....##.....", ".....##.....", ".....##.....", ".....##.....", ".....##.....", "##...##...##", ".##..##..##.", "..########..", "...######...", "....####....", "....####....", ".....##....." };
        for (int i = 0; i < 12; i++) { const char *r = R[up ? 11 - i : i]; for (int a = 0; a < 12;) { if (r[a] != '#') { a++; continue; } int b = a; while (b < 12 && r[b] == '#') b++; QF(q, u + a, v + i, b - a, 1, c); a = b; } }
    }
    static int SqQnh() { const char *m = MetGet(g_apt); for (; *m; m++) if (*m == ' ' && (m[1] == 'Q' || m[1] == 'A') && m[2] >= '0' && m[2] <= '9' && m[3] >= '0' && m[3] <= '9' && m[4] >= '0' && m[4] <= '9' && m[5] >= '0' && m[5] <= '9') return stoi(m + 2); return 0; }
    void SqObj(const Sq &q, char k, const char *cs, int u, int v, int w, int h, const char *tip) { char id[20] = "SQ?:"; id[2] = k; scpy(id + 4, cs, 12); AddScreenObject(14, id, QR(q, u, v, w, h), false, tip); }
    void SqStrip(const Sq &q, const Strip &s, bool obj, bool al) {
        const COLORREF BG = CqBg(), CELL = RGB(214, 208, 238), SHD = RGB(116, 108, 144), INK = CqInk(), DIS = RGB(140, 131, 168), BLU = RGB(58, 158, 250), GRN = RGB(60, 214, 74), TEA = RGB(100, 170, 160), BEI = RGB(250, 250, 216), YEL = RGB(240, 236, 92), VLC = RGB(176, 240, 212);
        CPlugIn *pl = GetPlugIn(); CFlightPlan fp = pl->FlightPlanSelect(s.cs); const bool ok = fp.IsValid() && !s.veh; CFlightPlanData fd = fp.GetFlightPlanData(); CFlightPlanControllerAssignedData ad = fp.GetControllerAssignedData();
        const bool loc = ok && ieq(fd.GetOrigin(), g_apt) && ieq(fd.GetDestination(), g_apt), L = s.veh ? false : loc || !s.arr, R = s.veh ? false : loc || s.arr; const COLORREF top = al ? RGB(245, 32, 8) : s.veh ? GRN : s.arr ? TEA : BLU, left = al ? top : s.veh ? GRN : s.arr ? BEI : BLU, act = loc ? YEL : s.arr ? BEI : BLU;
        // moldura, papel e riscas entre as casas
        QF(q, 0, 0, 728, 52, CELL); QF(q, 0, 0, 728, 3, top); QF(q, 0, 3, 3, 46, left); QF(q, 0, 49, 728, 3, SHD); QF(q, 725, 3, 3, 49, SHD);
        if (obj) {                                                        // a fita toda arrasta-se, menos onde se clica (stand, CLR, letras, V e L)
            char id[16] = "S:"; scpy(id + 2, s.cs, 12); const char *tip = s.veh ? "Drag: move  |  Right-click: remove" : "Drag: move  |  Click: select  |  Right-click: remove";
            const short Z[9][4] = { { 0, 0, 240, 52 }, { 240, (short)(L ? 26 : 0), 30, 52 }, { 270, 0, 16, 52 }, { 286, (short)(L ? 26 : 0), 32, 52 }, { 318, 0, 16, 52 }, { 384, 0, 277, 52 }, { 661, (short)(R ? 26 : 0), 30, 52 }, { 691, (short)(R ? 21 : 0), 22, 52 }, { 713, 0, 15, 52 } };
            if (s.veh || !ok) AddScreenObject(10, id, QR(q, 0, 0, 728, 52), true, tip); else for (const short *z : Z) AddScreenObject(10, id, QR(q, z[0], z[1], z[2], 52 - z[1]), true, tip);
        }
        if (s.veh) {
            for (int i = 0; i < 2; i++) { QF(q, i ? 218 : 160, 3, 1, 46, GRN); QF(q, i ? 219 : 161, 3, 1, 46, CqLt()); }
            QT(q, q.s, 62, 5, "VEHICLE", INK); QT(q, q.b, 5, 21, s.cs, INK); QT(q, q.m, 223, 11, s.txt, INK); return;
        }
        QF(q, 219, 3, 114, 46, L ? act : BG); QF(q, 640, 3, 51, 46, R ? act : BG); if (R) QF(q, 487, 3, 50, 46, act);
        static const short SEP[11] = { 160, 218, 270, 333, 384, 435, 486, 537, 588, 639, 691 };
        for (int i = 0; i < 11; i++) { if (SEP[i] == 270) continue; QF(q, SEP[i], 3, 1, 46, s.arr ? CqDk() : BLU); QF(q, SEP[i] + 1, 3, 1, 46, SEP[i] == 218 && L ? act : SEP[i] == 639 && R ? act : CqLt()); }
        QF(q, 270, 3, 1, 46, !L ? CqDk() : loc ? RGB(150, 146, 50) : s.arr ? CqDk() : RGB(38, 104, 176)); if (!L) QF(q, 271, 3, 1, 46, CqLt());
        // voo
        char t[24]; int k; const int ta = TransAlt(); QT(q, q.b, 6, 21, s.cs, INK); if (!ok) return;
        QT(q, q.s, 8, 5, fd.GetOrigin(), INK); QT(q, q.s, 8, 39, fd.GetDestination(), INK);
        bool ex = false, eg = false, ew = fd.IsRvsm(); { const char *a = fd.GetAircraftInfo(), *e = a; for (; *e && *e != '-'; e++) {} for (; *e && *e != '/'; e++) { if (*e == 'X') ex = true; else if (*e == 'G') eg = true; else if (*e == 'W') ew = true; } }
        if (ew) { Fill(q.dc, QR(q, 44, 4, 10, 12), CqLt()); QT(q, q.s, 45, 5, "W", INK); QT(q, q.s, 80, 5, "W", INK); } if (ex) QT(q, q.s, 56, 5, "X", INK); if (eg) QT(q, q.s, 72, 5, "G", INK);
        scpy(t, fd.GetAircraftFPType(), 6); k = slen(t); const char w = fd.GetAircraftWtc(); if (w > ' ') { t[k++] = '/'; t[k++] = w; t[k] = 0; } QT(q, q.s, 109, 5, t, INK); QT(q, q.s, 109, 22, ad.GetSquawk(), INK);
        { int v = fd.GetTrueAirspeed(); if (v > 0) { if (v > 9999) v = 9999; t[0] = 'N'; for (int i = 4; i > 0; i--) { t[i] = (char)('0' + v % 10); v /= 10; } t[5] = 0; QT(q, q.s, 109, 39, t, INK); } }
        CRadarTarget rt = pl->RadarTargetSelect(s.cs); const bool pos = rt.IsValid() && rt.GetPosition().IsValid(); const int cfl = ad.GetClearedAltitude(), rfl = fd.GetFinalAltitude(); const bool down = s.arr && SqSec(s.cs) != 2;
        if (pos) { CRadarTargetPositionData p = rt.GetPosition(); const int al2 = p.GetPressureAltitude(); if (al2 - g_elev < 150 && p.GetReportedGS() < 60) scpy(t, "F000", 6); else SqLv(t, al2 <= ta ? al2 : p.GetFlightLevel(), ta); } else scpy(t, s.arr ? "" : "F000", 6); QT(q, q.s, 166, 5, t, INK); QArrow(q, 203, 4, !s.arr, INK);
        if (s.arr && (cfl == 1 || cfl == 2 || (s.fl & 2) || !down)) scpy(t, "F000", 6); else { const int v = cfl > 2 ? cfl : ad.GetFinalAltitude() > 0 ? ad.GetFinalAltitude() : rfl; if (v > 0) SqLv(t, v, ta); else t[0] = 0; } QT(q, q.b, 164, 21, t, INK);
        if (!s.arr && rfl > 0) { SqLv(t, rfl, ta); QT(q, q.s, 166, 39, t, INK); }
        // quadrados: RW, ST e QNH (partida a esquerda, chegada a direita); CLR e SID
        char qn[8] = "QNH", rd[8], ra[8], sid[10]; { const int v = SqQnh(); if (v) itos(v, qn); } scpy(rd, fd.GetDepartureRwy(), 5); scpy(ra, fd.GetArrivalRwy(), 5); scpy(sid, ProcName(fd.GetSidName()), 9);
        const COLORREF cl = L ? INK : DIS, cr = R ? INK : DIS; const char *dq = slen(qn) == 3 ? "QNH" : qn; const bool clr = fp.GetClearenceFlag();
        QB(q, 220, 11, 20, L && rd[0] ? rd : "RW", cl); QB(q, 241, 11, 28, L && s.stand[0] ? s.stand : "ST", cl); QB(q, 226, 30, 36, L ? dq : "QNH", cl); QB(q, 288, 11, 28, "CLR", cl, L && clr ? (int)BEI : -1); QB(q, 271, 30, 60, L && sid[0] ? sid : "SID", cl);
        QB(q, 641, 11, 20, R && ra[0] ? ra : "RW", cr); QB(q, 662, 11, 28, R && s.stand[0] ? s.stand : "ST", cr); QB(q, 647, 30, 36, R ? dq : "QNH", cr);
        // casas livres: as letras escritas a mao na primeira
        const bool ed = g_bxCs[0] && ieq(g_bxCs, s.cs); if (ed) { QF(q, 335, 3, 49, 46, RGB(255, 236, 60)); if (!s.box[0]) QF(q, 359, 19, 1, 17, INK); } if (s.box[0]) QC(q, q.b, 334, 50, 20, s.box, INK);
        // tres pontos
        SqP pt; SqPoints(pl, fp, s, pt); for (int i = 0; i < 3; i++) { const int e = 530 + i * 51; QE(q, q.s, e, 8, pt.n[i], INK); if (!i) QE(q, q.s, e, 23, pt.b, RGB(60, 160, 150)); QE(q, q.s, e, 38, pt.t[i], INK); }
        // V (visual) e L (aterragem), regras de voo e quem o tem
        if (R) { const bool v = (s.fl & 1) || cfl == 2; for (int i = 0; i < 2; i++) { const bool on = i ? (s.fl & 2) != 0 : v; const int u = 692 + i * 10; const RECT r = QR(q, u, 7, 11, 13); Fill(q.dc, r, on ? GRN : VLC); Frame(q.dc, r, CqDk()); QT(q, q.s, u + 2, 10, i ? "L" : "V", INK); } }
        const char *pn = fd.GetPlanType(); const char ru = pn ? upc(pn[0]) : 0; if (ru == 'V' || ru == 'Y' || ru == 'Z') { char z[2] = { ru, 0 }; const RECT r = QR(q, 715, 22, 11, 12); Fill(q.dc, r, RGB(226, 240, 48)); Frame(q.dc, r, CqDk()); QT(q, q.s, 717, 24, z, INK); }
        const char *who = fp.GetTrackingControllerId(); if (who && slen(who) > 4) { HFONT fw = FontN(Qk(10), 400, "LPFR Sans"); QC(q, fw, 692, 33, 38, who, INK); SelectObject(q.dc, q.s); DeleteObject(fw); } else QC(q, q.s, 692, 33, 37, who ? who : "", INK);   // v205: FRAPP, FRTMA cabem na casa
        if (!obj) return;
        char id[16]; if (L || R) { scpy(id, "T:", 4); scpy(id + 2, s.cs, 12); if (L) AddScreenObject(12, id, QR(q, 240, 0, 30, 26), false, "Click: stand (AUTO / choose)"); if (R) AddScreenObject(12, id, QR(q, 661, 0, 30, 26), false, "Click: stand (AUTO / choose)"); }
        scpy(id, "W:", 4); scpy(id + 2, s.cs, 12); AddScreenObject(11, id, QR(q, 334, 0, 50, 52), false, "Click, then type a letter (E, W, L...)  |  Right-click: clear");
        if (L) SqObj(q, 'K', s.cs, 286, 0, 32, 26, "Click: clearance given (yes / no)"); if (R) { SqObj(q, 'V', s.cs, 691, 0, 11, 21, "Visual approach"); SqObj(q, 'L', s.cs, 702, 0, 11, 21, "Cleared to land"); }
    }
    static int SqSec(const char *cs) { int sd, ix; return !SeqFind(cs, sd, ix) ? 0 : sd ? 2 : g_above[ix].rwy ? 1 : 0; }
    bool ArrEta(const char *cs, char *out) { return SqArrEta(GetPlugIn(), cs, out); }
    void SqHead(const Sq &q, int v, const char *t, const char *id) {      // "Airborne", "On Ground"
        QF(q, 0, v, 728, 1, CqDk()); QF(q, 0, v + 1, 728, 1, CqLt()); QC(q, q.m, 0, 728, v + 8, t, CqInk()); AddScreenObject(14, id, QR(q, 0, v, 728, 26), false, "Right-click: new vehicle");
    }
    void DrawSeq(HDC dc) {
        SqScale(); const int x = sx, y = sy, W = SqW(), H = SqH(), dk = SaveDC(dc); IntersectClipRect(dc, x, y, x + W, y + H); SetBkMode(dc, TRANSPARENT);
        Sq q; q.dc = dc; q.x = x; q.y = y; const auto fnt = [](int h, const char *n) { return CreateFontA(-Qk(h), 0, 0, 0, 400, 0, 0, 0, ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, n); };
        q.s = fnt(11, "LPFR Strip S"); q.m = fnt(13, "LPFR Strip M"); q.b = fnt(16, "LPFR Strip B"); HGDIOBJ old = SelectObject(dc, q.s);
        Fill(dc, mkrect(x, y, x + W, y + H), CqBg());
        // barra de titulo
        QF(q, 0, 0, SB_W, SB_T, RGB(222, 217, 240)); QF(q, 0, SB_T, SB_W, 1, CqDk()); QF(q, 0, SB_T + 1, SB_W, 1, CqLt()); QC(q, q.s, 0, SB_W, 5, "RWY SEQUENCE", CqInk()); QB(q, SB_W - 16, 1, 14, "X", CqDk());
        AddScreenObject(1, "LFR_S_TITLE", QR(q, 0, 0, SB_W - 18, SB_T), true, "Drag window"); AddScreenObject(2, "LFR_S_CLOSE", QR(q, SB_W - 18, 0, 18, SB_T), false, "Close");
        q.x = x + Qk(SB_X); const bool dr = g_dragCs[0] && g_dragScr == this, al = g_rwWho[0] != 0, bl = al && GetTickCount() / 500 % 2; const int a = SqAir();
        SqHead(q, SqTop(0) - 26, "Airborne", "SQG:0"); { Sq p = q; for (int i = 0; i < a; i++) { p.y = y + Qk(SqTop(0) + i * SB_P); SqStrip(p, g_above[i], true, bl && ieq(g_above[i].cs, g_rwWho)); } }
        // a pista: amarela livre, vermelha ocupada
        { const int v = SqTop(1); char t[32] = "Runway "; int k = 7; for (int i = 0; i < 2; i++) { if (i && g_rwN[1][0]) t[k++] = '/'; for (const char *r = g_rwN[i]; *r && *r != ' '; r++) t[k++] = *r; } t[k] = 0; const bool red = al ? bl : g_rwOcc;
          QF(q, 0, v, 728, 24, red ? RGB(245, 32, 8) : RGB(218, 236, 40)); QC(q, q.m, 0, 728, v + 7, t, red ? RGB(110, 20, 25) : CqInk()); if (al) QT(q, q.m, 12, v + 7, g_rwWho, red ? RGB(255, 236, 60) : RGB(200, 10, 10));
          AddScreenObject(14, "SQB:", QR(q, 0, v, 728, 24), false, al ? "Click: seen (stops the sound)" : "Drop a strip here: runway occupied"); }
        { Sq p = q; for (int i = a; i < g_na; i++) { p.y = y + Qk(SqTop(2) + (i - a) * SB_P); SqStrip(p, g_above[i], true, bl && ieq(g_above[i].cs, g_rwWho)); } }
        SqHead(q, SqTop(3), "On Ground", "SQG:1"); int hid = 0; { Sq p = q; for (int j = 0; j < g_nb; j++) { p.y = y + Qk(SqTop(4) + j * SB_P); if (p.y + Qk(52) > y + H) { hid++; continue; } SqStrip(p, g_below[j], true, bl && ieq(g_below[j].cs, g_rwWho)); } }
        if (hid) { char t[12] = "+"; itos(hid, t + 1); q.y = y; QE(q, q.m, 712, SqTop(3) + 8, t, CqInk()); }   // as que nao cabem no ecra
        if (dr) { int sd, ix; if (SeqFind(g_dragCs, sd, ix)) { Sq p = q; p.y = g_dragY; SqStrip(p, sd ? g_below[ix] : g_above[ix], false, false); } }                                             // a copia que segue o rato, com o topo no rato
        Frame(dc, mkrect(x, y, x + W, y + H), CqDk()); SqGrip(dc, x + W, y + H, "LFR_S_SIZE"); SelectObject(dc, old); DeleteObject(q.s); DeleteObject(q.m); DeleteObject(q.b); RestoreDC(dc, dk);
    }
    bool SqClick(const char *id, POINT Pt, RECT Area, int Button) {
        if (id[0] != 'S' || id[1] != 'Q' || !id[2] || id[3] != ':') return false; CPlugIn *pl = GetPlugIn(); const char *cs = id + 4;
        if (id[2] == 'G') { if (Button == BUTTON_RIGHT) pl->OpenPopupEdit(Area, 7106, ""); return true; }
        if (id[2] == 'B') { if (g_rwWho[0]) RwMute(); else if (Button == BUTTON_RIGHT) pl->OpenPopupEdit(Area, 7106, ""); RefreshSeqScreens(); return true; }
        if (id[2] == 'K') { StartTagFunction(cs, NULL, 0, "", NULL, TAG_ITEM_FUNCTION_SET_CLEARED_FLAG, Pt, Area); return true; }
        int sd, ix; if ((id[2] == 'V' || id[2] == 'L') && SeqFind(cs, sd, ix)) { Strip &s = sd ? g_below[ix] : g_above[ix]; s.fl ^= id[2] == 'V' ? 1 : 2; SyMark(); RefreshSeqScreens(); } return true;
    }
