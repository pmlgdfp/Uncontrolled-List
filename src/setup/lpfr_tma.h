// ======================================================================
//  v205: posicao LPFR_U_APP, Faro TMA (119.130, FL110 a FL240). Ve o mesmo que LPFR_APP; so muda a frequencia, o nome e os niveis. Com ela ligada, LPFR_APP fica ate ao FL100; sem ela, LPFR_APP tem tudo, como antes.
//  O .ese da vACC nao a tem. Junta-se aqui, no ficheiro que cada um ja tem: a posicao, os setores divididos no FL105 (como o Porto: PRAPP em baixo, PRTMA em cima) e as linhas de fronteira.
//  Codigos: LPFR_APP = FRAPP, LPFR_U_APP = FRTMA (no Porto: PRAPP e PRTMA).
//  v215: ate aqui o indicativo era LPFR_TMA; os mapas da rede so conhecem os que acabam em APP, TWR, GND... Os ficheiros que ainda o tenham mudam para LPFR_U_APP.
//  Depois: lista das frequencias, perfis de ligacao, CPDLC (LPYU) e os mapas do TopSky que so apareciam com LPFR_APP.
// ======================================================================
static const char *const TM_S[3][3] = { { "LPPC\xB7TMAFR\xB7" "000\xB7" "245", "LPPC\xB7TMAFR\xB7" "000\xB7" "105", "LPPC\xB7TMAFR\xB7" "105\xB7" "245" }, { "LPPC\xB7" "DELFAR\xB7" "095\xB7" "245", "LPPC\xB7" "DELFAR\xB7" "095\xB7" "105", "LPPC\xB7" "DELFAR\xB7" "105\xB7" "245" },
    { "LPPC\xB7" "DELFAR BEJS\xB7" "075\xB7" "245", "LPPC\xB7" "DELFAR BEJS\xB7" "075\xB7" "105", "LPPC\xB7" "DELFAR BEJS\xB7" "105\xB7" "245" } };
