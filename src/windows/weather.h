// ======================================================================
//  v116: METAR / TAF / NOTAMs de Faro
//  - METAR: o do IPMA (servico meteo da vACC, o mesmo do TopSky), a cada minuto; se falhar, o do EuroScope.
//  - TAF: descarregado da internet (o TAF oficial do IPMA, via aviationweather.gov), a cada 10 min.
//  - NOTAMs: ver windows/notams.h
//  Os downloads sao feitos noutro fio (nao trava o EuroScope) e so se aplicam no fio principal.
// ======================================================================
struct MetRec { char st[5]; char txt[400]; bool used; DWORD t; };
static MetRec g_met[12];
static char g_metSel[5] = "LPFR";                                    // muda com o aeroporto (AptSet)
static int MetMin(const char *m) {                                    // "232230Z" -> minutos do mes; -1 = nao tem hora
    for (; *m; m++) { int i = 0; while (i < 6 && m[i] >= '0' && m[i] <= '9') i++; if (i == 6 && m[6] == 'Z') { const auto v = [&](int k) { return (m[k] - '0') * 10 + m[k + 1] - '0'; }; return v(0) * 1440 + v(2) * 60 + v(4); } } return -1;
}
static void MetSet(const char *st, const char *m) {
    int f = -1, old = 0;
    for (int i = 0; i < 12; i++) if (g_met[i].used && ieq(g_met[i].st, st) && GetTickCount() - g_met[i].t < 7200000) {   // v189: o METAR chega por dois lados (IPMA e EuroScope). Um mais antigo nunca tapa o mais novo; da mesma hora fica o que ca esta (menos se for corrigido)
        const int a = MetMin(g_met[i].txt), b = MetMin(m); int d = a < 0 || b < 0 ? 1 : b - a; if (d < -28800) d += 44640; if (d > 28800) d -= 44640; if (d < 0) return; if (!d && !hasSub(m, "COR ")) { g_met[i].t = GetTickCount(); return; }
    }
    for (int i = 0; i < 12; i++) {
        if (g_met[i].used && ieq(g_met[i].st, st)) { f = i; break; }
        if (!g_met[i].used && f < 0) f = i;
    }
    if (f < 0) { for (int i = 1; i < 12; i++) if (g_met[i].t < g_met[old].t) old = i; f = old; }
    scpy(g_met[f].st, st, 5); scpy(g_met[f].txt, m, 400); g_met[f].used = true; g_met[f].t = GetTickCount();
}
static const char *MetGet(const char *st) {
    for (int i = 0; i < 12; i++) if (g_met[i].used && ieq(g_met[i].st, st)) return g_met[i].txt;
    return "";
}

// v188: QNH de qualquer aerodromo do mundo (destino de cada aviao). Pede-se so o que e preciso, todos juntos, ao servico de METAR da VATSIM; de 10 em 10 min, ou logo que aparece um destino novo
struct DqR { char st[5]; short q; DWORD at, use; }; static const int DQN = 400; static DqR g_dq[DQN]; static char g_dqU[330] = ""; static struct { char st[5]; short q; } g_dqX[64]; static int g_dqK = 0; static volatile int g_dqOk = 0; static DWORD g_dqAt = 0;
static int DqRead(const char *m) {                                    // Q1013 ou A2992 (polegadas) -> hPa
    for (; *m; m++) if (m[0] == ' ' && (m[1] == 'Q' || m[1] == 'A') && m[2] >= '0' && m[2] <= '9' && m[3] >= '0' && m[3] <= '9' && m[4] >= '0' && m[4] <= '9' && m[5] >= '0' && m[5] <= '9' && !(m[6] >= 'A' && m[6] <= 'Z')) { const int v = stoi(m + 2), q = m[1] == 'Q' ? v : (int)(v * 0.338639); if (q > 900 && q < 1090) return q; } return 0;
}
static int DqOf(const char *d) {                                      // QNH desse aerodromo; 0 = (ainda) nao se sabe
    if (!d || slen(d) != 4 || ieq(d, "ZZZZ")) return 0; for (int i = 0; i < 4; i++) if (upc(d[i]) < 'A' || upc(d[i]) > 'Z') return 0; const DWORD n = GetTickCount(); for (int i = 0; i < 12; i++) if (g_met[i].used && ieq(g_met[i].st, d) && n - g_met[i].t < 2700000) { if (const int q = DqRead(g_met[i].txt)) return q; break; }   // o METAR que ja ca esta (Faro, por exemplo)
    int o = 0; for (int i = 0; i < DQN; i++) { DqR &r = g_dq[i]; if (r.st[0] && ieq(r.st, d)) { r.use = Nz(n); return r.q; } if (g_dq[o].st[0] && (!r.st[0] || n - r.use > n - g_dq[o].use)) o = i; }
    DqR &r = g_dq[o]; for (int i = 0; i < 4; i++) r.st[i] = upc(d[i]); r.st[4] = 0; r.q = 0; r.at = 0; r.use = Nz(n); return 0;
}
static bool DqWant() {                                                // junta ate 60 que estejam por pedir
    const DWORD n = GetTickCount(); int k = 0, c = 0; for (int i = 0; i < DQN && c < 60; i++) { DqR &r = g_dq[i]; if (!r.st[0]) continue; if (n - r.use > 1800000) { r.st[0] = 0; continue; } if (r.at && n - r.at < 600000) continue; if (n - r.use > 60000) continue; if (k) g_dqU[k++] = ','; for (int j = 0; j < 4; j++) g_dqU[k++] = r.st[j]; r.at = Nz(n); c++; } g_dqU[k] = 0; return c > 0;
}

