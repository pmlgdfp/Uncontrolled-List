// LPPC Tools - plugin pessoal para EuroScope (Faro)
//  - Janela "Posicoes Ativas": posicoes de controlo ligadas, com FREQ
//  - Janela "Tempo ARR/DEP": linha de tempo em segundos (0 em cima):
//      ARR = tempo ate a soleira (conta para tras a cada segundo, sem saltos de 5 s)
//      DEP = tempo desde o inicio da corrida de descolagem
// Commands: .LFRPOS (active positions)   .LFRTIMER or .LFRTEMPO (ARR/DEP timer)
//           .LFRTIMER 180 (scale up to 180 s)
#include "core/win32.h"
#define LFR_NAME g_mdName                                              // "LPPC Tools" ou o nome da parte (core/parts.h); o nome interno (CPlugIn) e o mesmo
#include "EuroScopePlugIn.h"
#include "data/font_windows.h"
#include "data/font_lists.h"
#include "data/font_areas.h"
#include "data/font_areas_zoom.h"
#include "data/font_labels.h"
#include "core/parts.h"
using namespace EuroScopePlugIn;

// ------------------------------------------------------------------ utilitarios
static int slen(const char *s) { int n = 0; while (s && s[n]) n++; return n; }
static void scpy(char *d, const char *s, int max) {
    int i = 0;
    if (s) for (; s[i] && i < max - 1; i++) d[i] = s[i];
    d[i] = 0;
}
static char upc(char c) { return (c >= 'a' && c <= 'z') ? (char)(c - 32) : c; }
static bool ieq(const char *a, const char *b) {
    if (!a || !b) return false;
    while (*a && *b) { if (upc(*a) != upc(*b)) return false; a++; b++; }
    return *a == *b;
}
static bool istarts(const char *a, const char *p) {
    if (!a) return false;
    while (*p) { if (upc(*a) != upc(*p)) return false; a++; p++; }
    return true;
}
static bool isAtis(const char *cs) {  // qualquer indicativo acabado em ATIS (LPFR_ATIS, LPPT_D_ATIS, ...)
    int n = slen(cs);
    return n >= 4 && istarts(cs + n - 4, "ATIS");
}
static int scmp(const char *a, const char *b) {
    while (*a && *a == *b) { a++; b++; }
    return (unsigned char)*a - (unsigned char)*b;
}
static int itos(int v, char *b) {  // devolve comprimento
    char t[16]; int n = 0; bool neg = v < 0; unsigned u = neg ? -v : v;
    do { t[n++] = (char)('0' + u % 10); u /= 10; } while (u);
    int k = 0; if (neg) b[k++] = '-';
    while (n) b[k++] = t[--n];
    b[k] = 0; return k;
}
static int stoi(const char *s) {
    int v = 0; bool any = false;
    while (*s == ' ') s++;
    while (*s >= '0' && *s <= '9') { v = v * 10 + (*s - '0'); s++; any = true; }
    return any ? v : -1;
}
static void fmt_mmss(int sec, char *b) {  // "1:25"
    if (sec < 0) sec = 0;
    int k = itos(sec / 60, b); b[k++] = ':';
    int s = sec % 60; b[k++] = (char)('0' + s / 10); b[k++] = (char)('0' + s % 10); b[k] = 0;
}
static void fmt_freq(double f, char *b) {  // "120.755"
    int khz = (int)(f * 1000.0 + 0.5);
    int k = itos(khz / 1000, b); b[k++] = '.';
    int r = khz % 1000;
    b[k++] = (char)('0' + r / 100); b[k++] = (char)('0' + (r / 10) % 10); b[k++] = (char)('0' + r % 10); b[k] = 0;
}
static double angdiff(double a, double b) {
    double d = a - b;
    while (d > 180.0) d -= 360.0;
    while (d < -180.0) d += 360.0;
    return d < 0 ? -d : d;
}
static double sind(double deg) {   // seno em graus (sem biblioteca matematica)
    while (deg > 180.0) deg -= 360.0;
    while (deg < -180.0) deg += 360.0;
    double x = deg * 3.14159265358979 / 180.0, x2 = x * x;
    return x * (1 - x2 / 6 * (1 - x2 / 20 * (1 - x2 / 42 * (1 - x2 / 72 * (1 - x2 / 110)))));
}
static double absd(double v) { return v < 0 ? -v : v; }
static DWORD Nz(DWORD t) { return t ? t : 1; }                       // v185: instante, nunca zero. (Antes era "| 1", que o punha 1 ms no futuro: se a conta era feita logo a seguir dava um numero enorme, e a pressao piscava e o fim do vetor perdia-se)
static RECT mkrect(int l, int t, int r, int b) { RECT x; x.left = l; x.top = t; x.right = r; x.bottom = b; return x; }

// ------------------------------------------------------------------ dados de Faro
static CPosition P(double la, double lo) { CPosition p; p.m_Latitude = la; p.m_Longitude = lo; return p; }
// extremos da pista 10/28 (mesmos pontos da pista vermelha do mapa)
static double THR10_LA = 37.0 + 1.0 / 60 + 2.000 / 3600, THR10_LO = -(7.0 + 59.0 / 60 + 8.210 / 3600);
static double THR28_LA = 37.0 + 0.0 / 60 + 48.420 / 3600, THR28_LO = -(7.0 + 57.0 / 60 + 32.550 / 3600);

// ------------------------------------------------------------------ partidas (corrida de descolagem)
struct DepTrack { char cs[16]; DWORD start; int lastGs; bool active; DWORD seen; bool used; };
static DepTrack g_dep[40];
// chegadas confirmadas: so entram no tempo depois de vistas no ar na final (evita avioes no chao, ex. no holding point)
struct ArrLatch { char cs[16]; DWORD seen; bool used; };
static ArrLatch g_arrOk[40];
// velocidade calculada pelas duas ultimas posicoes do radar (kt); -1 se nao der para calcular
static int CalcSpeed(CRadarTarget &rt, CRadarTargetPositionData &pos) {
    CRadarTargetPositionData pr = rt.GetPreviousPosition(pos);
    if (!pr.IsValid()) return -1;
    int dt = pr.GetReceivedTime() - pos.GetReceivedTime();
    if (dt <= 0 || dt > 30) return -1;
    return (int)(pos.GetPosition().DistanceTo(pr.GetPosition()) / (double)dt * 3600.0 + 0.5);
}
// v137: no chao e ate ~700 ft o .ese tira os avioes do radar (avioes_no_chao.txt) e o EuroScope deixa de ligar o alvo ao
// plano de voo. Ai liga-se pelo indicativo: senao o temporizador ARR/DEP, o fim do voo e a Extended Label ficavam sem dados.
static CFlightPlan FpOf(CPlugIn *pl, CRadarTarget &rt) {
    CFlightPlan fp = rt.GetCorrelatedFlightPlan(); if (fp.IsValid()) return fp;
    CRadarTargetPositionData p = rt.GetPosition();
    return p.IsValid() && p.GetPressureAltitude() < 1500 ? pl->FlightPlanSelect(rt.GetCallsign()) : fp;
}
static CRadarTarget RtOf(CPlugIn *pl, CFlightPlan &fp) {
    CRadarTarget rt = fp.GetCorrelatedRadarTarget(); if (rt.IsValid()) return rt;
    CRadarTarget r2 = pl->RadarTargetSelect(fp.GetCallsign());
    return r2.IsValid() && r2.GetPosition().IsValid() && r2.GetPosition().GetPressureAltitude() < 1500 ? r2 : rt;
}
// rumo do aviao: em baixo o EuroScope da 0 (norte) enquanto o aviao esta fora do radar, e a linha de 2 min apontava para cima
// na corrida de descolagem. Ai calcula-se pelas ultimas posicoes; sem elas, usa-se a proa que o aviao manda.
static double TrkOf(CRadarTarget &rt) {
    double t = rt.GetTrackHeading(); CRadarTargetPositionData p = rt.GetPosition();
    if (!p.IsValid() || p.GetPressureAltitude() >= 2500) return t;
    CPosition a = p.GetPosition(); CRadarTargetPositionData q = p;
    for (int i = 0; i < 4; i++) {
        q = rt.GetPreviousPosition(q); if (!q.IsValid()) break;
        CPosition b = q.GetPosition(); if (b.DistanceTo(a) > 0.03) return b.DirectionTo(a);
    }
    return p.GetReportedHeadingTrueNorth();
}
// SID/STAR sem a transicao automatica do ficheiro de setor ("SOTEX2VxELVAR" -> "SOTEX2V")
static const char *ProcBase(const char *s) {
    static char o[4][16]; static int k = 0; char *d = o[k = (k + 1) & 3]; int n = 0;
    if (!s) s = "";
    for (; s[n] && n < 15; n++) {
        if ((s[n] == 'x' || s[n] == 'X') && n >= 4 && s[n - 1] >= 'A' && s[n - 1] <= 'Z' && s[n - 2] >= '0' && s[n - 2] <= '9') break;
        d[n] = s[n];
    }
    d[n] = 0; return d;
}
// v187: nomes como no AIP. No sector da vACC alguns vem encurtados (ETOL1F = ETTOL1F, SOT9C = SOTEX9C, ALA9A = ALAGU9A, GIM8A = GIMAL8A): so muda o que se ve; para o EuroScope vao sempre os nomes dele
static void ProcReal(char *d, int mx) {
    static const char *const T[4][2] = { { "ETOL", "ETTOL" }, { "SOT", "SOTEX" }, { "ALA", "ALAGU" }, { "GIM", "GIMAL" } };
    for (int i = 0; i < 4; i++) {
        int k = 0, n = 0; while (T[i][0][k] && d[k] == T[i][0][k]) k++; if (T[i][0][k] || d[k] < '0' || d[k] > '9') continue; char t[24];
        for (const char *q = T[i][1]; *q; q++) t[n++] = *q; for (const char *q = d + k; *q && n < 22; q++) t[n++] = *q; t[n] = 0; if (n < mx) for (int j = 0; j <= n; j++) d[j] = t[j]; return;
    }
}
static const char *ProcName(const char *s) { char *d = (char *)ProcBase(s); ProcReal(d, 16); return d; }
#include "tower/sequence.h"
static int g_scaleMax = 180;   // v172: 0 a 180 s, de 10 em 10 (tem de ter os 40, 60 e 120)
#include "traffic/beyond_range.h"
#include "core/globals.h"
static void LfrSay(CPlugIn *pl, const char *h, const char *s, const char *m, bool a, bool b, bool c, bool d, bool e);   // windows/messages.h
#include "tower/slots.h"
#include "data/app_map.h"
#include "setup/map_updates.h"
#include "windows/weather.h"
#include "tower/ctot_network.h"
#include "core/shared_values.h"
#include "routes/route.h"
#include "core/window_positions.h"
#include "core/version.h"
#include "labels/cpdlc_state.h"
#include "labels/aircraft.h"
#include "map/topsky_map.h"
#include "windows/sensors.h"
#include "map/area_numbers.h"
#include "alerts/conflict.h"
#include "labels/label_layout.h"
#include "traffic/landed.h"

class CLfrScreen; void AptCmd(CPlugIn *pl, const char *q);
static CLfrScreen *g_screens[24];
static CLfrScreen *g_panScr = 0, *g_rScr = 0; static bool g_panOn = false, g_rUp = false, g_rBg = false;   // rato (controls/mouse.h)
static HWND g_rWnd = 0; static POINT g_rDn;   // direito carregado em cima do radar: o mapa nao anda (v136)
static CLfrScreen *g_lScr = 0; static int g_lSt = 0; static POINT g_lPt; static COLORREF g_lPix[9];               // esquerdo: em cima de uma janela? (ver o duplo clique)
static int g_rSt = 0; static POINT g_rPt; static DWORD g_rTick = 0; static COLORREF g_rPix[9];
static void RadarMenuGo() {   // tecla F24 = Radar Menu (TopSkySettingsLocal.txt)
    if (g_rBg && GetTickCount() - g_rTick < 2500) { keybd_event(0x87, 0, 0, 0); keybd_event(0x87, 0, 2, 0); }
    g_rScr = 0; g_rSt = 0;
}
static CLfrScreen *g_zoomScr = 0; static DWORD g_zoomTick = 0; static HHOOK g_hook = 0;
static HHOOK g_roHk = 0; static DWORD g_ownPop = 0; static RECT RoOwn(RECT r) { g_ownPop = GetTickCount() | 1; return r; }   // v204: uma lista aberta por este plugin (controls/list_wheel.h)
#define OpenPopupList(a, b, c) OpenPopupList(RoOwn(a), b, c)
static void RoCheck(bool last);
static LRESULT __stdcall LfrMouseProc(int code, WPARAM wp, LPARAM lp);
static void RefreshAllLfr();

#include "windows/messages.h"
#include "core/primary_frequency.h"
#include "windows/full_screen.h"
#include "routes/star_points.h"
#include "labels/always_callsign.h"
#include "core/aircraft_speed.h"
#include "core/export.h"
#include "routes/vfr.h"
#include "routes/prediction.h"
#include "routes/directs.h"
#include "core/topsky_hooks.h"
#include "alerts/conflict_all.h"
#include "labels/callsign_star.h"
#include "windows/atis.h"
#include "lists/auto_clearance.h"
#include "setup/startup.h"
#include "core/local_server.h"
#include "labels/entry_triangle.h"
#include "setup/first_run.h"
#include "setup/vacc_files.h"
#include "tower/runway_state.h"
#include "tower/dep_sequence.h"
#include "tower/line_up_behind.h"
#include "tower/ground_states.h"
#include "tower/strip_areas.h"
static bool SqArrEta(CPlugIn *pl, const char *cs, char *out) {   // hora prevista de aterragem (UTC, hhmm)
    CRadarTarget rt = pl->RadarTargetSelect(cs);
    if (!rt.IsValid()) return false;
    CRadarTargetPositionData pos = rt.GetPosition();
    int gs = pos.GetReportedGS(); if (gs < 60) return false;
    CPosition t10 = P(THR10_LA, THR10_LO), t28 = P(THR28_LA, THR28_LO), ac = pos.GetPosition();
    double d = t10.DistanceTo(ac); double d2 = t28.DistanceTo(ac); if (d2 < d) d = d2;
    int sec = (int)(d / gs * 3600.0) - pos.GetReceivedTime();
    LFR_SYSTEMTIME st; GetSystemTime(&st);
    int m = st.wHour * 60 + st.wMinute + (st.wSecond + (sec > 0 ? sec : 0) + 30) / 60;
    m %= 1440;
    out[0] = (char)('0' + m / 600); out[1] = (char)('0' + (m / 60) % 10);
    out[2] = (char)('0' + (m % 60) / 10); out[3] = (char)('0' + m % 10); out[4] = 0;
    return true;
}
static void SyIn(CPlugIn *pl, const char *s);                          // tower/strip_sync.h
static CLfrScreen *g_s2Scr = 0; static int g_lstMenu = -1; static void ScFnGo(int id, const char *s);   // map/second_radar.h, lists/list_style.h

