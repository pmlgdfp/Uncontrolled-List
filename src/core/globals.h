// ===================== v100: dados globais (Lost List, F11, area VFR) =====================
// ---- Lost List (como nos sistemas reais): voos sob a minha responsabilidade (assumidos por mim) que, ainda
// no ar, perderam a vigilancia: o radar deixou de atualizar (coasting) ou o transponder deixou de dar Mode C.
// A torre continua responsavel ate aterrarem, por isso ficam na lista enquanto estiverem perdidos.
// Saem sozinhos quando o radar volta, quando aterram, quando deixam de ser meus ou quando o piloto se desliga
// (na VATSIM isso acaba o voo). Nao entram se estiverem a menos de 5 NM do destino (ADES filter, como no TopSky).
struct LostRec { char cs[12]; DWORD lastSeen; double la, lo; char sq[6]; char t[6]; char why[6]; bool lost, chk, used; DWORD lostAt; };
static LostRec g_lost[40];
static LostRec *LostFind(const char *cs, bool make) {
    int fr = -1;
    for (int i = 0; i < 40; i++) {
        if (g_lost[i].used && ieq(g_lost[i].cs, cs)) return &g_lost[i];
        if (!g_lost[i].used && fr < 0) fr = i;
    }
    if (!make || fr < 0) return 0;
    LostRec &r = g_lost[fr];
    scpy(r.cs, cs, 12); r.used = true; r.lost = false; r.chk = false; r.sq[0] = 0; r.t[0] = 0; r.why[0] = 0; r.lastSeen = GetTickCount();
    return &r;
}
static int LostCount() { int n = 0; for (int i = 0; i < 40; i++) if (g_lost[i].used && g_lost[i].lost) n++; return n; }
static void LostUpdate(CPlugIn *pl) {
    bool seen[40]; for (int i = 0; i < 40; i++) seen[i] = false;
    for (CFlightPlan fp = pl->FlightPlanSelectFirst(); fp.IsValid(); fp = pl->FlightPlanSelectNext(fp)) {
        const char *cs = fp.GetCallsign();
        LostRec *r = LostFind(cs, false);
        if (!fp.GetTrackingControllerIsMe()) continue;                  // ja nao e meu: sai (nao fica marcado)
        CRadarTarget rt = fp.GetCorrelatedRadarTarget();
        if (!rt.IsValid() || !rt.GetPosition().IsValid()) continue;     // sem alvo nenhum: piloto saiu
        CRadarTargetPositionData pos = rt.GetPosition();
        int alt = pos.GetPressureAltitude(), gs = pos.GetReportedGS();
        if (alt < 300 && gs < 60) continue;                             // no chao: aterrou (ou ainda nao saiu)
        bool coast = pos.GetReceivedTime() > 15, noC = !pos.GetTransponderC();
        if (!coast && !noC) continue;                                   // radar normal: nao esta perdido
        if (!r) {
            CFlightPlanData fd = fp.GetFlightPlanData();
            if (ieq(fd.GetDestination(), g_apt)) {                     // ADES filter: perto de Faro nao entra
                CPosition a = pos.GetPosition(), f; f.m_Latitude = ARP_LA; f.m_Longitude = ARP_LO;
                if (a.DistanceTo(f) < 5.0) continue;
            }
            r = LostFind(cs, true); if (!r) continue;
            LFR_SYSTEMTIME st; GetSystemTime(&st);
            int m = st.wHour * 60 + st.wMinute;
            r->t[0] = (char)('0' + m / 600); r->t[1] = (char)('0' + (m / 60) % 10); r->t[2] = (char)('0' + (m % 60) / 10); r->t[3] = (char)('0' + m % 10); r->t[4] = 0;
            r->lost = true; r->lostAt = GetTickCount();
        }
        r->la = pos.GetPosition().m_Latitude; r->lo = pos.GetPosition().m_Longitude;
        scpy(r->sq, fp.GetControllerAssignedData().GetSquawk(), 6);
        scpy(r->why, coast ? "CST" : "NO C", 6);
        seen[r - g_lost] = true;
    }
    for (int i = 0; i < 40; i++) if (g_lost[i].used && !seen[i]) g_lost[i].used = false;   // recuperado, aterrou, saiu ou ja nao e meu
}
static void LostPos(double la, double lo, char *o) {   // "3705N00758W"
    int k = 0; double a = la < 0 ? -la : la, b = lo < 0 ? -lo : lo;
    int d = (int)a, m = (int)((a - d) * 60.0);
    o[k++] = (char)('0' + d / 10); o[k++] = (char)('0' + d % 10); o[k++] = (char)('0' + m / 10); o[k++] = (char)('0' + m % 10); o[k++] = la < 0 ? 'S' : 'N';
    d = (int)b; m = (int)((b - d) * 60.0);
    o[k++] = (char)('0' + d / 100); o[k++] = (char)('0' + (d / 10) % 10); o[k++] = (char)('0' + d % 10);
    o[k++] = (char)('0' + m / 10); o[k++] = (char)('0' + m % 10); o[k++] = lo < 0 ? 'W' : 'E'; o[k] = 0;
}

// ---- area dos voos VFR (List_VFR_FPL_Area do TopSky)
static const double VFR_AREA[][2] = {
    { 42.2955958, -9.2532349 }, { 32.7503226, -17.9956055 }, { 32.0453328, -16.6882324 }, { 36.9520867, -7.2207642 },
    { 38.182069, -6.9213867 }, { 38.4836948, -7.2015381 }, { 38.9893026, -6.8719482 }, { 39.4446776, -7.0532227 },
    { 40.1704789, -6.7730713 }, { 41.0337871, -6.6467285 }, { 41.463312, -6.1468506 }, { 41.9431487, -5.9793091 } };
