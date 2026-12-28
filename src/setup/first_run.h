// ======================================================================
//  v197: o que os .bat do pacote faziam, feito pelo plugin ao abrir o EuroScope, so quando falta (nao e preciso correr nada):
//   1. chao de Faro: junta as nossas alteracoes (_LPFR\sector_patch.txt) ao sector original da vACC que esta na pasta do EuroScope e grava o resultado na pasta LPPC, com o nome que o Ground
//      Radar procura (GRpluginMaps.txt). O original nao e mexido. So grava se o resultado bater certo (SHA-256);
//   2. .ese mais recente: zonas sem radar por cima dos aeroportos (_LPFR\avioes_no_chao.txt) e as SID de Faro que faltam (_LPFR\sids_extra.txt). O original fica guardado em _LPFR.
//      Com um ficheiro _LPFR\mostrar_avioes.txt (vazio) esta parte nao se faz;
//   3. ICAO_Airlines.txt: as companhias que faltam (_LPFR\companhias.txt);
//   4. perfis .prf que apontem para um sector que ja nao existe: passam para o mais recente;
//   5. costa do mapa do radar (TopSkyMaps.txt): a do sector deste PC, sem o bocado entre a Ria Formosa e Huelva, que ja vem desenhado como no radar de Faro. So se o pacote a trouxer por fazer.
//  Corre num fio a parte. No fim diz na Message Window o que fez; vale a partir da vez seguinte que se abre o EuroScope.
// ======================================================================
static volatile int g_suEnd = 0, g_suOk = 0, g_suBad = 0;               // bits: 1 chao, 2 .ese, 4 companhias, 8 perfis, 32 costa; g_suBad 16 = falta o sector original da vACC
static void Sha256(const unsigned char *p, DWORD n, char *hex) {
    static const DWORD K[64] = { 0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
        0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2 };
    DWORD h[8] = { 0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19 }, w[64]; unsigned char t[128]; const DWORD full = n / 64, rest = n % 64, tail = rest < 56 ? 1 : 2;
    for (DWORD i = 0; i < 128; i++) t[i] = 0; for (DWORD i = 0; i < rest; i++) t[i] = p[full * 64 + i]; t[rest] = 0x80; { const DWORD e = tail * 64; t[e - 1] = (unsigned char)(n << 3); t[e - 2] = (unsigned char)(n >> 5); t[e - 3] = (unsigned char)(n >> 13); t[e - 4] = (unsigned char)(n >> 21); t[e - 5] = (unsigned char)(n >> 29); }
    const auto R = [](DWORD x, int k) { return (x >> k) | (x << (32 - k)); };
    for (DWORD b = 0; b < full + tail; b++) {
        const unsigned char *q = b < full ? p + b * 64 : t + (b - full) * 64; for (int i = 0; i < 16; i++) w[i] = ((DWORD)q[i * 4] << 24) | ((DWORD)q[i * 4 + 1] << 16) | ((DWORD)q[i * 4 + 2] << 8) | q[i * 4 + 3];
        for (int i = 16; i < 64; i++) { const DWORD x = w[i - 15], y = w[i - 2]; w[i] = w[i - 16] + (R(x, 7) ^ R(x, 18) ^ (x >> 3)) + w[i - 7] + (R(y, 17) ^ R(y, 19) ^ (y >> 10)); }
        DWORD v[8]; for (int i = 0; i < 8; i++) v[i] = h[i];
        for (int i = 0; i < 64; i++) { const DWORD x = v[7] + (R(v[4], 6) ^ R(v[4], 11) ^ R(v[4], 25)) + ((v[4] & v[5]) ^ (~v[4] & v[6])) + K[i] + w[i], y = (R(v[0], 2) ^ R(v[0], 13) ^ R(v[0], 22)) + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2])); v[7] = v[6]; v[6] = v[5]; v[5] = v[4]; v[4] = v[3] + x; v[3] = v[2]; v[2] = v[1]; v[1] = v[0]; v[0] = x + y; }
        for (int i = 0; i < 8; i++) h[i] += v[i];
    }
    for (int i = 0; i < 64; i++) hex[i] = "0123456789ABCDEF"[(h[i / 8] >> (28 - i % 8 * 4)) & 15]; hex[64] = 0;
}
static bool SuPut(const char *rel, const char *b, DWORD n) {            // grava um ficheiro (caminho a partir da pasta do EuroScope)
    char p[400]; SpPath(p, rel); HANDLE h = CreateFileA(p, 0x40000000, 0, 0, 2, 0x80, 0); if (h == (HANDLE)(long)-1 || !h) return false; DWORD w = 0; WriteFile(h, b, n, &w, 0); CloseHandle(h); return w == n;
}
static DWORD SuSize(const char *rel) { char p[400]; SpPath(p, rel); HANDLE h = CreateFileA(p, 0x80000000, 1, 0, 3, 0x80, 0); if (h == (HANDLE)(long)-1 || !h) return 0; const DWORD n = GetFileSize(h, 0); CloseHandle(h); return n == 0xFFFFFFFF ? 0 : n; }
static bool SuHas(const char *rel) { char p[400]; SpPath(p, rel); HANDLE h = CreateFileA(p, 0x80000000, 1, 0, 3, 0x80, 0); if (h == (HANDLE)(long)-1 || !h) return false; CloseHandle(h); return true; }
static bool SuNewest(const char *mask, char *bn) {                      // o LPPC-Package_* mais recente (pelo nome) da pasta do EuroScope
    char p[400]; SpPath(p, mask); static SelFind f; bn[0] = 0; HANDLE h = FindFirstFileA(p, &f); if (h == (HANDLE)(long)-1 || !h) return false; do { if (scmp(f.name, bn) > 0 && slen(f.name) < 90) scpy(bn, f.name, 100); } while (FindNextFileA(h, &f)); FindClose(h); return bn[0] != 0;
}
static char *SuNew(DWORD n) { return (char *)HeapAlloc(GetProcessHeap(), 0, n); }
static const char *SuEol(const char *p) { while (*p && *p != '\n') p++; return p; }
static const char *SuFind(const char *b, const char *s) { for (; *b; b++) { int i = 0; while (s[i] && b[i] == s[i]) i++; if (!s[i]) return b; } return 0; }

