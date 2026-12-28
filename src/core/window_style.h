    // esquerda, clara a direita e em baixo) e barra de deslocar com setas quando ha mais linhas do que cabem.
    enum { UI_TB = 14, UI_SB = 17 };
    static COLORREF UiBev() { return RGB(204, 208, 202); }     // riscas claras
    static COLORREF UiDrk() { return RGB(50, 56, 60); }        // riscas escuras
    static HFONT FontList(int h) {
        return CreateFontA(-h, 0, 0, 0, 400, 0, 0, 0, ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                           CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, "LPFR Courier");
    }
    void UiWin(HDC dc, int x, int y, int W, int H, COLORREF body) {
        Fill(dc, mkrect(x, y, x + W, y + H), body);
        Frame(dc, mkrect(x, y, x + W, y + H), RGB(96, 102, 106));
        Line(dc, x + W - 1, y, x + W - 1, y + H, RGB(134, 140, 144)); Line(dc, x, y + H - 1, x + W, y + H - 1, RGB(134, 140, 144));
    }
    // barra de titulo: escolhe a letra e repoe a que estava
    void UiTitle(HDC dc, int x, int y, int W, const char *t, const char *idT, const char *idX, bool ln = false) {
        HFONT f = FontN(11, 400, "LPFR Sans"); HGDIOBJ o = SelectObject(dc, f);
        const COLORREF SQ = RGB(220, 220, 220);
        Fill(dc, mkrect(x, y, x + W, y + UI_TB), RGB(97, 97, 97));
        Fill(dc, mkrect(x + 3, y + 4, x + 9, y + 10), SQ); Fill(dc, mkrect(x + W - 10, y + 4, x + W - 4, y + 10), SQ);
        SIZE z; GetTextExtentPoint32A(dc, t, slen(t), &z);
        Text(dc, x + (W - z.cx) / 2, y - 1, t, RGB(210, 210, 210));
        if (ln) Fill(dc, mkrect(x, y + UI_TB, x + W, y + UI_TB + 2), UiBev());
        SelectObject(dc, o); DeleteObject(f);
        AddScreenObject(1, idT, mkrect(x, y, x + W - 18, y + UI_TB), true, "Drag window");
        AddScreenObject(2, idX, mkrect(x + W - 18, y, x + W, y + UI_TB), false, "Close");
    }
    // caixa a tracejado (indicativo com CPDLC no plano de voo, ainda sem ser meu)
    static void DashBox(HDC dc, int L, int T, int R, int B, COLORREF c) {
        for (int i = L; i < R; i += 7) { int e = i + 5 < R ? i + 5 : R; Line(dc, i, T, e, T, c); Line(dc, i, B - 1, e, B - 1, c); }
        for (int i = T; i < B; i += 7) { int e = i + 5 < B ? i + 5 : B; Line(dc, L, i, L, e, c); Line(dc, R - 1, i, R - 1, e, c); }
    }
    // painel afundado: linhas dentro de L..R, T..B
    void UiSunk(HDC dc, int L, int T, int R, int B) {
        Line(dc, L, T, R, T, UiDrk()); Line(dc, L, T, L, B, UiDrk());
        Fill(dc, mkrect(R - 2, T + 1, R, B), UiBev()); Fill(dc, mkrect(L, B - 2, R, B), UiBev());
    }
    // barra de deslocar: seta em cima, seta em baixo e o "elevador" entre as duas
    void UiScroll(HDC dc, int L, int T, int B, int li, int first, int vis, int n) {
        const int w = UI_SB, a = 13, R = L + w;
        Fill(dc, mkrect(L, T, R, B), RGB(97, 97, 97));
        UiSunk(dc, L, T, R, B);
        const int x0 = L + 2, x1 = R - 4, xm = (x0 + x1) / 2, t0 = T + 2, b1 = B - 4;
        // seta para cima (lado esquerdo claro, direito e base escuros) e para baixo (topo e esquerda claros)
        Line(dc, xm, t0, x0, t0 + a - 2, UiBev()); Line(dc, xm - 1, t0, x0 - 1, t0 + a - 2, UiBev());
        Line(dc, xm, t0, x1, t0 + a - 2, UiDrk()); Line(dc, x0, t0 + a - 2, x1 + 1, t0 + a - 2, UiDrk());
        Fill(dc, mkrect(x0, b1 - a + 1, x1 + 1, b1 - a + 3), UiBev());
        Line(dc, x0, b1 - a + 2, xm, b1, UiBev()); Line(dc, x0 + 1, b1 - a + 2, xm + 1, b1, UiBev()); Line(dc, x1, b1 - a + 2, xm, b1, UiDrk());
        int tT = t0 + a, tB = b1 - a, tr = tB - tT; if (tr < 12) return;
        int h = tr * vis / n; if (h < 10) h = 10;
        int off = n > vis ? (tr - h) * first / (n - vis) : 0, y0 = tT + off;
        Fill(dc, mkrect(x0, y0, x1 + 1, y0 + h), RGB(74, 80, 85));
        Fill(dc, mkrect(x0, y0, x1 + 1, y0 + 2), UiBev()); Fill(dc, mkrect(x0, y0, x0 + 2, y0 + h), UiBev());
        Line(dc, x1, y0 + 1, x1, y0 + h, UiDrk()); Line(dc, x0 + 1, y0 + h - 1, x1 + 1, y0 + h - 1, UiDrk());
        char id[8] = "LWu0"; id[3] = (char)('0' + li);
        id[2] = 'U'; AddScreenObject(31, id, mkrect(L, T, R, tT), false, "Up");
        id[2] = 'D'; AddScreenObject(31, id, mkrect(L, tB, R, B), false, "Down");
        if (y0 > tT) { id[2] = 'u'; AddScreenObject(31, id, mkrect(L, tT, R, y0), false, "Page up"); }
        if (y0 + h < tB) { id[2] = 'd'; AddScreenObject(31, id, mkrect(L, y0 + h, R, tB), false, "Page down"); }
    }
    // nao deixar uma janela sair do radar (so no desenho; a posicao guardada nao muda)
    // janela guardada num ecra maior: se ficou toda fora deste, volta para dentro
    void UiInside(int &x, int &y, int W, int H) {
        RECT ra = GetRadarArea(); if (ra.right - ra.left < 600 || ra.bottom - ra.top < 400) return;
        if (x > ra.right - 30) x = ra.right - W; if (y > ra.bottom - 30) y = ra.bottom - H; if (x < ra.left) x = ra.left; if (y < ra.top) y = ra.top;
    }
    void UiClamp(int &x, int &y, int W, int H) {
        RECT ra = GetRadarArea();
        if (ra.right - ra.left < 200 || ra.bottom - ra.top < 200) return;
        if (x + W > ra.right) x = ra.right - W; if (y + H > ra.bottom) y = ra.bottom - H;
        if (x < ra.left) x = ra.left; if (y < ra.top) y = ra.top;
    }
    int lsc[10], lnr[10], lvs[10];              // primeira linha a mostrar / numero de linhas / linhas por pagina
    bool ListScroll(const char *id) {
        int i = id[3] - '0'; if (i < 0 || i >= 10) return false;
        int st = id[2] == 'U' ? -1 : id[2] == 'D' ? 1 : id[2] == 'u' ? -(lvs[i] - 1) : id[2] == 'd' ? lvs[i] - 1 : 0;
        if (!st) return false;
        lsc[i] += st; if (lsc[i] > lnr[i] - lvs[i]) lsc[i] = lnr[i] - lvs[i]; if (lsc[i] < 0) lsc[i] = 0;
        RequestRefresh(); return true;
    }