// ------------------------------------------------------------------ plugin
static DWORD g_lastFnTick = 0; static int g_lastFnId = 0;
#include "map/app_menus.h"
#include "tower/sid_menu.h"
#include "tower/stand_for_all.h"
static void HandleFn(CPlugIn *pl, int FunctionId, const char *sItemString, RECT Area) {
    if (FunctionId >= 7111 && FunctionId <= 7114) {   // stand de uma partida (Departure List, coluna STD)
        if (!g_depEditCs[0]) return;
        DWORD now = GetTickCount();
        if (FunctionId == g_lastFnId && now - g_lastFnTick < 250) return;
        g_lastFnId = FunctionId; g_lastFnTick = now;
        DepStand *ds = DepStandGet(g_depEditCs, true); if (!ds) return;
        if (FunctionId == 7113) { pl->OpenPopupEdit(Area, 7114, ds->st); g_lastFnId = 0; return; }
        if (FunctionId == 7112) { ds->man = false; ds->st[0] = 0; }
        else {
            char v[8]; int k = 0;
            for (const char *p = sItemString ? sItemString : ""; *p && k < 7; p++) if (*p != ' ') v[k++] = upc(*p);
            v[k] = 0; scpy(ds->st, v, 8); ds->man = v[0] != 0;
        }
        { int sd, ix; if (SeqFind(g_depEditCs, sd, ix)) { Strip &q = sd ? g_below[ix] : g_above[ix]; if (!q.arr) { scpy(q.stand, ds->st, 8); q.standManual = ds->man; SyMark(); } } }   // a fita da RWY Sequence fica com a mesma
        RefreshAllLfr(); return;
    }
    if (FunctionId >= 7170 && FunctionId <= 7171 + AO_N) {   // v190: campo da janela do ATIS (7170 = linha de informacao, 7171... = os outros, o ultimo = pista)
        if (!AtTyped(FunctionId - 7171, sItemString)) LfrSay(g_msgPl, "Message", LFR_NAME, "ATIS: that value is not valid.", true, false, false, false, false); RefreshAllLfr(); return;
    }
    if (FunctionId == 7116) {   // TEXT2 escrito numa das listas
        // O EuroScope interpreta o que se escreve no scratch pad: um nome de ponto vira um direto, "H120" uma proa,
        // "PUSH" um estado, etc., e o texto desaparece. Um * a frente evita isso: e posto aqui e nao aparece nas listas.
        if (!g_txtEditCs[0]) return;
        DWORD now = GetTickCount();
        if (FunctionId == g_lastFnId && now - g_lastFnTick < 250) return;
        g_lastFnId = FunctionId; g_lastFnTick = now;
        char v[64]; int k = 0; const char *p = sItemString ? sItemString : "";
        while (*p == ' ' || *p == '*') p++;
        if (*p) { v[k++] = '*'; while (*p && k < 60) v[k++] = *p++; while (k > 1 && v[k - 1] == ' ') k--; }
        v[k] = 0;
        CFlightPlan fp = pl->FlightPlanSelect(g_txtEditCs);
        if (fp.IsValid() && !fp.GetControllerAssignedData().SetScratchPadString(v))
            LfrSay(pl, "Message", LFR_NAME, "TEXT2 not changed (another controller has this flight)", true, true, false, false, false);
        RefreshAllLfr(); return;
    }
    if (FunctionId >= 7121 && FunctionId <= 7124) {   // Message Window
        DWORD now = GetTickCount(); if (FunctionId == g_lastFnId && now - g_lastFnTick < 250) return;
        g_lastFnId = FunctionId; g_lastFnTick = now; MsgFn(pl, FunctionId, sItemString); RefreshAllLfr(); return;
    }
    if (FunctionId == 7140) {   // etiqueta do radar, tipo de aeronave: mostrar / tirar a rota (Tags_TopSky.txt)
        DWORD now = GetTickCount(); if (FunctionId == g_lastFnId && now - g_lastFnTick < 250) return;
        g_lastFnId = FunctionId; g_lastFnTick = now; CFlightPlan fp = pl->FlightPlanSelectASEL(); if (fp.IsValid()) NrToggle(fp.GetCallsign()); RefreshAllLfr(); return;
    }
    if ((FunctionId >= 7130 && FunctionId <= 7132) || (FunctionId >= 7160 && FunctionId <= 7164)) {   // Shortcut..., segundo radar e menus das listas
        DWORD now = GetTickCount(); if (FunctionId == g_lastFnId && now - g_lastFnTick < 250) return;
        g_lastFnId = FunctionId; g_lastFnTick = now; ScFnGo(FunctionId, sItemString ? sItemString : ""); return;
    }
    if (FunctionId >= 7210 && FunctionId <= 7214) {   // menus da janela APP (map/app_menus.h)
        DWORD now = GetTickCount(); if (FunctionId == g_lastFnId && now - g_lastFnTick < 250) return;
        g_lastFnId = FunctionId; g_lastFnTick = now; ApFn(pl, FunctionId, sItemString, Area); return;
    }
    if (FunctionId >= 7220 && FunctionId <= 7225) { DWORD now = GetTickCount(); if (FunctionId == g_lastFnId && now - g_lastFnTick < 250) return; g_lastFnId = FunctionId; g_lastFnTick = now; SdFn(pl, FunctionId, sItemString); return; }   // SID de uma calha (tower/sid_menu.h)
    if (FunctionId < 7101 || FunctionId > 7105) return;
    DWORD now = GetTickCount();
    if (FunctionId == g_lastFnId && now - g_lastFnTick < 250) return;   // nao tratar duas vezes
    g_lastFnId = FunctionId; g_lastFnTick = now;
    int sd, ix;
    if (!g_editCs[0] || !SeqFind(g_editCs, sd, ix)) return;
    Strip &st = sd ? g_below[ix] : g_above[ix];
    char v[8]; int k = 0;
    for (const char *p = sItemString ? sItemString : ""; *p && k < 7; p++) if (*p != ' ') v[k++] = upc(*p);
    v[k] = 0;
    if (FunctionId == 7101) scpy(st.box, v, 4);
    else if (FunctionId == 7102 || FunctionId == 7103) { scpy(st.stand, v, 8); st.standManual = true; if (st.arr) { const Strip c = st; SetStandOf(c.cs, v); SgNew(pl, c.cs, v); } else if (DepStand *d = DepStandGet(st.cs, true)) { scpy(d->st, v, 8); d->man = v[0] != 0; } }   // escrita / escolhida a mao (v203: tambem para o Ground Radar)
    else if (FunctionId == 7104) {   // AUTO: a do Ground Radar ou, se ainda nao ha, a escolhida como o GR faz
        const char *a = st.arr ? AutoStand(pl, st.cs) : ""; if (!*a && st.arr) a = StandOf(st.cs); st.standManual = false; if (!st.arr) if (DepStand *d = DepStandGet(st.cs, false)) { d->man = false; d->st[0] = 0; }
        scpy(st.stand, a, 8); if (st.arr) { const Strip c = st; if (c.stand[0]) { SetStandOf(c.cs, c.stand); SgNew(pl, c.cs, c.stand); } }
    }
    else if (FunctionId == 7105) { pl->OpenPopupEdit(Area, 7102, st.stand); g_lastFnId = 0; return; }
    SyMark(); RefreshAllLfr();
}

static int SeqHeight() { return SQ_TB + 2 + g_rowsA * SQ_ROW + 3 + 4 + g_rowsB * SQ_ROW + 1; }

static void SuNome();
class CLfrPlugin : public CPlugIn {
public:
    HANDLE hFont, hFont2, hFont3, hFont4, hFont5, hFont6, hFont7;
    CLfrPlugin() : CPlugIn(COMPATIBILITY_CODE, g_mdName, "1.0", "Pedro Pinto", "(c) 2026-2027 Pedro Pinto") {
        if (MA() && g_std) SuNome();                                       // antes de o EuroScope abrir os ecras
        DWORD nf = 0;
        hFont = AddFontMemResourceEx((void *)g_fontData, (DWORD)sizeof(g_fontData), 0, &nf);
        hFont2 = AddFontMemResourceEx((void *)g_fontList, (DWORD)sizeof(g_fontList), 0, &nf);   // letra das listas
        hFont3 = AddFontMemResourceEx((void *)g_fontAreas, (DWORD)sizeof(g_fontAreas), 0, &nf);  // numeros das restricoes (TopSky: Areas_Label_Font)
        hFont4 = AddFontMemResourceEx((void *)g_fontSans, (DWORD)sizeof(g_fontSans), 0, &nf);    // titulos, menus e numeros do mapa
        hFont5 = AddFontMemResourceEx((void *)g_fontType, (DWORD)sizeof(g_fontType), 0, &nf);    // Sensor Status
        hFont6 = AddFontMemResourceEx((void *)g_fontZonas, (DWORD)sizeof(g_fontZonas), 0, &nf); g_znOk = hFont6 != 0;   // numeros das restricoes com o zoom
        hFont7 = AddFontMemResourceEx((void *)g_fontRadar, (DWORD)sizeof(g_fontRadar), 0, &nf); g_rdOk = hFont7 != 0; if (M(MD_LAB)) TgHook();   // etiquetas dos avioes
        if (M(MD_SEQ)) { int v = 1; JanGet(false, "LFR_RWA", v); g_rwOn = v != 0; v = 0; JanGet(false, "LFR_VL", v); g_sqVL = v != 0; }
        RegisterTagItemFunction("Route with times on/off", 7140);
        RegisterTagItemType("Callsign (uncorrelated track)", 7150); RegisterTagItemType("Callsign (uncorrelated track, detailed)", 7151); RegisterTagItemType("Pressure setting (label)", 7152); RegisterTagItemType("Pressure setting (detailed)", 7153);
        LoadStands(); if (g_std) LoadBravoDates(); if (!g_std) { if (M(MD_SLW)) g_capDef = true; else g_capRate = 0; }   // slots: noutro aeroporto so com .LFRCAP
        if (X(MX_UPD) && (g_std || !MA())) UpdStart();   // ver (sem aplicar) se a vACC mudou os mapas do Ground Radar
        g_hook = SetWindowsHookExA(WH_MOUSE, LfrMouseProc, NULL, GetCurrentThreadId());   // roda do rato no radar de solo
        g_kHook = SetWindowsHookExA(WH_KEYBOARD, LfrKeyProc, NULL, GetCurrentThreadId());  // F11: ecra inteiro
        g_msgPl = this; if (!g_barT && (X(MX_KEY | MX_BAR) || M(MD_MSG))) g_barT = SetTimer(0, 0, 120, BarTimer); { int v = MA() ? 0 : 1; JanGet(false, "LFR_BAR", v); g_barOn = v == 0; v = 1; JanGet(false, "LFR_AUTO", v); g_auOn = v != 0; v = 1; JanGet(false, "LFR_SYNC", v); g_syOn = v != 0; v = 1; JanGet(false, "LFR_STCA", v); g_cfOn = v != 0; }
        if (MA()) LfrSay(this, "Message", LFR_NAME, "Loaded (build 228). F11 = full screen. .LFRHELP = list of commands.", true, false, false, false, false); else LfrSay(this, "Message", LFR_NAME, "Loaded.", true, false, false, false, false);
        if (MA()) LfrSay(this, "Message", LFR_NAME, hFont ? "Radar font loaded (applies to labels after EuroScope restart)" : "Radar font could not be loaded",
                           true, false, false, false, false);
        if (X(MX_TSF)) TsFonts(); if (MA() && g_std) { PrfHeal(this); SpStart(); PrfAll(this); SuStart(); } if (!MA() && M(MD_TMA)) SuStartT(); if (!MA() && X(MX_GND)) GfStart();
    }
    virtual ~CLfrPlugin() {
        CmStop(); ExStop(); SgStop(); if (g_pnT) { KillTimer(0, g_pnT); g_pnT = 0; } if (g_sndT) { KillTimer(0, g_sndT); g_sndT = 0; } g_msgPl = 0; if (g_barT) { KillTimer(0, g_barT); g_barT = 0; } BarUndo(); TgUnhook(); g_rdOk = false; TsUnhook(); AtStop(); CfStop(); CsStarOff(); IaStop();
        if (g_full) ToggleFull();
        if (g_hook) { UnhookWindowsHookEx(g_hook); g_hook = 0; }
        if (g_kHook) { UnhookWindowsHookEx(g_kHook); g_kHook = 0; }
        if (g_roHk) { UnhookWindowsHookEx(g_roHk); g_roHk = 0; }
        g_zoomScr = 0; if (hFont) RemoveFontMemResourceEx(hFont); if (hFont2) RemoveFontMemResourceEx(hFont2);
        if (hFont3) RemoveFontMemResourceEx(hFont3); if (hFont4) RemoveFontMemResourceEx(hFont4); if (hFont5) RemoveFontMemResourceEx(hFont5); if (hFont6) RemoveFontMemResourceEx(hFont6); if (hFont7) RemoveFontMemResourceEx(hFont7);
    }
    virtual CRadarScreen *OnRadarScreenCreated(const char *sDisplayName, bool NeedRadarContent, bool GeoReferenced,
                                               bool CanBeSaved, bool CanBeCreated);
    virtual void OnTimer(int Counter);
    // METAR que o EuroScope recebe (o mesmo do ATIS / do aeroporto posto com .QD)
    virtual void OnNewMetarReceived(const char *sStation, const char *sFullMetar) {
        if (!sStation || !sFullMetar || !*sStation) return; if (!g_mt1[0] && slen(sStation) == 4) scpy(g_mt1, sStation, 5);
        bool had = *MetGet(g_metSel) != 0;
        MetSet(sStation, sFullMetar); if (AtP *q = AtOf(sStation)) AtMake(this, *q);
        if (!had && !ieq(sStation, g_metSel)) { scpy(g_metSel, sStation, 5); g_taf[0] = 0; g_tafOnce = false; g_atis[0] = 0; g_atisOnce = false; }
    }
    virtual void OnGetTagItem(CFlightPlan FlightPlan, CRadarTarget RadarTarget, int ItemCode, int, char sItemString[16], int *pColorCode, COLORREF *pRGB, double *) {
        if (ItemCode == 7150 || ItemCode == 7151) LinkTag(RadarTarget, ItemCode, sItemString, pColorCode, pRGB);
        else if (ItemCode == 7152 || ItemCode == 7153) QTag(this, FlightPlan, RadarTarget, ItemCode, sItemString, pColorCode, pRGB);
    }
    void UpdateDepartures();
    // stand atribuida pelo Ground Radar (mensagem "GRP/S/<stand>" no scratch pad)
    virtual void OnFlightPlanControllerAssignedDataUpdate(CFlightPlan FlightPlan, int DataType) {
        if (!FlightPlan.IsValid()) return;
        if (DataType == CTR_DATA_TYPE_GROUND_STATE) { GsSet(FlightPlan.GetCallsign(), FlightPlan.GetGroundState()); RefreshAllLfr(); return; }
        if (DataType == CTR_DATA_TYPE_HEADING || DataType == CTR_DATA_TYPE_DIRECT_TO) { const char *d = FlightPlan.GetControllerAssignedData().GetDirectToPointName(); VcMark(FlightPlan.GetCallsign(), DataType == CTR_DATA_TYPE_DIRECT_TO && d && d[0]); if (FlightPlan.GetTrackingControllerIsMe()) { CRadarTarget rt = RadarTargetSelect(FlightPlan.GetCallsign()); VcSync(FlightPlan, rt); } RefreshAllLfr(); return; }
        if (DataType != CTR_DATA_TYPE_SCRATCH_PAD_STRING) return;
        const char *sp = FlightPlan.GetControllerAssignedData().GetScratchPadString(); if (sp && istarts(sp, "LFR/")) { SyIn(this, sp + 4); return; }
        if (sp && GsMap(sp)) { GsSet(FlightPlan.GetCallsign(), sp); RefreshAllLfr(); return; }   // estado do Ground Radar (READY, DEICE...)
        if (sp && istarts(sp, "GRP/S/")) {
            char c[12], v[8]; scpy(c, FlightPlan.GetCallsign(), 12); scpy(v, sp + 6, 8); if (!SgIn(c, v)) return; const bool man = *KvGet(KvCs('P', c)) != 0;   // v225: vale a ultima mudanca, menos uma automatica que ainda nao sabia da escolhida a mao
            SgLay(c, v, man); RefreshAllLfr();
        }
    }
    // texto escrito na caixa (E, W, L...) ou na stand de uma fita
    virtual void OnFunctionCall(int FunctionId, const char *sItemString, POINT Pt, RECT Area) {
        if (FunctionId >= 7100 && FunctionId < 7400) g_ownPop = 0;
        HandleFn(this, FunctionId, sItemString, Area);
    }
    virtual void OnCompileFrequencyChat(const char *sSenderCallsign, double Frequency, const char *sChatMessage) { MsgFreqIn(sSenderCallsign, Frequency, sChatMessage); }
    virtual void OnCompilePrivateChat(const char *sSenderCallsign, const char *sReceiverCallsign, const char *sChatMessage) { MsgPrivIn(sSenderCallsign, sReceiverCallsign, sChatMessage); }
    virtual void OnFlightPlanDisconnect(CFlightPlan FlightPlan) {
        int sd, ix;
        if (FlightPlan.IsValid() && SeqFind(FlightPlan.GetCallsign(), sd, ix)) SeqTake(sd, ix);
    }
};
static CLfrPlugin *g_plugin = 0;

// ------------------------------------------------------------------ ecra
struct ArrItem { char cs[16]; int t; };
struct PosItem { char cs[20]; char fq[12]; };

class CLfrScreen : public CRadarScreen {
public:
    bool ground;
    bool tOn, pOn, sOn, aOn, slOn; int slx, sly;
    int tx, ty, px, py, sx, sy, ax, ay;
    CLfrScreen(bool isGround) {
        ground = isGround;
        tOn = (isGround || !MA()) && M(MD_TIM); pOn = !MA() && M(MD_POS); slOn = !MA() && M(MD_SLW); slx = 700; sly = 120; sOn = (isGround || !MA()) && M(MD_SEQ); sqFit = false; aOn = (isGround || !MA()) && M(MD_ARR); arX = arY = -1; arO[0] = arO[1] = 0;
        tx = 60; ty = 120; px = 360; py = 120; sx = 250; sy = 120; if (!isGround && !MA()) { sx = tx = 9000; slx = 800; }   // 9000 = ainda sem sitio: a direita, longe das listas do EuroScope
        InitWins(); ApInit(); BoxInit(); AtInit(); CpInit(); MsgInit(); S2Init();
        for (int i = 0; i < 24; i++) if (!g_screens[i]) { g_screens[i] = this; break; }
    }
    virtual ~CLfrScreen() {
        CpFree(); S2Free(); if (g_s2RcScr == this) g_s2RcScr = 0; if (g_tfHScr == this) { g_tfHScr = 0; g_nTfH = 0; }
        for (int i = 0; i < 24; i++) if (g_screens[i] == this) g_screens[i] = 0;
        if (g_zoomScr == this) g_zoomScr = 0; if (g_s2Scr == this) g_s2Scr = 0;
        if (g_panScr == this) { g_panScr = 0; g_panOn = false; } if (g_rScr == this) g_rScr = 0; if (g_lScr == this) g_lScr = 0;
    }
    virtual void OnAsrContentToBeClosed(void) { delete this; }
    void GdlOn() { int v = M(MD_DEP) ? 0 : 1; JanGet(false, "LFR_W9_on", v); if (!ground) lw[LW_GDL].on = v != 0; }
    void ModOn(int m) {                                                 // partes que chegaram de outra DLL (core/parts.h)
        const auto sv = [&](const char *n) { int v = 1; JanGet(ground, n, v); return v != 0; };   // o que se fechou fica fechado
        for (int i = 0; i < LW_GDL; i++) if (!ground && (m & 1 << i)) { char n[] = "LFR_W0_on"; n[5] = (char)('0' + i); lw[i].on = sv(n); } if (m & MD_TIM) tOn = sv("LFR_T_on"); if (m & MD_SEQ) { sOn = sv("LFR_S_on"); kOn = ground && sv("LFR_K_on"); } if (m & MD_ARR) aOn = sv("LFR_AR_on"); if (!ground) { if (m & MD_S2) s2On = true; if (m & MD_MSG) gOn = true; if (m & MD_NOT) nbOn = true; } if (m & MD_POS) pOn = true; if (m & MD_SLW) slOn = true;
    }

