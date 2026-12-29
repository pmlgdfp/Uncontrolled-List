// ======================================================================
//  v199: o mesmo plugin para qualquer sector e em partes.
//   - Pastas: em EuroScope\LPPC\Plugins\LPFRTools fica tudo como sempre. Noutro sitio, "LPPC" passa a ser a pasta do pacote de cada um (duas acima
//     da DLL), os ficheiros do plugin ficam ao lado da DLL e o sector e o .sct / .ese mais recente.
//   - Partes: o nome da DLL diz o que ela liga (Departure-List.dll = so a Departure List...). Com varias carregadas trabalha so a primeira, com as partes de todas.
//   - Aeroporto: LPFR no pacote de Faro; nos outros e o do indicativo com que se liga, o da pista ativa ou o de .LFRAIRPORT.
// ======================================================================
enum { MD_DEP = 1, MD_UNC = 2, MD_TML = 4, MD_LOST = 8, MD_CLK = 16, MD_EXT = 32, MD_SEN = 64, MD_SEC = 128, MD_ETW = 256,   // os bits 0 a 8 sao as janelas LW_
       MD_S2 = 1 << 9, MD_STCA = 1 << 10, MD_SEQ = 1 << 11, MD_ARR = 1 << 12, MD_TIM = 1 << 13, MD_APPW = 1 << 14, MD_CPD = 1 << 15, MD_MSG = 1 << 16, MD_MET = 1 << 17, MD_NOT = 1 << 18,
       MD_ATIS = 1 << 19, MD_RTE = 1 << 20, MD_VFR = 1 << 21, MD_LAB = 1 << 22, MD_TRF = 1 << 23, MD_SCR = 1 << 24, MD_SLOT = 1 << 25, MD_POS = 1 << 26, MD_APPS = 1 << 27, MD_FULL = 1 << 28, MD_SLW = 1 << 29, MD_TMA = 1 << 30, MD_ALL = 0x7FFFFFFF };
// segundo grupo: chao, rato, teclas, indicativo sempre, autorizacao automatica, plano das zonas, aviso de mapas novos, letra das janelas do TopSky, barra de baixo, Global Departure List
enum { MX_GND = 1, MX_MOU = 2, MX_KEY = 4, MX_CSN = 8, MX_AUT = 16, MX_AUP = 32, MX_UPD = 64, MX_TSF = 128, MX_BAR = 256, MX_GDL = 512, MX_ALL = 1023 };
struct ModName { const char *f, *n; int m, x; };
static const ModName g_modN[] = {
    { "radarlabels", "Radar Labels", MD_LAB }, { "extendedlabel", "Extended Label", MD_EXT }, { "departurelist", "Departure List", MD_DEP | MD_SLOT, MX_GDL }, { "uncontrolledlist", "Uncontrolled List", MD_UNC },
    { "trafficmanagementlist", "Traffic Management List", MD_TML }, { "lostlist", "Lost List", MD_LOST }, { "sectorlist", "Sector List", MD_SEC }, { "etwrlist", "ETWR List", MD_ETW }, { "globaldeparturelist", "Global Departure List", 0, MX_GDL }, { "radarclock", "Radar Clock", MD_CLK },
    { "sensorstatus", "Sensor Status", MD_SEN }, { "secondradar", "Second Radar", MD_S2 | MD_TRF }, { "conflictalert", "Conflict Alert", MD_STCA }, { "runwaysequence", "Runway Sequence", MD_SEQ },
    { "deparrlist", "DEP ARR List", MD_ARR }, { "deparrtimer", "DEP ARR Timer", MD_TIM }, { "routesandvectors", "Routes and Vectors", MD_RTE | MD_EXT }, { "vfrroutes", "VFR Routes", MD_VFR | MD_RTE },
    { "cpdlclabels", "CPDLC Labels", MD_CPD }, { "messagewindow", "Message Window", MD_MSG }, { "metarbar", "METAR Bar", MD_MET }, { "notamwindow", "NOTAM Window", MD_NOT }, { "trafficbeyondrange", "Traffic Beyond Range", MD_TRF }, { "activepositions", "Active Positions", MD_POS },
    { "airportwind", "Airport Wind", MD_APPS }, { "runwaymanager", "Runway Manager", MD_APPS }, { "arrivalsdepartures", "Arrivals Departures", MD_APPS }, { "airportatis", "Airport ATIS", MD_ATIS }, { "fullscreen", "Full Screen", MD_FULL, MX_BAR }, { "lpfrslots", "LPFR Slots", MD_SLOT | MD_SLW }, { "lpfrappwindow", "LPFR APP Window", MD_APPW }, { "lpfrtma", "LPFR TMA", MD_TMA },
    { "groundtrafficfilter", "Ground Traffic Filter", 0, MX_GND }, { "radarmouse", "Radar Mouse", 0, MX_MOU }, { "radarkeys", "Radar Keys", 0, MX_KEY }, { "alwayscallsign", "Always Callsign", 0, MX_CSN },
    { "lpfrautoclearance", "LPFR Auto Clearance", 0, MX_AUT }, { "lppcairspaceplan", "LPPC Airspace Plan", 0, MX_AUP }, { "lppcmapupdates", "LPPC Map Updates", 0, MX_UPD }, { "topskyfonts", "TopSky Fonts", 0, MX_TSF } };   // estas tres so dizem as aplicacoes (.exe) em que aeroporto se esta