// ---- downloads
#include "windows/notams.h"
static char g_taf[1400], g_tafNext[1400];
static volatile int g_wxBusy = 0, g_wxReadyTaf = 0, g_wxReadyNot = 0;
static volatile int g_wxJob = 0;                  // 1 = TAF, 2 = NOTAMs
static char g_wxUrl[200];
static DWORD g_tafAt = 0, g_notAt = 0; static bool g_tafOnce = false, g_notOnce = false;
static char *g_wxBuf = 0; static const DWORD WXBUF = 8000000;
static char g_metNext[400] = "", g_metNextSt[5] = ""; static volatile int g_wxReadyMet = 0; static DWORD g_metAt = 0; static bool g_metOnce = false; static DWORD g_metNewAt = 0;
static char g_atis[4] = "", g_atisNext[4] = "", g_atisFr[4] = "", g_atisFrNext[4] = ""; static bool g_atisFrNew = false, g_gmNew = false, g_gmAck = false; static volatile int g_wxReadyAtis = 0; static DWORD g_atisAt = 0; static bool g_atisOnce = false;
static DWORD WxGet(const char *url) {              // devolve bytes lidos para g_wxBuf (0 = falhou)
    DWORD n = 0, got;
    void *in = InternetOpenA("Mozilla/5.0 (Windows NT 10.0) LPFR", 0, 0, 0, 0);
    const char *hdr = 0; DWORD one = 1;
    if (in && InternetSetOptionA(in, 65, &one, 4)) hdr = "Accept-Encoding: gzip, deflate\r\n";   // comprimido (menos dados)
    void *u = in ? InternetOpenUrlA(in, url, hdr, hdr ? (DWORD)-1 : 0, 0x80000000 | 0x04000000 | 0x00000100, 0) : 0;
    if (u) {
        while (n < WXBUF - 1) {
            got = 0;
            if (!InternetReadFile(u, g_wxBuf + n, WXBUF - 1 - n > 16384 ? 16384 : WXBUF - 1 - n, &got) || !got) break;
            n += got;
        }
        InternetCloseHandle(u);
    }
    if (in) InternetCloseHandle(in);
    g_wxBuf[n] = 0;
    return n;
}
static void WxClean(char *s) {                     // tira etiquetas HTML e junta espacos
    char *o = s; bool tag = false, sp = false;
    for (char *p = s; *p; p++) {
        char c = *p;
        if (c == '<') { tag = true; continue; }
        if (tag) { if (c == '>') { tag = false; if (!sp) { *o++ = ' '; sp = true; } } continue; }
        if (c == '&') {   // &nbsp; &amp; ...
            char *e = p; while (*e && *e != ';' && e - p < 8) e++;
            if (*e == ';') { p = e; c = ' '; }
        }
        if (c == '\r' || c == '\n' || c == '\t') c = ' ';
        if (c == ' ') { if (sp) continue; sp = true; } else sp = false;
        *o++ = c;
    }
    *o = 0;
}
static DWORD WxPost(const char *host, const char *path, const char *body) {   // o mesmo que WxGet, com formulario
    DWORD n = 0, got; void *in = InternetOpenA("Mozilla/5.0 (Windows NT 10.0) LPFR", 0, 0, 0, 0); const char *hdr = "Content-Type: application/x-www-form-urlencoded\r\n"; DWORD one = 1; if (in && InternetSetOptionA(in, 65, &one, 4)) hdr = "Content-Type: application/x-www-form-urlencoded\r\nAccept-Encoding: gzip, deflate\r\n";
    void *c = in ? InternetConnectA(in, host, 443, 0, 0, 3, 0, 0) : 0, *u = c ? HttpOpenRequestA(c, "POST", path, 0, 0, 0, 0x80000000 | 0x04000000 | 0x00800000 | 0x00000100, 0) : 0;
    if (u && HttpSendRequestA(u, hdr, (DWORD)-1, (void *)body, slen(body))) while (n < WXBUF - 1) { got = 0; if (!InternetReadFile(u, g_wxBuf + n, WXBUF - 1 - n > 16384 ? 16384 : WXBUF - 1 - n, &got) || !got) break; n += got; }
    if (u) InternetCloseHandle(u); if (c) InternetCloseHandle(c); if (in) InternetCloseHandle(in); g_wxBuf[n] = 0; return n;
}
static int WxNotams() {                                              // todas as paginas (30 de cada vez). 0 = nao respondeu
    int n = 0, all = 0; for (int pg = 0; pg < 20; pg++) {
        char b[600]; int k = 0; const auto ad = [&](const char *q) { while (*q && k < 590) b[k++] = *q++; b[k] = 0; }; ad("searchType=0&designatorsForLocation="); for (int i = 0; i < NAPN; i++) { if (i) ad("%2C"); ad(NAP[i]); } ad("&offset="); k += itos(pg * 30, b + k); b[k] = 0; ad("&notamsOnly=false&radius=10&latitudeDirection=N&longitudeDirection=W&sortColumns=5+false&sortDirection=true");
        if (WxPost("notams.aim.faa.gov", "/notamSearch/search", b) < 40) return pg ? NotSort(g_notNext, n) : 0; const char *t = g_wxBuf; while (*t && !istarts(t, "\"totalNotamCount\"")) t++; if (!*t) return pg ? NotSort(g_notNext, n) : 0; t += 17; while (*t == ':' || *t == ' ') t++; all = stoi(t);
        n = NotTake(g_wxBuf, n, g_notNext); if ((pg + 1) * 30 >= all) break;
    }
    return NotSort(g_notNext, n);
}
static void AupTake(const char *b); static bool g_aupWant = false; static volatile int g_aupBad = 0;                              // map/topsky_map.h
// letra da informacao do ATIS ligado na rede: XXXX_ATIS (ou XXXX_A_ATIS / XXXX_D_ATIS). Vem em atis_code; se vier vazio, tira-se do texto (INFORMATION K)
static void AtisFind(const char *b, const char *st, char *out) {
    out[0] = 0; char l2 = 0;
    for (; *b; b++) {
        if (*b != '"' || !istarts(b + 1, st) || b[5] != '_') continue;
        const char *e = b + 6; while (*e && *e != '"' && e - b < 16) e++;
        if (*e != '"' || !istarts(e - 4, "ATIS")) continue;
        const char *q = e + 1, *z = q; char l = 0; while (*z && z - q < 6000 && !istarts(z, "\"callsign\"")) z++;      // so ate ao controlador seguinte
        for (const char *p = q; p < z && !l; p++) if (istarts(p, "\"atis_code\"")) { p += 11; while (*p == ' ' || *p == ':') p++; if (*p == '"' && upc(p[1]) >= 'A' && upc(p[1]) <= 'Z') l = upc(p[1]); break; }
        for (const char *p = q; p < z && !l; p++) {
            const int k = istarts(p, "INFORMATION ") ? 12 : istarts(p, "INFO ") ? 5 : istarts(p, "ATIS ") ? 5 : 0; if (!k) continue;
            const char c = upc(p[k]), d = upc(p[k + 1]); if (c >= 'A' && c <= 'Z' && !(d >= 'A' && d <= 'Z')) l = c;
        }
        if (!l) continue; if (b[6] == 'D' && b[7] == '_') { l2 = l; continue; }                                            // o de partidas so se nao houver outro
        out[0] = l; out[1] = 0; return;
    }
    if (l2) { out[0] = l2; out[1] = 0; }
}
// v207: posicoes ligadas do pais (dados da rede VATSIM). O EuroScope so da as que estao ao alcance do radar
struct PosR { char cs[16]; double f; }; enum { POS_N = 40 }; static PosR g_posN[POS_N], g_posX[POS_N]; static int g_nPosN = 0, g_nPosX = 0; static DWORD g_posAt = 0;
static bool PosCs(const char *c) {                                    // indicativo de uma posicao de controlo
    static const char *const S[] = { "_DEL", "_GND", "_TWR", "_APP", "_DEP", "_CTR", "_FSS" }; const int n = c ? slen(c) : 0; if (n < 6) return false; for (const char *q : S) if (ieq(c + n - 4, q)) return true; return TmaCs(c);
}
static int PosParse(const char *b, PosR *o) {
    int n = 0; for (; *b && n < POS_N; b++) {
        if (*b != '"' || !istarts(b, "\"callsign\"")) continue; const char *p = b + 10; while (*p == ' ' || *p == ':') p++; if (*p != '"' || upc(p[1]) != g_apt[0] || upc(p[2]) != g_apt[1]) continue; char c[16]; int k = 0; for (p++; *p && *p != '"' && k < 15; p++) c[k++] = upc(*p); c[k] = 0; if (!PosCs(c)) continue;
        for (int i = 0; i < 60 && *p && !istarts(p, "\"frequency\""); i++) p++; if (!istarts(p, "\"frequency\"")) continue; p += 11; while (*p == ' ' || *p == ':' || *p == '"') p++; int a = 0, d = 0, m = 0; while (*p >= '0' && *p <= '9') a = a * 10 + *p++ - '0'; if (*p == '.') for (p++; *p >= '0' && *p <= '9' && m < 3; p++, m++) d = d * 10 + *p - '0'; while (m++ < 3) d *= 10;
        if (a < 118 || a > 136) continue; scpy(o[n].cs, c, 16); o[n++].f = a + d / 1000.0; }
    return n;
}
static DWORD WINAPI WxThread(void *mod) {
    if (g_wxJob == 1) {
        DWORD n = WxGet(g_wxUrl);
        if (n > 10 && n < 1400) { scpy(g_tafNext, g_wxBuf, 1400); WxClean(g_tafNext); g_wxReadyTaf = 1; }
    } else if (g_wxJob == 4) {   // METAR do IPMA (o mesmo servico que o TopSky da vACC usa)
        char url[160]; int k = 0; const char *a = "https://meteo.vatsim.pt/api/v1/ipma/metar/topsky?airport_icao_codes=";
        for (; *a; a++) url[k++] = *a;
        for (const char *s = g_wxUrl; *s && k < 150; s++) url[k++] = *s;
        url[k] = 0;
        g_metNext[0] = 0; scpy(g_metNextSt, g_wxUrl, 5);
        DWORD n = WxGet(url);
        if (n > 10 && n < 2000) {
            char *p = g_wxBuf; char *b = 0;
            for (; *p; p++) if (istarts(p, "(prefix)")) { b = p + 8; break; }
            if (!b) { b = g_wxBuf; while (*b == '"' || *b == ' ') b++; }
            char *e = b; while (*e && !istarts(e, "(suffix)") && *e != '"' && *e != '\r' && *e != '\n') e++;
            *e = 0;
            if (e - b > 8) scpy(g_metNext, b, 400);
        }
        if (!g_metNext[0]) {                       // o servico da vACC nao respondeu: o METAR da rede VATSIM
            k = 0; for (a = "https://metar.vatsim.net/"; *a; a++) url[k++] = *a; for (const char *s = g_wxUrl; *s && k < 150; s++) url[k++] = *s; url[k] = 0;
            n = WxGet(url); if (n > 15 && n < 1000 && istarts(g_wxBuf, g_wxUrl)) { char *e = g_wxBuf; while (*e && *e != '\r' && *e != '\n') e++; *e = 0; scpy(g_metNext, g_wxBuf, 400); }
        }
        g_wxReadyMet = 1;
    } else if (g_wxJob == 3) {   // letra do ATIS da estacao (dados da rede VATSIM)
        DWORD n = WxGet("https://data.vatsim.net/v3/vatsim-data.json");
        if (n > 1000 && !g_trfReady) {   // avioes fora do alcance (v135)
            LFR_SYSTEMTIME st; GetSystemTime(&st);
            g_nTrfNext = TrfParse(g_wxBuf, n, g_trfNext, TRF_MAX, GetTickCount(), st.wHour * 3600 + st.wMinute * 60 + st.wSecond);
            g_trfReady = 1;
        }
        if (n > 1000) { AtisFind(g_wxBuf, g_wxUrl, g_atisNext); AtisFind(g_wxBuf, g_apt, g_atisFrNext); g_nPosX = PosParse(g_wxBuf, g_posX); g_wxReadyAtis = 1; }              // sem resposta: fica a letra que ja la estava
    } else if (g_wxJob == 5) {   // zonas do AUP de hoje (LARA da vACC, o mesmo servico que o TopSky usa)
        if (WxGet("https://lara.vatsim.pt/api/areas/LP/rule/?format=eaup_timing") > 20 && hasSub(g_wxBuf, "\"areas\"")) { g_aupBad = 0; AupTake(g_wxBuf); } else g_aupBad = 1;   // falhou: tenta outra vez daqui a 1 min
    } else if (g_wxJob == 6) {   // QNH dos destinos
        char url[380]; int k = 0; for (const char *a = "https://metar.vatsim.net/"; *a; a++) url[k++] = *a; for (const char *s = g_dqU; *s; s++) url[k++] = *s; url[k] = 0; g_dqK = 0;
        if (WxGet(url) > 10) for (char *p = g_wxBuf; *p && g_dqK < 64;) { char *e = p; while (*e && *e != '\n') e++; const char z = *e; *e = 0; if (p[0] >= 'A' && p[0] <= 'Z' && p[4] == ' ') { const int q = DqRead(p); if (q) { scpy(g_dqX[g_dqK].st, p, 5); g_dqX[g_dqK++].q = (short)q; } } if (!z) break; p = e + 1; }
        g_dqOk = 1;
    } else if (g_wxJob == 2) {
        const int got = WxNotams();
        g_nNotNext = got; g_wxReadyNot = 1;
    }
    g_wxBusy = 0;
    if (mod) FreeLibraryAndExitThread((HINSTANCE)mod, 0);
    return 0;
}
static char g_metX[5][5], g_metAsk[5] = "";                          // v207: aeroportos com ATIS no EuroScope: o METAR deles tambem vem por aqui; g_metAsk = este ja a seguir
static int MetList(char o[8][5]) { int n = 0; const auto ad = [&](const char *a) { if (!a[0]) return; for (int i = 0; i < n; i++) if (ieq(o[i], a)) return; scpy(o[n++], a, 5); }; ad(g_metSel); ad(g_apt); for (int i = 0; i < 5; i++) ad(g_metX[i]); return n; }
static void WxStart(int job) {
    if (g_wxBusy) return;
    if (!g_wxBuf) g_wxBuf = (char *)HeapAlloc(GetProcessHeap(), 0, WXBUF);
    if (!g_not) { g_not = (NotamRec *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(NotamRec) * NOTMAX); g_notNext = (NotamRec *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(NotamRec) * NOTMAX); }
    if (!g_wxBuf || !g_not || !g_notNext) return;
    g_wxJob = job;
    if (job == 3) scpy(g_wxUrl, g_metSel, 8);
    if (job == 4) { static char ls[5] = ""; static int ix = 0; char l[8][5]; const int n = MetList(l); if (g_metAsk[0]) { scpy(g_wxUrl, g_metAsk, 8); g_metAsk[0] = 0; } else { ix = ieq(ls, g_metSel) && n ? (ix + 1) % n : 0; scpy(ls, g_metSel, 5); scpy(g_wxUrl, n ? l[ix] : g_metSel, 8); } }   // a vez: o da janela do MET, o da pessoa e os que tem ATIS
    if (job == 1) {
        const char *a = "https://aviationweather.gov/api/data/taf?ids="; int k = 0;
        for (; *a; a++) g_wxUrl[k++] = *a;
        for (const char *s = g_metSel; *s && k < 190; s++) g_wxUrl[k++] = *s;
        g_wxUrl[k] = 0;
    }
    g_wxBusy = 1;
    HINSTANCE mod = 0; GetModuleHandleExA(4, (const char *)&WxThread, &mod);
    HANDLE t = CreateThread(0, 0, WxThread, mod, 0, 0);
    if (t) CloseHandle(t); else g_wxBusy = 0;
}
static DWORD g_aupAt = 0;
static bool WxTick() {                             // no OnTimer (fio principal); true = ha dados novos
    bool ch = false; NotLoad();
    if (g_wxReadyTaf) { scpy(g_taf, g_tafNext, 1400); g_wxReadyTaf = 0; ch = true; }
    if (g_wxReadyMet) { if (g_metNext[0]) MetSet(g_metNextSt, g_metNext); g_wxReadyMet = 0; ch = true; }
    if (g_wxReadyAtis) {
        scpy(g_atis, g_atisNext, 4); g_wxReadyAtis = 0; ch = true; g_nPosN = g_nPosX; for (int i = 0; i < g_nPosN; i++) g_posN[i] = g_posX[i]; g_posAt = Nz(GetTickCount());
        if (scmp(g_atisFr, g_atisFrNext) != 0) { static bool first = true; g_atisFrNew = !first && g_atisFrNext[0]; first = false; scpy(g_atisFr, g_atisFrNext, 4); RefreshAllLfr(); }   // barra do radar de solo
    }
    if (g_wxReadyNot) {
        if (g_nNotNext > 0) { for (int i = 0; i < g_nNotNext; i++) g_not[i] = g_notNext[i]; g_nNot = g_nNotNext; g_notOff = false; NotSave(); } else g_notOff = true;
        g_wxReadyNot = 0; ch = true;
    }
    if (g_trfReady) { TrfApply(); g_trfReady = 0; ch = true; }
    if (g_dqOk) { for (int i = 0; i < g_dqK; i++) for (int j = 0; j < DQN; j++) if (g_dq[j].st[0] && ieq(g_dq[j].st, g_dqX[i].st)) { g_dq[j].q = g_dqX[i].q; break; } if (g_dqK) RefreshAllLfr(); g_dqOk = 0; }
    DWORD now = GetTickCount(), every = g_trfHi > 0 && g_netOn ? 15000 : 60000;
    if (!M(MD_MET | MD_NOT | MD_ATIS | MD_TRF | MD_S2 | MD_RTE | MD_EXT)) { if (!g_wxBusy && g_netOn && (!g_atisOnce || now - g_atisAt >= 30000)) { g_atisOnce = true; g_atisAt = now; WxStart(3); } return ch; }   // so a janela das posicoes
    char ml[8][5]; const int mn = MetList(ml); if (!g_wxBusy && (!g_metOnce || now - g_metAt > (mn < 3 ? 60000u : 120000u / mn) || (g_metAsk[0] && now - g_metAt > 1500))) { g_metOnce = true; g_metAt = now; WxStart(4); }
    else if (!g_wxBusy && g_aupWant && (!g_aupAt || now - g_aupAt > (g_aupBad ? 60000u : 300000u))) { g_aupAt = Nz(now); WxStart(5); }   // logo a seguir ao METAR: as restricoes do dia
    else if (!g_wxBusy && (!g_dqAt || now - g_dqAt > 4000) && DqWant()) { g_dqAt = Nz(now); WxStart(6); }
    else if (!g_wxBusy && (!g_tafOnce || now - g_tafAt > 600000)) { g_tafOnce = true; g_tafAt = now; WxStart(1); }
    else if (!g_wxBusy && (!g_notOnce || now - g_notAt > (g_notOff ? 300000u : 1800000u))) { g_notOnce = true; g_notAt = now; WxStart(2); }
    else if (!g_wxBusy && (!g_atisOnce || now - g_atisAt >= every)) { g_atisOnce = true; g_atisAt = now; WxStart(3); }
    return ch;
}
static bool NotamSaysBravoClosed() {               // algum NOTAM de LPFR fecha a TWY B?
    char t[6][8]; const int n = NotTwy(t, 6); for (int i = 0; i < n; i++) if (ieq(t[i], "B")) return true; return false;
}
