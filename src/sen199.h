// v199: sensores da Sensor Status de qualquer pais: um ficheiro sensors.txt ao lado da DLL, uma linha por sensor
//   tipo:nome:latitude:longitude:alcance em NM       (tipo R = radar, W = WAM, A = ADS-B; ate 16 linhas; "//" = comentario). Sem ficheiro: os de Portugal.
static char g_snN[16][14], g_snT[17]; static double g_snP[16][3]; static int g_snC = -1;
static void SnLoad() {
    if (g_snC >= 0) return; g_snC = 0; char *b = TmRead("LPPC\\Plugins\\LPFRTools\\sensors.txt"); if (!b) return;
    const char *p = b; if ((unsigned char)p[0] == 0xEF) p += 3;
    for (; *p && g_snC < 16; p = TmNext(p)) { const char t = upc(*p); if ((t != 'R' && t != 'W' && t != 'A') || p[1] != ':') continue; char f[24]; if (!TmFld(p, 1, f, 13)) continue; scpy(g_snN[g_snC], f, 14); g_snT[g_snC] = t;
        for (int i = 0; i < 3; i++) { TmFld(p, 2 + i, f, 20); g_snP[g_snC][i] = TrfNum(f); } if (g_snP[g_snC][2] <= 0) g_snP[g_snC][2] = 100; g_snC++; }
    RtFree(b);
}