static const char *const TM_L = "LPFR_U_APP:Faro TMA:119.130:FRTMA:U:LPFR:APP:";      // como LPPR_U_APP:Porto Control:120.430:PRTMA:U:LPPR:APP:
struct TmOut { char *b; DWORD n; void cp(const char *a, const char *e) { while (a < e) b[n++] = *a++; } void s(const char *a) { while (*a) b[n++] = *a++; } };
static int TmAt(const char *p, const char *e) { for (int i = 0; i < 3; i++) { const int k = slen(TM_S[i][0]); if (p + k <= e) { int j = 0; while (j < k && p[j] == TM_S[i][0][j]) j++; if (j == k) return i; } } return -1; }
static bool TmHas(const char *p, const char *e) { for (; p < e; p++) if (TmAt(p, e) >= 0) return true; return false; }
static void TmPut(TmOut &o, const char *p, const char *e, int k, const char *own) {   // uma linha: k = 1 parte de baixo, 2 parte de cima, 0 = nomes como estao; own = o que fica em vez de FRTMA
    while (p < e) { const int i = k ? TmAt(p, e) : -1; if (i >= 0) { o.s(TM_S[i][k]); p += slen(TM_S[i][0]); } else if (own && istarts(p, "FRTMA")) { o.s(own); p += 5; } else o.b[o.n++] = *p++; }
}
static const char *TmNx(const char *p) { p = SuEol(p); return *p ? p + 1 : p; }
#ifdef TMA_EXE
static const bool g_std = true; static void TmKeep(const char *) {}   // o programa LPFR-TMA.exe guarda a copia no SuPut dele
#else
static void TmKeep(const char *f) {                                     // v209: so na parte LPFR-TMA.dll: guarda uma copia ao lado do ficheiro, antes de o mudar
    if (g_std) return; char o[430], p[440]; const char *q = f; char in[400]; if (f[0] && f[1] != ':') { SpPath(in, f); q = in; } q = MPath(q, o); const int k = MCpy(p, q, 410); MCpy(p + k, ".before_LPFR_TMA", 20); if (!MIs(p)) CopyFileA(q, p, 1);
}
#endif
static void TmClean(const char *f);
static bool TmEse(char *bn) {                                           // devolve true se o .ese em uso tem a posicao
    static const char *const UP = "FRTMA:FRAPP", *const LO = "FRAPP"; if (!SuNewest("LPPC-Package_*.ese", bn)) return false; DWORD n = 0; char *t = RtRead(bn, n); if (!t) return false; t[n] = 0; if (SuFind(t, ";LPFR-TMA")) { RtFree(t); TmClean(bn); return true; }
    TmOut o; o.n = 0; o.b = SuNew(n + 40000); int seen = 0; bool ok = false; if (o.b) {
        for (const char *p = t; *p;) {
            const char *x = TmNx(p), *e = x; while (e > p && (e[-1] == '\n' || e[-1] == '\r')) e--;
            if (o.n + (DWORD)(t + n - p) + 9000 > n + 40000) { seen = 0; break; }
            if (istarts(p, "LPFR_APP:") && SuFind(p, ":FRTMA:") && SuFind(p, ":FRTMA:") < e) {
                TmPut(o, p, x, 0, LO); o.s(";LPFR-TMA: posicao LPFR_U_APP (119.130, FL110-FL240)\r\n"); const char *q = p; for (int c = 0; q < e && c < 7; q++) if (*q == ':') c++;
                o.s(TM_L); o.cp(q, x); seen |= 1; p = x; continue;
            }
            if (istarts(p, "SECTOR:")) {
                const char *z = x; while (*z && *z != '\r' && *z != '\n' && !istarts(z, "SECTOR:")) z = TmNx(z); const int s = TmAt(p + 7, e); const bool bej = istarts(p + 7, "LPPC\xB7" "DELFAR BEJN\xB7" "105\xB7" "245:");
                if (s >= 0) {
                    const char *lim = p + 7 + slen(TM_S[s][0]) + 1, *m = lim; while (m < e && *m != ':') m++; const char *h = m + 1; while (h < e && *h >= '0' && *h <= '9') h++;
                    for (int k = 1; k < 3; k++) { o.s("SECTOR:"); o.s(TM_S[s][k]); o.s(":"); if (k == 1) o.cp(lim, m); else o.s("10500"); o.s(":"); if (k == 1) o.s("10500"); else o.cp(m + 1, h); o.cp(e, x); for (const char *q = x; q < z; q = TmNx(q)) TmPut(o, q, TmNx(q), k, istarts(q, "OWNER:") ? k == 1 ? LO : UP : 0); if (k == 1) o.cp(e, x); }
                    seen |= 2;
                } else for (const char *q = p; q < z; q = TmNx(q)) { const bool ow = istarts(q, "OWNER:"); if (q > p && TmHas(q, TmNx(q))) { TmPut(o, q, TmNx(q), 1, 0); TmPut(o, q, TmNx(q), 2, 0); } else TmPut(o, q, TmNx(q), 0, ow ? bej ? UP : LO : 0); }
                if (bej) seen |= 4; p = z; continue;
            }
            const bool cx = istarts(p, "COPX:") || istarts(p, "FIR_COPX:");
            if ((cx || istarts(p, "DISPLAY:") || istarts(p, "DISPLAY_SECTORLINE:")) && TmHas(p, e)) {
                if (!cx) { TmPut(o, p, x, 1, 0); TmPut(o, p, x, 2, 0); } else {
                    int c = 0, lv = 0; bool ctr = false; for (const char *q = p; q < e; q++) { if (*q == ':') { c++; if ((c == 8 || c == 9) && q[1] >= '0' && q[1] <= '9') { const int v = stoi(q + 1); if (v > lv) lv = v; } } else if (istarts(q, "CTRFR")) ctr = true; }
                    const bool low = ctr || (lv && lv < 10500); TmPut(o, p, x, low ? 1 : 2, 0);
                    if (istarts(p, "COPX:LPFR:") && SuFind(p, "\xB7" "CENL\xB7") && SuFind(p, "\xB7" "CENL\xB7") < e) { o.s("COPX:LPFR:*:*:*:*:"); o.s(TM_S[0][1]); o.s(":"); o.s(TM_S[0][2]); o.s(":10000:*:TMAFR"); o.cp(e, x); o.s("COPX:*:*:*:LPFR:*:"); o.s(TM_S[0][2]); o.s(":"); o.s(TM_S[0][1]); o.s(":*:11000:APPFR"); o.cp(e, x); seen |= 8; }
                } p = x; continue;
            }
            o.cp(p, x); p = x;
        }
        if (seen == 15) { char or_[180]; scpy(or_, "LPPC\\_LPFR\\", 20); scpy(or_ + slen(or_), bn, 100); scpy(or_ + slen(or_), ".antes_TMA", 12); if (g_std) { if (!SuSize(or_)) SuPut(or_, t, n); } else TmKeep(bn); ok = SuPut(bn, o.b, o.n); if (ok) g_suOk |= 64; else g_suBad |= 64; }
        HeapFree(GetProcessHeap(), 0, o.b);
    }
    RtFree(t); return ok;
}
static void TmFile(const char *f, int what) {                           // 0 frequencias, 1 perfis de ligacao, 2 CPDLC, 3 mapas do TopSky, 4 definicoes locais do TopSky
    TmClean(f); DWORD n = 0; char *t = RtRead(f, n); if (!t) return; t[n] = 0; TmOut o; o.n = 0; o.b = SuNew(n + 6000); bool ch = false; const char *const nl = SuFind(t, "\r\n") ? "\r\n" : "\n"; const auto ln = [&](const char *s) { o.s(s); o.s(nl); };
    static const char *const CS[1] = { "LPFR_U_APP" }; const bool has = what < 3 ? SuFind(t, what == 2 ? "LOGIN:LPYU:" : "LPFR_U_APP") != 0 : what == 4 && SuFind(t, "[LPFR_U_APP]") != 0;
    if (o.b && !has) for (const char *p = t; *p;) {
        const char *x = TmNx(p);
        if (what == 0 && istarts(p, "AG:LPFR_APP")) { o.cp(p, x); for (const char *c : CS) { o.s("AG:"); o.s(c); o.s(" Faro TMA:119.130:novoice:"); ln(c); } ch = true; p = x; continue; }
        if (what == 1 && istarts(p, "PROFILE:LPFR_APP:")) {
            const char *z = x; while (*z && !istarts(z, "PROFILE:") && !istarts(z, "END")) z = TmNx(z); o.cp(p, z); for (const char *c : CS) { o.s("PROFILE:"); o.s(c); o.cp(p + 16, x); ln("ATIS2:Faro TMA - CPDLC LOGON LPYU."); for (const char *q = x; q < z; q = TmNx(q)) if (istarts(q, "ATIS3:") || istarts(q, "ATIS4:")) o.cp(q, TmNx(q)); } ch = true; p = z; continue; }
        if (what == 2 && istarts(p, "LOGIN:LPYF:")) { TmPut(o, p, x, 0, "FRAPP"); ln("LOGIN:LPYU:FARO TMA:FRTMA"); ch = true; p = x; continue; }
        if (what == 3 && istarts(p, "AND_ACTIVE:ID:FRTMA:")) { o.s("AND_ACTIVE:ID:FRTMA,FRAPP:"); o.cp(p + 20, x); ch = true; p = x; continue; }
        if (what == 4 && istarts(p, "[LPFR_APP]")) { const char *z = x; while (*z && *z != '[' && *z != '{') z = TmNx(z); o.cp(p, z); for (const char *c : CS) { o.s("["); o.s(c); ln("]"); for (const char *q = x; q < z; q = TmNx(q)) if (*q > ' ' && *q != '/') o.cp(q, TmNx(q)); } ch = true; p = z; continue; }
        o.cp(p, x); p = x;
    }
    if (ch) { TmKeep(f); if (SuPut(f, o.b, o.n)) g_suOk |= 64; else g_suBad |= 64; } if (o.b) HeapFree(GetProcessHeap(), 0, o.b); RtFree(t);
}
static bool g_tmUp = false;                                             // o ficheiro ja tinha a posicao: a copia guardada continua a ser a do original
static void TmClean(const char *f) {                                    // os nomes de antes: LPFR_TMA (ate a v214) passa a LPFR_U_APP; as versoes 205 a 207 tinham os dois, e Faro Control em vez de Faro TMA
    DWORD n = 0; char *t = RtRead(f, n); if (!t) return; t[n] = 0; TmOut o; o.n = 0; bool ch = false; const bool tma = SuFind(t, "LPFR_TMA") != 0, two = tma && SuFind(t, "LPFR_U_APP"), old = SuFind(t, "FRTMU") || SuFind(t, "Faro Control:119.130") || SuFind(t, "Faro Control - CPDLC LOGON LPYU") || SuFind(t, "LPYU:FARO CTL"); o.b = tma || old ? SuNew(n + 4000) : 0;
    if (o.b) {
        static const char *const R[][2] = { { "LPFR_TMA:Faro TMA:119.130:FRTMA::LPFR:TMA:", TM_L }, { "LPFR_TMA:Faro Control:119.130:FRTMA::LPFR:TMA:", TM_L }, { "LPFR_TMA", "LPFR_U_APP" }, { ":FRTMU", "" }, { ",FRTMU", "" }, { "; LPFR_U_APP e a mesma, com indicativo de APP", "" }, { "Faro Control:119.130", "Faro TMA:119.130" }, { "Faro Control - CPDLC LOGON LPYU", "Faro TMA - CPDLC LOGON LPYU" }, { "LOGIN:LPYU:FARO CTL:FRTMA", "LOGIN:LPYU:FARO TMA:FRTMA" } }; enum { NR = 9 }; bool skip = false;
        for (const char *p = t; *p && o.n < n + 3900;) {
            const char *x = TmNx(p); if (istarts(p, "PROFILE:") || istarts(p, "END") || *p == '[' || *p == '{') skip = two && (istarts(p, "PROFILE:LPFR_U_APP:") || istarts(p, "[LPFR_U_APP]"));
            if (!skip && !(two && (istarts(p, "LPFR_U_APP:") || istarts(p, "AG:LPFR_U_APP"))) && !istarts(p, "LOGIN:LPYU:FARO CTL:FRTMU")) while (p < x) { int k = 0; while (k < NR && !istarts(p, R[k][0])) k++; if (k < NR) { o.s(R[k][1]); p += slen(R[k][0]); ch = true; } else o.b[o.n++] = *p++; } else ch = true;
            p = x;
        }
        if (ch) { g_tmUp = true; if (SuPut(f, o.b, o.n)) g_suOk |= 64; else g_suBad |= 64; g_tmUp = false; } HeapFree(GetProcessHeap(), 0, o.b);
    }
    RtFree(t);
}
static void SuTma() { char bn[100]; if (!TmEse(bn)) return; TmFile("LPPC\\Settings\\VoiceChannels.txt", 0); TmFile("LPPC\\Settings\\Settings.txt", 1); TmFile("LPPC\\Plugins\\topsky\\TopSkyCPDLC.txt", 2); TmFile("LPPC\\Plugins\\topsky\\TopSkyMaps.txt", 3); TmFile("LPPC\\Plugins\\topsky\\TopSkySettingsLocal.txt", 4); }