// ---------- 1. chao de Faro
struct SuOut { char *b; DWORD n, mx; bool bad; void ch(char c) { if (n < mx) b[n++] = c; else bad = true; } void add(const char *s, DWORD k) { while (k--) ch(*s++); } };
static int SuEsc(const char *s, int n, char *o) { int k = 0; for (int i = 0; i < n; i++) { if (s[i] == '\\' && i + 1 < n && (s[i + 1] == 't' || s[i + 1] == 'r' || s[i + 1] == '\\')) { i++; o[k++] = s[i] == 't' ? '\t' : s[i] == 'r' ? '\r' : '\\'; } else o[k++] = s[i]; } return k; }
static bool SuCo(const char *s, const char *e) {                        // "N037.01.03.679 W007.58.24.265"
    static const char *const F = "Hddd.dd.dd.ddd Hddd.dd.dd.ddd"; for (int i = 0; i < 29; i++) { if (s + i >= e) return false; const char c = s[i]; if (F[i] == 'd' ? c < '0' || c > '9' : F[i] == 'H' ? (i ? c != 'E' && c != 'W' : c != 'N' && c != 'S') : c != F[i]) return false; } return true;
}
static char *SuPatch(const char *s, DWORD sn, const char *p, DWORD dn) {   // aplica as alteracoes. 0 = nao deu
    DWORD nl = 1; for (DWORD i = 0; i < sn; i++) if (s[i] == '\n') nl++; DWORD *L = (DWORD *)SuNew((nl + 1) * 4); if (!L) return 0; L[0] = 0; { DWORD k = 1; for (DWORD i = 0; i < sn; i++) if (s[i] == '\n') L[k++] = i + 1; } L[nl] = sn + 1;
    SuOut o; o.b = SuNew(dn + 64); o.n = 0; o.mx = dn + 1; o.bad = !o.b; static char tx[70000], un[70000];
    for (int ln = 0; !o.bad && *p; ln++) {
        const char *q = SuEol(p), *e = q > p && q[-1] == '\r' ? q - 1 : q; const char *nx = *q ? q + 1 : q; if (ln < 3 || e == p) { p = nx; continue; }
        const char *f[2] = { 0, 0 }; const char *x = p; for (int i = 0; i < 2; i++) { while (x < e && *x != '\t') x++; if (x < e) f[i] = ++x; } const char t = *p; const DWORD a = f[0] ? (DWORD)stoi(f[0]) : 0;
        if (!f[0] || (t != 'L' && a >= nl) || e - p > 69000) { o.bad = true; break; }
        if (t == 'C') { const DWORD c = f[1] ? (DWORD)stoi(f[1]) : 0; if (!f[1] || a + c > nl) { o.bad = true; break; } for (DWORD j = a; j < a + c; j++) { o.add(s + L[j], L[j + 1] - 1 - L[j]); o.ch('\n'); } }
        else if (t == 'R') { o.add(s + L[a], L[a + 1] - 1 - L[a]); o.ch('\n'); }
        else if (t == 'T') {
            const char *v = s + L[a]; const DWORD vn = L[a + 1] - 1 - L[a]; DWORD at = 0; const char *z = f[1];
            while (z && z < e) { const char *ze = z; while (ze < e && *ze != '\t') ze++; const DWORD i1 = (DWORD)stoi(z); while (z < ze && *z != ',') z++; if (z < ze) z++; const DWORD i2 = (DWORD)stoi(z); while (z < ze && *z != ',') z++; if (z < ze) z++; if (i1 < at || i2 < i1 || i2 > vn) { o.bad = true; break; } o.add(v + at, i1 - at); const int k = SuEsc(z, (int)(ze - z), un); o.add(un, k); at = i2; z = ze < e ? ze + 1 : e; }
            if (o.bad) break; o.add(v + at, vn - at); o.ch('\n');
        } else if (t == 'L') {
            const char *ze = f[0]; while (ze < e && *ze != '\t') ze++; const int k = SuEsc(f[0], (int)(ze - f[0]), tx);
            for (int i = 0; i < k; i++) {
                if (tx[i] == '{' && i + 1 < k && tx[i + 1] == '{') {      // {{linha:qual}} = coordenadas que ja estao no sector original
                    int j = i + 2; DWORD r[2] = { 0, 0 }; int c = 0; bool ok = true; for (; j < k && tx[j] != '}'; j++) { if (tx[j] == ':') { if (++c > 1) ok = false; } else if (tx[j] >= '0' && tx[j] <= '9') r[c > 1 ? 1 : c] = r[c > 1 ? 1 : c] * 10 + (tx[j] - '0'); else ok = false; }
                    if (ok && c == 1 && j + 1 < k && tx[j + 1] == '}') { if (r[0] >= nl) { o.bad = true; break; } const char *g = s + L[r[0]], *ge = s + L[r[0] + 1] - 1; int w = -1; for (; g < ge; g++) if (SuCo(g, ge)) { if (++w == (int)r[1]) break; g += 28; } if (g >= ge) { o.bad = true; break; } o.add(g, 29); i = j + 1; continue; }
                }
                o.ch(tx[i]);
            }
            o.ch('\n');
        } else o.bad = true;
        p = nx;
    }
    HeapFree(GetProcessHeap(), 0, L); if (o.bad || o.n != dn + 1) { if (o.b) HeapFree(GetProcessHeap(), 0, o.b); return 0; } o.b[dn] = 0; return o.b;   // sem o ultimo fim de linha
}
static void SuHead(const char *p, int ln, char *sha, DWORD &len) { sha[0] = 0; len = 0; while (ln-- && *p) { p = SuEol(p); if (*p) p++; } while (*p && *p != '\t' && *p != '\n') p++; if (*p != '\t') return; p++; int k = 0; while (k < 64 && *p > ' ') sha[k++] = *p++; sha[k] = 0; if (*p == '\t') len = (DWORD)stoi(p + 1); }
static void SuGround() {
    DWORD n = 0; char *pt = RtRead("LPPC\\_LPFR\\sector_patch.txt", n); if (!pt) return; char sh[65], dh[65], hx[65], nm[160]; DWORD sn, dn; SuHead(pt, 1, sh, sn); SuHead(pt, 2, dh, dn); nm[0] = 0;
    if (istarts(pt, "LPFRPATCH") && sn && dn) {
        DWORD m = 0; char *gm = RtRead("LPPC\\Plugins\\GroundRadar\\GRpluginMaps.txt", m); if (gm) { const char *a = SuFind(gm, "SCTFILEPATH:"); if (a) { const char *e = SuEol(a), *b = e; while (b > a && b[-1] != '\\' && b[-1] != ':') b--; int k = 0; scpy(nm, "LPPC\\", 10); k = 5; while (b < e && *b != '\r' && k < 150) nm[k++] = *b++; nm[k] = 0; } RtFree(gm); }
        if (istarts(nm + 5, "LPPC-Package_") && SuSize(nm) != dn) {
            bool seen = false; for (int d = 0; d < 2 && !seen; d++) {   // o original: na pasta do EuroScope, com o nome que tiver, ou em _LPFR\AIRAC
                const char *dir = d ? "LPPC\\_LPFR\\AIRAC\\" : ""; char ms[80], pa[400]; scpy(ms, dir, 40); scpy(ms + slen(ms), "LPPC-Package_*.sct", 30); SpPath(pa, ms); SelFind f; HANDLE h = FindFirstFileA(pa, &f); if (h == (HANDLE)(long)-1 || !h) continue;
                do {
                    char fr[220]; scpy(fr, dir, 40); scpy(fr + slen(fr), f.name, 150); if (SuSize(fr) != sn) continue; DWORD z = 0; char *s = RtRead(fr, z); if (!s) continue; Sha256((const unsigned char *)s, z, hx);
                    if (z == sn && scmp(hx, sh) == 0) { seen = true; char *r = SuPatch(s, z, pt, dn); bool ok = false; if (r) { Sha256((const unsigned char *)r, dn, hx); ok = scmp(hx, dh) == 0 && SuPut(nm, r, dn); HeapFree(GetProcessHeap(), 0, r); } if (ok) g_suOk |= 1; else g_suBad |= 1; }
                    RtFree(s);
                } while (!seen && FindNextFileA(h, &f)); FindClose(h);
            }
            if (!seen) g_suBad |= 16;
        }
    }
    RtFree(pt);
}

