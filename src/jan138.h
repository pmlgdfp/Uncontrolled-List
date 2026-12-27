// ======================================================================
//  v138: as janelas ficam como foram deixadas
//  Antes a posicao e o aberto/fechado iam so para o ficheiro ASR, que o EuroScope so grava se o utilizador mandar.
//  Agora o plugin grava-os sozinho em LPPC\Plugins\LPFRTools\janelas.txt (R = radar, G = radar de solo).
// ======================================================================
extern "C" { __declspec(dllimport) BOOL WINAPI WriteFile(HANDLE, const void *, DWORD, DWORD *, void *); }
struct JanVal { char k[20]; int v; };
static JanVal g_jan[200]; static int g_nJan = 0; static bool g_janIn = false, g_janNew = false; static DWORD g_janAt = 0;
static HANDLE JanFile(bool wr) {
    char path[300]; int k = (int)GetModuleFileNameA(0, path, 260); while (k > 0 && path[k - 1] != '\\') k--;
    const char *rel = "LPPC\\Plugins\\LPFRTools\\janelas.txt"; int j = 0; while (rel[j] && k + j < 298) { path[k + j] = rel[j]; j++; } path[k + j] = 0;
    HANDLE h = wr ? CreateFileA(path, 0x40000000, 0, 0, 2, 0x80, 0) : CreateFileA(path, 0x80000000, 1, 0, 3, 0x80, 0);
    return h == (HANDLE)(long)-1 ? 0 : h;
}
static void JanKey(char *o, bool g, const char *name) { o[0] = g ? 'G' : 'R'; o[1] = ' '; scpy(o + 2, name, 18); }
static JanVal *JanFind(const char *k) { for (int i = 0; i < g_nJan; i++) if (scmp(g_jan[i].k, k) == 0) return &g_jan[i]; return 0; }
static void JanPut(const char *k, int v) {
    JanVal *j = JanFind(k); if (!j) { if (g_nJan >= 200) return; j = &g_jan[g_nJan++]; scpy(j->k, k, 20); j->v = v; return; }
    j->v = v;
}
static void JanLoad() {
    if (g_janIn) return; g_janIn = true;
    HANDLE h = JanFile(false); if (!h) return;
    static char b[8200]; DWORD n = 0; ReadFile(h, b, 8190, &n, 0); CloseHandle(h); b[n] = 0;
    for (char *p = b; *p;) {
        char k[20]; int i = 0; while (*p && *p != '=' && *p != '\r' && *p != '\n') { if (i < 19) k[i++] = *p; p++; }
        k[i] = 0;
        if (*p == '=') { p++; int v = stoi(p); if (v >= 0 && i > 2 && !(k[2] == 'L' && k[6] == 'D' && k[7] == '_') && (k[0] == 'R' || k[0] == 'G') && k[1] == ' ') JanPut(k, v); }
        while (*p && *p != '\n') p++; if (*p) p++;
    }
}
static bool JanGet(bool g, const char *name, int &v) { JanLoad(); char k[20]; JanKey(k, g, name); JanVal *j = JanFind(k); if (!j) return false; v = j->v; return true; }
static void JanSet(bool g, const char *name, int v) {
    JanLoad(); if (v < 0) return; char k[20]; JanKey(k, g, name); JanVal *j = JanFind(k); if (j && j->v == v) return;
    JanPut(k, v); g_janNew = true; g_janAt = GetTickCount();
}
static void JanSave(bool now) {                    // grava 1 s depois da ultima mudanca, e ao fechar
    if (!g_janNew || (!now && GetTickCount() - g_janAt < 1000)) return;
    static char b[8200]; int n = 0;
    for (int i = 0; i < g_nJan && n < 8150; i++) { for (const char *s = g_jan[i].k; *s; s++) b[n++] = *s; b[n++] = '='; n += itos(g_jan[i].v, b + n); b[n++] = '\r'; b[n++] = '\n'; }
    HANDLE h = JanFile(true); if (!h) { g_janAt = GetTickCount() + 30000; if (now) g_janNew = false; return; }
    DWORD w = 0; WriteFile(h, b, n, &w, 0); CloseHandle(h); g_janNew = false;
}
