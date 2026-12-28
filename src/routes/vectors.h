// ---- v182: vetor AHDG do TopSky (clicar na bolinha de um aviao assumido, esticar, clicar outra vez): guarda onde ficou a ponta (routes/prediction.h)
static void VdMouse(WPARAM wp, MOUSEHOOKSTRUCTEX *m) {
    POINT c;
    if (wp == 0x0204) { if (g_vdCs[0]) { g_vdCs[0] = 0; RefreshAllLfr(); } return; }   // direito: desiste
    if (wp == 0x0200) {
        if (!g_vdCs[0]) return; CLfrScreen *s = ScrAt(m->hwnd, m->pt, c); if (!s || s != g_vdScr || (c.x == g_vdPt.x && c.y == g_vdPt.y)) return;
        g_vdPt = c; const DWORD n = GetTickCount(); if (n - g_vdMv >= 100) { g_vdMv = n; s->RequestRefresh(); } return;
    }
    if (wp != 0x0201) return; CLfrScreen *s = ScrAt(m->hwnd, m->pt, c);
    if (g_vdCs[0]) {                                                     // segundo clique
        if (s && s == g_vdScr && VdSeen()) { const CPosition e = s->ConvertCoordFromPixelToPosition(c); scpy(g_vcCs, g_vdCs, 12); g_vcLa = e.m_Latitude; g_vcLo = e.m_Longitude; g_vcAt = Nz(GetTickCount()); }
        g_vdCs[0] = 0; RefreshAllLfr(); return;
    }
    if (!s || s->ground || TsTool(c) || (s == g_s2RcScr && InR(c, g_s2Rc))) return; CPlugIn *pl = s->GetPlugIn(); int b = 100; char cs[12] = "";
    for (CRadarTarget t = pl->RadarTargetSelectFirst(); t.IsValid(); t = pl->RadarTargetSelectNext(t)) {
        CRadarTargetPositionData q = t.GetPosition(); if (!q.IsValid()) continue; const POINT p = s->ConvertCoordFromPositionToPixel(q.GetPosition()); const int dx = p.x - c.x, dy = p.y - c.y; if (dx > 9 || dx < -9 || dy > 9 || dy < -9 || dx * dx + dy * dy >= b) continue;
        CFlightPlan f = FpOf(pl, t); if (f.IsValid() && f.GetTrackingControllerIsMe()) { b = dx * dx + dy * dy; scpy(cs, f.GetCallsign(), 12); }
    }
    if (cs[0]) { scpy(g_vdCs, cs, 12); g_vdScr = s; g_vdPt = c; g_vdAt = GetTickCount(); g_vdOk = 0; }
}
//      clicar outra vez; botao direito = desistir. Tambem da para arrastar (carregar na bolinha, puxar e largar) e ha o botao Vector na barra de cima, que comeca no aviao selecionado.
//      Voo assumido: fica dada a proa ou, em cima de um ponto da rota dele, o direto. Os outros so com Ctrl (ou pelo botao): e um ensaio, desenha-se 1 minuto e nao da nada ao voo.
// ----                       v184 / v185: so com Ctrl; o dos voos assumidos era o do TopSky
static bool Moved(POINT a, POINT b, int d);
static bool TeBall(CLfrScreen *s, POINT c, int f, bool any, int R, char *cs) {   // aviao debaixo do rato
    CPlugIn *pl = s->GetPlugIn(); int b = R * R + 1; cs[0] = 0;
    for (CRadarTarget t = pl->RadarTargetSelectFirst(); t.IsValid(); t = pl->RadarTargetSelectNext(t)) {
        CRadarTargetPositionData q = t.GetPosition(); if (!q.IsValid()) continue; const CPosition a = q.GetPosition(); const POINT p = s->AcXY(f, a.m_Latitude, a.m_Longitude); const int dx = p.x - c.x, dy = p.y - c.y; if (dx > R || dx < -R || dy > R || dy < -R || dx * dx + dy * dy >= b) continue;
        if (q.GetReportedGS() < 50) continue; CFlightPlan fp = FpOf(pl, t); if (fp.IsValid() && (any || MineFp(fp))) { b = dx * dx + dy * dy; scpy(cs, fp.GetCallsign(), 12); }
    }
    return cs[0] != 0;
}
static void TeStart(CLfrScreen *s, int f, const char *cs, POINT c, bool hold, bool test) {
    CPlugIn *pl = s->GetPlugIn(); CFlightPlan fp = pl->FlightPlanSelect(cs); scpy(g_teCs, cs, 12); g_teScr = s; g_teF = f; g_tePt = g_teDn = c; g_teSt = 1; g_teAt = GetTickCount(); g_teM = !test && MineFp(fp); g_teHold = hold; g_teNm[0] = g_teErr[0] = 0; g_teArm = false; g_vdCs[0] = 0; g_hvCs[0] = 0;
    SetCursor(CuCross()); if (g_teM) { pl->SetASELAircraft(fp); RcPick(cs); } RefreshAllLfr();
}
static void TeEnd(CLfrScreen *s, POINT c) {                             // segundo clique, ou largar o botao
    CPlugIn *pl = s->GetPlugIn(); const CPosition e = s->TeLL(g_teF, c); g_teLa = e.m_Latitude; g_teLo = e.m_Longitude; g_teAt = GetTickCount(); g_teHold = false; g_teSt = 2; g_teErr[0] = 0;
    if (g_teM) {
        s->TePoint(g_teF, c, g_teNm); const char *er;
        if (g_teNm[0]) { er = CmDo(pl, "DCT", g_teCs, g_teNm); if (!er) g_teSt = 0; }
        else { char v[32]; int k = 0; const int a = (int)(g_teLa * 10000 + (g_teLa < 0 ? -0.5 : 0.5)), b = (int)(g_teLo * 10000 + (g_teLo < 0 ? -0.5 : 0.5)); if (a < 0) v[k++] = '-'; k += itos(a < 0 ? -a : a, v + k); v[k++] = '/'; if (b < 0) v[k++] = '-'; k += itos(b < 0 ? -b : b, v + k); v[k] = 0; er = CmDo(pl, "VEC", g_teCs, v); }
        if (er) scpy(g_teErr, er, 60);                                   // o EuroScope nao aceitou: fica desenhado 1 minuto, com o motivo
    } else scpy(g_teErr, "TEST", 60);
    RefreshAllLfr();
}
static bool TeFrom(CLfrScreen *s, const char *cs) {                     // sem carregar na bolinha: botao Vector e campo AHDG
    CPlugIn *pl = s->GetPlugIn(); CFlightPlan fp = pl->FlightPlanSelect(cs); if (!fp.IsValid()) return false; CRadarTarget rt = pl->RadarTargetSelect(fp.GetCallsign()); if (!rt.IsValid() || !rt.GetPosition().IsValid() || rt.GetPosition().GetReportedGS() < 60) return false;
    const CPosition a = rt.GetPosition().GetPosition(); const POINT p = s->AcXY(0, a.m_Latitude, a.m_Longitude); TeStart(s, 0, fp.GetCallsign(), p, false, false); return true;
}
static void TeButton(CLfrScreen *s) {
    if (g_teArm) { g_teArm = false; RefreshAllLfr(); return; } CFlightPlan fp = s->GetPlugIn()->FlightPlanSelectASEL(); if (fp.IsValid() && TeFrom(s, fp.GetCallsign())) return;
    g_teArm = true; g_teArmAt = GetTickCount(); g_teScr = s; RefreshAllLfr();   // ninguem selecionado: o proximo clique numa bolinha escolhe o aviao
}
// Uma janela por cima da bolinha (listas, menus do TopSky): o clique e dela. Compara-se o bocado do ecra a volta da bolinha antes e depois de se desenharem as janelas
enum { CV_N = 20, CV_W = 35 };
static struct { char cs[12]; int f; POINT p; } g_cv[CV_N]; static int g_nCv = 0; static CLfrScreen *g_cvScr = 0; static HDC g_cvDc = 0; static DWORD *g_cvPx = 0; static bool g_cvOk = false;
static void CvTake(CLfrScreen *s, HDC dc, int f) {                      // f = 0: depois das etiquetas; 1: depois de desenhar o 2nd radar
    if (!f) { g_nCv = 0; g_cvScr = s; g_cvOk = false; } else if (g_cvScr != s) return; if (g_teSt == 1) return;
    if (!g_cvDc) { LFR_BMI b = { 40, CV_N * CV_W, -2 * CV_W, 1, 32, 0, 0, 0, 0, 0, 0, 0 }; void *q = 0; g_cvDc = CreateCompatibleDC(0); HBITMAP h = CreateDIBSection(g_cvDc, &b, 0, &q, 0, 0); if (!h) { DeleteDC(g_cvDc); g_cvDc = 0; return; } SelectObject(g_cvDc, h); g_cvPx = (DWORD *)q; }
    CPlugIn *pl = s->GetPlugIn(); const RECT m = f ? s->S2Map() : s->GetRadarArea();
    for (CFlightPlan fp = pl->FlightPlanSelectFirst(); fp.IsValid() && g_nCv < CV_N; fp = pl->FlightPlanSelectNext(fp)) {
        if (!MineFp(fp)) continue; CRadarTarget t = pl->RadarTargetSelect(fp.GetCallsign()); if (!t.IsValid() || !t.GetPosition().IsValid()) continue; const CPosition a = t.GetPosition().GetPosition(); const POINT p = s->AcXY(f, a.m_Latitude, a.m_Longitude); if (!InR(p, m)) continue;
        BitBlt(g_cvDc, g_nCv * CV_W, 0, CV_W, CV_W, dc, p.x - CV_W / 2, p.y - CV_W / 2, SRCCOPY); scpy(g_cv[g_nCv].cs, fp.GetCallsign(), 12); g_cv[g_nCv].f = f; g_cv[g_nCv].p = p; g_nCv++;
    }
}
static void CvEnd(CLfrScreen *s, HDC dc) {                              // tudo desenhado
    if (g_cvScr != s || !g_cvDc) return; for (int i = 0; i < g_nCv; i++) BitBlt(g_cvDc, i * CV_W, CV_W, CV_W, CV_W, dc, g_cv[i].p.x - CV_W / 2, g_cv[i].p.y - CV_W / 2, SRCCOPY); g_cvOk = true;
}
static bool CvHid(CLfrScreen *s, int f, const char *cs, POINT c) {
    if (!g_cvOk || g_cvScr != s) return false; int i = 0; while (i < g_nCv && (g_cv[i].f != f || scmp(g_cv[i].cs, cs) != 0)) i++; if (i == g_nCv) return false; GdiFlush(); int n = 0, d = 0; const int x0 = c.x - g_cv[i].p.x + CV_W / 2, y0 = c.y - g_cv[i].p.y + CV_W / 2;
    for (int y = y0 - 8; y <= y0 + 8; y++) for (int x = x0 - 8; x <= x0 + 8; x++) if (x >= 0 && x < CV_W && y >= 0 && y < CV_W) { const DWORD *q = g_cvPx + y * CV_N * CV_W + i * CV_W + x; n++; if ((q[0] ^ q[CV_W * CV_N * CV_W]) & 0xF0F0F0) d++; }
    return n && d * 100 > n * 45;
}
static void TeOff() { g_teSt = 0; g_teHold = g_teArm = false; RefreshAllLfr(); }
static bool TeEsc() { if (g_teSt != 1 && !g_teArm) return false; TeOff(); return true; }   // tecla Esc
// true = o rato e so nosso: nem o EuroScope nem o TopSky o veem
static bool TeMouse(WPARAM wp, MOUSEHOOKSTRUCTEX *m) {
    POINT c; if (wp == 0x0205 && g_teUpR) { g_teUpR = false; return true; } if (g_teArm && GetTickCount() - g_teArmAt > 30000) TeOff();
    if (wp == 0x0202) {                                                  // largar o esquerdo
        if (g_teSt == 1 && g_teHold) { g_teHold = false; g_teUp = false; CLfrScreen *s = ScrAt(m->hwnd, m->pt, c); if (s && s == g_teScr && Moved(c, g_teDn, 14)) { if (g_teF && !InR(c, s->S2Map())) TeOff(); else TeEnd(s, c); } return true; }   // arrastou: e aqui que fica
        if (g_teUp) { g_teUp = false; return true; } return false;
    }
    if (wp == 0x0200) {
        CLfrScreen *s = ScrAt(m->hwnd, m->pt, c); if (s && !s->ground) { MsMove(c); if (g_teSt != 1) CuTick(c); } if (g_teSt != 1) return false; if (g_teHold && !(GetKeyState(1) & 0x8000)) g_teHold = false;   // largou fora da janela
        if (g_panScr) return false; if (!s || s != g_teScr) return g_teHold; SetCursor(CuCross());
        if (c.x != g_tePt.x || c.y != g_tePt.y) { g_tePt = c; const DWORD n = GetTickCount(); if (n - g_teMv >= 40) { g_teMv = n; s->RequestRefresh(); } } return true;
    }
    if (wp == 0x0204) { if (g_teSt != 1) { if (g_teArm) TeOff(); return false; } TeOff(); g_teUpR = true; return true; }   // direito: desiste
    if (wp != 0x0201 && wp != 0x0203) return false; CLfrScreen *s = ScrAt(m->hwnd, m->pt, c);
    if (g_teSt == 1) {                                                   // segundo clique
        if (!s || s != g_teScr) { TeOff(); return false; } g_teUp = true; if (InR(c, g_teBt)) { TeOff(); return true; }   // o botao Vector outra vez, ou outra janela: desiste
        CRadarTarget rt = s->GetPlugIn()->RadarTargetSelect(g_teCs); POINT p = c; if (rt.IsValid() && rt.GetPosition().IsValid()) { const CPosition a = rt.GetPosition().GetPosition(); p = s->AcXY(g_teF, a.m_Latitude, a.m_Longitude); }
        if (!Moved(c, p, 10)) { if (g_teM) RcPick(g_teCs); if (GetTickCount() - g_teAt > 500) TeOff(); return true; }   // outra vez na bolinha: desiste (duplo clique nao conta)
        RECT tb = s->GetToolbarArea(), ra = s->GetRadarArea(); const LONG y = (tb.bottom > ra.top ? tb.bottom : ra.top) + 18; if (c.y < y) { g_teUp = false; TeOff(); return false; }   // barra de cima: o clique e dela
        if (g_teF && !InR(c, s->S2Map())) TeOff(); else TeEnd(s, c); return true;
    }
    if (!s || s->ground) return false; const int f = s == g_s2RcScr && InR(c, g_s2Rc) ? 1 : 0; if (f && !InR(c, s->S2Map())) return false; const bool ctrl = (GetKeyState(0x11) & 0x8000) != 0; char cs[12];
    HWND rw = GetAncestor(m->hwnd, 2); const bool fg = !rw || GetForegroundWindow() == rw;   // o clique e nosso: se a janela nao era a da frente, passa a ser (era o que o EuroScope fazia)
    if (g_teArm) { if (!TeBall(s, c, f, true, 16, cs)) return false; if (!fg) SetForegroundWindow(rw); TeStart(s, f, cs, c, true, false); return true; }
    if (ctrl) { if (!TeBall(s, c, f, true, 12, cs)) return false; if (g_teSt == 2 && scmp(cs, g_teCs) == 0) { g_teUp = true; TeOff(); return true; } if (!fg) SetForegroundWindow(rw); TeStart(s, f, cs, c, true, true); return true; }
    if (TsTool(c) || !TeBall(s, c, f, false, 9, cs) || CvHid(s, f, cs, c)) return false; if (!fg) SetForegroundWindow(rw); TeStart(s, f, cs, c, true, false); return true;
}

