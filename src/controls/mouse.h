    // Roda carregada + mover = arrastar o mapa. Clique com o direito num sitio vazio do mapa = Radar Menu do TopSky
    // (o plugin carrega na tecla F24, que esta definida no TopSkySettingsLocal.txt: Shortcut_RadarMenu=0x87).
    // Esquerdo = selecionar, como sempre. Direito em cima de etiquetas, listas e janelas = igual ao que era.
    RECT GetRadarArea() { RECT r = CRadarScreen::GetRadarArea(); r.bottom -= g_barCut; return r; }   // o que se ve (ver windows/full_screen.h)
    DWORD rfTick = 0;                                  // ultimo redesenho deste ecra
    POINT mpA, mpL; CPosition mLd, mRu; double mLaX = 0, mLoX = 0, mLaY = 0, mLoY = 0, mPx0 = 0, mKal = 1.0; bool mChk = false; DWORD mTick = 0;
    double PixDeg() {                                  // pixeis de um grau de latitude (mede o zoom)
        POINT a = ConvertCoordFromPositionToPixel(P(g_faro ? 36.5 : ARP_LA - .5, g_faro ? -8.0 : ARP_LO)), b = ConvertCoordFromPositionToPixel(P(g_faro ? 37.5 : ARP_LA + .5, g_faro ? -8.0 : ARP_LO));
        double dx = b.x - a.x, dy = b.y - a.y, d2 = dx * dx + dy * dy; if (d2 <= 0) return 0;
        double r = d2; for (int i = 0; i < 40; i++) r = 0.5 * (r + d2 / r);
        return r;
    }
    void PanStart(POINT c) {
        mpA = mpL = c; GetDisplayArea(&mLd, &mRu); mPx0 = PixDeg(); mChk = false; mTick = 0;
        if (ground) mKal = zKal;
        POINT x = c, y = c; x.x += 200; y.y += 200;
        CPosition a = ConvertCoordFromPixelToPosition(c), bx = ConvertCoordFromPixelToPosition(x), by = ConvertCoordFromPixelToPosition(y);
        mLaX = (bx.m_Latitude - a.m_Latitude) / 200; mLoX = (bx.m_Longitude - a.m_Longitude) / 200;
        mLaY = (by.m_Latitude - a.m_Latitude) / 200; mLoY = (by.m_Longitude - a.m_Longitude) / 200;
    }
    void PanApply() {
        double dx = mpL.x - mpA.x, dy = mpL.y - mpA.y, q = 1.0 / mKal;
        double la = (mLd.m_Latitude + mRu.m_Latitude) / 2, lo = (mLd.m_Longitude + mRu.m_Longitude) / 2;
        double nla = la - (dx * mLaX + dy * mLaY), nlo = lo - (dx * mLoX + dy * mLoY);
        SetDisplayArea(P(nla + (mLd.m_Latitude - la) * q, nlo + (mLd.m_Longitude - lo) * q),
                       P(nla + (mRu.m_Latitude - la) * q, nlo + (mRu.m_Longitude - lo) * q));
        mTick = GetTickCount(); mChk = true; RequestRefresh();
    }
    void PanMove(POINT c, bool last) { mpL = c; if (last || GetTickCount() - mTick >= 12) PanApply(); }
    void PanCheck() {                                  // o zoom nao pode mudar ao arrastar: se mudou, acerta
        if (!mChk) return; mChk = false;
        double p1 = PixDeg(); if (p1 <= 0 || mPx0 <= 0) return;
        double k = mPx0 / p1; if (k > 0.99 && k < 1.01) return;
        double n = mKal * k; if (n < 0.5 || n > 2.0) return;
        mKal = n; PanApply(); mChk = false;
    }
    // o sitio do clique esta vazio? compara-se o mapa antes e depois de desenhar etiquetas, listas e janelas
    static void Pix9(HDC dc, POINT c, COLORREF *o) { for (int i = 0; i < 9; i++) o[i] = GetPixel(dc, c.x + i % 3 - 1, c.y + i / 3 - 1); }
    void RClickRefresh(HDC dc, int Phase) {
        if (this != g_rScr) return;
        if (Phase == REFRESH_PHASE_BEFORE_TAGS && g_rSt == 1) { Pix9(dc, g_rPt, g_rPix); g_rSt = 2; }
        else if (Phase == REFRESH_PHASE_AFTER_LISTS && g_rSt == 2) {
            COLORREF n[9]; Pix9(dc, g_rPt, n); int df = 0; for (int i = 0; i < 9; i++) if (n[i] != g_rPix[i]) df++;
            g_rBg = df < 2; g_rSt = 3; if (g_rUp) RadarMenuGo();
        }
    }
