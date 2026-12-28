// ======================================================================
//  v144: sem a barra de baixo do EuroScope (linhas de mensagens, separadores e linha de comandos): o mapa vai ate ao fundo do ecra
//  A janela do EuroScope passa a acabar abaixo do ecra, como o F11 ja faz em cima com a barra do titulo; a barra continua la e a funcionar.
//  O que se escreve no teclado aparece na Message Window (ou num quadradinho em baixo, se ela estiver fechada). .LFRBAR mostra / esconde.
// ======================================================================
extern "C" {
__declspec(dllimport) BOOL WINAPI IsWindow(HWND);
__declspec(dllimport) BOOL WINAPI IsIconic(HWND);
}
static int g_barTab = 85;                                           // altura dos nomes dos separadores (um por linha, 17 px), por cima das linhas de mensagens
static bool g_barOn = true; static int g_barCut = 0; static LONG g_barSet = 0, g_barNat = 0, g_barVis = 0; static HWND g_barRoot = 0, g_barV = 0; static long g_barA = 0;
static DWORD g_barAt = 0, g_barT0 = 0; static int g_barTry = 0; static UINT g_barT = 0; char g_cmdTxt[MSG_T + 32] = "";
static BOOL __stdcall BarBig(HWND h, LPARAM) {
    RECT r; if (IsWindowVisible(h) && GetWindowRect(h, &r)) { long a = (r.right - r.left) * (r.bottom - r.top); if (a > g_barA) { g_barA = a; g_barV = h; } } return 1;
}
static void BarSize(HWND h, const RECT &r, LONG bottom) { SetWindowPos(h, 0, 0, 0, r.right - r.left, bottom - r.top, 0x0002 | 0x0004 | 0x0010 | 0x0400); }   // so a altura; sem o Windows a cortar no fim do ecra
static void BarUndo() {
    RECT r; if (g_barSet && IsWindow(g_barRoot) && !IsIconic(g_barRoot) && GetWindowRect(g_barRoot, &r) && r.bottom == g_barSet) BarSize(g_barRoot, r, g_barNat);
    g_barSet = 0; g_barCut = 0;
}
// raB = fim da area do radar dentro da janela do mapa; tk = quando esse ecra foi desenhado
static void BarTick(LONG raB, DWORD tk) {
    const DWORD now = GetTickCount(); if (!g_barOn) { if (g_barSet) { BarUndo(); RefreshAllLfr(); } return; }
    if (g_barTry < 90 && now - g_barT0 > 60000) { g_barT0 = now; g_barTry = 0; }
    if (g_barTry > 8 || raB < 400 || (g_barAt && (int)(tk - g_barAt) <= 0)) return;          // a espera que o EuroScope desenhe com o tamanho novo
    if (!CmdLine() || !g_cmdRoot || IsIconic(g_cmdRoot)) return; HWND h = g_cmdRoot; RECT r, v; if (!GetWindowRect(h, &r)) return;
    MONITORINFO mi; mi.cbSize = sizeof(mi); if (!GetMonitorInfoA(MonitorFromWindow(h, 2), &mi)) return;
    if (h != g_barRoot || r.bottom != g_barSet) {                   // tamanho normal (ao abrir, F11, minimizar e voltar)
        g_barSet = 0; g_barCut = 0; const LONG M = mi.rcMonitor.bottom, K = mi.rcWork.bottom; const bool all = r.bottom >= M - 2 && r.bottom <= M + 14, wk = r.bottom >= K - 2 && r.bottom <= K + 14;
        if ((!all && !wk) || r.right - r.left < mi.rcMonitor.right - mi.rcMonitor.left - 30) return;   // janela pequena: fica como esta
        g_barRoot = h; g_barNat = r.bottom; g_barVis = all ? M : K;
    }
    g_barA = 0; g_barV = 0; EnumChildWindows(h, BarBig, 0); if (!g_barV || !GetWindowRect(g_barV, &v)) return;
    const LONG d = g_barVis + g_barTab - (v.top + raB); if (d >= -1 && d <= 1) { if (!g_barCut) { g_barCut = g_barTab; RefreshAllLfr(); } return; }
    if (d < -120 || d > 400) return;
    if (++g_barTry > 8) { BarUndo(); return; }                      // o EuroScope nao deixa: volta ao normal e nao insiste
    BarSize(h, r, r.bottom + d); if (GetWindowRect(h, &v) && v.bottom == r.bottom + d) { g_barSet = v.bottom; g_barCut = g_barTab; g_barAt = now; } else { g_barSet = v.bottom; BarUndo(); g_barTry = 99; }
}
static bool BarEnter(bool star) { return g_barSet && (star ? MsgStar() : MsgEnter()); }   // so quando a linha do EuroScope esta escondida
static void FwTick();                                               // core/topsky_hooks.h
static void __stdcall BarTimer(HWND, UINT, UINT, DWORD) {           // o que se esta a escrever na linha de comandos
    if (X(MX_KEY)) FwTick(); if (M(MD_MSG)) { RcTick(); MqTick(); }
    static HWND h = 0; if (g_sndSt || !g_barSet) { if (g_cmdTxt[0] && !g_sndSt) { g_cmdTxt[0] = 0; RefreshAllLfr(); } return; }
    if (!h || !IsWindow(h)) h = CmdLine(); if (!h) return;
    static char b[MSG_T + 32]; b[0] = 0; SendMessageA(h, 0x000D, sizeof(b), (LPARAM)b); if (scmp(b, g_cmdTxt) != 0) { scpy(g_cmdTxt, b, sizeof(g_cmdTxt)); RefreshAllLfr(); }
}
// o fim do texto, o que couber na largura
static const char *BarTail(HDC dc, const char *s, int w) { SIZE z; for (; *s; s++) { GetTextExtentPoint32A(dc, s, slen(s), &z); if (z.cx <= w) break; } return s; }
// ---- o perfil ainda abre uma versao de antes da v140 (que nao passa sozinha para a mais recente)? Esse ficheiro passa a ser igual a este
extern "C" {
__declspec(dllimport) BOOL WINAPI MoveFileExA(const char *, const char *, DWORD);
__declspec(dllimport) BOOL WINAPI CopyFileA(const char *, const char *, BOOL);
}
static void PrfHeal(CPlugIn *pl) {
    char path[560], me[560]; HINSTANCE mod = 0; GetModuleHandleExA(6, (const char *)&PrfHeal, &mod); if (!mod || !GetModuleFileNameA(mod, me, 520)) return;
    int k = (int)GetModuleFileNameA(0, path, 260); while (k > 0 && path[k - 1] != '\\') k--; const char *m = "*.prf"; for (int i = 0; (path[k + i] = m[i]) != 0; i++) {}
    static SelFind f; HANDLE h = FindFirstFileA(path, &f); if (h == (HANDLE)(long)-1 || !h) return; int done[8], nd = 0;
    do {
        DWORD n = 0; char *b = RtRead(f.name, n); if (!b) continue;
        for (const char *p = b; *p; p++) {
            if ((*p != 'L' && *p != 'l') || !istarts(p, "LPFRTools_v")) continue; int v = 0; const char *q = p + 11; while (*q >= '0' && *q <= '9' && v < 10000) v = v * 10 + *q++ - '0';
            if (v < 90 || v >= 140 || !istarts(q, ".dll")) continue; bool had = false; for (int i = 0; i < nd; i++) had = had || done[i] == v; if (had || nd >= 8) continue; done[nd++] = v;
            char a[560], o[560], t[8]; int j = 0; const char *rel = "LPPC\\Plugins\\LPFRTools\\LPFRTools_v"; for (; j < k; j++) a[j] = path[j]; while (*rel) a[j++] = *rel++; itos(v, t); for (int i = 0; t[i]; i++) a[j++] = t[i]; scpy(a + j, ".dll", 8);
            for (int i = 0; i <= j; i++) o[i] = a[i]; scpy(o + j, "_antiga.bak", 16); if (ieq(a, me)) continue;
            if (MoveFileExA(a, o, 1)) { if (CopyFileA(me, a, 0)) LfrSay(pl, "Message", LFR_NAME, "Profile updated: the newest version now loads by itself at the next start.", true, false, false, false, false); else MoveFileExA(o, a, 1); }   // (um DLL aberto pode mudar de nome, mas nao ser escrito por cima)
        }
        RtFree(b);
    } while (FindNextFileA(h, &f));
    FindClose(h);
}
// ---- nomes das listas do EuroScope (LPPC\ICAO), lidos do disco: nome de radio da companhia (TAP -> AIR PORTUGAL) e nome do aeroporto (LPPT -> LISBON/...)
struct IcTab { char *b; bool rd; char key[8], out[60]; };
static const char *IcLook(IcTab &t, const char *file, const char *key, int kn, int col) {   // linha "CHAVE<tab>campo 1<tab>campo 2..."
    if (!t.rd) { DWORD n = 0; t.rd = true; t.b = RtRead(file, n); }
    if (!t.b) return ""; if (ieq(t.key, key)) return t.out;
    for (int i = 0; i < kn; i++) t.key[i] = upc(key[i]); t.key[kn] = 0; t.out[0] = 0;
    for (const char *p = t.b; *p;) {
        int i = 0; while (i < kn && p[i] == t.key[i]) i++;
        if (i == kn && p[kn] == '\t') {
            p += kn; for (int c = 0; c < col; c++) { if (c) while (*p && *p != '\t' && *p != '\n') p++; if (*p != '\t') return t.out; p++; }
            int k = 0; while (*p && *p != '\t' && *p != '\r' && *p != '\n' && k < 50) t.out[k++] = *p++; t.out[k] = 0; return t.out;
        }
        while (*p && *p != '\n') p++; if (*p) p++;
    }
    return t.out;
}
static bool IcLet(const char *s, int n) { for (int i = 0; i < n; i++) if (upc(s[i]) < 'A' || upc(s[i]) > 'Z') return false; return true; }
static const char *AirTel(const char *cs) {                             // "" nas matriculas e nas companhias que nao estao na lista
    static IcTab t; if (cs && istarts(cs, "JGI")) return "JUGI";          // nao esta na lista
    if (!cs || !IcLet(cs, 3) || cs[3] < '0' || cs[3] > '9') return "";
    char k[4] = { cs[0], cs[1], cs[2], 0 }; return IcLook(t, "LPPC\\ICAO\\ICAO_Airlines.txt", k, 3, 2);
}
static const char *AptName(const char *ap) {
    static IcTab t; if (!ap || !IcLet(ap, 4) || ap[4]) return ""; return IcLook(t, "LPPC\\ICAO\\ICAO_Airports.txt", ap, 4, 1);
}
static void AddTel(char L[][96], int &nl, const char *cs) { const char *s = AirTel(cs); if (*s) scpy(L[nl++], s, 56); }
static void AddApt(char L[][96], int &nl, const char *ap) { const char *s = AptName(ap); if (*s) { scpy(L[nl], ap, 5); L[nl][4] = ' '; scpy(L[nl] + 5, s, 51); nl++; } }