// ---------- 2. .ese: avioes no chao e SID que faltam
static void SuEse() {
    if (SuHas("LPPC\\_LPFR\\mostrar_avioes.txt") || !SuSize("LPPC\\_LPFR\\avioes_no_chao.txt")) return; char bn[100]; if (!SuNewest("LPPC-Package_*.ese", bn)) return; DWORD n = 0, an = 0, dn = 0; char *t = RtRead(bn, n); if (!t) return; t[n] = 0;
    char *add = 0, *sd = 0, *o = 0; if (!SuFind(t, ";LPFR-CHAO-INICIO") && (add = RtRead("LPPC\\_LPFR\\avioes_no_chao.txt", an)) != 0) {
        const char *ft = SuFind(t, "[FREETEXT]"), *ra = SuFind(t, "[RADAR]"), *last = 0; static char nv[4000]; int k = 0; for (const char *p = t; *p; p = *SuEol(p) ? SuEol(p) + 1 : SuEol(p)) if (istarts(p, "SID:LPFR:")) last = p;
        if (!SuFind(t, ";LPFR-SID-INICIO") && last && (sd = RtRead("LPPC\\_LPFR\\sids_extra.txt", dn)) != 0) for (const char *p = sd; *p; p = *SuEol(p) ? SuEol(p) + 1 : SuEol(p)) {
            char w[3][12]; int c = 0; const char *x = p, *e = SuEol(p); while (x < e && c < 3) { while (x < e && (*x == ' ' || *x == '\t')) x++; int m = 0; while (x < e && *x > ' ') { if (m < 11) w[c][m++] = *x; x++; } w[c][m] = 0; if (m) c++; else break; }
            while (x < e && *x <= ' ') x++; if (c != 3 || x < e || slen(w[0]) != 2 || w[0][0] < '0' || w[0][0] > '9' || slen(w[2]) != 5) continue; const int ln = slen(w[1]); const char *base = 0; bool has = false;
            for (const char *l = t; *l && !has; l = *SuEol(l) ? SuEol(l) + 1 : SuEol(l)) {
                if (!istarts(l, "SID:LPFR:") || l[9] != w[0][0] || l[10] != w[0][1] || l[11] != ':') continue; const char *q = l + 12; int i = 0; while (i < ln && q[i] == w[1][i]) i++;
                if (!base && i == ln && q[ln] >= '0' && q[ln] <= '9' && q[ln + 1] >= 'A' && q[ln + 1] <= 'Z' && q[ln + 2] == ':') base = q; const char *z = q; while (*z && *z != ':' && *z != '\n') z++; if (z - q > 6 && z[-6] == 'x') { int j = 0; while (j < 5 && z[j - 5] == w[2][j]) j++; if (j == 5) has = true; }
            }
            if (has || !base || k > 3400) continue; const char *z = SuEol(base); while (z > base && (z[-1] == '\r' || z[-1] == ' ')) z--; const auto put = [&](const char *s, int m) { while (m-- > 0) nv[k++] = *s++; };
            put("SID:LPFR:", 9); put(w[0], 2); put(":", 1); put(base, ln + 2); put("x", 1); put(w[2], 5); put(base + ln + 2, (int)(z - base) - ln - 2); put(" ", 1); put(w[2], 5); put("\r\n", 2);
        }
        if (ft && ra && ra < ft && (o = SuNew(n + an + 4200)) != 0) {
            DWORD q = 0; const auto cp = [&](const char *a, const char *b) { while (a < b) o[q++] = *a++; }; const char *at = t; if (k && last < ft) { const char *e = SuEol(last); if (*e) e++; cp(at, e); const char *m = ";LPFR-SID-INICIO\r\n"; cp(m, m + slen(m)); cp(nv, nv + k); m = ";LPFR-SID-FIM\r\n"; cp(m, m + slen(m)); at = e; }
            cp(at, ft); cp(add, add + an); cp(ft, t + n); char or_[180]; scpy(or_, "LPPC\\_LPFR\\", 20); scpy(or_ + slen(or_), bn, 100); scpy(or_ + slen(or_), ".original", 12); if (!SuSize(or_)) SuPut(or_, t, n); if (SuPut(bn, o, q)) g_suOk |= 2; else g_suBad |= 2;
        }
    }
    if (o) HeapFree(GetProcessHeap(), 0, o); if (add) RtFree(add); if (sd) RtFree(sd); RtFree(t);
}

