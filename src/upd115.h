// ======================================================================
//  v115: aviso de atualizacoes da vACC (nada e aplicado sozinho)
//  O Ground Radar ja nao vai buscar os mapas da vACC a internet (Maps_URL aponta para o ficheiro local).
//  Em vez disso, ao abrir, o plugin ve se o ficheiro de mapas da vACC no GitHub mudou desde a ultima vez
//  que o aceitaste. Se mudou, avisa (os teus mapas continuam). .LFRMAPSOK = "ja vi, parar o aviso".
//  O pacote LPPC (sct, TopSky...) ja e verificado pelo LPPC File Checker, que pergunta antes de instalar.
// ======================================================================
extern "C" {
__declspec(dllimport) void *WINAPI InternetOpenA(const char *, DWORD, const char *, const char *, DWORD);
__declspec(dllimport) void *WINAPI InternetOpenUrlA(void *, const char *, const char *, DWORD, DWORD, DWORD);
__declspec(dllimport) BOOL WINAPI InternetReadFile(void *, void *, DWORD, DWORD *);
__declspec(dllimport) BOOL WINAPI InternetCloseHandle(void *);
__declspec(dllimport) HANDLE WINAPI CreateThread(void *, size_t, DWORD (WINAPI *)(void *), void *, DWORD, DWORD *);
__declspec(dllimport) BOOL WINAPI CloseHandle(HANDLE);
__declspec(dllimport) BOOL WINAPI GetModuleHandleExA(DWORD, const char *, HINSTANCE *);
__declspec(dllimport) void WINAPI FreeLibraryAndExitThread(HINSTANCE, DWORD);
}
static const char *const UPD_GR_URL = "https://raw.githubusercontent.com/pinatacolada/lppc-atfm/refs/heads/main/GRpluginMaps.txt";
static volatile int g_updState = 0;            // 0 a verificar, 1 ok, -1 sem resposta
static volatile DWORD g_updHash = 0;
static char g_updVer[48];
static unsigned char g_updBuf[8192];
static bool g_updDone = false;

static DWORD WINAPI UpdThread(void *mod) {
    DWORD h = 2166136261u, n = 0, got;
    bool first = true;
    void *in = InternetOpenA(LFR_NAME, 0, 0, 0, 0);
    void *u = in ? InternetOpenUrlA(in, UPD_GR_URL, 0, 0, 0x80000000 | 0x04000000 | 0x00000100, 0) : 0;
    if (u) {
        for (;;) {
            got = 0;
            if (!InternetReadFile(u, g_updBuf, sizeof(g_updBuf), &got)) { n = 0; break; }
            if (got == 0) break;
            if (first) {   // linha //VERSION: do ficheiro (para mostrar no aviso)
                first = false;
                const char *p = (const char *)g_updBuf; const char *key = "//VERSION:"; DWORD k = 0;
                while (key[k] && k < got && p[k] == key[k]) k++;
                if (!key[k]) { int j = 0; while (k < got && j < 46 && p[k] != '\r' && p[k] != '\n') g_updVer[j++] = p[k++]; g_updVer[j] = 0; }
            }
            for (DWORD i = 0; i < got; i++) { unsigned char c = g_updBuf[i]; if (c == '\r') continue; h ^= c; h *= 16777619u; }
            n += got;
        }
        InternetCloseHandle(u);
    }
    if (in) InternetCloseHandle(in);
    if (n >= 1000) { g_updHash = h; g_updState = 1; } else g_updState = -1;   // menos que isso: erro (404, sem net...)
    if (mod) FreeLibraryAndExitThread((HINSTANCE)mod, 0);
    return 0;
}
static void UpdStart() {
    HINSTANCE mod = 0;   // segura o plugin carregado ate o download acabar (pode-se fazer Unload sem crash)
    GetModuleHandleExA(4 /* FROM_ADDRESS */, (const char *)&UpdThread, &mod);
    HANDLE t = CreateThread(0, 0, UpdThread, mod, 0, 0);
    if (t) CloseHandle(t); else g_updState = -1;
}
static void UpdHex(DWORD v, char *o) { const char *d = "0123456789ABCDEF"; for (int i = 7; i >= 0; i--) { o[i] = d[v & 15]; v >>= 4; } o[8] = 0; }
static void UpdCheck(CPlugIn *pl) {   // chamado no OnTimer quando o download acabou
    if (g_updDone || g_updState == 0) return;
    g_updDone = true;
    if (g_updState < 0) return;   // sem internet: nao diz nada
    char hx[12]; UpdHex(g_updHash, hx);
    const char *old = pl->GetDataFromSettings("LFR_GRMAPS");
    if (!old || !*old) { pl->SaveDataToSettings("LFR_GRMAPS", "vACC GR maps already seen", hx); return; }   // 1.a vez: fica como referencia
    if (ieq(old, hx)) return;
    char m[200]; int k = 0;
    const char *a = "vACC changed the Ground Radar maps online";
    for (; *a; a++) m[k++] = *a;
    if (g_updVer[0]) { m[k++] = ' '; m[k++] = '('; for (a = g_updVer; *a && k < 120; a++) m[k++] = *a; m[k++] = ')'; }
    a = ". NOT applied - your maps stay. Check before updating. Type .LFRMAPSOK to stop this warning.";
    for (; *a && k < 198; a++) m[k++] = *a;
    m[k] = 0;
    LfrSay(pl, LFR_NAME, "Updates", m, true, true, true, true, true);
}
static void UpdAck(CPlugIn *pl) {
    if (g_updState != 1) { LfrSay(pl, LFR_NAME, "Updates", "Online check not finished (or no internet). Try again later.", true, true, false, false, false); return; }
    char hx[12]; UpdHex(g_updHash, hx);
    pl->SaveDataToSettings("LFR_GRMAPS", "vACC GR maps already seen", hx);
    LfrSay(pl, LFR_NAME, "Updates", "OK - current vACC Ground Radar maps marked as seen.", true, true, false, false, false);
}