    void LoadInt(const char *name, int &v) {
        const char *s = GetDataFromAsr(name);
        if (s && *s) { int x = stoi(s); if (x >= 0) v = x; }
        JanGet(ground, name, v);                       // o que ficou gravado da ultima vez manda
    }
    void SaveInt(const char *name, int v) { char b[16]; itos(v, b); SaveDataToAsr(name, LFR_NAME, b); JanSet(ground, name, v); }
    virtual void OnAsrContentLoaded(bool Loaded) {
        int a = tOn ? 1 : 0, b = pOn ? 1 : 0, c = sOn ? 1 : 0;
        LoadInt("LFR_T_on", a); LoadInt("LFR_P_on", b); LoadInt("LFR_S_on", c);
        tOn = a != 0 && M(MD_TIM); pOn = b != 0 && M(MD_POS); sOn = c != 0 && M(MD_SEQ);
        { int d = slOn ? 1 : 0; LoadInt("LFR_SL_on", d); slOn = d != 0 && M(MD_SLW); LoadInt("LFR_SL_x", slx); LoadInt("LFR_SL_y", sly); }
        LoadInt("LFR_S_x", sx); LoadInt("LFR_S_y", sy); { int d = ground ? 1 : 0; LoadInt("LFR_K_on", d); kOn = d != 0 && M(MD_SEQ); LoadInt("LFR_K_x", kx); LoadInt("LFR_K_y", ky); d = g_pkR; LoadInt("LFR_K_n", d); if (d >= 3 && d <= 30) g_pkR = d; }
        { int d = aOn ? 1 : 0; LoadInt("LFR_AR_on", d); aOn = (ground || !MA()) && d != 0 && M(MD_ARR); LoadInt("LFR_AR_x", arX); LoadInt("LFR_AR_y", arY); }
        { int a = g_rowsA, b = g_rowsB; LoadInt("LFR_S_ra", a); LoadInt("LFR_S_rb", b);
          if (a >= 1 && a <= 12) g_rowsA = a; if (b >= 2 && b <= 20) g_rowsB = b; }
        if (ground) { int k = g_sk, v = 0; LoadInt("LFR_S_k", k); LoadInt("LFR_S_v", v); if (k >= 80 && k <= 220) g_sk = k; if (v < 3) g_sk = 100; k = g_sqk; LoadInt("LFR_S_qk", k); if (k >= 70 && k <= 220) g_sqk = k; k = g_sqA; LoadInt("LFR_S_qa", k); if (k >= 1 && k <= 12) g_sqA = k; k = g_sqB; LoadInt("LFR_S_qb", k); if (k >= 2 && k <= 20) g_sqB = k; sqFit = v < 7; k = 0; LoadInt("LFR_S_qa", k); if (v == 7 && k && k < 6) { g_sqA = k + 1; if (g_sqB > 2) g_sqB--; SaveInt("LFR_S_qa", g_sqA); SaveInt("LFR_S_qb", g_sqB); SaveInt("LFR_S_v", 8); } }   // v159: o tamanho de antes da v152 (puxar o canto muda); v217: a vermelha desce uma calha, na mesma janela
        LoadInt("LFR_T_x", tx); LoadInt("LFR_T_y", ty); LoadInt("LFR_P_x", px); LoadInt("LFR_P_y", py);
        int m = g_scaleMax; LoadInt("LFR_T_mx2", m); if (m >= 30 && m <= 600) g_scaleMax = m;
        { int fn = g_finNm; LoadInt("LFR_FINAL", fn); if (fn >= 0 && fn <= 25) g_finNm = fn; }
        if (!ground) { int h = g_trfHi, l = g_trfLo; LoadInt("LFR_TRFH", h); LoadInt("LFR_TRFL", l); if (h <= 999 && l <= h) { g_trfHi = h; g_trfLo = l; } }
        { int c = g_capRate; LoadInt("LFR_CAP", c); if (c >= 0 && c <= 60) g_capRate = c;
          int a = g_capArr; LoadInt("LFR_CAPA", a); if (a >= 1 && a <= 60) g_capArr = a;
          int bm = g_bravoMode; LoadInt("LFR_BMODE", bm); if (bm >= 0 && bm <= 2) g_bravoMode = bm;
          int tm = g_term ? 1 : 0; LoadInt("LFR_TERM", tm); g_term = tm != 0; }
        LoadWins(); ApLoad(); BoxLoad(); AtLoad(); MsgLoad(); S2Load();
    }

    virtual bool OnCompileCommand(const char *cmd) {
        if (istarts(cmd, ".LFRAIRPORT")) { const char *q = cmd + 11; while (*q == ' ') q++; AptCmd(GetPlugIn(), q); return true; }
        if (!MA() && istarts(cmd, ".LFR")) {              // so os comandos das partes que estao ligadas
            static const struct { const char *c; int m; } K[] = { { ".LFRTEMPO", MD_TIM }, { ".LFRTIMER", MD_TIM }, { ".LFRDEP", MD_DEP }, { ".LFRUNC", MD_UNC }, { ".LFRTML", MD_TML }, { ".LFRLOST", MD_LOST }, { ".LFRCLOCK", MD_CLK }, { ".LFREXT", MD_EXT },
                { ".LFRSENSOR", MD_SEN }, { ".LFRSECT", MD_SEC }, { ".LFRETWR", MD_ETW }, { ".LFR2ND", MD_S2 }, { ".LFRMSG", MD_MSG }, { ".LFRCAP", MD_SLOT }, { ".LFRSLOTS", MD_SLW }, { ".LFRBOPEN", MD_SLOT }, { ".LFRBCLSD", MD_SLOT }, { ".LFRBAUTO", MD_SLOT }, { ".LFRFULL", MD_FULL }, { ".LFRMET", MD_MET }, { ".LFRSTCA", MD_STCA }, { ".LFRNOTAM", MD_NOT }, { ".LFRFINAL", MD_SEQ }, { ".LFRTRF", MD_TRF }, { ".LFRSEQ", MD_SEQ }, { ".LFRDSEQ", MD_SEQ }, { ".LFRVL", MD_SEQ }, { ".LFRTIDY", MD_SEQ | MD_ARR | MD_TIM | MD_APPW }, { ".LFRATIS", MD_ATIS }, { ".LFRAPP", MD_APPW }, { ".LFRARR", MD_ARR }, { ".LFRPOS", MD_POS }, { ".LFRSYNC", MD_SEQ | MD_ATIS | MD_RTE | MD_APPS | MD_APPW | MD_SLW } };
            static const struct { const char *c; int m; } Q[] = { { ".LFRGDL", MX_GDL }, { ".LFRTERM", MX_GND }, { ".LFRBAR", MX_BAR }, { ".LFRAUTO", MX_AUT }, { ".LFRMAPSOK", MX_UPD } };
            bool ok = false; for (const auto &k : K) if (istarts(cmd, k.c) && M(k.m)) ok = true; for (const auto &k : Q) if (istarts(cmd, k.c) && X(k.m)) ok = true; if (!ok) return false;
        }
        if (istarts(cmd, ".LFRTEMPO") || istarts(cmd, ".LFRTIMER")) {
            int v = stoi(cmd + 9);
            if (v >= 30 && v <= 600) { g_scaleMax = v; tOn = true; SaveInt("LFR_T_mx2", v); }
            else tOn = !tOn;
            SaveInt("LFR_T_on", tOn ? 1 : 0);
            RequestRefresh();
            return true;
        }
        {   // listas e janelas do ecra TopSky
            static const char *const C[] = { ".LFRDEP", ".LFRUNC", ".LFRTML", ".LFRLOST", ".LFRCLOCK", ".LFREXT", ".LFRSENSOR", ".LFRSECT", ".LFRETWR", ".LFRGDL" };
            for (int i = 0; i < LW_N; i++) if (istarts(cmd, C[i])) {
                if (ground) return true;
                lw[i].on = !lw[i].on; if (i == LW_EXT) g_extAuto = lw[i].on;
                SaveWin(i); RequestRefresh(); return true;
            }
        }
        if (istarts(cmd, ".LFRFULL")) { ToggleFull(); return true; }
        if (istarts(cmd, ".LFRSLOTS")) { slOn = !slOn; SaveInt("LFR_SL_on", slOn ? 1 : 0); RequestRefresh(); return true; }
        if (istarts(cmd, ".LFRHELP")) { LfrSay(GetPlugIn(), "Message", LFR_NAME, ".LFRATIS, .LFRNOTAM, .LFRSTCA, .LFRDEP .LFRUNC .LFRTML .LFRLOST (lists), .LFRCLOCK, .LFREXT, .LFRSENSOR, .LFRTIMER 180, .LFRARR, .LFRSEQ (.LFRSEQ 90 = size in %), .LFRDSEQ, .LFRVL (V and L buttons on the arrivals, T/O on the departures), .LFRTIDY (ground radar: put the windows clear of the map), .LFRFINAL 10, .LFRTRF 315, .LFRCAP 30 20, .LFRBOPEN / .LFRBCLSD / .LFRBAUTO (TWY B), .LFRAPP, .LFRMET, .LFRNOTAM, .LFRTERM, .LFRPOS, .LFRMSG (Message Window), .LFRSECT .LFRETWR .LFRGDL (lists), .LFR2ND (second radar) .LFRAUTO (automatic CFL and SSR code on/off) .LFRSYNC (RWY Sequence shared with other controllers on/off). Ctrl+F2...F12 = keys of the real keyboard", true, true, false, false, false); return true; }
        if (istarts(cmd, ".LFR2ND")) { if (!ground) { s2On = !s2On; S2Save(); RequestRefresh(); } return true; }
        if (istarts(cmd, ".LFRBAR")) { g_barOn = !g_barOn; g_barTry = 0; g_barAt = 0; SaveInt("LFR_BAR", g_barOn ? 0 : 1); return true; }   // a barra de baixo do EuroScope
        if (istarts(cmd, ".LFRSYNC")) { g_syOn = !g_syOn; JanSet(false, "LFR_SYNC", g_syOn ? 1 : 0); LfrSay(GetPlugIn(), "Message", LFR_NAME, g_syOn ? "Shared with other controllers: ON" : "Shared with other controllers: OFF", true, false, false, false, false); return true; }
        if (istarts(cmd, ".LFRAUTO")) { g_auOn = !g_auOn; JanSet(false, "LFR_AUTO", g_auOn ? 1 : 0); LfrSay(GetPlugIn(), "Message", LFR_NAME, g_auOn ? "Automatic CFL and SSR code for departures: ON" : "Automatic CFL and SSR code for departures: OFF", true, false, false, false, false); return true; }
        if (istarts(cmd, ".LFRMSG")) { gOn = !gOn; SaveInt("LFR_G_on", gOn ? 1 : 0); RequestRefresh(); return true; }
        if (istarts(cmd, ".LFRCAP")) {   // .LFRCAP 30 20 = movimentos/hora no total e so de chegadas; 0 = sem slots
            const char *q = cmd + 7; int v = stoi(q);
            while (*q == ' ') q++; while (*q >= '0' && *q <= '9') q++; int a = stoi(q);
            if (v >= 0 && v <= 60) { g_capDef = false; g_capRate = v; SaveInt("LFR_CAP", v); }
            if (a >= 1 && a <= 60) { g_capArr = a; SaveInt("LFR_CAPA", a); }
            SlotUpdate(GetPlugIn()); RequestRefresh(); return true;
        }
        if (istarts(cmd, ".LFRBOPEN") || istarts(cmd, ".LFRBCLSD") || istarts(cmd, ".LFRBAUTO") || istarts(cmd, ".LFRBRAVO")) {
            // TWY B: aberta (30/20), fechada (15/10) ou automatico (mapa/NOTAM)
            if (istarts(cmd, ".LFRBOPEN")) g_bravoMode = 1; else if (istarts(cmd, ".LFRBCLSD")) g_bravoMode = 2; else if (istarts(cmd, ".LFRBAUTO")) g_bravoMode = 0;
            SaveInt("LFR_BMODE", g_bravoMode); SlotUpdate(GetPlugIn());
            char m[120]; int k = 0;
            const char *a = g_bravoMode == 0 ? "AUTO - " : (g_bravoMode == 1 ? "FORCED - " : "FORCED - ");
            for (; *a; a++) m[k++] = *a;
            a = g_bravo ? "TWY B closed: Faro slots at half capacity (" : "TWY B open: Faro slots at full capacity (";
            for (; *a; a++) m[k++] = *a;
            k += itos(g_effT, m + k); a = "/h total, "; for (; *a; a++) m[k++] = *a;
            k += itos(g_effA, m + k); a = "/h arrivals)"; for (; *a; a++) m[k++] = *a; m[k] = 0;
            LfrSay(GetPlugIn(), "Message", LFR_NAME, m, true, false, false, false, false);
            RequestRefresh(); return true;
        }
        if (istarts(cmd, ".LFRMAPSOK")) { UpdAck(GetPlugIn()); return true; }
        if (istarts(cmd, ".LFRMET")) { MetToggle(); RequestRefresh(); return true; }
        if (istarts(cmd, ".LFRATIS")) { atOn = !atOn; RequestRefresh(); return true; }
        if (istarts(cmd, ".LFRSTCA")) { g_cfOn = !g_cfOn; JanSet(false, "LFR_STCA", g_cfOn ? 1 : 0); LfrSay(GetPlugIn(), "Message", LFR_NAME, g_cfOn ? "Conflict alert for VFR and for all traffic: ON" : "Conflict alert for VFR and for all traffic: OFF (TopSky alerts stay on)", true, false, false, false, false); return true; }
        if (istarts(cmd, ".LFRNOTAM")) { nbOn = !nbOn; SaveInt("LFR_NB_on", nbOn ? 1 : 0); RequestRefresh(); return true; }
        if (istarts(cmd, ".LFRTERM")) {
            g_term = !g_term; SaveInt("LFR_TERM", g_term ? 1 : 0);
            LfrSay(GetPlugIn(), "Message", LFR_NAME, g_term ? "End of flight at landing: ON (transfer to GND or release)" : "End of flight at landing: OFF", true, false, false, false, false);
            return true;
        }
        if (istarts(cmd, ".LFRAPP")) {   // janela APP propria (radar de solo)
            if (ground) { apOn = !apOn; ApSave(); RequestRefresh(); }
            return true;
        }
        if (istarts(cmd, ".LFRFINAL")) {   // .LFRFINAL 10 = as chegadas entram na RWY Sequence a 10 NM na final; 0 = so quando a TWR assume
            const char *q = cmd + 9; while (*q == ' ') q++;
            if (*q >= '0' && *q <= '9') { int v = stoi(q); if (v >= 0 && v <= 25) { g_finNm = v; SaveInt("LFR_FINAL", v); } }
            char m[80]; if (g_finNm > 0) { scpy(m, "Arrivals enter the RWY Sequence on final at ", 60); int k = slen(m); k += itos(g_finNm, m + k); scpy(m + k, " NM", 6); }
            else scpy(m, "Arrivals enter the RWY Sequence only when TWR assumes", 70);
            LfrSay(GetPlugIn(), "Message", LFR_NAME, m, true, true, false, false, false);
            return true;
        }
        if (istarts(cmd, ".LFRTRF")) {   // .LFRTRF 315 = avioes fora do alcance ate FL315; .LFRTRF 100 315 = entre os dois; 0 = nao mostrar
            const char *q = cmd + 7; int a = stoi(q); while (*q == ' ') q++; while (*q >= '0' && *q <= '9') q++; int b = stoi(q);
            if (a >= 0 && a <= 999) {
                if (b >= 0 && b <= 999 && b >= a) { g_trfLo = a; g_trfHi = b; } else { g_trfLo = 0; g_trfHi = a; }
                SaveInt("LFR_TRFH", g_trfHi); SaveInt("LFR_TRFL", g_trfLo);
            }
            char m[80]; int k = 0;
            if (g_trfHi > 0) { scpy(m, "Traffic beyond range shown between FL", 60); k = slen(m); Pad(g_trfLo, 3, m + k); k += 3; scpy(m + k, " and FL", 10); k = slen(m); Pad(g_trfHi, 3, m + k); }
            else scpy(m, "Traffic beyond range not shown", 60);
            LfrSay(GetPlugIn(), "Message", LFR_NAME, m, true, true, false, false, false);
            RequestRefresh(); return true;
        }
        if (istarts(cmd, ".LFRVL")) {                                      // chegadas: poe ou tira os botoes V (visual) e L (autorizada a aterrar)
            g_sqVL = !g_sqVL; JanSet(false, "LFR_VL", g_sqVL ? 1 : 0); LfrSay(GetPlugIn(), "Message", LFR_NAME, g_sqVL ? "V and L buttons on the arrivals, T/O on the departures: ON" : "V and L buttons on the arrivals: OFF", true, false, false, false, false); RefreshAllLfr(); return true;
        }
        if (istarts(cmd, ".LFRDSEQ")) {                                    // DEP Sequence: abre / fecha; .LFRDSEQ 15 = quantas calhas cabem
            const char *q = cmd + 8; const int a = stoi(q); if (a >= 3 && a <= 30) { g_pkR = a; kOn = true; SaveInt("LFR_K_n", a); } else kOn = !kOn; SaveInt("LFR_K_on", kOn ? 1 : 0); RefreshAllLfr(); return true;
        }
        if (istarts(cmd, ".LFRSEQ")) {
            // .LFRSEQ = abre / fecha; .LFRSEQ 90 = tamanho das fitas (70 a 200 %); .LFRSEQ <acima> <abaixo> (ex.: 5 15) = fitas que cabem, e a altura da DEP / ARR List e do temporizador
            const char *q = cmd + 7; int a = stoi(q);
            while (*q == ' ') q++; while (*q >= '0' && *q <= '9') q++; int b = stoi(q);
            if (a >= 1 && a <= 12) { g_rowsA = a; if (b >= 2 && b <= 20) g_rowsB = b; sOn = true; SaveInt("LFR_S_ra", g_rowsA); SaveInt("LFR_S_rb", g_rowsB); g_sqA = g_rowsA; g_sqB = g_rowsB; SaveInt("LFR_S_qa", g_sqA); SaveInt("LFR_S_qb", g_sqB); }
            else if (a >= 70 && a <= 200) { g_sqk = g_sqe = a; SaveInt("LFR_S_qk", g_sqk); sOn = true; PkApart(); }
            else sOn = !sOn;
            SaveInt("LFR_S_on", sOn ? 1 : 0); RefreshSeqScreens(); return true;
        }
        if (istarts(cmd, ".LFRTIDY")) {                                    // arrumar as janelas do radar de solo: nada por cima do mapa nem de outra janela
            for (int i = 0; i < 24; i++) if (g_screens[i] && (g_screens[i]->ground || !MA())) { g_screens[i]->sqFit = true; g_screens[i]->kx = 9000; g_screens[i]->RequestRefresh(); } return true;
        }
        if (istarts(cmd, ".LFRARR")) {
            const bool v = !aOn; for (int i = 0; i < 24; i++) if (g_screens[i] && (g_screens[i]->ground || !MA())) { g_screens[i]->aOn = v; g_screens[i]->RequestRefresh(); }
            JanSet(true, "LFR_AR_on", v ? 1 : 0); return true;
        }
        if (istarts(cmd, ".LFRPOS")) {
            pOn = !pOn; SaveInt("LFR_P_on", pOn ? 1 : 0); RequestRefresh(); return true;
        }
        return false;
    }

