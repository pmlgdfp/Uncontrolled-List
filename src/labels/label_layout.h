// ======================================================================
//   - entre dois campos ha 7 px (o EuroScope deixa a largura de uma letra, 9 px);
//   - a seta de subir/descer tem 8 x 12 px, haste de 2 px, e ocupa um campo de 15 px.
//  A letra "LPFR Radar" (data/font_labels.h) vem dentro do plugin e entra no lugar da "EuroScope" instalada no Windows: ja nao depende dela.
//  Nenhum ficheiro do EuroScope e mexido; se a versao dele for outra e o sitio nao se reconhecer, fica tudo como dantes.
// ======================================================================
static bool g_rdOk = false;                                          // letra carregada
typedef HFONT (__stdcall *TGCFI)(const LFR_LOGFONTA *);
typedef BOOL (__stdcall *TGEXT)(HDC, const char *, int, SIZE *);
struct TgSlot { void **p; void *mod; void *old; void *nw; };         // ponteiro trocado, modulo a que pertence, o de antes e o nosso
static TgSlot g_tgF = { 0, 0, 0, 0 }, g_tgE = { 0, 0, 0, 0 }; static const unsigned char *g_tgRet = 0, *g_tgIt = 0;   // g_tgIt (v187): onde mede cada campo

static HFONT __stdcall TgFont(const LFR_LOGFONTA *l) {
    if (l && g_rdOk && ieq(l->face, "EuroScope")) { LFR_LOGFONTA k = *l; scpy(k.face, "LPFR Radar", 32); HFONT f = ((TGCFI)g_tgF.old)(&k); if (f) return f; }
    return ((TGCFI)g_tgF.old)(l);
}
static BOOL __stdcall TgExt(HDC dc, const char *s, int n, SIZE *z) {
    const BOOL r = ((TGEXT)g_tgE.old)(dc, s, n, z);
    const unsigned char *ra = (const unsigned char *)__builtin_return_address(0); if (!r || !z || !g_tgRet) return r;
    if (n == 1 && ra == g_tgRet) { z->cx = (z->cx * 7 + 4) / 9; g_stHit = false; } else if (ra == g_tgIt) StLab((const char *)__builtin_frame_address(1), s, n, z);
    return r;
}
static unsigned char *TgPe(void *mod, DWORD &rva) {                  // cabecalho e tabela de importacoes
    unsigned char *m = (unsigned char *)mod; if (!m || m[0] != 'M' || m[1] != 'Z') return 0; unsigned char *nt = m + *(DWORD *)(m + 0x3c);
    if (nt[0] != 'P' || nt[1] != 'E' || *(unsigned short *)(nt + 24) != 0x10b) return 0; rva = *(DWORD *)(nt + 24 + 104); return rva ? nt : 0;
}
static bool TgSwap(TgSlot &t, void *mod, const char *fn, void *nw) {
    if (t.p) return true; DWORD rva = 0; unsigned char *m = (unsigned char *)mod; if (!TgPe(mod, rva)) return false;
    for (DWORD *d = (DWORD *)(m + rva); d[3]; d += 5) {
        if (!ieq((const char *)(m + d[3]), "GDI32.dll") || !d[0]) continue; DWORD *n = (DWORD *)(m + d[0]); void **a = (void **)(m + d[4]);
        for (; *n; n++, a++) if (!(*n & 0x80000000UL) && scmp((const char *)(m + *n + 2), fn) == 0) { t.old = *a; t.nw = nw; t.mod = mod; if (!t.old || !TsPut(a, nw)) return false; t.p = a; return true; }
    }
    return false;
}
// o sitio do EuroScope que mede a letra "W" para separar os campos da etiqueta (push "W" ... call GetTextExtentPoint32A): so conta se houver um unico
static const unsigned char *TgFind(void *mod, void **slot) {
    DWORD rva = 0; unsigned char *m = (unsigned char *)mod, *nt = TgPe(mod, rva); if (!nt) return 0; const int ns = *(unsigned short *)(nt + 6); unsigned char *s = nt + 24 + *(unsigned short *)(nt + 20);
    const unsigned char *tx = 0, *found = 0; DWORD tn = 0; for (int i = 0; i < ns; i++, s += 40) if (s[0] == '.' && s[1] == 't' && s[2] == 'e' && s[3] == 'x' && s[4] == 't') { tx = m + *(DWORD *)(s + 12); tn = *(DWORD *)(s + 8); break; }
    s = nt + 24 + *(unsigned short *)(nt + 20); DWORD r0 = 0, rn = 0; for (int i = 0; i < ns; i++, s += 40) if (s[0] == '.' && s[1] == 'r' && s[2] == 'd') { r0 = *(DWORD *)(s + 12); rn = *(DWORD *)(s + 8); break; }
    if (!tx || tn < 200 || rn < 4) return 0; int hits = 0;
    for (DWORD i = 0; i + 130 < tn; i++) {
        if (tx[i] != 0x68) continue; const DWORD o = *(const DWORD *)(tx + i + 1) - (DWORD)(size_t)m; if (o <= r0 || o + 2 >= r0 + rn) continue;   // so constantes
        const unsigned char *w = m + o; if (w[0] != 'W' || w[1] || w[-1]) continue;
        for (DWORD j = i + 5; j < i + 110; j++) if (tx[j] == 0xff && tx[j + 1] == 0x15 && *(void ***)(tx + j + 2) == slot) { hits++; found = tx + j + 6; break; }
    }
    if (hits == 1) {                                                 // v187: a mesma funcao, onde mede cada campo e guarda o retangulo da etiqueta. So conta se for tudo igual a versao 3.2.9 que foi estudada
        static const unsigned char A[] = { 0xFF, 0xB5, 0x98, 0xFE, 0xFF, 0xFF, 0x8D, 0x46, 0xFF, 0x8B, 0xB5, 0x04, 0xFF, 0xFF, 0xFF, 0x89, 0x85, 0x10, 0xFF, 0xFF, 0xFF, 0x8D, 0x4E, 0x0C, 0xC7, 0x46, 0x08, 1, 0, 0, 0 },
            C[] = { 0x8B, 0x95, 0x38, 0xFF, 0xFF, 0xFF, 0x8B, 0xB5, 0xA8, 0xFE, 0xFF, 0xFF, 0x42, 0x8B, 0x8D, 0x50, 0xFF, 0xFF, 0xFF },
            D[] = { 0x8B, 0x85, 0x50, 0xFF, 0xFF, 0xFF, 0x8B, 0x95, 0x04, 0xFF, 0xFF, 0xFF, 0x03, 0xC6, 0x89, 0x85, 0x50, 0xFF, 0xFF, 0xFF, 0x39, 0x42, 0x18, 0x7D, 0x03, 0x89, 0x42, 0x18, 0x8B, 0x4A, 0x14, 0x8B, 0xB5, 0x38, 0xFF, 0xFF, 0xFF };
        const auto eq = [](const unsigned char *a, const unsigned char *b, int n) { while (n-- > 0) if (*a++ != *b++) return false; return true; }; const unsigned char *w = found;
        if ((DWORD)(w - tx) + 0x1100 < tn && eq(w + 0x1f, A, sizeof(A)) && w[0xc54] == 0xff && w[0xc55] == 0x15 && *(void ***)(w + 0xc56) == slot && eq(w + 0xd31, C, sizeof(C)) && eq(w + 0x1084, D, sizeof(D))) g_tgIt = w + 0xc5a;
    }
    return hits == 1 ? found : 0;
}
static bool TgHook() {                                               // true = a letra das etiquetas passou a ser a nossa
    void *exe = GetModuleHandleA(0), *cx = GetModuleHandleA("CacheXDll.dll"); bool f = g_rdOk && cx && TgSwap(g_tgF, cx, "CreateFontIndirectA", (void *)TgFont);
    if (f && exe && TgSwap(g_tgE, exe, "GetTextExtentPoint32A", (void *)TgExt)) { g_tgRet = TgFind(exe, g_tgE.p); }
    return f;
}
static void TgOff(TgSlot &t) { if (t.p && *t.p == t.nw) TsPut(t.p, t.old); t.p = 0; }
static bool TgBell() { return g_rdOk && g_tgF.p; }                    // a letra das etiquetas e a nossa: tem o sino (no lugar do acento grave)
static void TgUnhook() { g_tgRet = g_tgIt = 0; TgOff(g_tgE); TgOff(g_tgF); }
