// ======================================================================
//  v181: as janelas a parte (Janelas\*.html) mandam ordens ao EuroScope, para as listas do APP Screen se editarem como as do radar
//  O plugin ouve so em 127.0.0.1 (nada fica aberto para a rede). A porta e uma chave ao acaso vao no dados.js, que so as janelas abertas neste PC conseguem ler: sem a chave certa nada e aceite.
// ======================================================================
typedef unsigned int CmS; enum { CM_NO = 0xFFFFFFFF, CM_MAX = 6 };
static struct {
    int(__stdcall *su)(unsigned short, void *); CmS(__stdcall *so)(int, int, int); int(__stdcall *bi)(CmS, const void *, int); int(__stdcall *li)(CmS, int); int(__stdcall *io)(CmS, long, unsigned long *);
    CmS(__stdcall *ac)(CmS, void *, int *); int(__stdcall *rc)(CmS, char *, int, int); int(__stdcall *se)(CmS, const char *, int, int); int(__stdcall *sh)(CmS, int); int(__stdcall *cl)(CmS); int(__stdcall *er)(void);
} g_ws;
static CmS g_cmL = CM_NO; static UINT g_cmT = 0; static struct { CmS s; int n; DWORD t; char b[1600]; } g_cmC[CM_MAX];
// SID / STAR / pista na rota, como o EuroScope guarda: "SID/28 ..." (ou "LPFR/28 ...") no principio, "... STAR/28" (ou "... LPFR/28") no fim
static bool CmProc(const char *b, int n, const char *ap) {            // a palavra b[0..n] e uma SID, uma STAR ou "LPFR/28"?
    int k = 0; while (k < n && b[k] != '/') k++; if (k == 4 && k < n) { int i = 0; while (i < 4 && upc(b[i]) == upc(ap[i])) i++; if (i == 4) return true; }
    int l = 0; while (l < k && upc(b[l]) >= 'A' && upc(b[l]) <= 'Z') l++; return l >= 2 && l <= 5 && k - l >= 2 && b[l] >= '0' && b[l] <= '9' && upc(b[l + 1]) >= 'A' && upc(b[l + 1]) <= 'Z' && (k - l == 2 || upc(b[l + 2]) == 'X');
}
static const char *CmRoute(CFlightPlan &fp, const char *v, bool arr) {
    CFlightPlanData fd = fp.GetFlightPlanData(); const char *r = fd.GetRoute(); if (!r) r = ""; while (*r == ' ') r++; int n = slen(r); while (n > 0 && r[n - 1] == ' ') n--; if (n > 1400) return "Route too long";
    static char o[1500]; int k = 0; const char *ap = arr ? fd.GetDestination() : fd.GetOrigin();
    if (!arr) { int e = 0; while (e < n && r[e] != ' ') e++; if (CmProc(r, e, ap)) { while (e < n && r[e] == ' ') e++; r += e; n -= e; } for (; *v; v++) o[k++] = *v; if (k && n) o[k++] = ' '; }
    else { int b = n; while (b > 0 && r[b - 1] != ' ') b--; if (CmProc(r + b, n - b, ap)) { n = b; while (n > 0 && r[n - 1] == ' ') n--; } }
    for (int i = 0; i < n; i++) o[k++] = r[i]; if (arr && *v) { if (k) o[k++] = ' '; for (; *v; v++) o[k++] = *v; } o[k] = 0;
    return fd.SetRoute(o) && fd.AmendFlightPlan() ? 0 : "Flight plan not changed";
}
static void CmVec(CFlightPlanControllerAssignedData &ad, const char *cs) { VcMark(cs, false); const char *d = ad.GetDirectToPointName(); if (d && d[0]) ad.SetDirectToPointName(""); }   // proa nova: o direto acaba
static const char *CmDo(CPlugIn *pl, const char *op, const char *cs, const char *v) {                                   // 0 = feito; senao o motivo
    if (ieq(op, "CDM") || ieq(op, "NOTE")) { KvSet(KvCs(op[0] == 'C' ? 'T' : 'N', cs), v); return 0; }   // v190: TOBT, arranque e REA das listas CDM; OP_TEXT do APP Screen: guarda e passa aos outros
    if (pl->GetConnectionType() == CONNECTION_TYPE_NO) return "EuroScope is not connected"; CFlightPlan fp = pl->FlightPlanSelect(cs); if (!fp.IsValid()) return "Flight not known by EuroScope";
    CFlightPlanControllerAssignedData ad = fp.GetControllerAssignedData(); const int n = stoi(v), st = fp.GetState(); bool ok = true; if (!ieq(op, "ROUTE")) pl->SetASELAircraft(fp);
    if (ieq(op, "SEL")) {}
    else if (ieq(op, "ASSUME")) { if (st == FLIGHT_PLAN_STATE_TRANSFER_TO_ME_INITIATED) fp.AcceptHandoff(); else ok = fp.StartTracking(); }
    else if (ieq(op, "REFUSE")) fp.RefuseHandoff();
    else if (ieq(op, "TRANSFER")) { if (!fp.GetTrackingControllerIsMe()) return "Not your flight"; ok = pl->ControllerSelect(v).IsValid() && fp.InitiateHandoff(v); }
    else if (ieq(op, "RELEASE")) { if (!fp.GetTrackingControllerIsMe()) return "Not your flight"; ok = fp.EndTracking(); }
    else if (ieq(op, "CFL")) ok = n >= 0 && n <= 66000 && ad.SetClearedAltitude(n);
    else if (ieq(op, "RFL")) ok = n >= 0 && n <= 66000 && ad.SetFinalAltitude(n);
    else if (ieq(op, "HDG")) { ok = n >= 0 && n <= 360 && ad.SetAssignedHeading(n); if (ok && n > 0) CmVec(ad, cs); }
    else if (ieq(op, "VEC")) {                                           // vetor esticado no APP Screen: "latitude/longitude" da ponta (em decimos de milesimo de grau)
        int a = 0, b = 0, sg = 1; const char *p = v; if (*p == '-') { sg = -1; p++; } a = sg * stoi(p); while (*p && *p != '/') p++; if (!*p) return "No position"; p++; sg = 1; if (*p == '-') { sg = -1; p++; } b = sg * stoi(p);
        CRadarTarget rt = pl->RadarTargetSelect(cs); if (!rt.IsValid() || !rt.GetPosition().IsValid()) return "No radar position"; const CPosition e = P(a / 10000.0, b / 10000.0); const int h = VcHdg(rt.GetPosition().GetPosition(), e);
        scpy(g_vcCs, cs, 12); g_vcLa = a / 10000.0; g_vcLo = b / 10000.0; g_vcAt = Nz(GetTickCount()); ok = ad.SetAssignedHeading(h); if (ok) { CmVec(ad, cs); VcSync(fp, rt); }
    }
    else if (ieq(op, "SPD")) ok = n >= 0 && n <= 500 && ad.SetAssignedSpeed(n);
    else if (ieq(op, "DCT")) { ok = ad.SetDirectToPointName(v); if (ok) { VcMark(cs, v[0] != 0); if (v[0] && ad.GetAssignedHeading() > 0) ad.SetAssignedHeading(0); } }
    else if (ieq(op, "SSR")) { for (int i = 0; i < 4; i++) if (v[i] < '0' || v[i] > '7') return "Not a valid code"; ok = !v[4] && ad.SetSquawk(v); }
    else if (ieq(op, "TEXT2")) { char t[44]; int k = 0; while (*v == ' ' || *v == '*') v++; if (*v) { t[k++] = '*'; while (*v && k < 40) t[k++] = *v++; } t[k] = 0; ok = ad.SetScratchPadString(t); }   // o * a frente: ver a funcao 7116
    else if (ieq(op, "SID")) return CmRoute(fp, v, false);
    else if (ieq(op, "STAR")) return CmRoute(fp, v, true);
    else if (ieq(op, "COORD")) {
        char p[12]; int k = 0; while (v[k] && v[k] != '/' && k < 11) { p[k] = v[k]; k++; } p[k] = 0; const char *tc = fp.GetTrackingControllerCallsign(); if (fp.GetTrackingControllerIsMe() || !tc || !*tc) return "No other sector to coordinate with"; if (!*p) return "No entry point"; ok = fp.InitiateCoordination(tc, p, v[k] ? stoi(v + k + 1) : 0);
    }
    else if (ieq(op, "ROUTE")) {} else return "Unknown command";
    if (ok) return 0; static char e[60]; const char *tc = fp.GetTrackingControllerCallsign(); if (fp.GetTrackingControllerIsMe() || !tc || !*tc) return "Not accepted by EuroScope"; int k = 0; for (const char *q = "Flight assumed by "; *q; q++) e[k++] = *q; scpy(e + k, tc, 20); return e;
}
static void CmReply(CmS s, const char *q, int m) {
    char f[4][64]; int k = 0, n = 0; f[0][0] = f[1][0] = f[2][0] = f[3][0] = 0; for (int i = 0; i < m; i++) { const char c = q[i]; if (c == '|' && k < 3) { f[k++][n] = 0; n = 0; } else if (c >= 32 && c < 127 && n < 63) f[k][n++] = c; } f[k][n] = 0;
    g_exN = 0; const char *e = !g_cmKey[0] || scmp(f[0], g_cmKey) != 0 ? "Not allowed" : 0; CPlugIn *pl = g_msgPl; if (!e) e = pl ? CmDo(pl, f[1], f[2], f[3]) : "EuroScope is closing";
    if (e) { ExS("ERR|"); ExS(e); }
    else {
        ExS("OK|"); CFlightPlan fp = pl->FlightPlanSelect(f[2]); if (fp.IsValid()) ExFlight(pl, fp); else ExS("{}"); g_cmAt = GetTickCount(); RefreshAllLfr();
        if (ieq(f[1], "ROUTE")) {                                       // [nome, latitude, longitude, tipo (ver TjP), minutos, ...]
            static TjP T[TJ_MAX]; CRadarTarget rt = pl->RadarTargetSelect(f[2]); const int n = TjBuild(pl, fp, rt, T, TJ_MAX, 0, ieq(f[3], "ALL")); ExS("|["); for (int j = 0; j < n; j++) { if (j) ExS(","); ExQ(T[j].n); ExS(","); ExD(T[j].la); ExS(","); ExD(T[j].lo); ExS(","); ExI(T[j].k); ExS(","); ExI(T[j].min); } ExS("]");
        }
    }
    static char h[260]; k = 0; for (const char *p = "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nAccess-Control-Allow-Origin: *\r\nCache-Control: no-store\r\nConnection: close\r\nContent-Length: "; *p; p++) h[k++] = *p; char t[16]; itos(g_exN, t); for (const char *p = t; *p; p++) h[k++] = *p; for (const char *p = "\r\n\r\n"; *p; p++) h[k++] = *p;
    g_ws.se(s, h, k, 0); g_ws.se(s, g_exB, g_exN, 0);
}
static void __stdcall CmTimer(HWND, UINT, UINT, DWORD) {
    if (g_cmL == CM_NO || !g_exB) return; const DWORD now = GetTickCount();
    for (int j = 0; j < 4; j++) { CmS s = g_ws.ac(g_cmL, 0, 0); if (s == CM_NO) break; unsigned long y = 1; g_ws.io(s, (long)0x8004667E, &y); int i = 0; while (i < CM_MAX && g_cmC[i].s != CM_NO) i++; if (i == CM_MAX) { g_ws.cl(s); break; } g_cmC[i].s = s; g_cmC[i].n = 0; g_cmC[i].t = now; }
    for (int i = 0; i < CM_MAX; i++) {
        auto &c = g_cmC[i]; if (c.s == CM_NO) continue; const int r = g_ws.rc(c.s, c.b + c.n, (int)sizeof(c.b) - 1 - c.n, 0); bool end = false;
        if (r > 0) c.n += r; else if (r == 0 || g_ws.er() != 10035) end = true; c.b[c.n] = 0;
        int b = 0; while (b + 3 < c.n && !(c.b[b] == '\r' && c.b[b + 1] == '\n' && c.b[b + 2] == '\r' && c.b[b + 3] == '\n')) b++;
        if (b + 3 < c.n) {
            int len = 0; for (int q = 0; q < b; q++) if (c.b[q] == '\n' && istarts(c.b + q + 1, "Content-Length:")) { const char *p = c.b + q + 16; while (*p == ' ') p++; len = stoi(p); }
            if (!istarts(c.b, "POST ") || len <= 0 || len > 300) end = true; else if (c.n >= b + 4 + len) { CmReply(c.s, c.b + b + 4, len); g_ws.sh(c.s, 1); end = true; }
        } else if (c.n >= (int)sizeof(c.b) - 1) end = true;
        if (end || now - c.t > 3000) { g_ws.cl(c.s); c.s = CM_NO; }
    }
}
static void CmStart() {                                               // uma vez, quando a pasta das janelas existe
    static bool done = false; if (done) return; done = true; for (int i = 0; i < CM_MAX; i++) g_cmC[i].s = CM_NO;
    void *w = LoadLibraryA("ws2_32.dll"), *a = LoadLibraryA("advapi32.dll"); if (!w || !a) return; static const char *const N[] = { "WSAStartup", "socket", "bind", "listen", "ioctlsocket", "accept", "recv", "send", "shutdown", "closesocket", "WSAGetLastError" };
    for (int i = 0; i < 11; i++) { void *p = GetProcAddress(w, N[i]); if (!p) return; ((void **)&g_ws)[i] = p; }
    unsigned char r[8]; typedef unsigned char(__stdcall * RG)(void *, unsigned long); RG rg = (RG)GetProcAddress(a, "SystemFunction036"); if (!rg || !rg(r, 8)) return; char key[20]; for (int i = 0; i < 16; i++) { const int v = r[i >> 1] >> (i & 1 ? 0 : 4) & 15; key[i] = (char)(v < 10 ? '0' + v : 'a' + v - 10); } key[16] = 0;
    static unsigned char wd[512]; if (g_ws.su(0x0202, wd) != 0) return; CmS s = g_ws.so(2, 1, 6); if (s == CM_NO) return;
    for (int p = 47811; p < 47831; p++) {
        struct { short f; unsigned char ph, pl; unsigned int ip; char z[8]; } sa = { 2, (unsigned char)(p >> 8), (unsigned char)(p & 255), 0x0100007F, { 0, 0, 0, 0, 0, 0, 0, 0 } };
        if (g_ws.bi(s, &sa, 16) == 0 && g_ws.li(s, 8) == 0) { unsigned long y = 1; g_ws.io(s, (long)0x8004667E, &y); g_cmL = s; g_cmPort = p; scpy(g_cmKey, key, 20); g_cmT = SetTimer(0, 0, 25, CmTimer); return; }
    }
    g_ws.cl(s);
}
static void CmStop() { if (g_cmT) { KillTimer(0, g_cmT); g_cmT = 0; } if (g_cmL == CM_NO) return; for (int i = 0; i < CM_MAX; i++) if (g_cmC[i].s != CM_NO) { g_ws.cl(g_cmC[i].s); g_cmC[i].s = CM_NO; } g_ws.cl(g_cmL); g_cmL = CM_NO; g_cmPort = 0; }
