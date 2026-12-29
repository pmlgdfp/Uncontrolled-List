// ======================================================================
//  v174: dados para as janelas a parte (LPPC\_LPFR\Janelas): RWY Manager, listas e ecra do APP
//  dados.js: de 5 em 5 s (e logo que a pista ativa muda), a pista ativa, stands, SID, STAR, CTOT e squawk dos voos de Faro. mapa.js: os mapas e as restricoes ligadas, quando mudam.
//  So se a pasta existir. Os mapas sao lidos dos ficheiros deste PC; mapa.js nao vai no pacote.
// ======================================================================
static char *g_exB = 0; static int g_exN = 0; enum { EX_MAX = 3000000 };
static void ExS(const char *s) { while (s && *s && g_exN < EX_MAX - 4) { if (*s == '\'' || *s == '\\' || (unsigned char)*s < 32) { s++; continue; } g_exB[g_exN++] = *s++; } }
static void ExI(int v) { char t[16]; if (v < 0) { ExS("-"); v = -v; } itos(v, t); ExS(t); }
static void ExD(double v) { if (v < 0) { ExS("-"); v = -v; } int i = (int)v, f = (int)((v - i) * 10000 + 0.5); if (f > 9999) { f = 0; i++; } ExI(i); ExS("."); char t[6]; for (int k = 3; k >= 0; k--) { t[k] = (char)('0' + f % 10); f /= 10; } t[4] = 0; ExS(t); }
static bool ExOut(const char *name, int dirs = 2) {
    bool ok = false;                                               // na pasta das janelas de Faro e na das aplicacoes (.exe), as que existirem
    for (int i = 0; i < dirs; i++) {
        char path[420]; int j; if (i) { j = (int)GetEnvironmentVariableA("LOCALAPPDATA", path, 300); if (j < 3 || j > 290) continue; } else { j = (int)GetModuleFileNameA(0, path, 260); while (j > 0 && path[j - 1] != '\\') j--; }
        for (const char *r = i ? "\\RadarTools\\" : "LPPC\\_LPFR\\Janelas\\"; *r; r++) path[j++] = *r; for (const char *r = name; *r; r++) path[j++] = *r; path[j] = 0;
        HANDLE h = CreateFileA(path, 0x40000000, 1, 0, 2, 0x80, 0); if (h == (HANDLE)(long)-1 || !h) continue;
        DWORD w = 0; WriteFile(h, g_exB, g_exN, &w, 0); CloseHandle(h); ok = true;
    }
    return ok;
}
static void ExQ(const char *s) { ExS("\""); for (; s && *s; s++) if (*s != '"') { char c[2] = { *s, 0 }; ExS(c); } ExS("\""); }
static void ExCol(COLORREF c) { ExI((int)(((c & 255) << 16) | (c & 0xff00) | ((c >> 16) & 255))); }
static bool ExIn(double a, double o) { return a > 35.4 && a < 43.6 && o > -12.6 && o < -5.2; }
// SIDs do sector deste PC (LPPC-Package_*.ese), para as janelas mostrarem a SID certa dos voos que o EuroScope ainda nao conhece: "LPFR 28 EVURA3V EVURA|..." (aeroporto, pista, SID, ultimo ponto)
static void ExSids() {
    static char *t = 0; static int n = 0; static char la[5] = ""; if (t && !ieq(la, g_apt)) { HeapFree(GetProcessHeap(), 0, t); t = 0; n = 0; }
    if (!t) {
        t = (char *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, 16384); if (!t) return; scpy(la, g_apt, 5); char ks[12] = "STAR:XXXX:", kd[12] = "SID:XXXX:"; for (int i = 0; i < 4; i++) ks[5 + i] = kd[4 + i] = g_apt[i]; char path[560]; int k = (int)GetModuleFileNameA(0, path, 260); while (k > 0 && path[k - 1] != '\\') k--; const char *m = "LPPC-Package_*.ese"; for (int i = 0; (path[k + i] = m[i]) != 0; i++) {}
        static SelFind f; char bn[128]; bn[0] = 0; HANDLE h = FindFirstFileA(path, &f); if (h != (HANDLE)(long)-1 && h) { do { if (scmp(f.name, bn) > 0) scpy(bn, f.name, 128); } while (FindNextFileA(h, &f)); FindClose(h); }
        char *b = bn[0] ? TmRead(bn) : 0; if (b) {
            for (const char *p = b; *p && n < 16200; p = TmNext(p)) {
                const bool star = TmKey(p, ks); if (!star && !g_std && !TmKey(p, kd)) continue; if (!star && g_std && (!TmKey(p, "SID:LP") || p[8] != ':' || !((p[6] == 'F' && p[7] == 'R') || (p[6] == 'P' && (p[7] == 'T' || p[7] == 'R')) || (p[6] == 'M' && p[7] == 'A')))) continue;
                if (star) { char rw[8], nm[28]; TmFld(p, 2, rw, 6); TmFld(p, 3, nm, 26); bool x = false; for (const char *q = nm; *q; q++) if (*q == 'x') x = true; if (x) continue; for (const char *q = g_apt; *q; q++) t[n++] = *q; t[n++] = ' '; for (const char *q = rw; *q; q++) t[n++] = *q; t[n++] = ' '; for (const char *q = nm; *q; q++) t[n++] = *q; for (const char *q = " - S|"; *q; q++) t[n++] = *q; continue; }
                char rw[8], nm[28]; TmFld(p, 2, rw, 6); TmFld(p, 3, nm, 26); const char *e = TmEol(p), *z = e; while (z > p && (z[-1] == '\r' || z[-1] == ' ')) z--; const char *y = z; while (y > p && y[-1] != ' ' && y[-1] != ':') y--; if (z - y < 2 || z - y > 6) continue;
                for (int i = 4; i < 8; i++) t[n++] = p[i]; t[n++] = ' '; for (const char *q = rw; *q; q++) t[n++] = *q; t[n++] = ' '; for (const char *q = ProcBase(nm); *q; q++) t[n++] = *q; t[n++] = ' '; while (y < z) t[n++] = *y++; t[n++] = '|';
            }
            RtFree(b);
        }
    }
    ExS("window.SIDS=\""); ExS(t); ExS("\";");
}
static void ExMap() {
    g_exN = 0; ExS("window.MAPA={");
    for (int top = 0; top < 2; top++) {                             // l = por baixo das zonas, u = por cima
    ExS(top ? "u:[" : "l:["); float la = 999, lo = 999; COLORREF c = 0; int st = -1, w = -1; float z = -1; bool open = false;
    for (int i = 0; i < g_nTm; i++) {
        const TmIt &t = g_tm[i]; if (t.k != 1 || (t.map >= 0 && g_tmM[t.map].top) != (top == 1) || (t.map >= 0 && !g_tmM[t.map].on && !g_tmM[t.map].ex) || t.st == 9 || (!ExIn(t.a, t.o) && !ExIn(t.a2, t.o2))) continue; if (t.a == t.a2 && t.o == t.o2) continue;
        if (!open || c != t.c || st != t.st || w != t.w || z != t.z) { if (open) ExS("]],"); ExS("["); ExCol(t.c); ExS(","); ExI(t.w); ExS(","); ExI(t.st); ExS(","); ExI((int)(t.z * 10)); ExS(",["); c = t.c; st = t.st; w = t.w; z = t.z; la = 999; open = true; }
        else if (la != t.a || lo != t.o) ExS(",0,");
        else ExS(",");
        if (la != t.a || lo != t.o) { ExD(t.a); ExS(","); ExD(t.o); ExS(","); }
        ExD(t.a2); ExS(","); ExD(t.o2); la = t.a2; lo = t.o2;
    }
    if (open) ExS("]]"); ExS("],");
    }
    ExS("t:["); bool f = false;
    for (int i = 0; i < g_nTm; i++) {
        const TmIt &t = g_tm[i]; if ((t.k != 3 && t.k != 2) || (t.map >= 0 && !g_tmM[t.map].on && !g_tmM[t.map].ex) || !ExIn(t.a, t.o)) continue; if (t.k == 3 && !g_tmTxt) continue;
        if (f) ExS(","); f = true; ExS("["); ExD(t.a); ExS(","); ExD(t.o); ExS(","); ExCol(t.c); ExS(","); ExI((int)(t.z * 10)); ExS(",");
        if (t.k == 2) ExQ(g_tmS[t.tx].n); else { char s[44]; int k = 0; for (const char *q = g_tmTxt + t.tx; k < t.n && k < 43; k++) s[k] = q[k]; s[k] = 0; ExQ(s); } ExS(t.k == 2 ? ",1]" : ",0]");
    }
    ExS("],a:["); f = false;
    for (int i = 0; i < g_nTa; i++) {
        const TaArea &a = g_ta[i]; if ((!a.act && !a.pre) || a.np < 3) continue; if (f) ExS(","); f = true; ExS("["); ExQ(a.n); ExS(","); ExI(a.act ? 1 : 0); ExS(","); ExI(a.fill ? 1 : 0); ExS(",");
        if (a.la > 900) ExS("0,0"); else { ExD(a.la); ExS(","); ExD(a.lo); } ExS(","); ExI(a.lo1); ExS(","); ExI(a.hi1); ExS(",["); for (int j = 0; j < a.np; j++) { if (j) ExS(","); ExD(g_tmP[a.p0 + j][0]); ExS(","); ExD(g_tmP[a.p0 + j][1]); } ExS("],"); ExCol(TaCol(a)); ExS("]");
    }
    ExS("]};"); ExSids(); ExOut("mapa.js", 1);
}
static int ExRwy(CPlugIn *pl) {                                    // pista ativa de Faro no EuroScope: 10, 28 ou 0 (primeiro a das chegadas)
    int dep = 0;
    for (CSectorElement e = pl->SectorFileElementSelectFirst(SECTOR_ELEMENT_RUNWAY); e.IsValid(); e = pl->SectorFileElementSelectNext(e, SECTOR_ELEMENT_RUNWAY)) {
        const char *a = e.GetAirportName(); if (!a || upc(a[0]) != 'L' || upc(a[1]) != 'P' || upc(a[2]) != 'F' || upc(a[3]) != 'R') continue;
        for (int i = 0; i < 2; i++) { const char *n = e.GetRunwayName(i); if (!n) continue; while (*n == ' ') n++; const int r = *n == '1' ? 10 : *n == '2' ? 28 : 0; if (!r) continue; if (e.IsElementActive(false, i)) return r; if (e.IsElementActive(true, i)) dep = r; }
    }
    return dep;
}
static void ExRwN(CPlugIn *pl, char *o) {                          // a mesma pista pelo nome, em qualquer aeroporto (25L, 07...)
    o[0] = 0; if (g_faro) { const int r = ExRwy(pl); if (r) itos(r, o); return; }
    for (CSectorElement e = pl->SectorFileElementSelectFirst(SECTOR_ELEMENT_RUNWAY); e.IsValid(); e = pl->SectorFileElementSelectNext(e, SECTOR_ELEMENT_RUNWAY)) {
        const char *a = e.GetAirportName(); if (!a || !istarts(a, g_apt)) continue;
        for (int i = 0; i < 2; i++) { const char *n = e.GetRunwayName(i); if (!n) continue; while (*n == ' ') n++; const bool ar = e.IsElementActive(false, i); if (!ar && (o[0] || !e.IsElementActive(true, i))) continue; int k = 0; for (; n[k] && n[k] != ' ' && k < 3; k++) o[k] = upc(n[k]); o[k] = 0; if (ar) return; }
    }
}
static char g_qd[8][5], g_mt1[5] = ""; static int g_qdN = 0;
static void QdAdd(const char *q) {
    while (*q) {
        while (*q == ' ') q++; int n = 0; while (q[n] && q[n] != ' ') n++; char a[5]; bool ok = n == 4; for (int i = 0; ok && i < 4; i++) { a[i] = upc(q[i]); if (a[i] < 'A' || a[i] > 'Z') ok = false; } a[4] = 0; q += n; if (!ok) continue;
        int i = 0; while (i < g_qdN && !ieq(g_qd[i], a)) i++; if (i < g_qdN) { for (; i < g_qdN - 1; i++) scpy(g_qd[i], g_qd[i + 1], 5); g_qdN--; } else if (g_qdN < 8) scpy(g_qd[g_qdN++], a, 5);
    }
}
static void QdKey() {                                              // o EuroScope nao passa os comandos dele aos plugins: le-se a linha quando se carrega em Enter
    HWND h = CmdLine(); if (!h || GetFocus() != h) return; char b[80]; b[0] = 0; SendMessageA(h, 0x000D, sizeof(b), (LPARAM)b); const char *p = b; while (*p == ' ') p++; if (istarts(p, ".QD") && p[3] == ' ') QdAdd(p + 4);
}
static bool ExIsAp(CPlugIn *pl, const char *a) { for (CSectorElement e = pl->SectorFileElementSelectFirst(SECTOR_ELEMENT_AIRPORT); e.IsValid(); e = pl->SectorFileElementSelectNext(e, SECTOR_ELEMENT_AIRPORT)) if (ieq(e.GetName(), a)) return true; return false; }
static void ExMyAp(CPlugIn *pl, char *o) {
    o[0] = 0; CController me = pl->ControllerMyself(); const char *c = pl->GetConnectionType() != CONNECTION_TYPE_NO && me.IsValid() ? me.GetCallsign() : 0;
    if (c && slen(c) > 5 && c[4] == '_') { char t[5]; for (int i = 0; i < 4; i++) t[i] = upc(c[i]); t[4] = 0; if (ExIsAp(pl, t)) { scpy(o, t, 5); return; } }
    if (g_qdN) { scpy(o, g_qd[0], 5); return; } if (c && g_mt1[0]) { scpy(o, g_mt1, 5); return; }
    int b = 0; for (CSectorElement e = pl->SectorFileElementSelectFirst(SECTOR_ELEMENT_AIRPORT); e.IsValid(); e = pl->SectorFileElementSelectNext(e, SECTOR_ELEMENT_AIRPORT)) { const char *n = e.GetName(); if (!n || slen(n) != 4) continue; const int v = (e.IsElementActive(false, 0) ? 2 : e.IsElementActive(true, 0) ? 1 : 0) * 2 + (ieq(n, g_apt) ? 1 : 0); if (v > 1 && v > b) { b = v; scpy(o, n, 5); } }
}
static void ExActs(CPlugIn *pl) {                                  // act:{LPFR:"28",LPPT:"02"}: a pista ativa de cada aeroporto no EuroScope
    ExS(",act:{"); bool f = false; char dn[24][5]; int nd = 0;
    for (int w = 0; w < 2; w++) for (CSectorElement e = pl->SectorFileElementSelectFirst(SECTOR_ELEMENT_RUNWAY); e.IsValid(); e = pl->SectorFileElementSelectNext(e, SECTOR_ELEMENT_RUNWAY)) {
        const char *a = e.GetAirportName(); if (!a || slen(a) < 4) continue; char t[5]; for (int i = 0; i < 4; i++) t[i] = upc(a[i]); t[4] = 0; bool had = false; for (int i = 0; i < nd; i++) if (ieq(dn[i], t)) had = true; if (had || nd >= 24 || t[0] < 'A' || t[1] < 'A' || t[2] < 'A' || t[3] < 'A') continue;
        for (int i = 0; i < 2; i++) { const char *n = e.GetRunwayName(i); if (!n || !e.IsElementActive(w == 1, i)) continue; while (*n == ' ') n++; char r[4]; int k = 0; for (; n[k] && n[k] != ' ' && k < 3; k++) r[k] = upc(n[k]); r[k] = 0; if (!k) continue; scpy(dn[nd++], t, 5); if (f) ExS(","); f = true; ExS(t); ExS(":"); ExQ(r); break; }
    }
    ExS("}");
}
static bool DtGone(const char *cs, const char *dn); static int NptOf(CFlightPlan &fp, char *o);   // routes/prediction.h, routes/directs.h
static int g_cmPort = 0; static char g_cmKey[20] = ""; static DWORD g_cmAt = 0;                                     // cmd180.h: por onde as janelas mandam ordens
static void ExN(const char *k, int v) { ExS(k); ExS(":"); ExI(v); ExS(","); }
static void ExT(const char *k, const char *s) { if (!s || !*s) return; ExS(k); ExS(":"); ExQ(s); ExS(","); }
static int EvPel(CFlightPlan &f); static char EvTri(CFlightPlan &f, int lv, bool ex);   // labels/entry_triangle.h
static bool ExCo(int fs) { return fs == FLIGHT_PLAN_STATE_COORDINATED || fs == FLIGHT_PLAN_STATE_TRANSFER_TO_ME_INITIATED || fs == FLIGHT_PLAN_STATE_ASSUMED || fs == FLIGHT_PLAN_STATE_TRANSFER_FROM_ME_INITIATED; }
static void ExFlight(CPlugIn *pl, CFlightPlan &fp) {                // um voo: {std:...,sid:...,...}
    CFlightPlanData fd = fp.GetFlightPlanData(); const char *cs = fp.GetCallsign(); const bool d = ieq(fd.GetOrigin(), g_apt), a = ieq(fd.GetDestination(), g_apt); const int fs = fp.GetState(); const bool co = ExCo(fs);
    CFlightPlanControllerAssignedData ad = fp.GetControllerAssignedData(); ExS("{"); const char *st = "", *s; int c;
    if (d) { DepStand *q = DepStandGet(cs, false); if (q && q->st[0]) st = q->st; } if (!*st && a) st = StandOf(cs); ExT("std", st);
    if (d) { char q[12]; SdTxt(pl, fp, false, q); const bool sp = !ieq(q, ProcName(fd.GetSidName())); ExT("sid", sp ? q : ProcBase(fd.GetSidName())); } if (a) ExT("star", ProcBase(fd.GetStarName()));
    char ct[8]; if (d && CtotText(cs, ct)) ExT("ctot", ct); ExT("ssr", ad.GetSquawk());
    if ((c = ad.GetClearedAltitude()) > 0) ExN("cfl", c); if ((c = ad.GetFinalAltitude()) > 0) ExN("rfl", c); if ((c = ad.GetAssignedHeading()) > 0) ExN("hdg", c); if ((c = ad.GetAssignedSpeed()) > 0) ExN("spd", c); { const char *dc = ad.GetDirectToPointName(); char np[12]; if (dc && !DtGone(cs, dc)) ExT("dct", dc); const int nk = NptOf(fp, np); ExT("np", np); if (nk == 2) ExN("di", 1); }
    { const int pe = EvPel(fp), l = pe ? pe : ad.GetClearedAltitude() > 2 ? ad.GetClearedAltitude() : fp.GetFinalAltitude(); const char t = EvTri(fp, l, false); if (t) { ExN("pe", l); ExN("pt", t == '}' ? 1 : 2); } }   // v196: nivel de entrada, pelo chao (1) ou pelo teto (2)
    if (d) ExT("dr", fd.GetDepartureRwy()); if (d || a) ExT("rwy", d && !a ? fd.GetDepartureRwy() : fd.GetArrivalRwy());
    s = ad.GetScratchPadString(); if (s && !SpHid(s)) { while (*s == '*') s++; char t[40]; scpy(t, s, 40); ExT("txt", t); }
    if (co) {                                                                                                       // Sector List: ETN, PEL, COPN, SI e ETA
        const int mi = fp.GetSectorEntryMinutes(), el = fp.GetEntryCoordinationAltitude(); if (mi >= 0) ExN("etn", mi); if (el > 2) ExN("pel", el);
        ExT("cop", fp.GetEntryCoordinationPointName()); ExT("si", fp.GetCoordinatedNextController());
        CFlightPlanExtractedRoute er = fp.GetExtractedRoute(); int np = er.GetPointsNumber(), m = np > 0 ? er.GetPointDistanceInMinutes(np - 1) : -1; if (m >= 0) ExN("eta", m);
    }
    if (StOn(cs)) ExN("al", 1); if (StMs(cs)) ExN("ms", 1);                                                            // v187: alerta STCA e aviso MSAW
    if (!fp.GetTrackingControllerIsMe()) ExT("trk", fp.GetTrackingControllerCallsign());
    ExS("st:"); ExI(co ? (fs == FLIGHT_PLAN_STATE_ASSUMED ? 2 : fs == FLIGHT_PLAN_STATE_TRANSFER_FROM_ME_INITIATED ? 4 : fs == FLIGHT_PLAN_STATE_TRANSFER_TO_ME_INITIATED ? 3 : 1) : 0); ExS("}");   // 0 = nao e meu, 1 = coordenado, 2 = assumido, 3 = a passar para mim, 4 = a passar para outro
}
static bool ExData(CPlugIn *pl, const char *rw) {
    g_exN = 0; ExS("window.ES={k:"); ExI((int)(GetTickCount() & 0x7fffffff)); if (g_cmPort) { ExS(",cp:"); ExI(g_cmPort); ExS(",ck:\""); ExS(g_cmKey); ExS("\""); } ExS(",on:"); ExI(pl->GetConnectionType() != CONNECTION_TYPE_NO ? 1 : 0);
    CController me = pl->ControllerMyself(); if (me.IsValid() && me.IsController()) { ExS(",me:"); ExQ(me.GetCallsign()); } ExS(",ap:"); ExQ(g_apt); { char wa[5]; ExMyAp(pl, wa); ExS(",wa:"); ExQ(wa); } ExActs(pl); ExS(",rw:"); ExQ(rw); ExS(",ct:["); bool f = false;
    for (CController c = pl->ControllerSelectFirst(); c.IsValid(); c = pl->ControllerSelectNext(c)) {                 // posicoes ligadas, para as transferencias
        if (!c.IsController() || isAtis(c.GetCallsign()) || c.GetFacility() < 2 || (me.IsValid() && ieq(c.GetCallsign(), me.GetCallsign()))) continue;
        if (f) ExS(","); f = true; ExS("["); ExQ(c.GetCallsign()); ExS(","); ExQ(c.GetPositionId()); ExS(","); ExI((int)(c.GetPrimaryFrequency() * 1000 + 0.5)); ExS("]");
    }
    ExS("],f:{"); f = false;
    for (CFlightPlan fp = pl->FlightPlanSelectFirst(); fp.IsValid(); fp = pl->FlightPlanSelectNext(fp)) {
        CFlightPlanData fd = fp.GetFlightPlanData(); const char *sp = fp.GetControllerAssignedData().GetScratchPadString(); if (!ieq(fd.GetOrigin(), g_apt) && !ieq(fd.GetDestination(), g_apt) && !ExCo(fp.GetState()) && !(sp && *sp && !SpHid(sp)) && !StOn(fp.GetCallsign())) continue;
        if (f) ExS(","); f = true; ExQ(fp.GetCallsign()); ExS(":"); ExFlight(pl, fp);
    }
    ExS("},st:["); f = false; for (int i = 0; i < STN; i++) if (g_st[i].t && StOn(g_st[i].cs)) { if (f) ExS(","); f = true; ExQ(g_st[i].cs); }   // v188: todos os que estao em alerta, tambem os que o EuroScope nao tem
    ExS("]"); for (int w = 0; w < 2; w++) { ExS(w ? ",nt:{" : ",cd:{"); f = false; for (int i = 0; i < KV_N; i++) { const KvR &r = g_kv[i]; if (r.k[0] != (w ? 'N' : 'T') || !r.k[1]) continue; if (f) ExS(","); f = true; ExQ(r.k + 1); ExS(":"); ExQ(r.v); } ExS("}"); }   // v190: o que ha marcado nas listas CDM e o OP_TEXT do APP Screen, aqui e nos outros controladores
    ExS("};"); return ExOut("dados.js");
}
static void CmStart();
// v183: com dois EuroScope abertos (o segundo por proxy) escreviam os dois, a vez, e as janelas saltavam de um para o outro. Agora so escreve o que esta ligado direto a rede;
// se nenhum estiver, o primeiro que abriu. Quando esse fecha, passa para o outro.
extern "C" {
__declspec(dllimport) HANDLE WINAPI CreateMutexA(void *, BOOL, const char *);
__declspec(dllimport) DWORD WINAPI WaitForSingleObject(HANDLE, DWORD);
__declspec(dllimport) BOOL WINAPI ReleaseMutex(HANDLE);
}
static HANDLE g_exM[2]; static bool g_exH[2];
static bool ExHold(int i) {
    if (!g_exM[i]) g_exM[i] = CreateMutexA(0, 0, i ? "LPFRTools_janelas_1" : "LPFRTools_janelas_0"); if (!g_exM[i]) return true;
    if (!g_exH[i]) { const DWORD r = WaitForSingleObject(g_exM[i], 0); g_exH[i] = r == 0 || r == 0x80; } return g_exH[i];
}
static void ExDrop(int i) { if (g_exH[i]) { ReleaseMutex(g_exM[i]); g_exH[i] = false; } }
static bool ExMine(CPlugIn *pl) {
    if (pl->GetConnectionType() == CONNECTION_TYPE_DIRECT) { ExDrop(1); return ExHold(0); }
    const bool f = ExHold(0); ExDrop(0); if (!f) { ExDrop(1); return false; } return ExHold(1);
}
static void ExStop() { for (int i = 0; i < 2; i++) { ExDrop(i); if (g_exM[i]) CloseHandle(g_exM[i]); g_exM[i] = 0; } }
static void ExTick(CPlugIn *pl, int n) {
    static bool on = true; static int rev = -1; static char lr[4] = "?", ls[5] = ""; if (!on && n % 10) return; char rw[4]; ExRwN(pl, rw); const bool cmd = g_cmAt && GetTickCount() - g_cmAt < 6000; if (n % 5 && scmp(rw, lr) == 0 && !cmd) return; if (!ExMine(pl)) return; scpy(lr, rw, 4);   // muda a pista, ou ordem de uma janela: escreve logo
    if (!g_exB) g_exB = (char *)HeapAlloc(GetProcessHeap(), 0, EX_MAX); if (!g_exB) return;
    on = ExData(pl, rw); if (!on) { ls[0] = 0; return; } CmStart(); if (!ieq(ls, g_apt)) { scpy(ls, g_apt, 5); g_exN = 0; ExSids(); ExOut("sids.js"); }
    if (g_std) { TmLoad(pl); TmTick(pl); if (g_tm && g_tmP && rev != g_tmRev) { rev = g_tmRev; ExMap(); } }
}