static bool InVfrArea(double la, double lo) {
    const int n = sizeof(VFR_AREA) / sizeof(VFR_AREA[0]); bool in = false;
    for (int i = 0, j = n - 1; i < n; j = i++) {
        double yi = VFR_AREA[i][0], xi = VFR_AREA[i][1], yj = VFR_AREA[j][0], xj = VFR_AREA[j][1];
        if (((yi > la) != (yj > la)) && (lo < (xj - xi) * (la - yi) / (yj - yi) + xi)) in = !in;
    }
    return in;
}

// ---- F11: ecra inteiro, sem a barra de titulo do Windows e sem a barra de menus do EuroScope (CONNECT, etc.)
static HHOOK g_kHook = 0; static int g_tbH = 0;
static bool g_full = false; static HWND g_fullWnd = 0; static LONG g_fullStyle = 0; static WINDOWPLACEMENT g_fullWp;
static void ToggleFull() {
    if (!g_full) {
        HWND h = GetActiveWindow(); if (!h) h = GetForegroundWindow(); if (!h) return;
        HWND r = GetAncestor(h, 3); if (r) h = r;                        // janela principal do EuroScope
        DWORD pid = 0; GetWindowThreadProcessId(h, &pid); if (pid != GetCurrentProcessId()) return;
        MONITORINFO mi; mi.cbSize = sizeof(mi);
        if (!GetMonitorInfoA(MonitorFromWindow(h, 2), &mi)) return;
        g_fullWnd = h; g_fullStyle = GetWindowLongA(h, -16);
        g_fullWp.length = sizeof(WINDOWPLACEMENT); GetWindowPlacement(h, &g_fullWp);
        if (IsZoomed(h)) ShowWindow(h, 9);
        SetWindowLongA(h, -16, g_fullStyle & ~(0x00C00000L | 0x00040000L | 0x01000000L));   // sem titulo, sem moldura
        int tb = (g_tbH > 0 && g_tbH < 120) ? g_tbH : 0;   // a barra do EuroScope fica acima do ecra
        RECT m = mi.rcMonitor;
        SetWindowPos(h, 0, m.left, m.top - tb, m.right - m.left, m.bottom - m.top + tb, 0x0020 | 0x0004);
        g_full = true;
    } else {
        HWND w = g_fullWnd; g_full = false; if (!w) return;
        SetWindowLongA(w, -16, g_fullStyle & ~0x01000000L);
        SetWindowPlacement(w, &g_fullWp);
        SetWindowPos(w, 0, 0, 0, 0, 0, 0x0020 | 0x0004 | 0x0001 | 0x0002);
    }
}
static void RefreshAllLfr();
#include "controls/keys.h"
#include "tower/strip_letter.h"
static bool BarEnter(bool);                                         // windows/full_screen.h
static DWORD g_rcKey = 0, g_rcClk = 0; static POINT g_rcPt; static void *g_rcScr = 0;   // windows/messages.h: NUM + e ultimo clique no mapa, para saber se foi num aviao
static void FwKey();                                                // core/topsky_hooks.h
static bool TeEsc();                                                // routes/vectors.h
static void QdKey();                                                // core/export.h: .QD escrito na linha de comandos
static LRESULT __stdcall LfrKeyProc(int code, WPARAM wp, LPARAM lp) {
    if (code == 0 && wp == 0x87 && !(lp & 0x80000000)) RefreshAllLfr();   // F24 (Radar Menu, controls/mouse.h): mostrar logo
    if (code == 0 && wp == 0x1B && !(lp & 0x80000000) && TeEsc()) return 1;   // Esc: larga o vetor
    if (code == 0 && wp == 0x6B) g_rcKey = Nz(GetTickCount());               // NUM +: selecionar pelo indicativo
    if (code == 0 && BoxKey(wp, lp)) return 1;                               // letra no quadrado da fita (tower/strip_letter.h)
    if (X(MX_KEY) && code == 0 && FkKey(wp, lp)) return 1;                                // Ctrl+F (controls/keys.h)
    if (M(MD_APPS) && code == 0 && wp == 0x0D && !(lp & 0xC0000000)) QdKey();
    if (X(MX_KEY) && code == 0 && wp == 0x0D && !(lp & 0xC0000000)) FwKey();               // Enter na janela Flight Plan do TopSky = Apply
    if (M(MD_MSG) && code == 0 && wp == 0x0D && !(lp & 0xC0000000) && BarEnter(false)) return 1;   // Enter: a Message Window envia para o separador aberto
    if (M(MD_MSG) && code == 0 && wp == 0x6A && !(lp & 0xC0000000) && BarEnter(true)) return 1;    // NUM *: para a frequencia, ao aviao selecionado
    if (M(MD_FULL) && code == 0 && wp == 0x7A) {   // F11
        if (!(lp & 0x80000000L) && !(lp & 0x40000000L)) ToggleFull();
        return 1;
    }
    return CallNextHookEx(g_kHook, code, wp, lp);
}
static DWORD g_clkTick = 0; static POINT g_clkPt;   // ultimo clique com o botao esquerdo no radar
static char g_extCs[12] = ""; static bool g_extAuto = true;   // ultimo avião selecionado (Extended Label)