    virtual void OnMoveScreenObject(int ObjectType, const char *sObjectId, POINT Pt, RECT Area, bool Released) {
        if (AcMove(sObjectId, Area, Released)) return;
        if (ApMove(sObjectId, Area, Released)) return;
        if (BoxMove(sObjectId, Area, Released)) return;
        if (MsgMove(sObjectId, Pt, Area, Released)) return;
        if (S2Move(sObjectId, Area, Released)) return;
        if (ieq(sObjectId, "LFR_T_TITLE")) { tx = Area.left; ty = Area.top; if (Released) { SaveInt("LFR_T_x", tx); SaveInt("LFR_T_y", ty); } }
        else if (ieq(sObjectId, "LFR_SL_TITLE")) { slx = Area.left; sly = Area.top; if (Released) { SaveInt("LFR_SL_x", slx); SaveInt("LFR_SL_y", sly); } }
        else if (ieq(sObjectId, "LFR_P_TITLE")) { px = Area.left; py = Area.top; if (Released) { SaveInt("LFR_P_x", px); SaveInt("LFR_P_y", py); } }
        else if (ieq(sObjectId, "LFR_A_TITLE")) { arX = Area.left < 0 ? 0 : Area.left; arY = Area.top < 0 ? 0 : Area.top; if (Released) { SaveInt("LFR_AR_x", arX); SaveInt("LFR_AR_y", arY); } }
        else if (ieq(sObjectId, "LFR_S_SIZE") || ieq(sObjectId, "LFR_T_SIZE")) {
            if (sObjectId[4] == 'S') { const int k = (Area.right - sx) * 100 / SB_W; g_sqk = g_sqe = k < 70 ? 70 : k > 220 ? 220 : k; const int n = (Area.bottom - sy - Qk(SB_T) - 3 - Qk(SB_R) + Qk(SB_P) / 2) / Qk(SB_P) - g_sqA; g_sqB = n < 2 ? 2 : n > 20 ? 20 : n; if (Released) { SaveInt("LFR_S_qk", g_sqk); SaveInt("LFR_S_qb", g_sqB); PkApart(); } RefreshAllLfr(); return; }   // para o lado, o tamanho; para baixo, quantas calhas cabem
            const int k = (Area.right - tx) * 100 / TM_WB; g_sk = k < 80 ? 80 : k > 220 ? 220 : k; SqMax();
            if (Released) { int ux, uy; ArSpot(ux, uy); const bool ov = (tOn && sOn && tx < sx + SqW() && sx < tx + TM_W) || (aOn && tOn && ux < tx + TM_W && tx < ux + AR_W) || (aOn && sOn && ux < sx + SqW() && sx < ux + AR_W); RECT ra = GetRadarArea(); if (ov || (tOn && tx + TM_W > ra.right) || ty + SeqHeight() > ra.bottom) SqPlace(); else SaveInt("LFR_S_k", g_sk); }
        }
        else if (ieq(sObjectId, "LFR_S_TITLE")) { sx = Area.left; sy = Area.top; if (Released) { SaveInt("LFR_S_x", sx); SaveInt("LFR_S_y", sy); } }
        else if (sObjectId[0] == 'L' && sObjectId[1] == 'W' && sObjectId[2] == 'T') {   // listas do ecra TopSky
            int i = sObjectId[3] - '0';
            if (i >= 0 && i < LW_N) { lw[i].x = Area.left; lw[i].y = Area.top; if (Released) SaveWin(i); }
        }
        else if (ieq(sObjectId, "LFR_K_TITLE")) { kx = Area.left; ky = Area.top; pkTmp = false; if (Released) { SaveInt("LFR_K_x", kx); SaveInt("LFR_K_y", ky); } }
        else if (ieq(sObjectId, "LFR_K_SIZE")) { PkSize(Area, Released); return; }
        else if (istarts(sObjectId, "PK") && sObjectId[2] != 'P' && sObjectId[2] && sObjectId[3] == ':') PkDrag(sObjectId + 4, Pt, Released);   // v223: qualquer sitio da calha serve para a arrastar, tambem os que abrem um menu (o EuroScope nao da clique quando se arrasta, nem arrasto quando so se clica)
        else if (istarts(sObjectId, "S:") || istarts(sObjectId, "T:") || istarts(sObjectId, "SQD:") || istarts(sObjectId, "SQF:") || istarts(sObjectId, "SQT:")) {        // arrastar uma fita
            scpy(g_dragCs, sObjectId + (sObjectId[1] == 'Q' ? 4 : 2), 12); g_dragX = Pt.x; g_dragY = Pt.y; g_dragScr = this;
            if (Released) { SeqDrop(g_dragCs, Pt.y); g_dragCs[0] = 0; g_dragScr = 0; }
        }
        RequestRefresh();
    }
    virtual void OnClickScreenObject(int ObjectType, const char *sObjectId, POINT Pt, RECT Area, int Button) {
        g_rcClk = 0; if (AcClick(sObjectId, Button) || ArClick(sObjectId)) return;
        if (sObjectId[0] == 'L' && sObjectId[1] == 'C' && sObjectId[3] == ':') { ListCellClick(sObjectId, Pt, Area, Button); return; }
        if (istarts(sObjectId, "LXA:")) { TeFrom(this, sObjectId + 4); return; }
        if (istarts(sObjectId, "LXT:")) { char cs[12]; scpy(cs, sObjectId + 4, 12); Text2Edit(cs, Area); return; }
        if (SensorClick(sObjectId)) return;
        if (ApLabel(sObjectId, Pt) || ApClick(sObjectId)) return;
        if (BoxClick(sObjectId) || AtClick(sObjectId, Area)) return;
        if (MsgClick(sObjectId, Button)) return;
        if (S2Click(sObjectId, Area, Button) || ScClick(sObjectId, Area)) return;
        if (sObjectId[0] == 'L' && sObjectId[1] == 'W' && sObjectId[3] >= '0' && sObjectId[3] < '0' + LW_N && !sObjectId[4]) {
            int i = sObjectId[3] - '0';
            if (ListScroll(sObjectId)) return;
            if (sObjectId[2] == 'X') { lw[i].on = false; g_clkTick = 0; }
            else if (ListMenu(i, sObjectId[2], Area)) return;
            SaveWin(i); RequestRefresh(); return;
        }
        if (ieq(sObjectId, "LFR_T_CLOSE")) { tOn = false; SaveInt("LFR_T_on", 0); }
        else if (ieq(sObjectId, "LFR_SL_CLOSE")) { slOn = false; SaveInt("LFR_SL_on", 0); }
        else if (ieq(sObjectId, "LFR_SL_B")) { g_bravoMode = (g_bravoMode + 1) % 3; SaveInt("LFR_BMODE", g_bravoMode); SlotUpdate(GetPlugIn()); }
        else if (ieq(sObjectId, "LFR_P_CLOSE")) { pOn = false; SaveInt("LFR_P_on", 0); }
        else if (ieq(sObjectId, "LFR_K_CLOSE")) { kOn = false; SaveInt("LFR_K_on", 0); }
        else if (ieq(sObjectId, "LFR_S_CLOSE")) { sOn = false; SaveInt("LFR_S_on", 0); }
        else if (ieq(sObjectId, "LFR_A_CLOSE")) { aOn = false; SaveInt("LFR_AR_on", 0); }
        else if (istarts(sObjectId, "W:") || istarts(sObjectId, "T:")) {   // caixa (E/W/L...) ou stand: escrever
            int sd, ix;
            if (sObjectId[0] == 'W' && (ix = PkFind(sObjectId + 2)) >= 0) { if (!(g_may & AR_PK)) {} else if (Button == BUTTON_RIGHT) { g_pk[ix].box[0] = 0; BoxEnd(); PkMark(); } else BoxStart(g_pk[ix].cs); }   // DEP Sequence
            else if (SeqFind(sObjectId + 2, sd, ix) && (SqEdit(sd) || (sObjectId[0] == 'T' && (sd ? g_below[ix] : g_above[ix]).arr))) {
                Strip &st = sd ? g_below[ix] : g_above[ix];
                if (Button == BUTTON_RIGHT && sObjectId[0] == 'W') { st.box[0] = 0; BoxEnd(); SyMark(); }
                else if (sObjectId[0] == 'W') {
                    BoxStart(st.cs);                                   // escreve-se logo no teclado (tower/strip_letter.h)
                } else {   // stand: lista como a do Ground Radar (AUTO / escolher a mao das livres)
                    scpy(g_editCs, st.cs, 12);
                    CPlugIn *pl = GetPlugIn();
                    pl->OpenPopupList(Area, "Stand", 2);
                    int idx[200]; int n = 0;
                    for (int i = 0; i < g_nStands && n < 200; i++) idx[n++] = i;
                    for (int i = 1; i < n; i++)
                        for (int j = i; j > 0 && standCmp(g_stands[idx[j - 1]].name, g_stands[idx[j]].name) > 0; j--) { int t = idx[j]; idx[j] = idx[j - 1]; idx[j - 1] = t; }
                    for (int i = 0; i < n; i++) {
                        const char *nm = g_stands[idx[i]].name;
                        const char *who = StandBusy(pl, nm, st.cs);
                        pl->AddPopupListElement(nm, who, 7103, ieq(nm, st.stand), POPUP_ELEMENT_NO_CHECKBOX, *who != 0, false);
                    }
                    pl->AddPopupListElement("AUTO", "", 7104, !st.standManual, POPUP_ELEMENT_NO_CHECKBOX, false, true);
                    pl->AddPopupListElement("Write...", "", 7105, false, POPUP_ELEMENT_NO_CHECKBOX, false, true);
                }
            }
        } else if (SqClick(sObjectId, Pt, Area, Button) || PkClick(sObjectId, Pt, Area, Button)) {
        } else if (istarts(sObjectId, "S:") && Button == BUTTON_LEFT) {   // clicar numa fita: seleciona o voo
            CFlightPlan f = GetPlugIn()->FlightPlanSelect(sObjectId + 2); if (f.IsValid()) { GetPlugIn()->SetASELAircraft(f); RcPick(sObjectId + 2); }
        } else if (istarts(sObjectId, "S:") && Button == BUTTON_RIGHT) {   // tirar a fita
            int sd, ix;
            if (SeqFind(sObjectId + 2, sd, ix) && SqEdit(sd)) {
                CFlightPlan f = GetPlugIn()->FlightPlanSelect(sObjectId + 2);
                SeqTake(sd, ix); DoDismiss(sObjectId + 2, f.IsValid() ? f.GetGroundState() : "", true); SyMark();
            }
        }
        RefreshSeqScreens();
    }

    // -------------------------------------------------------------- zoom mais fino no radar de solo
    // A roda do rato e tratada pelo plugin (o EuroScope nao chega a fazer o salto dele):
    // cada volta da roda muda 5%, centrado onde esta o rato. Um so redesenho, sem atraso.
    double zKal = 1.0, zTarget = 0; bool zJustSet = false;
    double PixPerNm() {
        CPosition a = P(ARP_LA, ARP_LO), b = P(ARP_LA + 1.0 / 60.0, ARP_LO);
        POINT pa = ConvertCoordFromPositionToPixel(a), pb = ConvertCoordFromPositionToPixel(b);
        double dx = pb.x - pa.x, dy = pb.y - pa.y;
        double d2 = dx * dx + dy * dy; if (d2 <= 0) return 0;
        double r = d2; for (int i = 0; i < 30; i++) r = 0.5 * (r + d2 / r);
        return r;
    }
    struct ZmB { CPosition g, ld, ru; double ppn; };       // de onde se parte: ponto debaixo do rato, area mostrada e zoom
    bool ZoomBase(POINT c, ZmB &b) { b.ppn = PixPerNm(); if (b.ppn <= 0) return false; b.g = ConvertCoordFromPixelToPosition(c); GetDisplayArea(&b.ld, &b.ru); return true; }
    static double WheelF(int delta) { double f = 1.0, st = 1.05; int n = delta / 120; if (n == 0) n = delta > 0 ? 1 : -1; if (n > 0) for (int i = 0; i < n && i < 6; i++) f *= st; else for (int i = 0; i < -n && i < 6; i++) f /= st; return f; }
    void ZoomFrom(const ZmB &b, double f) {
        double q = 1.0 / f / zKal;                             // area nova = area atual encolhida/alargada a volta do rato
        CPosition nl = P(b.g.m_Latitude + (b.ld.m_Latitude - b.g.m_Latitude) * q, b.g.m_Longitude + (b.ld.m_Longitude - b.g.m_Longitude) * q);
        CPosition nr = P(b.g.m_Latitude + (b.ru.m_Latitude - b.g.m_Latitude) * q, b.g.m_Longitude + (b.ru.m_Longitude - b.g.m_Longitude) * q);
        SetDisplayArea(nl, nr); if (ground) { zTarget = b.ppn * f; zJustSet = true; } RequestRefresh();
    }
    bool ApWheel(POINT c, int delta) { if (!ApInside(c)) return false; int n = delta / 120; if (n == 0) n = delta > 0 ? 1 : -1; ApZoom(c, n); return true; }   // roda na janela APP
    bool WheelZoom(POINT spt, int delta) {
        HWND h = WindowFromPoint(spt); if (!h) return false;
        DWORD pid = 0; GetWindowThreadProcessId(h, &pid); if (pid != GetCurrentProcessId()) return false;
        RECT ra = GetRadarArea(), cr; GetClientRect(h, &cr);
        if (cr.right - cr.left < (ra.right - ra.left) - 8 || cr.bottom - cr.top < (ra.bottom - ra.top) - 8) return false;   // nao e o radar (ex.: chat)
        POINT c = spt; ScreenToClient(h, &c);
        if (c.x < ra.left || c.x > ra.right || c.y < ra.top || c.y > ra.bottom) return false;
        if (SqWheel(c, delta) || ApWheel(c, delta)) return true; ZmB b; if (!ZoomBase(c, b)) return false; ZoomFrom(b, WheelF(delta)); return true;
    }
    int zCal = 0; double zPpn0 = 0; CPosition zLd0, zRu0;
    void ZoomCheck() {
        if (zCal == 0) {   // 1.a vez: medir a diferenca entre a area pedida e a mostrada (por causa da rotacao), sem mudar o zoom
            zPpn0 = PixPerNm(); if (zPpn0 <= 0) return;
            GetDisplayArea(&zLd0, &zRu0); SetDisplayArea(zLd0, zRu0); zCal = 1; RequestRefresh(); return;
        }
        if (zCal == 1) {
            double p1 = PixPerNm(); zCal = 2;
            if (p1 > 0) {
                double k = zPpn0 / p1; if (k > 0.6 && k < 1.7) zKal = k;
                if (k > 1.01 || k < 0.99) {   // repor o zoom que estava
                    double cla = (zLd0.m_Latitude + zRu0.m_Latitude) / 2, clo = (zLd0.m_Longitude + zRu0.m_Longitude) / 2, q = 1.0 / zKal;
                    SetDisplayArea(P(cla + (zLd0.m_Latitude - cla) * q, clo + (zLd0.m_Longitude - clo) * q),
                                   P(cla + (zRu0.m_Latitude - cla) * q, clo + (zRu0.m_Longitude - clo) * q));
                    RequestRefresh();
                }
            }
            return;
        }
        if (!zJustSet) return;
        double ppn = PixPerNm();
        if (ppn > 0 && zTarget > 0) { double k = zKal * zTarget / ppn; if (k > 0.6 && k < 1.7) zKal = k; }
        zJustSet = false;
    }

