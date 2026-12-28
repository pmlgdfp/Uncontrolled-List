// ======================================================================
//  v204: a roda do rato em cima de uma lista aberta (stands, niveis, SID, controladores...) anda na lista. No radar de solo o plugin ficava com a roda toda para o zoom.
//  A lista e do EuroScope e ele nao diz quando a abre. Guarda-se a imagem do ecra antes de cada clique; se, ao rodar, o que esta debaixo do rato mudou, pode haver ali uma lista:
//  a roda passa para o EuroScope e logo a seguir ve-se o que ele fez. Se o mapa nao mexeu, andou na lista. Se mexeu, nao havia lista: volta tudo ao que estava e faz-se o zoom do plugin.
// ======================================================================
extern "C" { __declspec(dllimport) HDC WINAPI GetDC(HWND); __declspec(dllimport) int WINAPI ReleaseDC(HWND, HDC); __declspec(dllimport) UINT WINAPI RegisterWindowMessageA(const char *); __declspec(dllimport) BOOL WINAPI PostThreadMessageA(DWORD, UINT, WPARAM, LPARAM); }
enum { RO_W = 760, RO_H = 1100, RO_A = 64, RO_B = 20 };
struct RoMsg { HWND h; UINT m; WPARAM w; LPARAM l; DWORD t; POINT p; };
static HDC g_roDC = 0, g_roD2 = 0; static DWORD *g_roPx = 0, *g_roP2 = 0; static HWND g_roWnd = 0; static POINT g_roAt, g_roZp; static DWORD g_roT = 0, g_roZt = 0; static bool g_roNew = false; static UINT g_roId = 0;
static struct { int st; DWORD t; POINT c; int d; CLfrScreen *s; CLfrScreen::ZmB b; } g_ro;
static HDC RoNew(int w, int h, DWORD *&px) { LFR_BMI bi; char *z = (char *)&bi; for (int i = 0; i < (int)sizeof(bi); i++) z[i] = 0; bi.size = 40; bi.w = w; bi.h = -h; bi.planes = 1; bi.bits = 32; HDC d = CreateCompatibleDC(0); void *b = 0; HBITMAP m = CreateDIBSection(d, &bi, 0, &b, 0, 0); if (!d || !m) return 0; SelectObject(d, m); px = (DWORD *)b; return d; }
static int RoDiff(HWND h, int x, int y, int w, int hh) {                 // pontos diferentes entre o ecra e a imagem de antes do clique, numa zona da janela
    if (!g_roD2 && !(g_roD2 = RoNew(RO_W, RO_H, g_roP2))) return 0; const int u = x - g_roAt.x, v = y - g_roAt.y; HDC s = GetDC(h); if (!s) return 0; BitBlt(g_roD2, u, v, w, hh, s, x, y, SRCCOPY); ReleaseDC(h, s); GdiFlush(); int n = 0;
    for (int j = v; j < v + hh; j++) { const DWORD *a = g_roP2 + j * RO_W, *b = g_roPx + j * RO_W; for (int i = u; i < u + w; i++) { const DWORD p = a[i] & 0xffffff, q = b[i] & 0xffffff; if (p == q) continue; for (int k = 0; k < 24; k += 8) { const int e = (int)((p >> k) & 255) - (int)((q >> k) & 255); if (e > 3 || e < -3) { n++; break; } } } }
    return n;
}
static bool RoAt(HWND h, POINT c) { const int x = c.x - RO_A / 2, y = c.y - RO_B / 2, u = x - g_roAt.x, v = y - g_roAt.y; return u >= 0 && v >= 0 && u + RO_A <= RO_W && v + RO_B <= RO_H && RoDiff(h, x, y, RO_A, RO_B) * 25 > RO_A * RO_B; }   // debaixo do rato
static bool RoMaybe(HWND h, POINT c) {                                   // pode haver uma lista aberta debaixo do rato?
    if (!g_roT || h != g_roWnd) return false; const DWORD now = GetTickCount();
    if (g_roZt && now - g_roZt < 1500 && !Moved(c, g_roZp, 10)) { g_roZt = Nz(now); return false; }                                       // a mesma rodada: ja se sabe que e zoom
    if (g_roNew) { g_roNew = false; if (RoDiff(h, g_roAt.x, g_roAt.y, RO_W, RO_H) < 2500) { g_roT = 0; g_ownPop = 0; return false; } }   // o clique nao abriu nada
    if (RoAt(h, c)) return true; g_roZt = Nz(now); g_roZp = c; return false;
}
static void RoClick(HWND h, POINT c) {                                   // vai carregar-se num botao: como esta o ecra antes de a lista abrir
    g_roNew = true; g_roZt = 0; if (g_roT && h == g_roWnd && GetTickCount() - g_roT < 300000 && RoAt(h, c)) return;                         // nas setas da propria lista: fica a imagem de antes
    g_roT = 0; g_ownPop = 0; if (!g_roDC && !(g_roDC = RoNew(RO_W, RO_H, g_roPx))) return; HDC s = GetDC(h); if (!s) return; g_roAt.x = c.x - RO_W / 2; g_roAt.y = c.y > RO_H / 2 ? c.y - RO_H / 2 : 0;
    BitBlt(g_roDC, 0, 0, RO_W, RO_H, s, g_roAt.x, g_roAt.y, SRCCOPY); ReleaseDC(h, s); GdiFlush(); g_roWnd = h; g_roT = Nz(GetTickCount());
}
static void RoCheck(bool last) {                                         // o EuroScope ja tratou a roda: andou na lista ou mexeu no mapa?
    if (!g_ro.st) return; CLfrScreen *s = 0; for (int i = 0; i < 24; i++) if (g_screens[i] && g_screens[i] == g_ro.s) s = g_ro.s; if (!s || GetTickCount() - g_ro.t > 500) { g_ro.st = 0; return; }
    CPosition a, b; s->GetDisplayArea(&a, &b); const CLfrScreen::ZmB &o = g_ro.b; const double e = (o.ru.m_Latitude - o.ld.m_Latitude) * 1e-4, k = e < 0 ? -e : e;
    const double q[4] = { a.m_Latitude - o.ld.m_Latitude, a.m_Longitude - o.ld.m_Longitude, b.m_Latitude - o.ru.m_Latitude, b.m_Longitude - o.ru.m_Longitude }; bool same = true; for (int i = 0; i < 4; i++) if (q[i] > k || q[i] < -k) same = false;
    if (same) { g_ro.st = last ? 0 : 2; return; }
    g_ro.st = 0; g_roZt = Nz(GetTickCount()); g_roZp = g_ro.c;
    if (s->MsgWheel(g_ro.c, g_ro.d) || s->S2Wheel(g_ro.c, g_ro.d) || s->SqWheel(g_ro.c, g_ro.d) || (s->ground && s->ApWheel(g_ro.c, g_ro.d))) s->ZoomFrom(o, 1.0); else s->ZoomFrom(o, s->ground ? CLfrScreen::WheelF(g_ro.d) : 1.0);
}
static LRESULT __stdcall RoMsgProc(int code, WPARAM wp, LPARAM lp) { RoMsg *m = (RoMsg *)lp; if (code == 0 && wp == 1 && g_roId && m->m == g_roId) { m->m = 0; RoCheck(false); } return CallNextHookEx(g_roHk, code, wp, lp); }
static bool RoWheel(HWND h, CLfrScreen *s, POINT c, int d) {             // true = a roda passa para o EuroScope
    if (!d) return false; const bool win = s->MsgOver(c) || s->S2In(c) || s->SqIn(c) || (s->ground && M(MD_APPW) && s->ApInside(c)), map = X(MX_MOU) && s->ground && s == g_zoomScr; if ((!map && !(win && g_ownPop)) || !RoMaybe(h, c)) return false;   // fora do radar de solo so interessam as janelas do plugin com uma lista dele aberta por cima
    if (!g_roHk) { g_roId = RegisterWindowMessageA("LFR_WHEEL"); g_roHk = SetWindowsHookExA(3, RoMsgProc, NULL, GetCurrentThreadId()); if (!g_roHk) return false; }
    if (!s->ZoomBase(c, g_ro.b)) return false; g_ro.s = s; g_ro.c = c; g_ro.d = d; g_ro.t = GetTickCount(); g_ro.st = 1; PostThreadMessageA(GetCurrentThreadId(), g_roId, 0, 0); return true;
}
