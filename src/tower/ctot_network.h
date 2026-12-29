// ======================================================================
//  v220: CTOT da rede, para as calhas e para as listas.
//   O vIFF (viff-system.network) e o sistema de slots da VATSIM que o plugin CDM da vACC tambem usa. De minuto a minuto le-se a lista das partidas do aeroporto:
//   [{"callsign":"TAP1908",...,"taxi":10,"ctot":"1145",...},...]   ctot = hora de descolagem dada (vale de 5 min antes a 10 depois), taxi = minutos do stand a descolagem
//  So com ligacao a rede. Um voo com CTOT da rede fica com esse; se nao tiver, vale o das slots de Faro (tower/slots.h).
// ======================================================================
struct NetCt { char cs[12]; short ct, tx; }; enum { NC_N = 96, NC_MX = 600000 };
static NetCt g_nc[2][NC_N]; static volatile int g_ncN[2] = { 0, 0 }, g_ncI = 0, g_ncSt = 0;             // duas listas: a que se usa e a que o download esta a encher; g_ncSt: 1 = a ler, 2 = chegou
static char g_ncApt[5] = "", *g_ncBuf = 0; static DWORD g_ncAt = 0;
static int NcHm(const char *p) { for (int i = 0; i < 4; i++) if (p[i] < '0' || p[i] > '9') return -1; const int h = (p[0] - '0') * 10 + p[1] - '0', m = (p[2] - '0') * 10 + p[3] - '0'; return h < 24 && m < 60 ? h * 60 + m : -1; }     // "1145" -> 705
static const char *NcFind(const char *p, const char *e, const char *k) { const int n = slen(k); for (; p + n <= e; p++) { int i = 0; while (i < n && p[i] == k[i]) i++; if (i == n) return p + n; } return 0; }
static int NcRead(const char *b, int len, NetCt *o, int max) {           // devolve quantos tem CTOT; -1 = nao e uma lista
    if (len < 2 || b[0] != '[') return -1; int n = 0; const char *const E = b + len;
    for (const char *p = NcFind(b, E, "\"callsign\":\""); p && n < max;) {
        const char *q = NcFind(p, E, "\"callsign\":\""), *const e = q ? q : E; NetCt &r = o[n]; int k = 0; while (p + k < e && p[k] != '"' && k < 11) { r.cs[k] = p[k]; k++; } r.cs[k] = 0; r.ct = -1; r.tx = 10;
        for (const char *c = NcFind(p, e, "\"ctot\":\""); c && r.ct < 0; c = NcFind(c, e, "\"ctot\":\"")) if (c + 4 < e) r.ct = (short)NcHm(c);
        if (const char *t = NcFind(p, e, "\"taxi\":")) { int v = 0; while (t < e && *t >= '0' && *t <= '9' && v < 100) v = v * 10 + *t++ - '0'; if (v > 0 && v < 60) r.tx = (short)v; }
        if (r.ct >= 0 && r.cs[0]) n++; p = q;
    }
    return n;
}
static DWORD WINAPI NcThread(void *mod) {
    char u[96] = "https://viff-system.network/ifps/depAirport?airport="; scpy(u + slen(u), g_ncApt, 5); int k = 0; DWORD got; void *in = InternetOpenA("Mozilla/5.0 (Windows NT 10.0) LPFR", 0, 0, 0, 0), *h = in ? InternetOpenUrlA(in, u, 0, 0, 0x80000000 | 0x04000000 | 0x00000100, 0) : 0;
    if (h) { while (k < NC_MX - 1) { got = 0; if (!InternetReadFile(h, g_ncBuf + k, NC_MX - 1 - k > 16384 ? 16384 : NC_MX - 1 - k, &got) || !got) break; k += (int)got; } InternetCloseHandle(h); } if (in) InternetCloseHandle(in); g_ncBuf[k] = 0;
    const int w = 1 - g_ncI, n = NcRead(g_ncBuf, k, g_nc[w], NC_N); if (n >= 0) { g_ncN[w] = n; g_ncI = w; } g_ncSt = 2; if (mod) FreeLibraryAndExitThread((HINSTANCE)mod, 0); return 0;
}
static bool NcTick() {                                                   // 1 vez por segundo; true = ha horas novas
    const DWORD now = GetTickCount(); bool nw = false; if (g_ncSt == 1) return false; if (g_ncSt == 2) { g_ncSt = 0; nw = true; } const bool ap = !ieq(g_ncApt, g_apt); if (!ap && g_ncAt && now - g_ncAt < 60000) return nw;
    if (!g_ncBuf) g_ncBuf = (char *)HeapAlloc(GetProcessHeap(), 0, NC_MX); if (!g_ncBuf) return nw; if (ap) g_ncN[0] = g_ncN[1] = 0; scpy(g_ncApt, g_apt, 5); g_ncAt = Nz(now); g_ncSt = 1;
    HINSTANCE mod = 0; GetModuleHandleExA(4, (const char *)&NcThread, &mod); HANDLE t = CreateThread(0, 0, NcThread, mod, 0, 0); if (t) CloseHandle(t); else g_ncSt = 0; return nw;
}
static int NcOf(const char *cs, int *tx) { const int w = g_ncI; for (int i = 0; i < g_ncN[w]; i++) if (ieq(g_nc[w][i].cs, cs)) { if (tx) *tx = g_nc[w][i].tx; return g_nc[w][i].ct; } return -1; }     // em minutos do dia; -1 = nao tem
