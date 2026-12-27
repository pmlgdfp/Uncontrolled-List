// ======================================================================
//  v140: a DLL que o perfil carrega passa sozinha para a versao mais alta que houver em LPPC\Plugins\LPFRTools
//  Assim o perfil (.prf) nao precisa de ser mudado em cada versao: basta fechar e abrir o EuroScope.
//  So olha para a pasta do PC (nao vai a internet).
// ======================================================================
enum { LFR_VER = 208 };
extern "C" {
__declspec(dllimport) void *WINAPI LoadLibraryA(const char *);
__declspec(dllimport) void *WINAPI GetProcAddress(void *, const char *);
__declspec(dllimport) BOOL WINAPI FreeLibrary(void *);
}
static int SelVer(const char *s) {                 // "LPFRTools_v140.dll" -> 140; qualquer outro nome -> 0
    const char *p = "lpfrtools_v"; for (; *p; p++, s++) { char c = *s; if (c >= 'A' && c <= 'Z') c += 32; if (c != *p) return 0; }
    int v = 0, n = 0; while (*s >= '0' && *s <= '9' && n < 5) { v = v * 10 + *s++ - '0'; n++; }
    const char *e = ".dll"; for (; *e; e++, s++) { char c = *s; if (c >= 'A' && c <= 'Z') c += 32; if (c != *e) return 0; }
    return n && !*s ? v : 0;
}
static void *g_selMod = 0; static void (*g_selExit)(void) = 0;
static int SelBest() {                             // v186: a versao mais alta que ha na pasta (para avisar que falta fechar e abrir o EuroScope)
    char path[560]; int k = (int)GetModuleFileNameA(0, path, 260), b = 0; while (k > 0 && path[k - 1] != '\\') k--; const char *m = "LPPC\\Plugins\\LPFRTools\\LPFRTools_v*.dll"; for (; *m; m++) path[k++] = *m; path[k] = 0;
    static SelFind f; HANDLE h = FindFirstFileA(path, &f); if (h == (HANDLE)(long)-1 || !h) return 0; do { const int v = SelVer(f.name); if (v > b && f.lo > 100000) b = v; } while (FindNextFileA(h, &f)); FindClose(h); return b;
}
static bool SelInit(EuroScopePlugIn::CPlugIn **pp) {
    char path[560]; int k = (int)GetModuleFileNameA(0, path, 260); while (k > 0 && path[k - 1] != '\\') k--;
    const char *rel = "LPPC\\Plugins\\LPFRTools\\"; for (; *rel; rel++) path[k++] = *rel;
    const char *m = "LPFRTools_v*.dll"; for (int i = 0; (path[k + i] = m[i]) != 0; i++) {}
    static SelFind f; int best = LFR_VER; char bn[64]; bn[0] = 0;
    HANDLE h = FindFirstFileA(path, &f); if (h == (HANDLE)(long)-1 || !h) return false;
    do { int v = SelVer(f.name); if (v > best && f.lo > 100000) { best = v; scpy(bn, f.name, 64); } } while (FindNextFileA(h, &f));
    FindClose(h); if (!bn[0]) return false;
    scpy(path + k, bn, 64); void *d = LoadLibraryA(path); if (!d) return false;
    typedef void (*InitFn)(EuroScopePlugIn::CPlugIn **);
    InitFn in = (InitFn)GetProcAddress(d, "?EuroScopePlugInInit@@YAXPAPAVCPlugIn@EuroScopePlugIn@@@Z");
    g_selExit = (void (*)(void))GetProcAddress(d, "?EuroScopePlugInExit@@YAXXZ");
    if (!in || !g_selExit) { g_selExit = 0; FreeLibrary(d); return false; }
    *pp = 0; in(pp); if (!*pp) { g_selExit = 0; FreeLibrary(d); return false; }
    g_selMod = d; return true;
}
static bool SelExit() { if (!g_selMod) return false; g_selExit(); FreeLibrary(g_selMod); g_selMod = 0; g_selExit = 0; return true; }