    void BarRows(HDC dc) {                      // conversas abertas no EuroScope: um nome por linha, no canto de baixo (tem de ficar tudo escondido)
        static DWORD at = 0; const DWORD now = GetTickCount(); if (!g_barSet || now - at < 2000 || !CpOpen(dc)) return; at = now;
        const int H = 8 * 17, y0 = CRadarScreen::GetRadarArea().bottom - 25 - 7 * 17 - 8; int rows = 0; BitBlt(cpDC, 0, 0, 80, H, dc, 0, y0, SRCCOPY); GdiFlush();
        for (int r = 0; r < 8; r++) { int n = 0; for (int y = (7 - r) * 17 + 2; y < (7 - r) * 17 + 15; y++) for (int x = 2; x < 78; x++) if (CpLum(cpBits[y * CPW + x]) > 112) n++; if (n < 25 || n > 500) break; rows = r + 1; }
        const int t = 35 + 17 * rows; if (t > g_barTab && t <= 180) g_barTab = t;
    }
    double PxNm() { POINT p = ConvertCoordFromPositionToPixel(P(g_faro ? 37.0 : ARP_LA, g_faro ? -8.0 : ARP_LO)), q = ConvertCoordFromPositionToPixel(P(g_faro ? 39.0 : ARP_LA + 2, g_faro ? -8.0 : ARP_LO)); double x = p.x - q.x, y = p.y - q.y; return TrfSqrt(x * x + y * y) / 120.0; }
    virtual void OnRefresh(HDC hDC, int Phase) {
        const bool all = MA(); if (X(MX_MOU) && ground && Phase == REFRESH_PHASE_BEFORE_TAGS) { ZoomCheck(); VwCheck(); g_zoomScr = this; g_zoomTick = GetTickCount(); }
        if (X(MX_TSF) && !ground) {                          // numeros das restricoes ao tamanho do zoom (map/area_numbers.h)
            const bool nw = TsHook(); g_tsS = PxNm(); if (nw || (g_tsIat && g_tsUsed > 0 && ZnPx(g_tsS) != ZnPx(g_tsUsed))) { g_tsUsed = g_tsS; RefreshMapContent(); RequestRefresh(); }
        }
        if (Phase == REFRESH_PHASE_BEFORE_TAGS) { RoCheck(true); rfTick = Nz(GetTickCount()); if (X(MX_MOU)) PanCheck(); }
        if (X(MX_MOU) && !ground) RClickRefresh(hDC, Phase == REFRESH_PHASE_BEFORE_TAGS ? Phase : -1);
        if (Phase == REFRESH_PHASE_BEFORE_TAGS) {   // altura da barra de menus do EuroScope (para o F11 a esconder)
            RECT tb = GetToolbarArea();
            if (tb.bottom > tb.top && tb.top <= 4 && tb.bottom < 120) g_tbH = tb.bottom;
        }
        // (v100) sem bolinha/etiqueta propria dos avioes no chao: o TopSky ja mostra os assumidos (evita informacao a dobrar)
        if (M(MD_STCA) && (Phase == REFRESH_PHASE_AFTER_TAGS || Phase == REFRESH_PHASE_AFTER_LISTS)) StDraw(hDC);   // a etiqueta com o rato em cima so e desenhada entre as duas
        if (!ground && Phase == REFRESH_PHASE_AFTER_TAGS) { if (M(MD_CPD)) CpDraw(hDC); if (M(MD_VFR)) VfDraw(hDC); if (M(MD_RTE)) DrawNearRoutes(hDC, 0); if (M(MD_TRF)) DrawTraffic(hDC); if (M(MD_RTE)) CvTake(this, hDC, 0); if (this == g_lScr && g_lSt == 1) { Pix9(hDC, g_lPt, g_lPix); g_lSt = 2; } }
        if (Phase != REFRESH_PHASE_AFTER_LISTS) return;
        if (this == g_lScr && g_lSt == 2) { COLORREF n[9]; Pix9(hDC, g_lPt, n); int df = 0; for (int i = 0; i < 9; i++) if (n[i] != g_lPix[i]) df++; g_lSt = df >= 5 ? 3 : 4; }   // 3 = o clique foi numa janela
        if (!ground) { DrawHover(hDC, 0); if (all) DrawShortcut(hDC); else if (M(MD_MET)) MetAlone(hDC); if (s2On) { DrawS2(hDC); CvTake(this, hDC, 1); } DrawLists(hDC); }
        if (ground && M(MD_MET)) DrawAtisBar(hDC);
        if (sqFit && ground) SqPlace(); else if (kOn && ground && (kx >= 9000 || pkTmp)) PkPlace();
        if (kOn && !ground && kx >= 9000) { kx = (sOn ? sx : GetRadarArea().right - 12) - SqW() - 8; ky = sOn ? sy : GwTop() + 40; }
        if (!ground && !MA() && (sx >= 9000 || tx >= 9000)) { RECT ra = GetRadarArea(); const int y = GwTop() + 40; int x = ra.right - 20 - SqW(); if (sx >= 9000) { sx = x; sy = y; } x = (sOn ? x - 8 : ra.right - 20) - TM_W; if (tx >= 9000) { tx = x; ty = y; } }
        if (tOn) UiInside(tx, ty, TM_W, SeqHeight()); if (sOn) UiInside(sx, sy, SqW(), SqH()); if (kOn && kx < 9000) UiInside(kx, ky, SqW(), PkH()); if (pOn) UiInside(px, py, 170, 60); if (slOn) UiInside(slx, sly, 306, 240); if (ground && apOn && g_faro && M(MD_APPW)) UiInside(apx, apy, apw, aph);
        if (ground && apOn && g_faro && M(MD_APPW)) { ApObjects(); DrawApp(hDC); }
        DrawBoxes(hDC);
        if (X(MX_BAR)) BarRows(hDC);
        if (gOn) DrawMsg(hDC); else if (X(MX_BAR) && g_cmdTxt[0]) DrawCmd(hDC);
        if (tOn) DrawTimer(hDC);
        if (pOn) DrawPositions(hDC); if (slOn) DrawSlots(hDC);
        if (kOn && kx < 9000) DrawPark(hDC); if (sOn) DrawSeq(hDC);
        if (aOn) DrawArrList(hDC);
        if (!ground) { if (X(MX_MOU)) RClickRefresh(hDC, Phase); if (M(MD_RTE)) CvEnd(this, hDC); if (all || M(MD_RTE | MD_STCA | MD_VFR | MD_LAB)) TlPass(); }
    }

    // -------------------------------------------------------------- desenho comum
    static void Fill(HDC dc, RECT r, COLORREF c) { HBRUSH b = CreateSolidBrush(c); FillRect(dc, &r, b); DeleteObject(b); }
    static void Frame(HDC dc, RECT r, COLORREF c) { HBRUSH b = CreateSolidBrush(c); FrameRect(dc, &r, b); DeleteObject(b); }
    static void Line(HDC dc, int x1, int y1, int x2, int y2, COLORREF c) {
        HPEN p = CreatePen(PS_SOLID, 1, c); HGDIOBJ o = SelectObject(dc, p);
        MoveToEx(dc, x1, y1, 0); LineTo(dc, x2, y2); SelectObject(dc, o); DeleteObject(p);
    }
    static void Text(HDC dc, int x, int y, const char *s, COLORREF c) { SetTextColor(dc, c); TextOutA(dc, x, y, s, slen(s)); }
    static void TextFit(HDC dc, int x, int y, const char *s, COLORREF c, int w) {   // mais largo do que a casa: letras mais juntas
        const int n = slen(s), t = TextW(dc, s); if (t <= w || n < 2) { Text(dc, x, y, s, c); return; } const int e = SetTextCharacterExtra(dc, -((t - w + n - 1) / n)); Text(dc, x, y, s, c); SetTextCharacterExtra(dc, e);
    }
    static int TextW(HDC dc, const char *s) { SIZE z; GetTextExtentPoint32A(dc, s, slen(s), &z); return z.cx; }
    static HFONT FontN(int h, int w, const char *face) {
        return CreateFontA(-h, 0, 0, 0, w, 0, 0, 0, ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                           CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, face);
    }
    static HFONT Font(int h, int w) {
        return CreateFontA(-h, 0, 0, 0, w, 0, 0, 0, ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                           CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, g_rdOk ? "LPFR Radar" : "EuroScope");
    }
    // barra de titulo estilo TopSky: quadradinhos nos cantos, titulo ao centro
    void TitleBar(HDC dc, int x, int y, int w, const char *title, const char *idTitle, const char *idClose,
                  COLORREF bar, COLORREF txt, int h = 16) {
        RECT r = mkrect(x, y, x + w, y + h);
        Fill(dc, r, bar);
        int q = h <= 13 ? 4 : 6, m = (h - q) / 2;
        Fill(dc, mkrect(x + 3, y + m, x + 3 + q, y + m + q), txt);
        RECT c = mkrect(x + w - q - 6, y + m - 2, x + w - 2, y + m + q + 2);
        Fill(dc, mkrect(x + w - q - 4, y + m, x + w - 4, y + m + q), txt);
        int tw = TextW(dc, title);
        SIZE z; GetTextExtentPoint32A(dc, "A", 1, &z);
        Text(dc, x + (w - tw) / 2, y + (h - z.cy) / 2, title, txt);
        AddScreenObject(1, idTitle, mkrect(x, y, x + w - q - 8, y + h), true, "Drag window");
        AddScreenObject(2, idClose, c, false, "Close");
    }

    virtual void OnFunctionCall(int FunctionId, const char *sItemString, POINT Pt, RECT Area) {
        if (FunctionId >= 7100 && FunctionId < 7400) g_ownPop = 0;
        HandleFn(GetPlugIn(), FunctionId, sItemString, Area);
    }
    // -------------------------------------------------------------- avioes no chao em Faro (radar TopSky)
    // O filtro do radar ("Do not display aircraft below 500 ft") esconde tudo o que esta no chao, ate os nossos.
    static void Pad(int v, int n, char *o) { for (int i = n - 1; i >= 0; i--) { o[i] = (char)('0' + v % 10); v /= 10; } o[n] = 0; }
    void DrawGroundDots(HDC dc) {
        CPlugIn *pl = GetPlugIn();
        CPosition arp = P(ARP_LA, ARP_LO);
        const COLORREF SYM = RGB(218, 222, 226), LBL = RGB(240, 240, 240), GRN = RGB(150, 228, 140);
        HPEN pen = CreatePen(PS_SOLID, 1, SYM); HGDIOBJ op = SelectObject(dc, pen);
        HGDIOBJ ob = SelectObject(dc, GetStockObject(NULL_BRUSH));
        HFONT fL = Font(12, 400); HGDIOBJ of = SelectObject(dc, fL);
        SetBkMode(dc, TRANSPARENT);
        SIZE z; GetTextExtentPoint32A(dc, "A", 1, &z); int LH = z.cy + 1;
        for (CRadarTarget rt = pl->RadarTargetSelectFirst(); rt.IsValid(); rt = pl->RadarTargetSelectNext(rt)) {
            CRadarTargetPositionData pos = rt.GetPosition();
            if (!pos.IsValid()) continue;
            CPosition ac = pos.GetPosition();
            if (arp.DistanceTo(ac) > 4.0) continue;
            int alt = pos.GetPressureAltitude();
            if (alt >= 500) continue;                                    // acima do filtro o TopSky mostra normalmente
            POINT p = ConvertCoordFromPositionToPixel(ac);
            Ellipse(dc, p.x - 5, p.y - 5, p.x + 6, p.y + 6);
            Fill(dc, mkrect(p.x - 1, p.y - 1, p.x + 1, p.y + 1), SYM);
            CFlightPlan fp = rt.GetCorrelatedFlightPlan();
            if (!fp.IsValid() || !fp.GetTrackingControllerIsMe()) continue;   // nao e meu: so a bolinha
            char l1[16] = "", l2a[16], l2b[16] = "", l3[64], b[16];
            const char *asq = fp.GetControllerAssignedData().GetSquawk(), *tsq = pos.GetSquawk();
            if (asq && asq[0] && (!tsq || !ieq(asq, tsq))) scpy(l1, asq, 8);   // codigo atribuido se o do aviao for outro
            scpy(l2a, fp.GetCallsign(), 12);
            const char *nx = fp.GetCoordinatedNextController();
            if (nx && nx[0]) { CController c = pl->ControllerSelect(nx); if (c.IsValid() && c.GetPrimaryFrequency() > 100.0) fmt_freq(c.GetPrimaryFrequency(), l2b); }
            int k = 0;
            int a = alt < 0 ? 0 : alt; l3[k++] = 'A'; Pad((a + 50) / 100 > 99 ? 99 : (a + 50) / 100, 2, b); for (char *q = b; *q; q++) l3[k++] = *q;
            int cfl = fp.GetControllerAssignedData().GetClearedAltitude(); if (cfl <= 0) cfl = fp.GetFinalAltitude();
            if (cfl > 0) { l3[k++] = ' '; Pad(cfl / 100 > 999 ? 999 : cfl / 100, 3, b); for (char *q = b; *q; q++) l3[k++] = *q; }
            int gs = pos.GetReportedGS(); if (gs < 0) gs = 0; l3[k++] = ' '; l3[k++] = 'N'; Pad(gs > 999 ? 999 : gs, 3, b); for (char *q = b; *q; q++) l3[k++] = *q;
            {   // proximo ponto da rota
                CFlightPlanExtractedRoute er = fp.GetExtractedRoute();
                int np = er.GetPointsNumber(), ix = er.GetPointsCalculatedIndex(); if (ix < 0) ix = 0;
                const char *org = fp.GetFlightPlanData().GetOrigin();
                for (int q = ix; q < np; q++) {
                    const char *nm = er.GetPointName(q);
                    if (nm && nm[0] && !ieq(nm, org)) { l3[k++] = ' '; for (const char *t = nm; *t && k < 60; t++) l3[k++] = *t; break; }
                }
            }
            l3[k] = 0;
            int lx = p.x + 16, nl = l1[0] ? 3 : 2, ly = p.y - 12 - nl * LH;
            Line(dc, p.x + 4, p.y - 4, lx - 2, ly + (l1[0] ? LH : 0) + LH / 2, SYM);
            int yy = ly;
            if (l1[0]) { Text(dc, lx, yy, l1, LBL); yy += LH; }
            Text(dc, lx, yy, l2a, LBL);
            if (l2b[0]) Text(dc, lx + TextW(dc, l2a) + TextW(dc, " "), yy, l2b, GRN);
            yy += LH;
            Text(dc, lx, yy, l3, LBL);
        }
        SelectObject(dc, of); DeleteObject(fL);
        SelectObject(dc, ob); SelectObject(dc, op); DeleteObject(pen);
    }

    // -------------------------------------------------------------- lista de chegadas (C/S, ETA, stand)
    // Mesmas regras da lista ARR do Ground Radar: voos para LPFR a menos de 60 min, ate 10, por ETA,
    // saem quando ficam "Parked" (ou parados numa stand). A stand e a do Ground Radar (partilhada pelo scratch pad).
    struct ArrRow { char cs[12]; char eta[6]; char st[8]; int key; };
    static void HHMM(int m, char *o) {
        m %= 1440; if (m < 0) m += 1440;
        o[0] = (char)('0' + m / 600); o[1] = (char)('0' + (m / 60) % 10); o[2] = (char)('0' + (m % 60) / 10); o[3] = (char)('0' + m % 10); o[4] = 0;
    }
#include "tower/dep_arr_list.h"
    void DrawArrList(HDC dc) {
        CPlugIn *pl = GetPlugIn();
        CPosition t10 = P(THR10_LA, THR10_LO), t28 = P(THR28_LA, THR28_LO);
        LFR_SYSTEMTIME stm; GetSystemTime(&stm); int nowM = stm.wHour * 60 + stm.wMinute;
        ArrRow r[24]; int n = 0;
        for (CFlightPlan fp = pl->FlightPlanSelectFirst(); fp.IsValid() && n < 24; fp = pl->FlightPlanSelectNext(fp)) {
            CFlightPlanData fd = fp.GetFlightPlanData();
            if (!ieq(fd.GetDestination(), g_apt)) continue;
            const char *gsState = fp.GetGroundState();
            if ((gsState && ieq(gsState, "PARK")) || ArGone(fp.GetCallsign())) continue;               // "Parked": sai da lista (como no GR)
            CRadarTarget rt = pl->RadarTargetSelect(fp.GetCallsign());
            if (!rt.IsValid() || !rt.GetPosition().IsValid()) continue;
            CRadarTargetPositionData pos = rt.GetPosition(); CPosition ac = pos.GetPosition();
            double d = t10.DistanceTo(ac); double d2 = t28.DistanceTo(ac); if (d2 < d) d = d2;
            int agl = pos.GetPressureAltitude() - g_elev, gs = pos.GetReportedGS();
            bool onGnd = agl < 300 && d < 4.0;
            if (onGnd && gs < 3 && *StandAt(ac)) continue;               // ja estacionado
            int mins = -1;
            if (!onGnd) {
                CFlightPlanExtractedRoute er = fp.GetExtractedRoute();   // ETA pela rota (como o EuroScope/GR)
                int np = er.GetPointsNumber();
                if (np > 0) mins = er.GetPointDistanceInMinutes(np - 1);
                if (mins < 0 && gs > 60) mins = (int)(d / gs * 60.0 + 0.5);
                if (mins < 0 || mins > 60) continue;                     // so os proximos 60 minutos
            }
            ArrRow &w = r[n];
            scpy(w.cs, fp.GetCallsign(), 12);
            if (mins >= 0) { HHMM(nowM + mins, w.eta); SetEtaOf(w.cs, w.eta); }
            else scpy(w.eta, EtaOf(w.cs), 6);                             // ja aterrou: fica a ultima ETA
            w.key = onGnd ? -1 : mins;
            int sd, ix; const char *st = StandOf(w.cs);
            if (SeqFind(w.cs, sd, ix)) { Strip &s = sd ? g_below[ix] : g_above[ix]; if (s.stand[0]) st = s.stand; }
            scpy(w.st, st, 8);
            n++;
        }
        for (int i = 0; i < g_nTrf && n < 24; i++) {                    // chegadas ainda fora do alcance (dados da rede)
            int m = TrfEta(g_trf[i], 60); if (m < 0 || pl->RadarTargetSelect(g_trf[i].cs).IsValid()) continue;
            ArrRow &w = r[n]; scpy(w.cs, g_trf[i].cs, 12); HHMM(nowM + m, w.eta); SetEtaOf(w.cs, w.eta); w.key = m; scpy(w.st, StandOf(w.cs), 8); n++;
        }
        for (int i = 1; i < n; i++)
            for (int j = i; j > 0 && r[j - 1].key > r[j].key; j--) { ArrRow t = r[j]; r[j] = r[j - 1]; r[j - 1] = t; }
        static LRow lr[40]; static ArrRow d[40]; const int nd = BuildDep(lr, 40);                 // partidas: os mesmos voos da Departure List
        for (int i = 0; i < nd; i++) { scpy(d[i].cs, lr[i].cs, 12); d[i].eta[0] = 0; if (lr[i].key >= 0 && lr[i].key < 2400) { char *o = d[i].eta; const int k = lr[i].key; o[0] = (char)('0' + k / 1000); o[1] = (char)('0' + k / 100 % 10); o[2] = (char)('0' + k / 10 % 10); o[3] = (char)('0' + k % 10); o[4] = 0; } scpy(d[i].st, lr[i].t[3], 8); d[i].key = lr[i].key; }
        {                                                                // com o TTOT, por essa ordem
            for (int i = 0; i < nd; i++) { const int m = TtOf(lr[i].cs, lr[i].t[1], lr[i].key < 2400 ? lr[i].key : -1, lr[i].t[9], nowM); HHMM(m, d[i].eta); d[i].key = ((m - nowM) % 1440 + 1440 + 720) % 1440; }
            for (int i = 1; i < nd; i++) for (int j = i; j > 0 && d[j - 1].key > d[j].key; j--) { ArrRow t = d[j]; d[j] = d[j - 1]; d[j - 1] = t; }
            ArDraw(dc, d, nd, r, n);
        }
    }