static int g_md = MD_ALL, g_mx = MX_ALL; static const char *g_mdName = "LPPC Tools";
static bool M(int m) { return (g_md & m) != 0; }
static bool X(int m) { return (g_mx & m) != 0; }
static bool MA() { return g_md == MD_ALL; }                                // o plugin completo: so ele muda teclas, rato e barras do EuroScope
extern "C" {
__declspec(dllimport) HANDLE WINAPI CreateFileA(const char *, DWORD, DWORD, void *, DWORD, DWORD, HANDLE);
__declspec(dllimport) DWORD WINAPI GetModuleFileNameA(HANDLE, char *, DWORD);
__declspec(dllimport) BOOL WINAPI GetModuleHandleExA(DWORD, const char *, HINSTANCE *);
__declspec(dllimport) DWORD WINAPI GetEnvironmentVariableA(const char *, char *, DWORD);
__declspec(dllimport) BOOL WINAPI SetEnvironmentVariableA(const char *, const char *);
__declspec(dllimport) BOOL WINAPI CloseHandle(HANDLE);
}
struct SelFind { DWORD attr; DWORD t[6]; DWORD hi, lo, r0, r1; char name[260]; char alt[14]; char pad[2]; };
extern "C" __declspec(dllimport) HANDLE WINAPI FindFirstFileA(const char *, SelFind *);
extern "C" __declspec(dllimport) BOOL WINAPI FindNextFileA(HANDLE, SelFind *);
extern "C" __declspec(dllimport) BOOL WINAPI FindClose(HANDLE);
extern "C" __declspec(dllimport) BOOL WINAPI DeleteFileA(const char *);
static char g_root[300] = "", g_dir[300] = "", g_pkg[300] = "", g_sct[300] = "", g_ese[300] = ""; static bool g_std = true, g_mdIn = false;
static char MLow(char c) { return c >= 'A' && c <= 'Z' ? (char)(c + 32) : c; }
static int MCpy(char *d, const char *s, int max) { int k = 0; while (s[k] && k < max - 1) { d[k] = s[k]; k++; } d[k] = 0; return k; }
static int MLen(const char *s) { int n = 0; while (s[n]) n++; return n; }
static bool MPre(const char *s, const char *p) { for (; *p; s++, p++) if (MLow(*s) != MLow(*p)) return false; return true; }
static bool MHas(const char *s, const char *p) { for (; *s; s++) if (MPre(s, p)) return true; return false; }
static bool MIs(const char *p) { HANDLE h = CreateFileA(p, 0x80000000, 3, 0, 3, 0x80, 0); if (h == (HANDLE)(long)-1 || !h) return false; CloseHandle(h); return true; }
static void MUp(char *d) { int k = MLen(d); if (k) k--; while (k > 0 && d[k - 1] != '\\') k--; d[k] = 0; }   // pasta de cima
static DWORD g_scT = 0; static bool g_scE = false;                          // g_scE = o que esta escolhido tem o .ese ao lado
static void MScan(const char *dir, int deep) {                              // o .sct mais recente desta pasta
    char p[420]; int k = MCpy(p, dir, 300); if (!k) return; static SelFind f; MCpy(p + k, "*.sct", 10); HANDLE h = FindFirstFileA(p, &f);
    if (h != (HANDLE)(long)-1 && h) { do { char e[420]; int j = MCpy(e, dir, 290); j += MCpy(e + j, f.name, 120); if (j > 4) MCpy(e + j - 4, ".ese", 6); const bool has = MIs(e); if (has != g_scE ? has : f.t[5] >= g_scT) { g_scE = has; g_scT = f.t[5]; j = MCpy(g_sct, dir, 290); MCpy(g_sct + j, f.name, 300 - j); } } while (FindNextFileA(h, &f)); FindClose(h); }
    if (!deep) return; char sub[12][120]; int n = 0; MCpy(p + k, "*", 4); h = FindFirstFileA(p, &f); if (h == (HANDLE)(long)-1 || !h) return;
    do { if ((f.attr & 16) && f.name[0] != '.' && n < 12 && MLen(f.name) < 110) MCpy(sub[n++], f.name, 120); } while (FindNextFileA(h, &f)); FindClose(h);
    for (int i = 0; i < n; i++) { int j = MCpy(p, dir, 300); j += MCpy(p + j, sub[i], 118); p[j++] = '\\'; p[j] = 0; MScan(p, 0); }
}
static void MdInit() {
    if (g_mdIn) return; g_mdIn = true; HINSTANCE me = 0; char p[320]; GetModuleHandleExA(6, (const char *)&MdInit, &me); GetModuleFileNameA((HANDLE)me, p, 300); MCpy(g_dir, p, 300);
    { int k = (int)GetModuleFileNameA(0, g_root, 290); while (k > 0 && g_root[k - 1] != '\\') k--; g_root[k] = 0; }
    int k = MLen(g_dir); while (k > 0 && g_dir[k - 1] != '\\') k--; char b[80]; int j = 0; for (const char *s = p + k; *s && *s != '.' && j < 70; s++) if ((MLow(*s) >= 'a' && MLow(*s) <= 'z')) b[j++] = MLow(*s); b[j] = 0; g_dir[k] = 0;
    for (const ModName &m : g_modN) if (MPre(b, m.f)) { g_md = m.m; g_mx = m.x; g_mdName = m.n; }
    g_std = MHas(g_dir, "\\LPPC\\Plugins\\LPFRTools\\"); if (g_std) return; if (MA()) g_mdName = "Radar Tools";
    MCpy(g_pkg, g_dir, 300); { int at = -1; for (int i = 0; g_pkg[i]; i++) if (MPre(g_pkg + i, "\\Plugins\\")) at = i; if (at > 0) g_pkg[at + 1] = 0; else { MUp(g_pkg); MUp(g_pkg); } } if (!g_pkg[0]) MCpy(g_pkg, g_dir, 300);
    { char q[300]; MCpy(q, g_pkg, 300); MUp(q); MScan(g_root, 0); if (MLen(q) > 3) MScan(q, 1); else MScan(g_pkg, 1); } if (g_sct[0]) { int n = MCpy(g_ese, g_sct, 300); MCpy(g_ese + n - 4, ".ese", 6); }
}
// caminho de um ficheiro: so muda alguma coisa fora do pacote de Faro
static const char *MPath(const char *in, char *o) {
    MdInit(); const int r = MLen(g_root); if (g_std || !r || !MPre(in, g_root)) return in; const char *q = in + r; int k;
    if (MPre(q, "LPPC\\Plugins\\LPFRTools\\")) { k = MCpy(o, g_dir, 300); MCpy(o + k, q + 23, 420 - k); return o; }
    if (MPre(q, "LPPC\\Letra\\")) { k = MCpy(o, g_dir, 300); MCpy(o + k, q + 11, 420 - k); return o; }
    if (MPre(q, "LPPC\\ICAO\\") || MPre(q, "LPPC\\NavData\\")) {            // junto do pacote, na pasta de cima ou na do EuroScope
        char a[300]; MCpy(a, g_pkg, 300); for (int i = 0; i < 3; i++) { k = MCpy(o, i < 2 ? a : g_root, 300); MCpy(o + k, q + 5, 420 - k); if (MIs(o)) return o; MUp(a); } return o; }
    if (MPre(q, "LPPC\\")) { k = MCpy(o, g_pkg, 300); MCpy(o + k, q + 5, 420 - k); return o; }
    if (MPre(q, "LPPC-Package_*.sct")) return g_sct; if (MPre(q, "LPPC-Package_*.ese")) return g_ese;
    for (int i = 0; i < 2; i++) { const char *f = i ? g_ese : g_sct, *b = f; for (const char *s = f; *s; s++) if (*s == '\\') b = s + 1; if (*b && MPre(q, b) && !q[MLen(b)]) return f; }
    return in;
}
static HANDLE MOpen(const char *p, DWORD a, DWORD s, void *x, DWORD c, DWORD f, HANDLE t) { char o[430]; return CreateFileA(MPath(p, o), a, s, x, c, f, t); }
static HANDLE MFind(const char *p, SelFind *f) { char o[430]; return FindFirstFileA(MPath(p, o), f); }
static BOOL MDel(const char *p) { char o[430]; return DeleteFileA(MPath(p, o)); }
static HANDLE MRawOpen(const char *p, bool wr) { HANDLE h = CreateFileA(p, wr ? 0x40000000 : 0x80000000, wr ? 0 : 3, 0, wr ? 2 : 3, 0x80, 0); return h == (HANDLE)(long)-1 ? 0 : h; }   // o caminho tal e qual
static void MRawDel(const char *p) { DeleteFileA(p); }
#define CreateFileA MOpen
#define FindFirstFileA MFind
#define DeleteFileA MDel
// ---- uma so DLL a trabalhar: as outras entregam-lhe as partes delas
typedef void (__cdecl *ModAdd)(int);
static void ModNew(int m);                                                  // lpfr.cpp
static void __cdecl ModTake(int m) { const int n = m & ~g_md; g_md |= m; if (n) ModNew(n); }
static void ModNewX(int x);                                                 // lpfr.cpp
static void __cdecl ModTakeX(int x) { const int n = x & ~g_mx; g_mx |= x; if (n) ModNewX(n); }
static unsigned ModAt(const char *name) { char b[24]; const DWORD n = GetEnvironmentVariableA(name, b, 20); if (!n || n > 18) return 0; unsigned v = 0; for (char *c = b; *c >= '0' && *c <= '9'; c++) v = v * 10 + *c - '0'; return v; }
static bool ModGive() {                                                    // true = ja ha uma a trabalhar
    const unsigned v = ModAt("RADAR_TOOLS_HOST"), w = ModAt("RADAR_TOOLS_HOST_X"); if (!v || (g_mx && !w)) return false;
    if (g_md) ((ModAdd)v)(g_md); if (g_mx) ((ModAdd)w)(g_mx); return true;
}
static void ModSay(const char *name, const void *f) { unsigned v = (unsigned)f; char b[16]; int k = 15; b[k] = 0; while (v) { b[--k] = (char)('0' + v % 10); v /= 10; } SetEnvironmentVariableA(name, b + k); }
static void ModHost(bool on) {
    if (!on) { SetEnvironmentVariableA("RADAR_TOOLS_HOST", 0); SetEnvironmentVariableA("RADAR_TOOLS_HOST_X", 0); return; } ModSay("RADAR_TOOLS_HOST", (const void *)&ModTake); ModSay("RADAR_TOOLS_HOST_X", (const void *)&ModTakeX);
}
// ---- aeroporto da posicao
#include "data/elevations.h"
static char g_apt[5] = "LPFR"; static bool g_faro = true, g_aptFix = false; static int g_elev = 24; static double ARP_LA = 37.0144, ARP_LO = -7.9658; static char g_rwN[2][4] = { "10", "28" };
static int AptElev(const char *a) {
    int v = 0; for (int i = 0; i < 4; i++) { const char c = (char)(a[i] & 0xDF); if (c < 'A' || c > 'Z') return 0; v = v * 26 + c - 'A'; }
    int l = 0, h = ELV_N - 1; while (l <= h) { const int m = (l + h) / 2; const unsigned char *p = g_elv + m * 5; const int k = p[0] | p[1] << 8 | p[2] << 16; if (k == v) return (short)(p[3] | p[4] << 8); if (k < v) l = m + 1; else h = m - 1; } return 0;
}
static bool TmaCs(const char *cs) { return cs && (MPre(cs, "LPFR_TMA") || (MPre(cs, "LPFR_U") && MHas(cs, "_APP"))); }   // v205: a posicao de cima de Faro. v215: chama-se LPFR_U_APP; antes era LPFR_TMA
static bool HomeCs(const char *cs) { return cs && MPre(cs, g_apt) && cs[4] == '_'; }     // uma posicao do aeroporto (LPFR_TWR...)
