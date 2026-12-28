// ======================================================================
//  v206: o plugin passou a chamar-se "LPPC Tools". O EuroScope guarda o nome dele nas etiquetas (LPPC\Settings) e nas janelas de cada ecra (LPPC\ASR).
//  Se la ainda estiver o nome antigo, troca-o (tem o mesmo tamanho). As etiquetas so valem da vez seguinte que se abre o EuroScope.
// ======================================================================
static int NmFile(const char *rel) {
    DWORD n = 0; char *t = RtRead(rel, n); if (!t) return 0; static const char O[] = "LPFR Tools:"; int c = 0;
    for (DWORD i = 0; i + 11 <= n; i++) { int k = 0; while (k < 11 && t[i + k] == O[k]) k++; if (k == 11) { t[i + 2] = 'P'; t[i + 3] = 'C'; c++; i += 10; } }
    const int r = !c ? 0 : SuPut(rel, t, n) ? 1 : -1; RtFree(t); return r;
}
static void SuNome() {
    static const char *const D[2] = { "LPPC\\Settings\\", "LPPC\\ASR\\" }, *const E[2] = { "*.txt", "*.asr" };
    for (int d = 0; d < 2; d++) {
        char ms[60], pa[400]; scpy(ms, D[d], 40); scpy(ms + slen(ms), E[d], 10); SpPath(pa, ms); static SelFind f; HANDLE h = FindFirstFileA(pa, &f); if (h == (HANDLE)(long)-1 || !h) continue;
        do { if (f.hi || f.lo > 4000000 || SuFind(f.name, "_antes_")) continue; char fr[220]; scpy(fr, D[d], 40); scpy(fr + slen(fr), f.name, 150); const int r = NmFile(fr); if (r > 0) g_suOk |= 128; else if (r < 0) g_suBad |= 128; } while (FindNextFileA(h, &f)); FindClose(h);
    }
}