    // -------------------------------------------------------------- lista de sequencia (fitas)
    // cada fita: calha azul (partida) ou amarela (chegada), papel claro,
    // indicativo grande e colunas separadas: tipo, destino/origem, stand, SID/STAR, pista, nivel, squawk, hora
#include "tower/rwy_sequence.h"
#include "tower/window_fit.h"
#include "tower/dep_sequence_window.h"

    // -------------------------------------------------------------- v207: janela das slots: capacidade, ocupacao das proximas 2 horas e as partidas
    void DrawSlots(HDC dc) {
        const COLORREF HDR = RGB(196, 200, 204), TXT = RGB(214, 217, 214), YEL = RGB(240, 225, 41); const int TB = UI_TB, RH = 18, W = 306, now = NowSecOfDay() / 60; HFONT fR = FontN(14, 400, "LPFR Sans"); HGDIOBJ old = SelectObject(dc, fR); SetBkMode(dc, TRANSPARENT); const int nr = g_nSl < 14 ? g_nSl : 14;
        const int H = TB + 24 + 21 + 4 * RH + 7 + 22 + (nr ? nr : 1) * RH + 14; int x = slx, y = sly; UiClamp(x, y, W, H); UiWin(dc, x, y, W, H, RGB(74, 80, 85)); char ti[16]; scpy(ti, "Slots ", 16); scpy(ti + 6, g_apt, 5); UiTitle(dc, x, y, W, ti, "LFR_SL_TITLE", "LFR_SL_CLOSE"); SelectObject(dc, fR); SetBkMode(dc, TRANSPARENT);
        char t[60]; int k = 0, yy = y + TB + 4; const auto T = [&](int cx, const char *s, COLORREF c) { Text(dc, x + cx, yy + 1, s, c); }; const auto two = [&](int v) { t[k++] = (char)('0' + v / 10); t[k++] = (char)('0' + v % 10); t[k] = 0; }; const auto hm = [&](int m) { m = (m % 1440 + 1440) % 1440; k = 0; two(m / 60); two(m % 60); };
        if (g_capRate <= 0 || (g_capDef && !g_faro)) T(9, "Slots off  (.LFRCAP 30 20 = on)", HDR); else { k = itos(g_effT, t); scpy(t + k, "/h", 4); T(9, "ALL", HDR); T(40, t, TXT); k = itos(g_effA, t); scpy(t + k, "/h", 4); T(82, "ARR", HDR); T(114, t, TXT); }
        if (g_faro) { const char *b = g_bravo ? "CLSD" : "OPEN"; const RECT r = mkrect(x + 164, yy - 1, x + W - 8, yy + 18); Fill(dc, r, RGB(58, 63, 67)); Frame(dc, r, RGB(120, 126, 130)); T(170, "TWY B", HDR); T(216, b, g_bravo ? YEL : TXT); if (g_bravoMode == 0) T(258, "AUTO", HDR); AddScreenObject(2, "LFR_SL_B", r, false, "TWY B: automatic, open or closed"); }
        yy += 24; T(9, "FROM", HDR); T(70, "ALL", HDR); T(140, "ARR", HDR); yy += 21; UiSunk(dc, x + 3, yy, x + W - 5, yy + 4 * RH + 5); yy += 2;
        for (int i = 0; i < 4; i++, yy += RH) { int a = 0, b = 0; for (int j = i * SLOT_W; j < (i + 1) * SLOT_W; j++) { a += g_bT[j]; b += g_bA[j]; } const int ma = g_effT / 2, mb = g_effA / 2; hm(now + i * SLOT_W); T(9, t, TXT); k = itos(a, t); t[k++] = '/'; k += itos(ma, t + k); t[k] = 0; T(70, t, a >= ma ? YEL : TXT); k = itos(b, t); t[k++] = '/'; k += itos(mb, t + k); t[k] = 0; T(140, t, b >= mb ? YEL : TXT); }
        yy += 5; T(9, "C/S", HDR); T(92, "TTOT", HDR); T(148, "CTOT", HDR); T(204, "PUSH", HDR); yy += 22; UiSunk(dc, x + 3, yy, x + W - 5, yy + (nr ? nr : 1) * RH + 5); yy += 2; if (!nr) T(9, "-", TXT);
        for (int i = 0; i < nr; i++, yy += RH) { const SlD &d = g_sl[i]; char c[6]; const bool ct = CtotText(d.cs, c); T(9, d.cs, TXT); hm(now + d.want); T(92, t, TXT); if (!ct) continue; T(148, c, YEL); const int cm = CtotMin(d.cs); hm(cm - 15); k = 4; t[k++] = '-'; { const int m = ((cm - 10) % 1440 + 1440) % 1440; two(m / 60); two(m % 60); } T(204, t, TXT); }
        SelectObject(dc, old); DeleteObject(fR);
    }

    // -------------------------------------------------------------- janela Posicoes Ativas
    void DrawPositions(HDC dc) {
        PosItem it[64]; int n = 0; static struct { char cs[16]; DWORD t; } sn[48]; const DWORD now = GetTickCount();   // sn: quem o EuroScope viu ha pouco (se desapareceu, desligou-se)
        CPlugIn *pl = GetPlugIn(); const auto nm = [](const char *c) { return c; }; const auto has = [&](const char *c) { for (int i = 0; i < n; i++) if (ieq(it[i].cs, c)) return true; return false; };
        CController me = pl->ControllerMyself(); const char *mc = me.IsValid() && pl->GetConnectionType() != CONNECTION_TYPE_NO ? me.GetCallsign() : 0;
        if (mc && *mc && !isAtis(mc) && (me.IsController() || PosCs(mc))) {      // v207: a propria aparece logo que se liga; sem frequencia primaria escolhida no EuroScope, a frequencia fica a tracos
            const double f = me.GetPrimaryFrequency(); scpy(it[n].cs, nm(mc), 20); if (f > 117.9 && f < 137.0) fmt_freq(f, it[n].fq); else scpy(it[n].fq, "---.---", 12); n++; }
        for (CController c = pl->ControllerSelectFirst(); c.IsValid() && n < 64; c = pl->ControllerSelectNext(c)) {
            const char *s = c.GetCallsign(); const double f = c.GetPrimaryFrequency(); if (!s || !*s || isAtis(s) || (!c.IsController() && !PosCs(s)) || f < 117.9 || f > 137.0) continue;   // os observadores tem 199.998
            int o = 0; for (int i = 0; i < 48; i++) { if (ieq(sn[i].cs, s)) { o = i; break; } if (now - sn[i].t > now - sn[o].t) o = i; } scpy(sn[o].cs, s, 16); sn[o].t = now;
            if (!has(nm(s))) { scpy(it[n].cs, nm(s), 20); fmt_freq(f, it[n].fq); n++; }
        }
        if (g_netOn && g_posAt && now - g_posAt < 180000) for (int i = 0; i < g_nPosN && n < 64; i++) {       // as que estao longe demais para o EuroScope as ver
            bool gone = has(nm(g_posN[i].cs)); for (const auto &q : sn) if (ieq(q.cs, g_posN[i].cs) && now - q.t < 180000) gone = true; if (gone) continue; scpy(it[n].cs, nm(g_posN[i].cs), 20); fmt_freq(g_posN[i].f, it[n].fq); n++; }
        for (int i = 1; i < n; i++)  // ordenar por indicativo
            for (int j = i; j > 0 && scmp(it[j - 1].cs, it[j].cs) > 0; j--) { PosItem t = it[j]; it[j] = it[j - 1]; it[j - 1] = t; }

        const COLORREF HDR = RGB(196, 200, 204), TXT = RGB(214, 217, 214);
        HFONT fR = FontN(14, 400, "LPFR Sans"); HGDIOBJ old = SelectObject(dc, fR);
        const int TB = UI_TB, rowH = 18, xF = 9, xN = 76; int W = 150;            // v152: a largura acompanha o nome mais comprido
        for (int i = 0; i < n; i++) { int q = xN + TextW(dc, it[i].cs) + 18; if (q > W) W = q; } { int q = TextW(dc, "Active Positions") + 56; if (q > W) W = q; }
        int H = TB + 22 + (n ? n : 1) * rowH + 12;
        int x = px, y = py; UiClamp(x, y, W, H);
        SetBkMode(dc, TRANSPARENT);
        UiWin(dc, x, y, W, H, RGB(74, 80, 85));
        UiTitle(dc, x, y, W, "Active Positions", "LFR_P_TITLE", "LFR_P_CLOSE");
        SelectObject(dc, fR); SetBkMode(dc, TRANSPARENT);
        SIZE z; GetTextExtentPoint32A(dc, "A", 1, &z);
        int yy = y + TB + 1;
        Text(dc, x + xF, yy + (20 - z.cy) / 2, "FREQ", HDR); Text(dc, x + xN, yy + (20 - z.cy) / 2, "Name", HDR);
        yy += 21;
        UiSunk(dc, x + 3, yy, x + W - 5, yy + (n ? n : 1) * rowH + 5);
        yy += 2;
        if (!n) Text(dc, x + xF, yy + (rowH - z.cy) / 2, "-", TXT);
        for (int i = 0; i < n; i++, yy += rowH) { Text(dc, x + xF, yy + (rowH - z.cy) / 2, it[i].fq, TXT); Text(dc, x + xN, yy + (rowH - z.cy) / 2, it[i].cs, TXT); }
        SelectObject(dc, old); DeleteObject(fR);
    }

    // -------------------------------------------------------------- janela Tempo ARR/DEP
    int CollectArrivals(ArrItem *a, int max) {
        int n = 0;
        CPlugIn *pl = GetPlugIn();
        CPosition t10 = P(THR10_LA, THR10_LO), t28 = P(THR28_LA, THR28_LO);
        double out10 = t28.DirectionTo(t10);   // da soleira 10 para fora (oeste)
        double out28 = t10.DirectionTo(t28);   // da soleira 28 para fora (leste)
        for (CRadarTarget rt = pl->RadarTargetSelectFirst(); rt.IsValid() && n < max; rt = pl->RadarTargetSelectNext(rt)) {
            CFlightPlan fp = FpOf(pl, rt);
            if (!fp.IsValid()) continue;
            if (!ieq(fp.GetFlightPlanData().GetDestination(), g_apt)) continue;
            CRadarTargetPositionData pos = rt.GetPosition();
            if (!pos.IsValid()) continue;
            int gs = pos.GetReportedGS();
            if (gs < 60 || pos.GetPressureAltitude() > 7000) continue;
            int cs_ = CalcSpeed(rt, pos);
            if (cs_ >= 0 && cs_ < 50) continue;            // parado ou a rolar devagar: nao e chegada
            CPosition ac = pos.GetPosition();
            double trk = TrkOf(rt);
            double best = -1;
            // final da 10 (vem de oeste, rumo ~101) e final da 28 (vem de leste, rumo ~281)
            double d10 = t10.DistanceTo(ac), b10 = t10.DirectionTo(ac);
            if (d10 < 15.0 && angdiff(b10, out10) < 20.0 && angdiff(trk, out28) < 45.0) best = d10;
            double d28 = t28.DistanceTo(ac), b28 = t28.DirectionTo(ac);
            if (d28 < 15.0 && angdiff(b28, out28) < 20.0 && angdiff(trk, out10) < 45.0) best = d28;
            if (best < 0) continue;
            // so conta depois de ter sido visto no ar (200 ft ou mais acima do aerodromo) a vir na final
            const char *csn = rt.GetCallsign();
            int k = -1, fr = -1;
            for (int i = 0; i < 40; i++) {
                if (g_arrOk[i].used && ieq(g_arrOk[i].cs, csn)) { k = i; break; }
                if (!g_arrOk[i].used && fr < 0) fr = i;
            }
            if (k < 0) {
                if (pos.GetPressureAltitude() - g_elev < 200 || fr < 0) continue;
                k = fr; scpy(g_arrOk[k].cs, csn, 16); g_arrOk[k].used = true;
            }
            g_arrOk[k].seen = GetTickCount();
            double t = best / (double)gs * 3600.0 - (double)pos.GetReceivedTime();  // desconta o tempo desde a ultima posicao
            if (t < 0) t = 0;
            if (t > g_scaleMax) continue;
            scpy(a[n].cs, rt.GetCallsign(), 16); a[n].t = (int)(t + 0.5); n++;
        }
        return n;
    }

    void DrawTimer(HDC dc) {
        ArrItem arr[24]; int na = CollectArrivals(arr, 24);
        ArrItem dep[24]; int nd = 0;
        DWORD now = GetTickCount();
        for (int i = 0; i < 40 && nd < 24; i++) {
            if (!g_dep[i].used || !g_dep[i].active) continue;
            int el = (int)((now - g_dep[i].start) / 1000);
            if (el < 0 || el > g_scaleMax) continue;
            scpy(dep[nd].cs, g_dep[i].cs, 16); dep[nd].t = el; nd++;
        }
        // paineis cinzento-claro, faixa do cabecalho e escala ao centro mais escuras,
        // ARR/DEP a branco e numeros da escala a preto
        const COLORREF BG = RGB(198, 200, 204), BAR = RGB(252, 252, 252), TTL = RGB(70, 70, 76),
                       BRD = RGB(120, 123, 128), MID = RGB(160, 163, 168), TICK = RGB(25, 25, 28),
                       HDR = RGB(255, 255, 255), ARRC = RGB(25, 25, 30), DEPC = RGB(0, 18, 153), LEAD = RGB(70, 70, 76);
        const int W = TM_W, TB = SQ_TB, HB = Sk(16), midW = Sk(40), colW = (W - midW) / 2;
        const int H = SeqHeight();   // mesma altura da lista RWY Sequence
        int x = tx, y = ty;
        int xL = x + colW, xR = x + colW + midW;
        SetBkMode(dc, TRANSPARENT);
        HFONT fT = Font(Sk(10), 400), fH = Font(Sk(12), 700), fC = Font(Sk(12), 700), fS = Font(Sk(12), 700);   // v152: numeros da escala bem maiores
        HGDIOBJ old = SelectObject(dc, fT);
        Fill(dc, mkrect(x, y, x + W, y + H), BG);
        TitleBar(dc, x, y, W, "ARR / DEP Timer", "LFR_T_TITLE", "LFR_T_CLOSE", BAR, TTL, TB);
        // faixa do cabecalho (ARR | | DEP) e coluna da escala
        Fill(dc, mkrect(x, y + TB, x + W, y + TB + HB), MID);
        Fill(dc, mkrect(xL, y + TB + HB, xR, y + H), MID);
        Line(dc, xL, y + TB + HB, xL, y + H, BRD);
        Line(dc, xR, y + TB + HB, xR, y + H, BRD);
        Line(dc, x, y + TB + HB, xL, y + TB + HB, BRD);
        Line(dc, xR, y + TB + HB, x + W, y + TB + HB, BRD);
        SelectObject(dc, fH);
        int hy = y + TB + 2;
        Text(dc, x + (colW - TextW(dc, "ARR")) / 2, hy, "ARR", HDR);
        Text(dc, xR + (colW - TextW(dc, "DEP")) / 2, hy, "DEP", HDR);
        // escala (segundos, 0 em cima)
        int top = y + TB + HB + Sk(8), bot = y + H - Sk(8);
        SelectObject(dc, fS); SIZE zS; GetTextExtentPoint32A(dc, "0", 1, &zS);
        int tick = g_scaleMax <= 200 ? 5 : 20;
        int lab = tick;
        while ((bot - top) * lab / g_scaleMax < Sk(16)) lab += tick;   // numeros sem se sobreporem
        for (int s = 0; s <= g_scaleMax; s += tick) {   // 0 em baixo, tempo maior em cima
            int yy = bot - (bot - top) * s / g_scaleMax;
            const int tk = s % lab ? Sk(3) : Sk(5); Line(dc, xL, yy, xL + tk, yy, TICK); Line(dc, xR - tk, yy, xR, yy, TICK);
            if (s % lab == 0) { char b[8]; itos(s, b); Text(dc, xL + (midW - TextW(dc, b)) / 2, yy - zS.cy / 2, b, TICK); }
        }
        // ARR (esquerda) e DEP (direita): so o indicativo, sublinhado, com linha ate ao valor na escala
        SelectObject(dc, fC);
        for (int side = 0; side < 2; side++) {
            ArrItem *v = side ? dep : arr; int n = side ? nd : na;
            for (int i = 1; i < n; i++)   // de cima para baixo: tempo maior primeiro
                for (int j = i; j > 0 && v[j - 1].t < v[j].t; j--) { ArrItem t = v[j]; v[j] = v[j - 1]; v[j - 1] = t; }
            int lastY = top - 100;
            for (int i = 0; i < n; i++) {
                int ys = bot - (bot - top) * v[i].t / g_scaleMax;
                int yl = ys - Sk(38); if (yl < lastY + Sk(14)) yl = lastY + Sk(14); if (yl < top - 4) yl = top - 4; if (yl > bot - Sk(24)) yl = bot - Sk(24);   // indicativo acima, linha em diagonal
                lastY = yl;
                COLORREF c = side ? DEPC : ARRC;
                int yu = yl + Sk(14);   // a linha sai de baixo do indicativo, em diagonal ate ao valor na escala
                int tw = TextW(dc, v[i].cs);
                if (!side) {
                    Text(dc, x + 4, yl, v[i].cs, c);
                    Line(dc, x + 4 + tw * 2 / 5, yu, xL, ys, LEAD);
                } else {
                    int tx0 = x + W - 4 - tw;
                    Text(dc, tx0, yl, v[i].cs, c);
                    Line(dc, tx0 + tw * 3 / 5, yu, xR, ys, LEAD);
                }
            }
        }
        Frame(dc, mkrect(x, y, x + W, y + H), BRD); SqGrip(dc, x + W, y + H, "LFR_T_SIZE");
        SelectObject(dc, old); DeleteObject(fT); DeleteObject(fH); DeleteObject(fC); DeleteObject(fS);
    }

#include "controls/mouse.h"
#include "traffic/drawing.h"
#include "labels/cpdlc_frame.h"
#include "core/window_style.h"
#include "lists/list_windows.h"
#include "lists/list_style.h"
#include "map/app_window.h"
#include "windows/atis_window.h"
#include "windows/metar_notam_boxes.h"
#include "windows/message_window.h"
#include "map/second_radar.h"
};