// v201: o clique (g_rcPt) foi no simbolo ou na etiqueta deste aviao? (windows/messages.h)
static bool RcAt(const char *c) {
    CLfrScreen *s = 0; for (int i = 0; i < 24; i++) if (g_screens[i] && g_screens[i] == g_rcScr) s = g_screens[i]; if (!s || !g_msgPl) return false; CRadarTarget r = g_msgPl->RadarTargetSelect(c); if (!r.IsValid() || !r.GetPosition().IsValid()) return false;
    const POINT q = s->ConvertCoordFromPositionToPixel(r.GetPosition().GetPosition()); int x = q.x - g_rcPt.x, y = q.y - g_rcPt.y; if (x < 0) x = -x; if (y < 0) y = -y; return x <= 180 && y <= 80;
}
static void ApFpl() {                                                   // menu da janela APP: plano de voo do EuroScope (map/app_menus.h)
    for (int i = 0; i < 24; i++) if (g_screens[i] && g_screens[i] == g_apScr) g_screens[i]->StartTagFunction(g_apCs, NULL, 0, "", NULL, TAG_ITEM_FUNCTION_OPEN_FP_DIALOG, g_apPt, mkrect(g_apPt.x, g_apPt.y, g_apPt.x + 1, g_apPt.y + 1));
}
