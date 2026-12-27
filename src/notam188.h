// ======================================================================
//  v188: NOTAM de todos os aerodromos portugueses do continente e da Madeira (FIR Lisboa)
//   . vem do servico publico de NOTAM da FAA (mensagem ICAO completa), de 30 em 30 min; se falhar, tenta outra vez passados 5 min;
//   . o ultimo que chegou fica em LPPC\Plugins\LPFRTools\notams.txt e serve quando nao ha ligacao ao servico;
//   . os que ja acabaram nao aparecem. Mais recentes primeiro.
// ======================================================================
extern "C" {
__declspec(dllimport) void *WINAPI InternetConnectA(void *, const char *, unsigned short, const char *, const char *, DWORD, DWORD, DWORD);
__declspec(dllimport) void *WINAPI HttpOpenRequestA(void *, const char *, const char *, const char *, const char *, const char **, DWORD, DWORD);
__declspec(dllimport) BOOL WINAPI HttpSendRequestA(void *, const char *, DWORD, void *, DWORD);
__declspec(dllimport) BOOL WINAPI WriteFile(HANDLE, const void *, DWORD, DWORD *, void *);
}
struct NotamRec { char ap[5], id[12], fr[20], to[20], txt[1100]; int k; };   // k = ordem: ano e numero
static const int NOTMAX = 360, NAPN = 24;
static char NAP[NAPN][5] = { "LPFR", "LPPT", "LPPR", "LPMA", "LPPS", "LPCS", "LPBJ", "LPEV", "LPPM", "LPSO", "LPCB", "LPVR", "LPBG", "LPCO", "LPVZ", "LPCH", "LPBR", "LPJF", "LPMR", "LPMT", "LPST", "LPAR", "LPOV", "LPTN" };
static NotamRec *g_not = 0, *g_notNext = 0; static int g_nNot = 0, g_nNotNext = 0; static bool g_notOff = false, g_notIn = false; static char g_notWhen[24] = "";
static int NotAp(const char *a) { for (int i = 0; i < NAPN; i++) if (ieq(NAP[i], a)) return i; return -1; }
static int NotDay(int y, int m, int d) { if (m < 3) { y--; m += 12; } return 365 * y + y / 4 - y / 100 + y / 400 + (153 * (m - 3) + 2) / 5 + d; }
static int NotNow() { LFR_SYSTEMTIME s; GetSystemTime(&s); return (NotDay(s.wYear, s.wMonth, s.wDay) - NotDay(2000, 1, 1)) * 1440 + s.wHour * 60 + s.wMinute; }
static const char NMON[] = "JANFEBMARAPRMAYJUNJULAUGSEPOCTNOVDEC";
static int NotMin(const char *s) {                                   // "23-DEC-26 0535" -> minutos; 0 = sem data (UFN, PERM)
    if (slen(s) < 14 || s[2] != '-' || s[6] != '-') return 0; int m = 0; for (int i = 0; i < 12 && !m; i++) if (upc(s[3]) == NMON[i * 3] && upc(s[4]) == NMON[i * 3 + 1] && upc(s[5]) == NMON[i * 3 + 2]) m = i + 1; if (!m) return 0;
    return (NotDay(2000 + stoi(s + 7), m, stoi(s)) - NotDay(2000, 1, 1)) * 1440 + (s[10] - '0') * 600 + (s[11] - '0') * 60 + (s[12] - '0') * 10 + s[13] - '0';
}
static void NotDate(const char *s, char *o) {                        // "10/28/2026 1410" -> "28-OCT-26 1410"; PERM e UFN ficam
    if (s[0] < '0' || s[0] > '9' || slen(s) < 15) { scpy(o, s, 20); return; } const int m = (s[0] - '0') * 10 + s[1] - '0'; if (m < 1 || m > 12) { scpy(o, s, 20); return; }
    o[0] = s[3]; o[1] = s[4]; o[2] = '-'; for (int i = 0; i < 3; i++) o[3 + i] = NMON[m * 3 - 3 + i]; o[6] = '-'; o[7] = s[8]; o[8] = s[9]; o[9] = ' '; scpy(o + 10, s + 11, 9);
}
static int NotKey(const char *id) { return slen(id) >= 8 ? stoi(id + 6) * 10000 + stoi(id + 1) : 0; }
static const char *JGet(const char *b, const char *e, const char *key, char *o, int max) {   // "chave":"texto" dentro de b..e
    o[0] = 0; const int n = slen(key); for (const char *p = b; p + n + 4 < e; p++) {
        if (*p != '"' || p[n + 1] != '"' || p[n + 2] != ':' || !istarts(p + 1, key)) continue; p += n + 3; if (*p != '"') return 0; int k = 0;
        for (p++; p < e && *p != '"'; p++) { char c = *p; if (c == '\\') { p++; c = *p == 'n' || *p == 'r' || *p == 't' ? (*p == 'n' ? '\n' : ' ') : *p == 'u' ? '\'' : *p; if (*p == 'u') p += 4; } if (k < max - 1) o[k++] = c; } o[k] = 0; return p;
    }
    return 0;
}
static int NotTake(const char *b, int n, NotamRec *o) {              // junta os da pagina que chegou; devolve o total
    const char *p = b; static char m[4200]; static const char K[] = "\"facilityDesignator\""; const int kl = sizeof(K) - 1;
    while (*p && !istarts(p, K)) p++;
    while (*p && n < NOTMAX) {
        const char *e = p + kl; while (*e && !istarts(e, K)) e++; NotamRec &r = o[n]; char d[40];
        JGet(p, e, "icaoId", r.ap, 5); if (NotAp(r.ap) < 0) JGet(p, e, "facilityDesignator", r.ap, 5); JGet(p, e, "notamNumber", r.id, 12); JGet(p, e, "startDate", d, 24); NotDate(d, r.fr); JGet(p, e, "endDate", d, 24); NotDate(d, r.to); JGet(p, e, "icaoMessage", m, sizeof(m));
        const char *q = m; while (*q && !(q[0] == 'E' && q[1] == ')' && (q == m || q[-1] == '\n' || q[-1] == ' '))) q++; if (*q) q += 2; else q = m; int k = 0; bool sp = true; { const char *h = m; while (*h && !(h[0] == '\n' && h[1] == 'D' && h[2] == ')')) h++; if (*h) { for (h += 3; h < q - 2 && k < 160; h++) { const char c = *h < ' ' ? ' ' : *h; if (c == ' ') { if (sp) continue; sp = true; } else sp = false; r.txt[k++] = c; } if (!sp) r.txt[k++] = ' '; sp = true; } }   // horario (campo D) antes do texto
        for (; *q && k < (int)sizeof(r.txt) - 1; q++) { if (*q == '\n' && (istarts(q + 1, "F)") || istarts(q + 1, "G)") || istarts(q + 1, "CREATED") || istarts(q + 1, "SOURCE"))) break; const char c = *q < ' ' ? ' ' : *q; if (c == ' ') { if (sp) continue; sp = true; } else sp = false; r.txt[k++] = c; } while (k && r.txt[k - 1] == ' ') k--; r.txt[k] = 0;
        bool ok = NotAp(r.ap) >= 0 && r.id[0] && k > 2 && !hasSub(m, "NOTAMC"); for (int i = 0; i < n && ok; i++) if (scmp(o[i].id, r.id) == 0 && scmp(o[i].ap, r.ap) == 0) ok = false; if (ok) { r.k = NotKey(r.id); n++; } p = e;
    }
    return n;
}
static int NotSort(NotamRec *o, int n) {                             // tira os que ja acabaram; aerodromo pela ordem da lista, mais recentes primeiro
    const int now = NotNow(); int k = 0; for (int i = 0; i < n; i++) { const int t = NotMin(o[i].to); if (t && t < now && !hasSub(o[i].to, "EST")) continue; if (k != i) o[k] = o[i]; k++; }
    static NotamRec t; for (int i = 1; i < k; i++) { t = o[i]; const int a = NotAp(t.ap); int j = i; while (j && (NotAp(o[j - 1].ap) > a || (NotAp(o[j - 1].ap) == a && o[j - 1].k < t.k))) { o[j] = o[j - 1]; j--; } o[j] = t; } return k;
}
static HANDLE NotFile(bool wr) {
    char path[300]; int k = (int)GetModuleFileNameA(0, path, 260); while (k > 0 && path[k - 1] != '\\') k--; const char *rel = "LPPC\\Plugins\\LPFRTools\\notams.txt"; int j = 0; while (rel[j] && k + j < 298) { path[k + j] = rel[j]; j++; } path[k + j] = 0;
    HANDLE h = wr ? CreateFileA(path, 0x40000000, 0, 0, 2, 0x80, 0) : CreateFileA(path, 0x80000000, 1, 0, 3, 0x80, 0); return h == (HANDLE)(long)-1 ? 0 : h;
}
static void NotLoad() {                                              // LPFR|A7325/26|23-DEC-26 0535|UFN|texto   (1.a linha: # quando foi)
    if (g_notIn || !g_not) return; g_notIn = true; HANDLE h = NotFile(false); if (!h) return; char *b = (char *)HeapAlloc(GetProcessHeap(), 0, 420000); DWORD n = 0; if (b) ReadFile(h, b, 419990, &n, 0); CloseHandle(h); if (!b) return; b[n] = 0; int c = 0;
    for (char *p = b; *p && c < NOTMAX;) {
        char *e = p; while (*e && *e != '\r' && *e != '\n') e++; const char z = *e; *e = 0;
        if (*p == '#') { char *q = p + 1; while (*q == ' ') q++; scpy(g_notWhen, q, 24); } else {
            char *f[5]; int k = 0; f[k++] = p; for (char *q = p; *q && k < 5; q++) if (*q == '|') { *q = 0; f[k++] = q + 1; }
            if (k == 5 && NotAp(f[0]) >= 0) { NotamRec &r = g_not[c++]; scpy(r.ap, f[0], 5); scpy(r.id, f[1], 12); scpy(r.fr, f[2], 20); scpy(r.to, f[3], 20); scpy(r.txt, f[4], sizeof(r.txt)); r.k = NotKey(r.id); }
        }
        if (!z) break; p = e + 1; while (*p == '\r' || *p == '\n') p++;
    }
    HeapFree(GetProcessHeap(), 0, b); g_nNot = NotSort(g_not, c); g_notOff = g_nNot > 0;
}
static void NotSave() {
    HANDLE h = NotFile(true); if (!h) return; char *b = (char *)HeapAlloc(GetProcessHeap(), 0, 420000); if (!b) { CloseHandle(h); return; } int n = 0; const auto ad = [&](const char *s) { for (; *s && n < 419000; s++) b[n++] = *s == '|' ? '/' : *s; };
    LFR_SYSTEMTIME s; GetSystemTime(&s); char t[24]; int k = 0; const auto two = [&](int v) { t[k++] = (char)('0' + v / 10 % 10); t[k++] = (char)('0' + v % 10); }; two(s.wDay); t[k++] = '-'; for (int i = 0; i < 3; i++) t[k++] = NMON[s.wMonth * 3 - 3 + i]; t[k++] = '-'; two(s.wYear % 100); t[k++] = ' '; two(s.wHour); two(s.wMinute); t[k++] = 'Z'; t[k] = 0; scpy(g_notWhen, t, 24);
    ad("# "); ad(t); ad("\r\n"); for (int i = 0; i < g_nNot; i++) { const NotamRec &r = g_not[i]; const char *f[5] = { r.ap, r.id, r.fr, r.to, r.txt }; for (int j = 0; j < 5; j++) { if (j) b[n++] = '|'; ad(f[j]); } ad("\r\n"); } DWORD w = 0; WriteFile(h, b, n, &w, 0); CloseHandle(h); HeapFree(GetProcessHeap(), 0, b);
}
static bool NotLive(const NotamRec &r) { const int n = NotNow(), a = NotMin(r.fr), b = NotMin(r.to); return (!a || a <= n) && (!b || b > n); }
static int NotTwy(char o[][8], int max, const char *ap = g_apt) {                            // taxiways de Faro fechadas agora, por NOTAM ("TWY F CLSD DUE TO WIP"), por ordem alfabetica
    int n = 0; for (int i = 0; i < g_nNot; i++) {
        const NotamRec &r = g_not[i]; if (!ieq(r.ap, ap) || !istarts(r.txt, "TWY ") || !NotLive(r)) continue; const char *p = r.txt + 4; char w[8]; int k = 0; while (*p && *p != ' ' && k < 7) w[k++] = upc(*p++); w[k] = 0; while (*p == ' ') p++; if (!k || k > 3 || (!istarts(p, "CLSD") && !istarts(p, "CLOSED"))) continue;
        bool d = false; for (int j = 0; j < n; j++) d = d || scmp(o[j], w) == 0; if (d || n >= max) continue; int j = n++; while (j && scmp(o[j - 1], w) > 0) { scpy(o[j], o[j - 1], 8); j--; } scpy(o[j], w, 8);
    }
    return n;
}