// ecra do radar que esta debaixo do rato (h = janela do EuroScope, c = ponto dentro dela)
static CLfrScreen *ScrAt(HWND h, POINT spt, POINT &c) {
    c = spt; if (!h) return 0; ScreenToClient(h, &c);
    RECT cr; if (!GetClientRect(h, &cr)) return 0;
    CLfrScreen *b = 0; long ba = 0; DWORD now = GetTickCount();
    for (int i = 0; i < 24; i++) {
        CLfrScreen *s = g_screens[i]; if (!s || !s->rfTick || now + 1 - s->rfTick > 3000) continue;
        RECT ra = s->GetRadarArea(); long w = ra.right - ra.left, hh = ra.bottom - ra.top;
        if (cr.right - cr.left < w - 8 || cr.bottom - cr.top < hh - 8) continue;
        if (c.x < ra.left || c.x > ra.right || c.y < ra.top || c.y > ra.bottom) continue;
        long a = w * hh; if (!b || a > ba || (a == ba && s->rfTick > b->rfTick)) { b = s; ba = a; }
    }
    return b;
}
#include "routes/vectors.h"
#include "tower/strip_sync.h"
static bool Moved(POINT a, POINT b, int d) { int x = a.x - b.x, y = a.y - b.y; return x > d || x < -d || y > d || y < -d; }
// true = a mensagem ja foi tratada aqui
static bool MouseReal(WPARAM wp, MOUSEHOOKSTRUCTEX *m) {
    POINT c;
    if (wp == 0x0207) {                                   // roda carregada
        g_panOn = false; g_panScr = ScrAt(m->hwnd, m->pt, c);
        if (g_panScr && g_panScr->ground && g_panScr->ApInside(c)) g_panScr = 0;   // janela APP: nao e o mapa
        if (g_panScr) g_panScr->PanStart(c);
        return false;
    }
    if (wp == 0x0200) {                                   // mover
        if (g_panScr) {
            if (GetKeyState(0x04) >= 0) { g_panScr = 0; g_panOn = false; return false; }
            c = m->pt; ScreenToClient(m->hwnd, &c);
            if (!g_panOn && !Moved(c, g_panScr->mpA, 4)) return false;
            g_panOn = true; g_panScr->PanMove(c, false); return true;
        }
        if (g_rScr && !g_rUp) { c = m->pt; ScreenToClient(m->hwnd, &c); if (Moved(c, g_rPt, 5)) { g_rScr = 0; g_rSt = 0; } }
        if (g_rWnd && GetKeyState(0x02) >= 0) g_rWnd = 0;
        return g_rWnd && m->hwnd == g_rWnd;               // so a roda arrasta o mapa: o EuroScope nao ve este movimento
    }
    if (wp == 0x0208) {                                   // largar a roda
        if (g_panScr && g_panOn) { c = m->pt; ScreenToClient(m->hwnd, &c); g_panScr->PanMove(c, true); }
        g_panScr = 0; g_panOn = false; return false;
    }
    if (wp == 0x0204) {                                   // direito
        g_rSt = 0; g_rUp = false; g_rScr = ScrAt(m->hwnd, m->pt, c); g_rWnd = g_rScr ? m->hwnd : 0; g_rDn = c; if (g_rScr && (g_rScr->ground || TfHitAt(g_rScr, c))) g_rScr = 0;
        if (g_rScr) { g_rPt = c; g_rSt = 1; g_rTick = GetTickCount(); g_rScr->RequestRefresh(); }
        return false;
    }
    if (wp == 0x0205 && g_rScr) { g_rUp = true; if (g_rSt == 3) RadarMenuGo(); else g_rScr->RequestRefresh(); }
    if (wp == 0x0205 && g_rWnd) {                         // largar o direito: conta como clique no sitio onde se carregou
        HWND w = g_rWnd; g_rWnd = 0; c = m->pt; ScreenToClient(m->hwnd, &c);
        if (m->hwnd == w && (c.x != g_rDn.x || c.y != g_rDn.y)) {
            WPARAM k = (GetKeyState(0x10) < 0 ? 4 : 0) | (GetKeyState(0x11) < 0 ? 8 : 0);
            PostMessageA(w, 0x0205, k, (LPARAM)((g_rDn.y & 0xffff) << 16 | (g_rDn.x & 0xffff))); return true;
        }
    }
    return false;
}
#include "controls/list_wheel.h"
static LRESULT __stdcall LfrMouseProc(int code, WPARAM wp, LPARAM lp) {
    if (code == 0 && (wp == 0x0201 || wp == 0x0203 || wp == 0x0204 || wp == 0x0206 || wp == WM_MOUSEWHEEL)) {   // v204: listas abertas do EuroScope (controls/list_wheel.h)
        MOUSEHOOKSTRUCTEX *m = (MOUSEHOOKSTRUCTEX *)lp; POINT c; HWND h = wp == WM_MOUSEWHEEL ? WindowFromPoint(m->pt) : m->hwnd; CLfrScreen *s = h ? ScrAt(h, m->pt, c) : 0;
        if (s && wp != WM_MOUSEWHEEL) RoClick(h, c); else if (s && RoWheel(h, s, c, (short)((m->mouseData >> 16) & 0xffff))) return CallNextHookEx(g_hook, code, wp, lp);
    }
    if (code == 0 && M(MD_RTE) && TeMouse(wp, (MOUSEHOOKSTRUCTEX *)lp)) return 1;
    if (code == 0 && (wp == 0x0200 || wp == 0x0201 || wp == 0x0204)) VdMouse(wp, (MOUSEHOOKSTRUCTEX *)lp);
    if (code == 0 && wp == 0x0200 && g_dragCs[0]) { static HCURSOR hd = 0; if (!hd) hd = LoadCursorA(0, (const char *)32649); if (hd) SetCursor(hd); }   // v201: a arrastar uma fita, o rato e uma mao
    if (X(MX_MOU) && code == 0 && wp != WM_MOUSEWHEEL && MouseReal(wp, (MOUSEHOOKSTRUCTEX *)lp)) return 1;
    if (X(MX_MOU) && code == 0 && wp == 0x0203) {   // duplo clique no radar: o EuroScope punha a regua amarela de distancia. Conta como um clique normal, menos nas janelas (as do TopSky usam-no)
        MOUSEHOOKSTRUCTEX *m = (MOUSEHOOKSTRUCTEX *)lp; POINT c; CLfrScreen *s = ScrAt(m->hwnd, m->pt, c);
        if (s && !s->ground && !(s == g_lScr && g_lSt == 3 && !Moved(c, g_lPt, 6))) { PostMessageA(m->hwnd, 0x0201, 1, (LPARAM)((c.y << 16) | (c.x & 0xffff))); return 1; }
    }
    if (code == 0 && (wp == 0x0200 || wp == 0x0201)) {   // rato em cima de um aviao desenhado pelo plugin (DrawHover)
        MOUSEHOOKSTRUCTEX *m = (MOUSEHOOKSTRUCTEX *)lp; POINT c; CLfrScreen *s = g_nTfH || g_nTfH2 || g_hvCs[0] ? ScrAt(m->hwnd, m->pt, c) : 0; const TfHit *h = 0; int hm = 0;
        const bool up = wp == 0x0200 && !(GetKeyState(1) & 0x8000); if (s && s->ground) s = 0;
        if (s && up) h = AxHitAt(s, c, hm);
        const bool in = h || (g_hvCs[0] && s && up && s == (g_hvM ? g_s2RcScr : g_tfHScr) && InR(c, g_hvBox)) || (wp == 0x0201 && g_hvCs[0]);   // ao carregar a caixa fica (para se poder clicar nela)
        if (h && (!g_hvCs[0] || (!InR(c, g_hvBox) && scmp(g_hvCs, h->cs) != 0))) { scpy(g_hvCs, h->cs, 12); g_hvM = hm; g_hvBox = h->r; s->RequestRefresh(); }
        else if (!in && g_hvCs[0]) { g_hvCs[0] = 0; RefreshAllLfr(); }
    }
    if (code == 0 && wp == 0x0201) {   // botao esquerdo em baixo (ver DrawExtLabel)
        BoxEnd();
        MOUSEHOOKSTRUCTEX *m = (MOUSEHOOKSTRUCTEX *)lp; g_clkPt = m->pt; ScreenToClient(m->hwnd, &g_clkPt); g_clkTick = Nz(GetTickCount());
        POINT c; CLfrScreen *s = ScrAt(m->hwnd, m->pt, c); g_lScr = s && !s->ground ? s : 0; g_lSt = g_lScr ? 1 : 0; g_lPt = c; if (g_lScr) g_lScr->RequestRefresh(); g_rcScr = s; g_rcPt = c; g_rcClk = s ? g_clkTick : 0;
    }
    if (code == 0 && wp == WM_MOUSEWHEEL) {   // roda em cima da Message Window: andar para cima/baixo nas mensagens
        MOUSEHOOKSTRUCTEX *m = (MOUSEHOOKSTRUCTEX *)lp; HWND w = WindowFromPoint(m->pt); POINT c; CLfrScreen *sc = w ? ScrAt(w, m->pt, c) : 0;
        const int wd = (short)((m->mouseData >> 16) & 0xffff); if (sc && (sc->MsgWheel(c, wd) || sc->S2Wheel(c, wd) || (!sc->ground && sc->SqWheel(c, wd)))) return 1;
    }
    if (X(MX_MOU) && code >= 0 && wp == WM_MOUSEWHEEL && g_zoomScr && GetTickCount() - g_zoomTick < 3000) {
        MOUSEHOOKSTRUCTEX *m = (MOUSEHOOKSTRUCTEX *)lp;
        int d = (short)((m->mouseData >> 16) & 0xffff);
        if (d != 0 && g_zoomScr->WheelZoom(m->pt, d)) return 1;   // tratado: o EuroScope nao faz o salto grande
    }
    return CallNextHookEx(g_hook, code, wp, lp);
}

CRadarScreen *CLfrPlugin::OnRadarScreenCreated(const char *sDisplayName, bool, bool, bool, bool) {
    bool g = false;
    for (const char *s = sDisplayName; s && *s; s++) if (istarts(s, "Ground") || istarts(s, "SMR") || istarts(s, "vSMR")) { g = true; break; }
    return new CLfrScreen(g);
}

static void QTag(CPlugIn *pl, CFlightPlan &fp, CRadarTarget &t, int code, char *s, int *col, COLORREF *rgb) {
    if (!t.IsValid() || !fp.IsValid()) return; CRadarTargetPositionData p = t.GetPosition(); if (!p.IsValid() || !p.GetTransponderC() || p.GetReportedGS() < 40) return;
    const int st = fp.GetState(); if (code == 7152 && st == FLIGHT_PLAN_STATE_NON_CONCERNED) return; const CPosition a = p.GetPosition(); CFlightPlanData fd = fp.GetFlightPlanData(); QTxt(s, a.m_Latitude, a.m_Longitude, p.GetPressureAltitude(), p.GetFlightLevel(), fd.GetDestination()); if (!s[0]) return;
    if (col && rgb) { *col = TAG_COLOR_RGB_DEFINED; *rgb = CLfrScreen::AcCol(st, CLfrScreen::AcInf(fd.GetDestination(), fd.GetRoute())); }
}

// v185: campos do TopSky (core/topsky_hooks.h). NPT 233 / 234 e AHDG 166 / 167 (campo ativo / etiqueta): so mudam quando ha um direto que ele nao sabe, ou que ja passou. DIAS 405 / 253 e DMACH 404: so quando nao tem valor
static void TsTagFix(void *fv, void *rv, int code, char *s, int *col, COLORREF *rgb) {
    CFlightPlan f; CRadarTarget t; *(void **)&f = fv; *(void **)&t = rv; if (!s || !f.IsValid() || !t.IsValid()) return; CRadarTargetPositionData p = t.GetPosition(); if (!p.IsValid() || p.GetReportedGS() < 40) return;
    const int st = f.GetState(); const bool un = code == 234 || code == 167 || code == 253; bool add = false; if (un && st == FLIGHT_PLAN_STATE_NON_CONCERNED) return;
    if ((code == 166 || code == 167) && SdOn(f.GetCallsign()) && s[0] != '[') { add = !s[0]; scpy(s, "RWY HDG", 12); goto cor; } if ((code == 166 || code == 167) && (!s[0] || ieq(s, "AHDG"))) { const char *g = SdAft(f.GetCallsign(), false); if (!*g) g = SdAft(f.GetCallsign(), true); if (*g) { add = !s[0]; scpy(s, g, 12); goto cor; } }   // v224: depois de descolar, ate lhe darem outra coisa
    if (code >= 253) {
        if (!p.GetTransponderC() || (un ? s[0] != 0 : s[0] != 'D')) return; char i[4], m[4]; IsTxt(p.GetReportedGS(), p.GetPressureAltitude(), i, m); if (code == 404 && m[1] < '4') return; scpy(s, code == 404 ? m : i, 8); add = un;
    } else {
        char n[12]; const int k = NptOf(f, n); if (k == 6 && code >= 233) { if (s[0] && !ieq(s, "NPT") && !ieq(s, f.GetFlightPlanData().GetDestination()) && !CLfrScreen::CpdlcFl(f)) scpy(s, un ? "" : "NPT", 8); return; } if (!k || !n[0]) return; const char *d = f.GetControllerAssignedData().GetDirectToPointName(); if (!d) d = "";
        if (k == 5) { if (code < 233 || ieq(s, n) || (s[0] && !un && !ieq(s, "NPT") && CLfrScreen::CpdlcFl(f))) return; add = !s[0]; scpy(s, n, 12); goto cor; }   // v193: ponto VFR, que o TopSky nao conhece
        if (code >= 233) { if (k == 4 && n[0] == '{') { add = !s[0]; if (add && !un) return; scpy(s, n, 12); goto cor; } if (k == 1 || !s[0] || ieq(s, n)) return; if (!ieq(s, "NPT") && !(d[0] && ieq(s, d)) && CLfrScreen::CpdlcFl(f)) return; scpy(s, n, 12); return; }
        if (k == 4) return; if (k == 3) { if (ieq(s, d)) scpy(s, un ? "" : "AHDG", 8); return; } if (un ? s[0] != 0 : !ieq(s, "AHDG")) return; scpy(s, n, 12); add = un;
    }
cor:;
    if (add && col && rgb) { CFlightPlanData fd = f.GetFlightPlanData(); *col = TAG_COLOR_RGB_DEFINED; *rgb = CLfrScreen::AcCol(st, CLfrScreen::AcInf(fd.GetDestination(), fd.GetRoute())); }
}

