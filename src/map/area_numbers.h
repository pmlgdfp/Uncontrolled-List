// ======================================================================
//  v175: os numeros das restricoes (070, 999/245...) crescem e encolhem com o zoom; as altitudes minimas (2000, 3000, 3500...) ficam sempre iguais.
//  O TopSky desenha as restricoes com a letra "LPFR Areas", que so serve para isso, a negrito. Quando ele a escolhe, passa a receber a letra fina
//  "LPFR Zonas" (data/font_areas_zoom.h) no tamanho certo para o zoom: so tamanhos que existem pixel a pixel, para ficar sempre nitida.
//  O ficheiro do TopSky nao e mexido.
// ======================================================================
extern "C" {
struct LFR_LOGFONTA { LONG h, w, esc, ori, wt; unsigned char it, un, so, cs, op, cp, q, pf; char face[32]; };
__declspec(dllimport) int WINAPI GetObjectA(HGDIOBJ, int, void *);
__declspec(dllimport) void *WINAPI GetModuleHandleA(const char *);
__declspec(dllimport) BOOL WINAPI VirtualProtect(void *, DWORD, DWORD, DWORD *);
}
static int ZnPx(double s) {                                         // s = pixeis por milha nautica; igual nos dois radares
    static const unsigned char T[] = { 10, 11, 12, 14, 17, 18, 20, 24, 25, 34 }; static const float M[] = { 10.5f, 11.5f, 13, 15.5f, 17.5f, 19, 22, 24.5f, 29 };
    if (s < 0.3 || s > 400) return 14; const double h = 14 * s / 11.24; int i = 0; while (i < 9 && h >= M[i]) i++; return T[i];
}
static double TsScale();                                            // zoom do radar que esta a ser desenhado (0 = nao se sabe)
static bool g_znOk = false; static double g_tsS = 0, g_tsUsed = 0;   // zoom visto no nosso desenho / usado nas letras
typedef HGDIOBJ (__stdcall *TSSEL)(HDC, HGDIOBJ);
struct TsF { HFONT f; LFR_LOGFONTA k; };
static TsF g_tsF[96]; static int g_nTsF = 0; static TSSEL g_tsSel = 0; static void **g_tsIat = 0; static void *g_tsMod = 0; static bool g_tsNo = false;
static HGDIOBJ __stdcall TsSelect(HDC dc, HGDIOBJ o) {
    if (o && (((DWORD)(size_t)o >> 16) & 0x7f) == 0x0a) {           // e uma letra
        bool mine = false; for (int i = 0; i < g_nTsF && !mine; i++) mine = g_tsF[i].f == (HFONT)o;
        LFR_LOGFONTA l; const bool ok = !mine && GetObjectA(o, sizeof(l), &l) >= 28;
        if (ok && (ieq(l.face, "LPFR Areas") || ieq(l.face, "Radar Areas"))) {
            double s = TsScale(); if (s < 0.3 || s > 400) s = g_tsS; g_tsUsed = s; const int b = l.h < 0 ? -l.h : l.h;
            if (b >= 6 && b <= 40) {
                const int h = ZnPx(s); l.h = l.h < 0 ? -h : h; l.wt = 400; l.w = 0; if (g_znOk) scpy(l.face, "LPFR Zonas", 32); HFONT f = 0;
                for (int i = 0; i < g_nTsF && !f; i++) { const LFR_LOGFONTA &k = g_tsF[i].k; if (k.h == l.h && k.wt == l.wt && k.it == l.it && k.un == l.un && ieq(k.face, l.face)) f = g_tsF[i].f; }
                if (!f && g_nTsF < 96) { f = CreateFontA(l.h, 0, l.esc, l.ori, l.wt, l.it, l.un, l.so, l.cs, l.op, l.cp, l.q, l.pf, l.face); if (f) { g_tsF[g_nTsF].f = f; g_tsF[g_nTsF++].k = l; } }
                if (f) o = (HGDIOBJ)f;
            }
        }
    }
    return g_tsSel(dc, o);
}
static bool TsPut(void **p, void *v) { DWORD a = 0, b = 0; if (!VirtualProtect(p, 4, 4, &a)) return false; *p = v; VirtualProtect(p, 4, a, &b); return true; }
static bool TsHook() {                                              // true = acabou de ligar (o mapa tem de ser desenhado outra vez)
    if (g_tsIat || g_tsNo) return false; unsigned char *m = (unsigned char *)GetModuleHandleA("TopSky.dll"); if (!m) return false;
    g_tsNo = true; if (m[0] != 'M' || m[1] != 'Z') return false; unsigned char *nt = m + *(DWORD *)(m + 0x3c); if (nt[0] != 'P' || nt[1] != 'E' || *(unsigned short *)(nt + 24) != 0x10b) return false;
    DWORD rva = *(DWORD *)(nt + 24 + 104); if (!rva) return false;
    for (DWORD *d = (DWORD *)(m + rva); d[3]; d += 5) {             // {nomes, data, cadeia, dll, enderecos}
        if (!ieq((const char *)(m + d[3]), "GDI32.dll") || !d[0]) continue;
        DWORD *n = (DWORD *)(m + d[0]); void **a = (void **)(m + d[4]);
        for (; *n; n++, a++) if (!(*n & 0x80000000UL) && scmp((const char *)(m + *n + 2), "SelectObject") == 0) {
            g_tsSel = (TSSEL)*a; if (!g_tsSel || !TsPut(a, (void *)TsSelect)) { g_tsSel = 0; return false; }
            g_tsIat = a; g_tsMod = m; g_tsNo = false; return true;
        }
    }
    return false;
}
static void TsUnhook() {
    if (g_tsIat && GetModuleHandleA("TopSky.dll") == g_tsMod && *g_tsIat == (void *)TsSelect) TsPut(g_tsIat, (void *)g_tsSel);
    g_tsIat = 0; g_tsMod = 0; for (int i = 0; i < g_nTsF; i++) DeleteObject(g_tsF[i].f); g_nTsF = 0;
}
// ---- as letras dos numeros (LPPC\Letra) tem de estar no Windows ANTES de o TopSky abrir, senao ele usa outra.
// Ficam ligadas ja nesta sessao do Windows e registadas so para este utilizador (nao precisa de administrador).
extern "C" __declspec(dllimport) int WINAPI AddFontResourceExA(const char *, DWORD, void *);
static void TsFonts() {
    static const char *const NF[4] = { "LPFR Areas (TrueType)", "LPFR Sans (TrueType)", "Radar Areas (TrueType)", "Radar Sans (TrueType)" }, *const FF[4] = { "LPPC\\Letra\\LPFR_Areas.ttf", "LPPC\\Letra\\LPFR_Sans.ttf", "LPPC\\Letra\\Radar-Areas.ttf", "LPPC\\Letra\\Radar-Sans.ttf" }; const char *const *N = NF + (MA() ? 0 : 2), *const *F = FF + (MA() ? 0 : 2);
    typedef LONG (__stdcall *CRK)(size_t, const char *, DWORD, char *, DWORD, DWORD, void *, void **, DWORD *); typedef LONG (__stdcall *SV)(void *, const char *, DWORD, DWORD, const void *, DWORD); typedef LONG (__stdcall *CK)(void *);
    void *a = LoadLibraryA("advapi32.dll"); CRK cr = a ? (CRK)GetProcAddress(a, "RegCreateKeyExA") : 0; SV sv = a ? (SV)GetProcAddress(a, "RegSetValueExA") : 0; CK ck = a ? (CK)GetProcAddress(a, "RegCloseKey") : 0;
    void *k = 0; if (cr && sv && ck && cr(0x80000001UL, "Software\\Microsoft\\Windows NT\\CurrentVersion\\Fonts", 0, 0, 0, 0x20006, 0, &k, 0) != 0) k = 0;
    for (int i = 0; i < 2; i++) {
        char p[560]; int n = (int)GetModuleFileNameA(0, p, 260); while (n > 0 && p[n - 1] != '\\') n--; scpy(p + n, F[i], 64);
        HANDLE h = CreateFileA(p, 0x80000000, 1, 0, 3, 0x80, 0); if (h == (HANDLE)(long)-1 || !h) continue; CloseHandle(h);
        char z[430]; const char *f = MPath(p, z); AddFontResourceExA(f, 0, 0); if (k) sv(k, N[i], 0, 1, f, (DWORD)slen(f) + 1);
    }
    if (k) ck(k);
    { char p[560]; int n = (int)GetModuleFileNameA(0, p, 260); while (n > 0 && p[n - 1] != '\\') n--; scpy(p + n, "LPPC\\Plugins\\LPFRTools\\diag.txt", 64); DeleteFileA(p); }   // ficheiro de teste das versoes 146 a 152
}