// ---------- 3. companhias que faltam
static int SuC3(const char *p) { int v = 0; for (int i = 0; i < 3; i++) { if (p[i] < 'A' || p[i] > 'Z') return -1; v = v * 26 + p[i] - 'A'; } return p[3] == '\t' ? v : -1; }
static void SuAir() {
    static const char *const F = "LPPC\\ICAO\\ICAO_Airlines.txt"; DWORD n = 0, cn = 0; char *c = RtRead("LPPC\\_LPFR\\companhias.txt", cn); if (!c) return; char *t = RtRead(F, n); if (!t) { RtFree(c); return; } t[n] = 0; static const char *nw[17576]; for (int i = 0; i < 17576; i++) nw[i] = 0; int ch = 0;
    for (const char *p = c; *p; p = *SuEol(p) ? SuEol(p) + 1 : SuEol(p)) { const int v = SuC3(*p == '=' ? p + 1 : p); if (v >= 0) nw[v] = p; } char *o = SuNew(n + cn + 16); DWORD q = 0; if (o) {
        const auto cp = [&](const char *a, const char *b) { while (a < b) o[q++] = *a++; }; const auto end = [](const char *p) { const char *e = SuEol(p); return e > p && e[-1] == '\r' ? e - 1 : e; };
        for (const char *p = t; *p;) {
            const char *e = end(p), *x = SuEol(p); if (*x) x++; const int v = SuC3(p); const char *w = v >= 0 ? nw[v] : 0;
            if (w && *w == '=') { const char *we = end(++w); bool eq = we - w == e - p; for (const char *a = p, *b = w; eq && a < e; a++, b++) eq = *a == *b; if (!eq) { cp(w, we); ch++; } else cp(p, e); } else cp(p, e); if (v >= 0) nw[v] = 0; cp(e, x); p = x;
        }
        if (q && o[q - 1] != '\n') { o[q++] = '\r'; o[q++] = '\n'; } for (int i = 0; i < 17576; i++) if (nw[i]) { const char *w = nw[i]; if (*w == '=') w++; cp(w, end(w)); o[q++] = '\r'; o[q++] = '\n'; ch++; }
        if (ch) { if (SuPut(F, o, q)) g_suOk |= 4; else g_suBad |= 4; } HeapFree(GetProcessHeap(), 0, o);
    }
    RtFree(t); RtFree(c);
}

