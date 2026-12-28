    // ===================== v202: no radar de solo nada fica por cima do mapa do aeroporto nem de outra janela =====================
    // O mapa e visto por colunas do ecra: do cimo ao fundo do que a pista, os caminhos e as stands ocupam. As janelas vao para o sitio livre mais perto do seu; se nao couberem, encolhem.
    enum { GM_N = 160 };                                                  // colunas
    int gmT[GM_N], gmB[GM_N], gmX = 0, gmW = 12, gwN = 0, gwWait = 0; bool gmOk = false; DWORD gmAt = 0; RECT gwR[6];
    void GmAdd(double la, double lo, double m, double ppn) {              // um ponto do mapa, com m metros a volta
        const POINT p = ConvertCoordFromPositionToPixel(P(la, lo)); const int r = (int)(m / 1852.0 * ppn + 0.5); if (p.x + r < gmX) return;
        for (int c = p.x - r > gmX ? (p.x - r - gmX) / gmW : 0; c <= (p.x + r - gmX) / gmW && c < GM_N; c++) { if (p.y - r < gmT[c]) gmT[c] = p.y - r; if (p.y + r > gmB[c]) gmB[c] = p.y + r; }
    }
    void GmScan() {
        RECT ra = GetRadarArea(); gmX = ra.left; gmW = (ra.right - ra.left) / GM_N + 1; for (int c = 0; c < GM_N; c++) { gmT[c] = 1 << 28; gmB[c] = -(1 << 28); }
        const double ppn = ground ? PixPerNm() : 0; gmOk = ppn > 150; gmAt = Nz(GetTickCount()); if (!gmOk) return; const double dla = THR28_LA - THR10_LA, dlo = THR28_LO - THR10_LO, cs = sind(90.0 - THR10_LA); double sla = 0, slo = 0; int ns = 0;
        for (int i = -2; i <= 42; i++) GmAdd(THR10_LA + dla * i / 40, THR10_LO + dlo * i / 40, 75, ppn);
        for (int i = 0; i < g_nStands; i++) {                             // cada stand, e o caminho dela ate a pista
            const StandPoly &s = g_stands[i]; if (!s.n) continue; double la = 0, lo = 0; for (int k = 0; k < s.n; k++) { la += s.la[k]; lo += s.lo[k]; } la /= s.n; lo /= s.n; sla += la; slo += lo; ns++;
            GmAdd(la, lo, 65, ppn); const double L2 = dlo * dlo * cs * cs + dla * dla; double t = L2 > 0 ? ((lo - THR10_LO) * dlo * cs * cs + (la - THR10_LA) * dla) / L2 : 0; if (t < 0) t = 0; if (t > 1) t = 1;
            for (int k = 1; k < 4; k++) GmAdd(la + (THR10_LA + dla * t - la) * k / 4, lo + (THR10_LO + dlo * t - lo) * k / 4, 45, ppn);
        }
        if (g_faro && ns) {                                               // a paralela a pista, do lado das stands
            double nx = -dla, ny = dlo * cs, L = TrfSqrt(nx * nx + ny * ny); if (L <= 0) return; nx /= L; ny /= L; if ((sla / ns - THR10_LA) * ny + (slo / ns - THR10_LO) * cs * nx < 0) { nx = -nx; ny = -ny; }
            for (int i = 0; i <= 40; i++) GmAdd(THR10_LA + dla * i / 40 + ny * 190 / 111132.0, THR10_LO + dlo * i / 40 + nx * 190 / 111132.0 / cs, 45, ppn);
        }
    }
    int GwTop() { RECT ra = GetRadarArea(), tb = GetToolbarArea(); return (tb.bottom > ra.top ? tb.bottom : ra.top) + 24; }
    bool GwFree(int x, int y, int w, int h) {
        RECT ra = GetRadarArea(); if (x < ra.left || x + w > ra.right || y < GwTop() || y + h > ra.bottom) return false;
        if (gmOk) for (int c = (x - gmX) / gmW; c <= (x + w - 1 - gmX) / gmW && c < GM_N; c++) if (y + h > gmT[c] && y < gmB[c]) return false;
        for (int i = 0; i < gwN; i++) if (x < gwR[i].right + 5 && x + w + 5 > gwR[i].left && y < gwR[i].bottom + 5 && y + h + 5 > gwR[i].top) return false; return true;
    }
    void GwPut(int x, int y, int w, int h) { if (gwN < 6) gwR[gwN++] = mkrect(x, y, x + w, y + h); }
    bool GwFind(int w, int h, int ax, int ay, int &x, int &y, int st = 6) {   // o sitio livre mais perto de (ax, ay)
        RECT ra = GetRadarArea(); const int X = ra.right - 3 - w, Y = ra.bottom - 3 - h; int best = -1;
        for (int b = Y; b >= GwTop(); b -= st) for (int a = X; a >= ra.left + 3; a -= st) { const int d = (a > ax ? a - ax : ax - a) + (b > ay ? b - ay : ay - b); if ((best < 0 || d < best) && GwFree(a, b, w, h)) { best = d; x = a; y = b; } } return best >= 0;
    }
    void SqPlace() {
        RECT ra = GetRadarArea(); if (ra.right - ra.left < 900 || ra.bottom - ra.top < 500) return; if (ground && X(MX_MOU) && vwSt < 2 && ++gwWait < 60) { RequestRefresh(); return; }   // primeiro o mapa vai para o sitio dele
        GmScan(); gwN = 0; SqMax(); const int R = ra.right - 3, B = ra.bottom - 3; int x, y, ux, uy, h = SeqHeight(); ArSpot(ux, uy);
        // 1) DEP / ARR List e temporizador: ficam onde estao, se nao taparem nada
        bool ok = !tOn || GwFree(tx, ty, TM_W, h); if (ok && tOn) GwPut(tx, ty, TM_W, h); ok = ok && (!aOn || GwFree(ux, uy, AR_W, h)); if (ok && aOn) GwPut(ux, uy, AR_W, h);
        if (!ok) {
            gwN = 0; for (bool f = false;;) {
                h = SeqHeight(); const int W = (aOn ? AR_W + (tOn ? 6 : 0) : 0) + (tOn ? TM_W : 0); f = GwFind(W, h, R - W, B - h, x, y); if (!f) { if (g_rowsB > 7) { g_rowsB--; continue; } if (g_rowsA > 3) { g_rowsA--; continue; } if (g_sk > 80) { g_sk -= 5; continue; } x = R - W; y = B - h; }
                if (aOn) { arX = ux = x; arY = uy = y; GwPut(x, y, AR_W, h); x += AR_W + 6; } if (tOn) { tx = x; ty = y; GwPut(x, y, TM_W, h); } break;
            }
            SaveInt("LFR_AR_x", ux); SaveInt("LFR_AR_y", uy); SaveInt("LFR_T_x", tx); SaveInt("LFR_T_y", ty); SaveInt("LFR_S_k", g_sk); SaveInt("LFR_S_ra", g_rowsA); SaveInt("LFR_S_rb", g_rowsB);
        }
        // 2) RWY Sequence: ao lado da lista e a mesma altura; se nao couber, com espaco para menos fitas, e so no fim mais pequena
        if (sOn) {
            const int E = (aOn ? ux : tOn ? tx : R + 6) - 6; bool f = false; int k = 100, a = g_rowsA, b = g_rowsB;
            for (;;) { const int w = SB_W * k / 100, H = (SB_T + 10 + (a + b) * SB_P) * k / 100; f = GwFind(w, H, E - w, aOn ? uy : tOn ? ty : B - H, x, y); if (f) break; if (b > 6) b--; else if (a > 3) a--; else if (k > 80) k -= 5; else { x = E - w; y = B - H; break; } }
            if (x < ra.left) x = ra.left; sx = x; sy = y; g_sqk = g_sqe = k; g_sqA = a; g_sqB = b; GwPut(x, y, SB_W * k / 100, (SB_T + 10 + (a + b) * SB_P) * k / 100); SaveInt("LFR_S_x", sx); SaveInt("LFR_S_y", sy); SaveInt("LFR_S_qk", g_sqk); SaveInt("LFR_S_qa", g_sqA); SaveInt("LFR_S_qb", g_sqB);
        }
        // 3) janela APP: fica como esta, ou a maior que couber, com a mesma vista
        if (ground && apOn && g_faro && M(MD_APPW) && !GwFree(apx, apy, apw, ApH())) {
            int k = ApH() * 100 / (apw > 0 ? apw : 1); if (k < 42) k = 42; if (k > 62) k = 62; bool f = false;
            for (int w = apw < 1000 ? apw : 1000; w >= 260 && !f; w -= 20) { f = GwFind(w, w * k / 100, ra.left + 3, B - w * k / 100, x, y, 10); if (f) { apS = apS * w / apw; apx = x; apy = y; apw = w; aph = w * k / 100; ApSave(); } }
        }
        SaveInt("LFR_S_v", 7); sqFit = false; RequestRefresh();
    }
    // ate onde pode ir a RWY Sequence sem tapar o que esta por baixo dela
    void SqScale() {
        RECT ra = GetRadarArea(); if (!gmAt || GetTickCount() - gmAt > 1000) GmScan(); const int W = SB_W * g_sqk / 100, m = sy + (SqTop(4) + 2 * SB_P) * g_sqk / 100; sqLim = ra.bottom - 2; const auto lim = [&](bool on, int x, int y, int w) { if (on && x < sx + W && x + w > sx && y >= m && y - 4 < sqLim) sqLim = y - 4; };
        int ux, uy; ArSpot(ux, uy); lim(tOn, tx, ty, TM_W); lim(aOn, ux, uy, AR_W); lim(ground && apOn && g_faro && M(MD_APPW), apx, apy, apw); if (gmOk) for (int c = sx > gmX ? (sx - gmX) / gmW : 0; c <= (sx + W - gmX) / gmW && c < GM_N; c++) if (gmT[c] >= m && gmT[c] - 3 < sqLim) sqLim = gmT[c] - 3;
g_sqe = g_sqk;
    }
