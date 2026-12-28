// ===================== v192: sem o * a seguir ao indicativo =====================
// O TopSky acrescenta um * quando o voo nao tem codigo SSR atribuido e o aviao usa um codigo geral (acaba em 00: 1000, 2000, 7000...) ou so tem radar primario. No sistema da torre nao aparece.
// Sao dois sitios (etiqueta e listas): o salto que ja la esta por cima do * passa a ser feito sempre. So se mexe se tudo for exatamente o desta versao do TopSky; ao sair fica como estava.
static unsigned char *g_csM = 0; static bool g_csNo = false; static const unsigned CS_J[2] = { 0x3c333c, 0x3fc7f2 }, CS_P[2] = { 0x3c3411, 0x3fc8c7 };
static bool CsSame(const unsigned char *m, bool on) {                       // on = ja mudado
    if (m[0x6329c0] != '*' || m[0x6329c1]) return false;
    for (int i = 0; i < 2; i++) { const unsigned char *j = m + CS_J[i], *p = m + CS_P[i]; if (j[0] != (on ? 0x90 : 0x0f) || j[1] != (on ? 0xe9 : 0x84) || *(const unsigned *)(j + 2) != 0xe0 || p[0] != 0x68 || *(const unsigned char *const *)(p + 1) != m + 0x6329c0 || p[5] != 0x8d || p[11] != 0xe8 || p + 16 + *(const int *)(p + 12) != m + 0x13fb0 || p + 17 != j + 0xe6) return false; }
    return true;
}
static void CsPut(unsigned char *m, bool on) { for (int i = 0; i < 2; i++) { unsigned char *j = m + CS_J[i]; DWORD a = 0, b = 0; if (!VirtualProtect(j, 2, 0x40, &a)) continue; j[0] = on ? 0x90 : 0x0f; j[1] = on ? 0xe9 : 0x84; VirtualProtect(j, 2, a, &b); } }
static void CsStar() {
    if (g_csM || g_csNo) return; unsigned char *m = (unsigned char *)GetModuleHandleA("TopSky.dll"); if (!m) return; g_csNo = true;
    if (m[0] != 'M' || m[1] != 'Z' || *(DWORD *)(m + *(DWORD *)(m + 0x3c) + 24 + 56) < 0x6e5200 || !CsSame(m, false)) return; CsPut(m, true); g_csM = m; g_csNo = false;
}
static void CsStarOff() { if (g_csM && GetModuleHandleA("TopSky.dll") == (void *)g_csM && CsSame(g_csM, true)) CsPut(g_csM, false); g_csM = 0; }