// ---------- 4. perfis com um sector que ja nao existe
static void SuPrf() {
    static const char *const N[3] = { "LPPC ACS.prf", "LPPC APS.prf", "LPPC_CTR.prf" }; char bn[100]; if (!SuNewest("LPPC-Package_*.sct", bn)) return; { char es[100]; scpy(es, bn, 100); const int k = slen(es); scpy(es + k - 3, "ese", 4); if (!SuSize(es)) return; }
    for (int i = 0; i < 3; i++) {
        DWORD n = 0; char *t = RtRead(N[i], n); if (!t) continue; const char *a = SuFind(t, "\tsector\t"); if (a) {
            a += 8; const char *e = a; while (*e && *e != '\r' && *e != '\n') e++; char nm[160]; int k = 0; const char *b = a; while (b < e && *b == '\\') b++; while (b < e && k < 158) nm[k++] = *b++; nm[k] = 0;
            if (istarts(nm, "LPPC-Package_") && !SuSize(nm)) { char *o = SuNew(n + 200); if (o) { DWORD q = 0; const char *p = t; while (p < a) o[q++] = *p++; o[q++] = '\\'; for (k = 0; bn[k]; k++) o[q++] = bn[k]; p = e; while (p < t + n) o[q++] = *p++; if (SuPut(N[i], o, q)) g_suOk |= 8; else g_suBad |= 8; HeapFree(GetProcessHeap(), 0, o); } }
        }
        RtFree(t);
    }
}
// ---------- 5. costa do mapa do radar
static int SuPair(const char *p, const char *e, char *o) {              // "N037.. W008.." -> "N037..:W008.."; devolve quantas letras leu (0 = nao e)
    const char *q = p; int k = 0; for (int i = 0; i < 2; i++) { if (i) { if (q >= e || (*q != ' ' && *q != '\t')) return 0; while (q < e && (*q == ' ' || *q == '\t')) q++; o[k++] = ':'; } if (q >= e || (i ? *q != 'E' && *q != 'W' : *q != 'N' && *q != 'S')) return 0; o[k++] = *q++; int d = 0; while (q < e && k < 38 && ((*q >= '0' && *q <= '9') || *q == '.')) { if (*q == '.') d++; o[k++] = *q++; } if (d != 3) return 0; } o[k] = 0; return (int)(q - p);
}
static double SuDeg(const char *s) { double v[4] = { 0, 0, 0, 0 }, f = 0.1; int i = 0; const char c = *s++; for (; *s && *s != ':'; s++) { if (*s == '.') { i++; continue; } if (i < 3) v[i] = v[i] * 10 + (*s - '0'); else { v[3] += (*s - '0') * f; f *= 0.1; } } const double d = v[0] + v[1] / 60 + (v[2] + v[3]) / 3600; return c == 'S' || c == 'W' ? -d : d; }
static void SuCoast() {
    static const char *const F = "LPPC\\Plugins\\topsky\\TopSkyMaps.txt"; DWORD n = 0, m = 0; char *t = RtRead(F, n); if (!t) return; t[n] = 0; const char *a = SuFind(t, "// LPFR-COSTA-INICIO"), *z = a ? SuFind(a, "// LPFR-COSTA-FIM") : 0; char bn[100], *s = 0, *o = 0;
    if (z) { a = SuEol(a) + 1; const char *q = a; while (q < z && !istarts(q, "SCTDATA:")) { q = SuEol(q); if (*q) q++; } if (q < z && SuNewest("LPPC-Package_*.sct", bn) && (s = RtRead(bn, m)) != 0) { s[m] = 0; o = SuNew(n + 1500000); } }
    if (o) {
        const char *p = SuFind(s, "\nLP Landmark Continental Coastline"); static char pt[300][40]; int c = 0, seg = 0, seen = 0; DWORD q = 0; bool skip = false, bad = false; for (const char *x = t; x < a; x++) o[q++] = *x; const DWORD q0 = q;
        const auto out = [&](const char *x) { while (*x && q < q0 + 1400000) o[q++] = *x++; }; const auto flush = [&]() { if (c > 1) { for (int i = 0; i < c; i++) { out("COORD:"); out(pt[i]); out("\n"); } out("COORDLINE\n"); } };
        if (p) for (p++; *p;) {
            const char *e = SuEol(p); if (seg && e > p && *p != ' ' && *p != '\r') break; char w[2][40]; int k = 0; for (const char *x = p; x < e && k < 2;) { const int l = SuPair(x, e, w[k]); if (l) { k++; x += l; } else x++; } p = *e ? e + 1 : e; if (k < 2) continue; seg++;
            const char *lo = w[0]; while (*lo != ':') lo++; const double la = SuDeg(w[0]), ln = SuDeg(lo + 1); if (absd(la - 37.0331) < 0.0015 && absd(ln + 8.0408) < 0.0015) { skip = true; seen++; } if (absd(la - 37.1351) < 0.0015 && absd(ln + 6.8342) < 0.0015) { skip = false; seen++; }
            if (skip || !c || scmp(pt[c - 1], w[0]) != 0) { flush(); c = 0; if (skip) continue; scpy(pt[c++], w[0], 40); }
            if (c == 300) { flush(); scpy(pt[0], pt[299], 40); c = 1; } scpy(pt[c++], w[1], 40);
        }
        flush(); bad = seen != 2 || seg < 500 || q >= q0 + 1400000; for (const char *x = z; x < t + n; x++) o[q++] = *x; if (!bad) { if (SuPut(F, o, q)) g_suOk |= 32; else g_suBad |= 32; } HeapFree(GetProcessHeap(), 0, o);
    }
    if (s) RtFree(s); RtFree(t);
}
#include "setup/lpfr_tma.h"
#include "setup/rename.h"
static DWORD WINAPI SuThread(void *mod) { SuGround(); SuEse(); SuTma(); SuAir(); SuPrf(); SuCoast(); g_suEnd = 1; if (mod) FreeLibraryAndExitThread((HINSTANCE)mod, 0); return 0; }
static DWORD WINAPI SuThreadT(void *mod) { SuTma(); g_suEnd = 1; if (mod) FreeLibraryAndExitThread((HINSTANCE)mod, 0); return 0; }   // so a posicao LPFR_U_APP (LPFR-TMA.dll)
static void SuStartT() { static bool on = false; if (on) return; on = true; HINSTANCE mod = 0; GetModuleHandleExA(4, (const char *)&SuThreadT, &mod); HANDLE t = CreateThread(0, 0, SuThreadT, mod, 0, 0); if (t) CloseHandle(t); }
static void SuStart() { HINSTANCE mod = 0; GetModuleHandleExA(4, (const char *)&SuThread, &mod); HANDLE t = CreateThread(0, 0, SuThread, mod, 0, 0); if (t) CloseHandle(t); }
static void SuTick(CPlugIn *pl) {
    if (g_suEnd != 1) return; g_suEnd = 2; const int ok = g_suOk, bad = g_suBad; if (ok) {
        char t[200]; int k = 0; const auto put = [&](const char *s) { while (*s && k < 198) t[k++] = *s++; t[k] = 0; }; put("Ready:"); if (ok & 1) put(" Faro ground map,"); if (ok & 2) put(" sector file (aircraft on the ground, SIDs),"); if (ok & 4) put(" airline names,"); if (ok & 8) put(" profiles,"); if (ok & 32) put(" coastline,"); if (ok & 64) put(" LPFR_U_APP position,"); if (ok & 128) put(" new name (LPPC Tools),"); k--; put(". Close and open EuroScope once to use it.");
        LfrSay(pl, "Message", LFR_NAME, t, true, true, true, false, false);
    }
    if (bad & 16) LfrSay(pl, "Message", LFR_NAME, "Faro ground map not created: install the latest LPPC package from the vACC first (the original sector file is needed), then open EuroScope again.", true, true, true, false, false);
    if (bad == 64) LfrSay(pl, "Message", LFR_NAME, "LPFR_U_APP position not added yet (no permission). Close EuroScope, right click on it > Run as administrator, wait for \"Ready\", close it and open it normally.", true, true, true, false, false);
    else if (bad & 239) LfrSay(pl, "Message", LFR_NAME, "Could not write in the EuroScope folder (no permission). See LEIA-ME.txt, SEM PERMISSAO.", true, true, true, false, false);
}