// v187: campos do TopSky na etiqueta: 270 a 275, 10011 e 10012 = SID e STAR (nomes do AIP); 22 = indicativo, 72 / 78 = 1.o campo da linha de cima (vazio), ver alerts/conflict.h
static void StTag(void *p, void *fv, void *rv, int code, int td, char *s, int *col, COLORREF *rgb) {
    CFlightPlan f; *(void **)&f = fv; if (s && code >= 270) { if ((code == 270 || code == 272 || code == 274 || code == 10011) && f.IsValid() && g_plugin && (SdOn(f.GetCallsign()) || (ieq(f.GetFlightPlanData().GetOrigin(), g_apt) && SdGnd(g_plugin, f.GetCallsign())))) SdTxt(g_plugin, f, false, s); else ProcReal(s, 16); return; }   // v224: RWY HDG, proa ou direto tambem na SID das listas e da etiqueta do TopSky
    if (!s || !col || !rgb || !f.IsValid()) return; const char *cs = f.GetCallsign();
    if (code != 22) { if (!s[0] && TgBell() && StOn(cs)) { s[0] = '`'; s[1] = 0; *col = TAG_COLOR_RGB_DEFINED; *rgb = g_stC; } return; }
    COLORREF c = 0; const bool on = *col == TAG_COLOR_RGB_DEFINED && StRed(*rgb) && StAsk(p, fv, rv, 139, td, c); if (!on && CfOn(cs)) { StSet(cs, false, true); return; } if (on || StFind(cs)) StSet(cs, false, on); if (!on) return;   // a vermelho sem alerta (Level Band Highlight): fica como o TopSky o pos
    g_stC = c; const int st = f.GetState(); CFlightPlanData fd = f.GetFlightPlanData(); *rgb = CLfrScreen::AcCol(st == FLIGHT_PLAN_STATE_TRANSFER_TO_ME_INITIATED ? FLIGHT_PLAN_STATE_ASSUMED : st, CLfrScreen::AcInf(fd.GetDestination(), fd.GetRoute()));
}
// v195: VFR, assumido ou nao: indicativo (22) e nivel (15) a azul. Um aviso ou um destaque do TopSky (vermelho, laranja, amarelo) fica como ele o pos
static void VfTag(void *fv, int code, int *col, COLORREF *rgb) {
    CFlightPlan f; *(void **)&f = fv; if (!f.IsValid()) return; if (code == 22) VsDraw(f.GetCallsign()); if (!col || !rgb || !VfIs(f)) return;
    if (*col == TAG_COLOR_RGB_DEFINED && (*rgb & 255) > 200 && ((*rgb >> 16) & 255) < 130) return; *col = TAG_COLOR_RGB_DEFINED; *rgb = CLfrScreen::VfrCol();
}
#include "labels/level_fields.h"
void CLfrPlugin::UpdateDepartures() {
    DWORD now = GetTickCount();
    CPosition t10 = P(THR10_LA, THR10_LO), t28 = P(THR28_LA, THR28_LO);
    for (CRadarTarget rt = RadarTargetSelectFirst(); rt.IsValid(); rt = RadarTargetSelectNext(rt)) {
        CFlightPlan fp = FpOf(this, rt);
        if (!fp.IsValid() || !ieq(fp.GetFlightPlanData().GetOrigin(), g_apt)) continue;
        CRadarTargetPositionData pos = rt.GetPosition();
        if (!pos.IsValid()) continue;
        CPosition ac = pos.GetPosition();
        double dmin = t10.DistanceTo(ac); double d2 = t28.DistanceTo(ac); if (d2 < dmin) dmin = d2;
        if (dmin > 6.0) continue;
        // distancia ao eixo da pista (nm): fora da pista (holding point, taxiway) nao comeca a contar
        double xt = absd(t10.DistanceTo(ac) * sind(t10.DirectionTo(ac) - t10.DirectionTo(t28)));
        int gs = pos.GetReportedGS();
        int cspd = CalcSpeed(rt, pos);
        if (cspd >= 0 && cspd < gs - 30) gs = cspd;     // velocidade reportada estranha: usa a calculada
        const char *cs = rt.GetCallsign();
        int k = -1, freeK = -1;
        for (int i = 0; i < 40; i++) {
            if (g_dep[i].used && ieq(g_dep[i].cs, cs)) { k = i; break; }
            if (!g_dep[i].used && freeK < 0) freeK = i;
        }
        if (k < 0) {
            if (freeK < 0) continue;
            k = freeK; scpy(g_dep[k].cs, cs, 16); g_dep[k].used = true; g_dep[k].active = false;
            // ja estava a rolar quando foi visto pela primeira vez (ex.: plugin acabado de carregar)
            g_dep[k].lastGs = (gs >= 40 && gs < 150 && pos.GetPressureAltitude() < 600 && dmin < 1.8 && xt < 0.04) ? 0 : gs;
        }
        DepTrack &d = g_dep[k];
        d.seen = now;
        if (!d.active && d.lastGs < 40 && gs >= 40 && dmin < 1.8 && xt < 0.04) {
            // inicio estimado da corrida: idade da posicao + tempo para acelerar ate esta velocidade (~3 kt/s)
            double back = (double)pos.GetReceivedTime() + (double)gs / 3.0;
            d.start = now - (DWORD)(back * 1000.0);
            d.active = true;
        }
        d.lastGs = gs;
    }
    for (int i = 0; i < 40; i++)
        if (g_arrOk[i].used && now - g_arrOk[i].seen > 60000) g_arrOk[i].used = false;
    for (int i = 0; i < 40; i++) {
        if (!g_dep[i].used) continue;
        if (g_dep[i].active && (int)((now - g_dep[i].start) / 1000) > g_scaleMax + 5) g_dep[i].active = false;
        if (now - g_dep[i].seen > 120000) g_dep[i].used = false;
    }
}

static void ScFnGo(int id, const char *s) { for (int i = 0; i < 24; i++) if (g_screens[i] && g_screens[i] == g_s2Scr) g_s2Scr->ScFn(id, s); }
static void ScAll(int i) { for (int k = 0; k < 24; k++) if (g_screens[k] && !g_screens[k]->ground && GetTickCount() - g_screens[k]->rfTick < 3000) { g_screens[k]->ScToggle(i); return; } }
static void RefreshAllLfr() {
    for (int i = 0; i < 24; i++) if (g_screens[i]) g_screens[i]->RequestRefresh();
}
void CLfrScreen::RefreshSeqScreens() {
    for (int i = 0; i < 24; i++) if (g_screens[i] && g_screens[i]->sOn) g_screens[i]->RequestRefresh();
}

static double TsScale() {
    CLfrScreen *b = 0; for (int i = 0; i < 24; i++) { CLfrScreen *s = g_screens[i]; if (s && !s->ground && (!b || (int)(s->rfTick - b->rfTick) > 0)) b = s; } if (!b) return 0;
    return b->PxNm();
}
// ---- v199: aeroporto da posicao (fora do pacote de Faro)
static bool AptIn(CPlugIn *pl, const char *a, CPosition *p) {
    for (CSectorElement e = pl->SectorFileElementSelectFirst(SECTOR_ELEMENT_AIRPORT); e.IsValid(); e = pl->SectorFileElementSelectNext(e, SECTOR_ELEMENT_AIRPORT)) if (ieq(e.GetName(), a)) { if (p) e.GetPosition(p, 0); return true; } return false;
}
static void AptSet(CPlugIn *pl, const char *a) {
    const bool nw = !ieq(a, g_apt); CPosition p, q; if (AptIn(pl, a, &p)) { ARP_LA = p.m_Latitude; ARP_LO = p.m_Longitude; }
    int best = -1; for (CSectorElement e = pl->SectorFileElementSelectFirst(SECTOR_ELEMENT_RUNWAY); e.IsValid(); e = pl->SectorFileElementSelectNext(e, SECTOR_ELEMENT_RUNWAY)) {   // a pista ativa (aterragem primeiro); sem nenhuma, a primeira
        const char *n = e.GetAirportName(); if (!n || !istarts(n, a) || !e.GetPosition(&p, 0) || !e.GetPosition(&q, 1)) continue; const int v = e.IsElementActive(false, 0) || e.IsElementActive(false, 1) ? 2 : e.IsElementActive(true, 0) || e.IsElementActive(true, 1) ? 1 : 0; if (v <= best) continue;
        best = v; THR10_LA = p.m_Latitude; THR10_LO = p.m_Longitude; THR28_LA = q.m_Latitude; THR28_LO = q.m_Longitude; const char *r0 = e.GetRunwayName(0), *r1 = e.GetRunwayName(1); scpy(g_rwN[0], r0 ? r0 : "", 4); scpy(g_rwN[1], r1 ? r1 : "", 4);
    }
    if (best >= 0 && !ARP_LA && !ARP_LO) { ARP_LA = (THR10_LA + THR28_LA) / 2; ARP_LO = (THR10_LO + THR28_LO) / 2; } g_faro = ieq(a, "LPFR"); g_elev = AptElev(a); if (!nw) return;
    scpy(g_apt, a, 5); scpy(g_metSel, a, 5); g_taf[0] = 0; g_tafOnce = g_metOnce = g_atisOnce = false; g_atis[0] = 0; if (g_not) { scpy(NAP[0], a, 5); for (int i = 1; i < NAPN; i++) NAP[i][0] = 0; g_notOnce = false; } else { scpy(NAP[0], a, 5); for (int i = 1; i < NAPN; i++) NAP[i][0] = 0; }
    g_nStands = 0; LoadStands(); char m[60]; scpy(m, "Airport: ", 20); scpy(m + 9, g_apt, 5); scpy(m + slen(m), g_aptFix ? "" : " (change it with .LFRAIRPORT XXXX)", 40); LfrSay(pl, "Message", LFR_NAME, m, true, false, false, false, false);
    for (int i = 0; i < 24; i++) if (g_screens[i]) g_screens[i]->S2Home(); RefreshAllLfr();
}
static void AptTick(CPlugIn *pl) {
    static bool rdIn = false; static char fx[5] = ""; if (!rdIn) { rdIn = true; DWORD n = 0; char *b = RtRead("LPPC\\Plugins\\LPFRTools\\airport.txt", n); if (b) { if (n >= 4 && IcLet(b, 4)) { for (int i = 0; i < 4; i++) fx[i] = upc(b[i]); fx[4] = 0; } RtFree(b); } }
    if (fx[0]) { g_aptFix = true; AptSet(pl, fx); fx[0] = 0; return; } if (g_aptFix) { AptSet(pl, g_apt); return; }
    char w[5] = ""; CController me = pl->ControllerMyself(); if (me.IsValid() && me.IsController()) { const char *c = me.GetCallsign(); if (c && IcLet(c, 4) && c[4] == '_') { char t[5]; for (int i = 0; i < 4; i++) t[i] = upc(c[i]); t[4] = 0; if (AptIn(pl, t, 0)) scpy(w, t, 5); } }
    if (!w[0]) for (CSectorElement e = pl->SectorFileElementSelectFirst(SECTOR_ELEMENT_AIRPORT); e.IsValid(); e = pl->SectorFileElementSelectNext(e, SECTOR_ELEMENT_AIRPORT)) { const char *n = e.GetName(); if (n && slen(n) == 4 && (e.IsElementActive(false, 0) || e.IsElementActive(true, 0))) { if (!w[0] || ieq(n, g_apt)) scpy(w, n, 5); } }
    if (w[0]) AptSet(pl, w);
}
void AptCmd(CPlugIn *pl, const char *q) {
    if (g_std) { LfrSay(pl, "Message", LFR_NAME, "Airport: LPFR (fixed in this package).", true, false, false, false, false); return; } char a[5] = ""; if (IcLet(q, 4)) for (int i = 0; i < 4; i++) { a[i] = upc(q[i]); a[i + 1] = 0; }
    char p[420]; SpPath(p, "LPPC\\Plugins\\LPFRTools\\airport.txt"); if (!a[0] || ieq(a, "AUTO")) { DeleteFileA(p); g_aptFix = false; LfrSay(pl, "Message", LFR_NAME, "Airport: automatic (your callsign, or the active runway).", true, false, false, false, false); return; }
    if (!AptIn(pl, a, 0)) { LfrSay(pl, "Message", LFR_NAME, "That airport is not in the loaded sector file.", true, false, false, false, false); return; }
    HANDLE h = CreateFileA(p, 0x40000000, 0, 0, 2, 0x80, 0); if (h != (HANDLE)(long)-1 && h) { DWORD w = 0; WriteFile(h, a, 4, &w, 0); CloseHandle(h); } g_aptFix = true; AptSet(pl, a);
}
void CLfrPlugin::OnTimer(int Counter) {
    const bool all = MA(), lp = all && g_std; if (!g_std && Counter % 3 == 0) AptTick(this);
    { CLfrScreen *b = 0; for (int i = 0; i < 24; i++) { CLfrScreen *s = g_screens[i]; if (s && s->rfTick && GetTickCount() + 1 - s->rfTick < 3000 && (!b || (int)(s->rfTick - b->rfTick) > 0)) b = s; }   // barra de baixo
      if (b && X(MX_BAR)) BarTick(b->CRadarScreen::GetRadarArea().bottom, b->rfTick); }
    {   // ao ligar a rede: mostrar a Traffic Management List
        static bool was = false; bool con = GetConnectionType() != CONNECTION_TYPE_NO; if (!con) g_mt1[0] = 0;
        if (con && !was && M(MD_TML)) for (int i = 0; i < 24; i++) if (g_screens[i]) g_screens[i]->TmlOpen();
        was = con;
    }
    { int ct = GetConnectionType(); g_netOn = ct == CONNECTION_TYPE_DIRECT || ct == CONNECTION_TYPE_VIA_PROXY; }
    if (g_rtDone) { g_rtDone = 0; RefreshAllLfr(); }
    if (g_netOn && M(MD_SEQ | MD_SLOT | MD_DEP) && NcTick()) RefreshAllLfr();   // v220: CTOT da rede
    BoxTick(); if (X(MX_CSN)) AutoLink(this);                              // indicativo sempre: liga os alvos sem plano pelo indicativo
    if (all && Counter % 60 == 30) {                                // v186: ha uma versao mais nova na pasta
        static int told = LFR_VER; const int b = SelBest(); if (b > told) { told = b; char t[100]; int k = 0; for (const char *q = LFR_NAME; *q; q++) t[k++] = *q; t[k++] = ' '; k += itos(b, t + k); scpy(t + k, " is installed. Close and open EuroScope to use it.", 80); LfrSay(this, "Message", LFR_NAME, t, true, true, true, false, false); }
    }
    if (M(MD_RTE | MD_STCA | MD_VFR | MD_LAB)) IaTick(); if (M(MD_STCA)) CfHook(); if (M(MD_LAB)) CsStar(); if (M(MD_STCA) && Counter % 2 == 0) CfTick(this); if (M(MD_STCA | MD_S2 | MD_TRF)) StTick(this); if (M(MD_ATIS)) AtTick(this); if (M(MD_RTE | MD_VFR | MD_S2 | MD_TRF | MD_EXT)) { VfTick(this); VcTick(this); DtTick(this); } ArTick(this); if (Counter % 10 == 3) EvTick(this); if (X(MX_AUT) && (lp || !all) && Counter % 5 == 2) AutoTick(this);   // v182
    JanSave(false);                              // posicao das janelas
    if (M(MD_MSG)) MsgTick();                                   // Message Window: eco das mensagens enviadas
    if (M(MD_CPD | MD_EXT | MD_DEP | MD_S2) && CpTick(this)) RefreshAllLfr();           // CPDLC: ligado / a desligar
    if (M(MD_POS | MD_TMA)) PrimTick(this);                              // v208: a minha frequencia fica logo ligada
    if (M(MD_LOST)) LostUpdate(this);
    if (M(MD_SLOT) && Counter % 10 == 0) SlotUpdate(this);   // slots de Faro (CTOT)
    if (X(MX_UPD) && (lp || !all)) UpdCheck(this);                              // aviso de atualizacoes da vACC
    if (((M(MD_MET | MD_NOT | MD_ATIS | MD_TRF | MD_S2 | MD_RTE | MD_EXT | MD_POS) || X(MX_AUP)) && WxTick()) || Counter % 5 == 0)            // METAR/TAF/NOTAMs
        for (int i = 0; i < 24; i++) if (g_screens[i] && (g_screens[i]->mOn || g_screens[i]->nOn || g_screens[i]->nbOn)) g_screens[i]->RequestRefresh();
    if (X(MX_GND) && Counter % 2 == 0) TermUpdate(this);      // fim do voo na aterragem
    if (M(MD_SLOT) && Counter % 10 == 5) CtotWarn(this);       // aviso: janela do CTOT quase a acabar
    UpdateDepartures();
    if (lp) { SpTick(); SuTick(this); } else { if (M(MD_TMA)) SuTick(this); if (X(MX_GND)) GfTick(this); if (!all && X(MX_GND | MX_MOU | MX_AUP | MX_TSF) && Counter % 4 == 3) LnTick(this); } if (M(MD_SEQ)) { SeqUpdate(this); PkTick(this); bool op = false; for (int i = 0; i < 24; i++) if (g_screens[i] && g_screens[i]->sOn) op = true; static int up = 0; if (g_dragCs[0] && !(GetKeyState(1) & 0x8000)) { if (++up > 2) { g_dragCs[0] = 0; g_dragScr = 0; up = 0; } } else up = 0; } if (MA() || M(MD_SEQ | MD_ARR | MD_APPW)) { SgGr(); SgTick(this); } if (SyAll() || M(MD_ARR | MD_DEP | MD_SEC | MD_ETW | MD_EXT | MD_LAB | MD_S2 | MD_TRF)) SyTick(this);
    if (X(MX_AUP) && (lp || !all)) AupTick(); if (M(MD_APPS)) ExTick(this, Counter);                       // dados para as janelas a parte
    for (int i = 0; i < 24; i++)
        if (g_screens[i] && (g_screens[i]->sOn || g_screens[i]->aOn || g_screens[i]->kOn) && !g_screens[i]->tOn) g_screens[i]->RequestRefresh();
    for (int i = 0; i < 24; i++)
        if (g_screens[i] && g_screens[i]->tOn) g_screens[i]->RequestRefresh();
    if (Counter % 5 == 0)
        for (int i = 0; i < 24; i++)
            if (g_screens[i] && (g_screens[i]->pOn || g_screens[i]->slOn)) g_screens[i]->RequestRefresh();
    for (int i = 0; i < 24; i++)   // listas/relogio do ecra TopSky: atualizar a cada segundo
        if (g_screens[i] && !g_screens[i]->ground && !g_screens[i]->tOn && !g_screens[i]->sOn) g_screens[i]->RequestRefresh();
}

class CLfrStub : public CPlugIn { public: CLfrStub() : CPlugIn(COMPATIBILITY_CODE, g_mdName, "1.0", "Pedro Pinto", "(c) 2026-2027 Pedro Pinto") {} };
static CLfrStub *g_stub = 0;
static void ModNew(int m) { if (m & MD_LAB) TgHook(); if (m & MD_TMA) SuStartT(); for (int i = 0; i < 24; i++) if (g_screens[i]) { g_screens[i]->ModOn(m); g_screens[i]->RequestRefresh(); } }
static void ModNewX(int x) { if (x & MX_GND) GfStart(); if (x & MX_UPD) UpdStart(); if (x & MX_TSF) TsFonts(); if (x & MX_GDL) for (int i = 0; i < 24; i++) if (g_screens[i]) g_screens[i]->GdlOn(); RefreshAllLfr(); }
void __declspec(dllexport) EuroScopePlugInInit(EuroScopePlugIn::CPlugIn **ppPlugInInstance) {
    MdInit(); if (MA() && SelInit(ppPlugInInstance)) return;      // ha uma versao mais nova na pasta: usa essa
    if (ModGive()) { *ppPlugInInstance = g_stub = new CLfrStub(); return; }   // ja ha outra a trabalhar: fica com as partes desta
    ModHost(true); *ppPlugInInstance = g_plugin = new CLfrPlugin();
}
void __declspec(dllexport) EuroScopePlugInExit(void) {
    if (SelExit()) return; if (g_stub) { delete g_stub; g_stub = 0; return; }
    ModHost(false); JanSave(true);
    delete g_plugin;
    g_plugin = 0;
}
