// ======================================================================
//  v135: trafego fora do alcance da ligacao
//  por isso os que estao mais longe vem dos dados publicos da rede (atualizados a cada 15 s) e o plugin
//  desenha-os a cinzento, como os "unconcerned", ate ao nivel escolhido.
//  .LFRTRF 315 = ate FL315;  .LFRTRF 100 315 = entre FL100 e FL315;  .LFRTRF 0 = desligado.
// ======================================================================
extern "C" { __declspec(dllimport) BOOL WINAPI InternetSetOptionA(void *, DWORD, void *, DWORD); }
struct TrfFix { double la, lo; DWORD t; int fl; };
static const int TRF_RTE = 640;
struct Trf {
    char cs[12]; char ty[6]; char dst[6]; int alt, fl, gs, hdg, vs, rate; double vla, vlo; TrfFix f[6]; int nf;
    char dep[6], altn[6], eobt[6], eet[6], sq[6], asq[6], wtc, rul; int rfl, tas; char rte[TRF_RTE], rmk[320];   // plano de voo
};
static const int TRF_MAX = 700;
static Trf g_trfA[TRF_MAX], g_trfB[TRF_MAX];
static Trf *g_trf = g_trfA, *g_trfNext = g_trfB; static int g_nTrf = 0, g_nTrfNext = 0;
static volatile int g_trfReady = 0;
static bool g_netOn = false;                      // ligado a rede (nao simulador)
static int g_trfHi = 315, g_trfLo = 0;

