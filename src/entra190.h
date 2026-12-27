// ======================================================================
//  v191: ao abrir o EuroScope
//   . a imagem de entrada e o icone da torre (v190) sairam: o atalho do ambiente de trabalho volta ao icone do EuroScope (1 = tinha sido mudado, 2 = tinha sido criado: apaga-se);
//   . os tres perfis (LPPC ACS, LPPC APS e LPPC_CTR) iguais: se um ainda nao tiver o plugin, fica com o mesmo mapa, listas e plugins do que tem.
// ======================================================================
static volatile int g_spLnk = 0; static int g_spWas = 0;
static int SpPath(char *o, const char *rel) { int k = (int)GetModuleFileNameA(0, o, 260); while (k > 0 && o[k - 1] != '\\') k--; const int n = k; scpy(o + k, rel, 120); return n; }
static void SpWide(const char *s, unsigned short *o, int n) { typedef int(__stdcall * MW)(UINT, DWORD, const char *, int, unsigned short *, int); MW f = (MW)GetProcAddress(GetModuleHandleA("kernel32.dll"), "MultiByteToWideChar"); o[0] = 0; if (f) f(0, 0, s, -1, o, n); }
struct SpGuid { DWORD a; unsigned short b, c; unsigned char d[8]; };
static bool SpLinks(int was) {
    void *o = LoadLibraryA("ole32.dll"), *s = LoadLibraryA("shell32.dll"); if (!o || !s) return false; typedef long(__stdcall * CI)(void *); typedef long(__stdcall * CC)(const SpGuid *, void *, DWORD, const SpGuid *, void **); typedef long(__stdcall * SF)(HWND, int, HANDLE, DWORD, char *); typedef void(__stdcall * SN)(long, UINT, const void *, const void *); typedef void(__stdcall * CU)();
    CI ci = (CI)GetProcAddress(o, "CoInitialize"); CU cu = (CU)GetProcAddress(o, "CoUninitialize"); CC cc = (CC)GetProcAddress(o, "CoCreateInstance"); SF sf = (SF)GetProcAddress(s, "SHGetFolderPathA"); SN sn = (SN)GetProcAddress(s, "SHChangeNotify"); if (!ci || !cu || !cc || !sf || !sn) return false;
    static const SpGuid CL = { 0x00021401, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } }, IL = { 0x000214EE, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } }, IP = { 0x0000010B, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
    typedef long(__stdcall * QI)(void *, const SpGuid *, void **); typedef unsigned long(__stdcall * RL)(void *); typedef long(__stdcall * LD)(void *, const unsigned short *, DWORD); typedef long(__stdcall * SV)(void *, const unsigned short *, BOOL); typedef long(__stdcall * GP)(void *, char *, int, void *, DWORD); typedef long(__stdcall * S1)(void *, const char *); typedef long(__stdcall * SI)(void *, const char *, int);
    typedef long(__stdcall * GI)(void *, char *, int, int *); typedef BOOL(__stdcall * DF)(const char *); DF df = (DF)GetProcAddress(GetModuleHandleA("kernel32.dll"), "DeleteFileA"); char exe[300]; GetModuleFileNameA(0, exe, 290);
    if (ci(0) < 0) return false; unsigned short w[400];
    for (int d = 0; d < 2; d++) {
        char f[400]; f[0] = 0; if (sf(0, d ? 0x19 : 0x10, 0, 0, f) < 0 || !f[0]) continue; const int k = slen(f); if (k > 260) continue; scpy(f + k, "\\*.lnk", 8); SelFind fd; HANDLE h = FindFirstFileA(f, &fd); if (h == (HANDLE)(long)-1 || !h) continue;
        do {
            f[k] = '\\'; scpy(f + k + 1, fd.name, 130); SpWide(f, w, 400); void *l = 0, *p = 0; if (cc(&CL, 0, 1, &IL, &l) < 0 || !l) continue; void **vl = *(void ***)l;
            if (((QI)vl[0])(l, &IP, &p) >= 0 && p) {
                void **vp = *(void ***)p; char t[300]; int q = 0; t[0] = 0; if (((LD)vp[5])(p, w, 2) >= 0) ((GI)vl[16])(l, t, 290, &q); if (hasSub(t, "\\LPFRTools\\torre.ico")) { if (was == 2 && df) { df(f); sn(4, 1, f, 0); } else if (((SI)vl[17])(l, exe, 0) >= 0 && ((SV)vp[6])(p, w, 1) >= 0) sn(0x2000, 1, f, 0); }
                ((RL)vp[2])(p);
            }
            ((RL)vl[2])(l);
        } while (FindNextFileA(h, &fd)); FindClose(h);
    }
    cu(); return true;
}
static DWORD WINAPI SpThread(void *mod) { if (SpLinks(g_spWas)) g_spLnk = 2; if (mod) FreeLibraryAndExitThread((HINSTANCE)mod, 0); return 0; }
static void SpStart() { JanGet(false, "LFR_ICON", g_spWas); if (g_spWas != 1 && g_spWas != 2) return; HINSTANCE mod = 0; GetModuleHandleExA(4, (const char *)&SpThread, &mod); HANDLE t = CreateThread(0, 0, SpThread, mod, 0, 0); if (t) CloseHandle(t); }
static void SpTick() { if (g_spLnk == 2) { g_spLnk = 0; JanSet(false, "LFR_ICON", 0); } }
static void PrfAll(CPlugIn *pl) {                                      // LPPC ACS, LPPC APS e LPPC_CTR: o mesmo em todos (as mesmas listas, por isso o que se muda num vale para os tres)
    static const char *const N[3] = { "LPPC ACS.prf", "LPPC APS.prf", "LPPC_CTR.prf" }; static const char K[] = "\\LPFRTools\\LPFRTools"; char *b[3]; DWORD n[3] = { 0, 0, 0 }; int src = -1, ok = 0, bad = 0;
    for (int i = 0; i < 3; i++) { b[i] = RtRead(N[i], n[i]); if (b[i] && src < 0 && hasSub(b[i], K)) src = i; }
    if (src >= 0) for (int i = 0; i < 3; i++) {
        if (i == src || (b[i] && hasSub(b[i], K))) continue; char p[300], q[300]; SpPath(p, N[i]); scpy(q, p, 290); scpy(q + slen(q), ".antes", 8); if (b[i]) CopyFileA(p, q, 1);   // o que la estava fica guardado (so da primeira vez)
        char *o = (char *)HeapAlloc(GetProcessHeap(), 0, n[src] + 4); if (!o) continue; DWORD k = 0; for (const char *s = b[src]; *s;) { const char *e = s; while (*e && *e != '\n') e++; if (*e) e++; if (!istarts(s, "LastSession")) for (const char *c = s; c < e && (DWORD)(c - b[src]) < n[src]; c++) o[k++] = *c; s = e; }   // sem os dados de quem se liga: cada perfil guarda os seus
        HANDLE h = CreateFileA(p, 0x40000000, 1, 0, 2, 0x80, 0); DWORD w = 0; if (h != (HANDLE)(long)-1 && h) { WriteFile(h, o, k, &w, 0); CloseHandle(h); } if (w == k && k) ok++; else bad++; HeapFree(GetProcessHeap(), 0, o);
    }
    for (int i = 0; i < 3; i++) if (b[i]) RtFree(b[i]);
    if (ok) LfrSay(pl, "Message", LFR_NAME, "LPPC ACS, LPPC APS and LPPC_CTR profiles now have the same map, lists and plugins.", true, false, false, false, false); if (bad) LfrSay(pl, "Message", LFR_NAME, "Could not write the other LPPC profiles (no permission).", true, false, false, false, false);
}
