// ======================================================================
//  O EuroScope nao recebe a velocidade indicada, o Mach nem a pressao que o piloto tem posta: a velocidade e o Mach sao calculados (velocidade no
//  solo e altitude, atmosfera padrao, sem vento) e a pressao e medida (ver em baixo).
// ======================================================================
static double IsPw(double r, double e) { const double u = 1.0 - r; return 1.0 - e * (u + u * u / 2 + u * u * u / 3) + e * e * u * u * (1 + u) / 2; }   // r^e, para r entre 0,7 e 1
static void IsCalc(int gs, int alt, int &ias, int &mach) {              // nos e ft -> velocidade indicada (nos) e Mach (centesimos)
    double h = alt < 0 ? 0 : alt > 41000 ? 41000 : alt, r = 1.0 - 6.8756e-6 * h, sr = r * r * IsPw(r, 0.1279), dl = r * r * r * r * r * IsPw(r, 0.2559), sq = IsPw(r, 0.5);
    const double m = gs / (661.5 * sq); mach = (int)(m * 100 + 0.5); ias = (int)(gs * sr * (1.0 + 0.125 * (1.0 - dl) * m * m) + 0.5);
}
static int QnhFaro(int none = 1013) { const char *m = MetGet(g_apt); for (; *m; m++) if (m[0] == ' ' && m[1] == 'Q') { int v = 0, k = 2; while (m[k] >= '0' && m[k] <= '9') v = v * 10 + m[k++] - '0'; if (k == 6 && v > 900 && v < 1090) return v; } return none; }
static void QTxt(char *o, double, double, int, int, const char *) { o[0] = 0; }
static void IsTxt(int gs, int alt, char *ias, char *mch) { int i, m; IsCalc(gs, alt, i, m); i = (i + 5) / 10; if (i > 99) i = 99; if (m > 99) m = 99; ias[0] = (char)('0' + i / 10); ias[1] = (char)('0' + i % 10); ias[2] = 0; mch[0] = 'M'; mch[1] = (char)('0' + m / 10); mch[2] = (char)('0' + m % 10); mch[3] = 0; }   // "25", "M46"
static void QTag(CPlugIn *pl, CFlightPlan &fp, CRadarTarget &t, int code, char *s, int *col, COLORREF *rgb);   // itens 7152 / 7153 das etiquetas