static double TrfSqrt(double v) { if (v <= 0) return 0; double x = v > 1 ? v : 1; for (int i = 0; i < 40; i++) x = 0.5 * (x + v / x); return x; }
static double TrfNum(const char *s) {
    bool neg = false; double v = 0, k = 1; if (*s == '-') { neg = true; s++; }
    while (*s >= '0' && *s <= '9') v = v * 10 + (*s++ - '0');
    if (*s == '.') { s++; while (*s >= '0' && *s <= '9') { k /= 10; v += (*s++ - '0') * k; } }
    return neg ? -v : v;
}
static int TrfInt(const char *s) { double v = TrfNum(s); return (int)(v < 0 ? v - 0.5 : v + 0.5); }
static int TrfSec(const char *s) {                // "2026-12-22T11:57:03.12Z" -> segundos do dia (-1 = invalido)
    for (int i = 0; i < 19; i++) if (!s[i]) return -1;
    if (s[10] != 'T' || s[13] != ':' || s[16] != ':') return -1;
    return ((s[11] - '0') * 10 + s[12] - '0') * 3600 + ((s[14] - '0') * 10 + s[15] - '0') * 60 + (s[17] - '0') * 10 + s[18] - '0';
}
static bool TrfKey(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
// le "pilots" dos dados da rede para out[]; corre no fio dos downloads
static int TrfParse(const char *b, DWORD n, Trf *out, int max, DWORD nowTick, int nowSec) {
    const char *p = b, *e = b + n; int cnt = 0, upd = -1;
    for (const char *q = b; q + 40 < e && q < b + 4000; q++) if (*q == '"' && istarts(q, "\"update_timestamp\"")) { q += 18; while (*q == ' ' || *q == ':') q++; if (*q == '"') upd = TrfSec(q + 1); break; }
    while (p + 12 < e && !(*p == '"' && p[1] == 'p' && istarts(p, "\"pilots\""))) p++;
    while (p < e && *p != '[') p++;
    if (p >= e) return 0;
    p++;
    int lag = 8;                                   // idade do ficheiro quando chegou
    if (upd >= 0 && nowSec >= 0) { int d = (nowSec - upd + 86400) % 86400; if (d <= 40) lag = d; }
    while (p < e && cnt < max) {
        while (p < e && *p != '{' && *p != ']') p++;
        if (p >= e || *p == ']') break;
        Trf r; char *z = (char *)&r; for (unsigned i = 0; i < sizeof(r); i++) z[i] = 0;
        char key[24] = ""; int depth = 0, qnh = 1013, last = -1; bool inFp = false, la = false, lo = false;
        while (p < e) {
            char c = *p;
            if (c == '{') { depth++; p++; if (depth == 2) inFp = TrfKey(key, "flight_plan"); continue; }
            if (c == '}') { depth--; p++; if (depth == 1) inFp = false; if (depth == 0) break; continue; }
            if (c != '"') { p++; continue; }
            char s[TRF_RTE]; int k = 0; p++; const int SM = TRF_RTE - 1;
            while (p < e && *p != '"') { if (*p == '\\' && p + 1 < e) p++; if (k < 31) s[k++] = *p; p++; }
            s[k] = 0; p++;
            while (p < e && (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t')) p++;
            if (p < e && *p == ':') { scpy(key, s, 24); p++; } else continue;
            while (p < e && (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t')) p++;
            if (p >= e || *p == '{' || *p == '[') continue;
            k = 0;
            if (*p == '"') {
                p++;
                while (p < e && *p != '"') {
                    char ch = *p; if (ch == '\\' && p + 1 < e) { ch = *++p; if (ch == 'n' || ch == 'r' || ch == 't') ch = ' '; else if (ch == 'u') { ch = '?'; if (p + 4 < e) p += 4; } }
                    if (k < SM) s[k++] = ch; p++;
                }
                p++;
            }
            else while (p < e && *p != ',' && *p != '}' && *p != ' ' && *p != '\n' && *p != '\r') { if (k < 31) s[k++] = *p; p++; }
            s[k] = 0;
            if (depth == 1) {
                if (TrfKey(key, "callsign")) scpy(r.cs, s, 12);
                else if (TrfKey(key, "latitude")) { r.f[0].la = TrfNum(s); la = k > 0; }
                else if (TrfKey(key, "longitude")) { r.f[0].lo = TrfNum(s); lo = k > 0; }
                else if (TrfKey(key, "altitude")) r.alt = TrfInt(s);
                else if (TrfKey(key, "groundspeed")) r.gs = TrfInt(s);
                else if (TrfKey(key, "heading")) r.hdg = TrfInt(s);
                else if (TrfKey(key, "qnh_mb")) { int q = TrfInt(s); if (q > 900 && q < 1090) qnh = q; }
                else if (TrfKey(key, "transponder")) scpy(r.sq, s, 5);
                else if (TrfKey(key, "last_updated")) last = TrfSec(s);
            } else if (depth == 2 && inFp) {
                if (TrfKey(key, "arrival")) scpy(r.dst, s, 5);
                else if (TrfKey(key, "aircraft_short")) scpy(r.ty, s, 5);
                else if (TrfKey(key, "departure")) scpy(r.dep, s, 5);
                else if (TrfKey(key, "alternate")) scpy(r.altn, s, 5);
                else if (TrfKey(key, "deptime")) scpy(r.eobt, s, 5);
                else if (TrfKey(key, "enroute_time")) scpy(r.eet, s, 5);
                else if (TrfKey(key, "assigned_transponder")) scpy(r.asq, s, 5);
                else if (TrfKey(key, "flight_rules")) r.rul = s[0];
                else if (TrfKey(key, "cruise_tas")) r.tas = stoi(s[0] == 'N' ? s + 1 : s);
                else if (TrfKey(key, "route")) scpy(r.rte, s, TRF_RTE);
                else if (TrfKey(key, "remarks")) scpy(r.rmk, s, 320);
                else if (TrfKey(key, "altitude")) { const char *q = s; while (*q && (*q < '0' || *q > '9')) q++; int v = stoi(q); r.rfl = v > 0 && v < 1000 ? v * 100 : v; }
                else if (TrfKey(key, "aircraft")) {      // "A20N/M-SDE3..." ou "H/B77W/L"
                    if (s[0] && s[1] == '/') r.wtc = s[0];
                    else for (const char *q = s; *q; q++) if (*q == '/') { if (q[1] == 'L' || q[1] == 'M' || q[1] == 'H' || q[1] == 'J') r.wtc = q[1]; break; }
                }
            }
        }
        if (!r.cs[0] || !la || !lo || r.gs < 40) continue;                  // no chao: nao aparece (como no radar)
        double A = r.f[0].la, O = r.f[0].lo;
        if (A < 31.0 || A > 46.0 || O < -22.0 || O > 2.0) continue;         // Portugal, Espanha e a volta
        int age = lag; if (upd >= 0 && last >= 0) { int d = (upd - last + 86400) % 86400; if (d < 120) age += d; }
        r.f[0].t = nowTick - (DWORD)age * 1000;
        r.fl = r.alt + (1013 - qnh) * 27; r.f[0].fl = r.fl; r.nf = 1;
        out[cnt++] = r;
    }
    return cnt;
}
// junta os dados novos aos que ja havia (rasto, rumo real, a subir/descer); fio principal
static void TrfApply() {
    for (int i = 0; i < g_nTrfNext; i++) {
        Trf &r = g_trfNext[i]; const Trf *o = 0;
        for (int j = 0; j < g_nTrf; j++) if (scmp(g_trf[j].cs, r.cs) == 0) { o = &g_trf[j]; break; }
        double cl = sind(90.0 - r.f[0].la); if (cl < 0.2) cl = 0.2;
        double v = r.gs / 3600.0 / 60.0;                                      // graus de latitude por segundo
        r.vla = v * sind(90.0 - r.hdg); r.vlo = v * sind((double)r.hdg) / cl;
        if (!o) continue;
        int dt = (int)(r.f[0].t - o->f[0].t) / 1000;
        bool same = dt < 4 || (o->f[0].la == r.f[0].la && o->f[0].lo == r.f[0].lo);
        if (same) { for (int q = 0; q < 6; q++) r.f[q] = o->f[q]; r.nf = o->nf; r.vla = o->vla; r.vlo = o->vlo; r.alt = o->alt; r.fl = o->fl; r.hdg = o->hdg; r.vs = o->vs; r.rate = o->rate; continue; }
        r.nf = 1; for (int k = 0; k < o->nf && r.nf < 6; k++) r.f[r.nf++] = o->f[k];
        double dy = r.f[0].la - o->f[0].la, dx = (r.f[0].lo - o->f[0].lo) * cl, d = TrfSqrt(dy * dy + dx * dx);
        if (dt <= 90 && d * 60.0 > 0.3) { r.vla = v * dy / d; r.vlo = v * dx / d / cl; }   // rumo real entre as duas posicoes
        int fpm = (r.f[0].fl - o->f[0].fl) * 60 / dt; r.rate = fpm; r.vs = fpm > 250 ? 1 : (fpm < -250 ? -1 : 0);
    }
    Trf *t = g_trf; g_trf = g_trfNext; g_trfNext = t; g_nTrf = g_nTrfNext; g_nTrfNext = 0;
}
static bool TrfPos(const Trf &r, DWORD t, double &la, double &lo) {          // posicao num instante (ms)
    int d = (int)(t - r.f[0].t);
    if (d >= 0) { double s = d / 1000.0; la = r.f[0].la + r.vla * s; lo = r.f[0].lo + r.vlo * s; return true; }
    for (int k = 0; k + 1 < r.nf; k++) {
        int a = (int)(t - r.f[k + 1].t), w = (int)(r.f[k].t - r.f[k + 1].t);
        if (a < 0 || w <= 0) continue;
        double q = (double)a / w; la = r.f[k + 1].la + (r.f[k].la - r.f[k + 1].la) * q; lo = r.f[k + 1].lo + (r.f[k].lo - r.f[k + 1].lo) * q; return true;
    }
    return false;
}
// minutos ate aterrar em Faro (-1 = nao vem para Faro, ou falta mais do que max)
static int TrfEta(const Trf &r, int max) {
    if (!g_netOn || scmp(r.dst, g_apt) != 0 || r.gs < 60 || GetTickCount() - r.f[0].t > 90000) return -1;
    double cl = sind(90.0 - absd(ARP_LA)), dy = r.f[0].la - ARP_LA, dx = (r.f[0].lo - ARP_LO) * cl;
    int m = (int)(TrfSqrt(dx * dx + dy * dy) * 60.0 / r.gs * 60.0 + 5.5);      // direto, mais 5 min de aproximacao
    return m <= max ? m : -1;
}
// v182: a rolar na pista (descolagem, aterragem) ainda esta no chao: nao aparece. {latitude, longitude, elevacao em ft}
static bool GndAt(double la, double lo, int alt) {
    static const float A[][3] = { { 37.0144f, -7.9658f, 24 }, { 38.7742f, -9.1342f, 374 }, { 41.2481f, -8.6814f, 228 }, { 32.6979f, -16.7745f, 192 }, { 33.0734f, -16.3500f, 341 }, { 38.0789f, -7.9322f, 636 },
        { 38.7250f, -9.3552f, 325 }, { 38.5297f, -7.8919f, 807 }, { 37.1493f, -8.5840f, 5 }, { 38.7039f, -9.0359f, 46 }, { 39.8283f, -8.8875f, 187 }, { 38.8833f, -9.0301f, 11 }, { 37.4180f, -5.8931f, 112 },
        { 36.7446f, -6.0601f, 93 }, { 36.6452f, -6.3495f, 85 }, { 36.6749f, -4.4991f, 53 }, { 38.8913f, -6.8213f, 607 }, { 37.1749f, -5.6159f, 285 }, { 35.7269f, -5.9169f, 62 }, { 36.1512f, -5.3497f, 15 },
        { 33.3675f, -7.5898f, 656 }, { 34.0515f, -6.7515f, 276 }, { 42.2318f, -8.6268f, 856 }, { 42.8963f, -8.4151f, 1213 }, { 43.3021f, -8.3772f, 326 }, { 40.4719f, -3.5626f, 1998 }, { 37.1887f, -3.7774f, 1860 } };
    if (alt > 2300) return false; const double cl = sind(90.0 - (la < 0 ? -la : la));
    for (int i = 0; i < (int)(sizeof(A) / sizeof(A[0])); i++) if (alt < (int)A[i][2] + 200) { const double dy = (la - A[i][0]) * 60, dx = (lo - A[i][1]) * 60 * cl; if (dx * dx + dy * dy < 6.25) return true; }
    return false;
}
static bool TrfShow(const Trf &r, DWORD now) {
    int a = (r.fl + 50) / 100;
    return g_trfHi > 0 && a <= g_trfHi && a >= g_trfLo && now - r.f[0].t < 90000;
}
