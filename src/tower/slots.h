// ======================================================================
//  Slots de Faro (CTOT) - v110
//   - no maximo 30 movimentos por hora no total (chegadas + partidas);
//   - so de chegadas, no maximo 20 por hora.
//   Conta-se em janelas de 30 min (15 movimentos / 10 chegadas), com 1 movimento por minuto no maximo.
//  O Runway Manager da vACC so serve Lisboa, por isso o plugin faz os slots de Faro sozinho:
//   - as chegadas para LPFR (no ar, ate 3 h) ficam pela hora prevista de aterragem;
//   - as partidas de LPFR (ainda no chao) pedem a vez pela hora prevista de descolagem
//     (EOBT ou agora, mais o tempo de rolagem) e ficam com o primeiro minuto em que ainda ha capacidade;
//   - se a partida so cabe 5 ou mais minutos depois da hora prevista, recebe um CTOT
//   - o aviao pode pushar 10-15 min antes do CTOT (10 min do push a descolagem);
//   - um CTOT dado fica igual enquanto o aviao ainda conseguir descolar ate CTOT+10; se nao, e calculado outro.
//  Os slots por causa de OUTROS aeroportos ou de espaco aereo cheio vem da rede (vIFF), nao daqui.
//  .LFRCAP <total> <chegadas>  (ex.: .LFRCAP 30 20);  .LFRCAP 0 desliga os slots.
//  .LFRBCLSD = TWY B fechada (15/10), .LFRBOPEN = aberta (30/20), .LFRBAUTO = automatico (NOTAM/datas).
// ======================================================================
static int g_capRate = 30, g_capArr = 20; static bool g_capDef = false;   // g_capDef: os numeros de Faro, so valem em Faro
// TWY B fechada: a capacidade passa a metade (15 no total, 10 chegadas).
// Modo AUTO: fechada quando o mapa "TWY B CLOSED" do Ground Radar esta ativo (datas do NOTAM) ou quando um
// NOTAM de LPFR diz que a TWY B esta fechada. .LFRBOPEN / .LFRBCLSD forcam; .LFRBAUTO volta ao automatico.
static bool g_bravo = false;
static int g_bravoMode = 0;                 // 0 AUTO, 1 aberta, 2 fechada
static int g_bFrom = 0, g_bTo = 0;          // aammdd (do mapa do Ground Radar)
static bool NotamSaysBravoClosed();
static void LoadBravoDates() {               // le "MAP:TWY B CLOSED" / "ACTIVE:261215:270130:..." do GRpluginMaps.txt
    char path[300]; DWORD n = GetModuleFileNameA(0, path, 260);
    int k = (int)n; while (k > 0 && path[k - 1] != '\\') k--;
    const char *rel = "LPPC\\Plugins\\GroundRadar\\GRpluginMaps.txt";
    int j = 0; while (rel[j] && k + j < 298) { path[k + j] = rel[j]; j++; } path[k + j] = 0;
    HANDLE h = CreateFileA(path, 0x80000000, 1, 0, 3, 0x80, 0);
    if (h == (HANDLE)(long)-1 || !h) return;
    DWORD sz = GetFileSize(h, 0);
    if (sz == 0xFFFFFFFF || sz > 8000000) { CloseHandle(h); return; }
    char *buf = (char *)HeapAlloc(GetProcessHeap(), 0, sz + 1);
    if (!buf) { CloseHandle(h); return; }
    DWORD rd = 0; ReadFile(h, buf, sz, &rd, 0); CloseHandle(h); buf[rd] = 0;
    bool in = false;
    for (char *p = buf; *p;) {
        char *e = p; while (*e && *e != '\n') e++;
        if (istarts(p, "MAP:")) in = istarts(p, "MAP:TWY B CLOSED");
        else if (in && istarts(p, "ACTIVE:")) {
            const char *q = p + 7; int a = 0, b = 0;
            while (*q >= '0' && *q <= '9') a = a * 10 + (*q++ - '0');
            if (*q == ':') { q++; while (*q >= '0' && *q <= '9') b = b * 10 + (*q++ - '0'); }
            if (a > 0 && b >= a) { g_bFrom = a; g_bTo = b; }
            in = false;
        }
        p = *e ? e + 1 : e;
    }
    HeapFree(GetProcessHeap(), 0, buf);
}
static bool BravoClosedNow() {
    if (g_bravoMode == 1) return false;
    if (g_bravoMode == 2) return true;
    LFR_SYSTEMTIME st; GetSystemTime(&st);
    int d = (st.wYear % 100) * 10000 + st.wMonth * 100 + st.wDay;
    if (g_bFrom && d >= g_bFrom && d <= g_bTo) return true;
    return NotamSaysBravoClosed();
}
static int g_effT = 30, g_effA = 20;   // limites em uso (com ou sem a B)
static const int SLOT_TAXI = 10;      // do push a descolagem: 10 a 15 min (o aviao pode pushar 10-15 min antes do CTOT)
struct SlD { char cs[12]; int want; }; static SlD g_sl[64]; static int g_nSl = 0;   // v207: partidas e a hora a que queriam descolar (minutos a partir de agora), para a janela das slots
struct CtotRec { char cs[12]; int ctot; bool used; bool warned; };   // ctot em minutos do dia (UTC)
static CtotRec g_ctot[64];

static int NowSecOfDay() { LFR_SYSTEMTIME st; GetSystemTime(&st); return st.wHour * 3600 + st.wMinute * 60 + st.wSecond; }
static int RelMin(int t, int now) { int d = (t - now) % 1440; if (d < -720) d += 1440; if (d > 720) d -= 1440; return d; }
static CtotRec *CtotFind(const char *cs) {
    for (int i = 0; i < 64; i++) if (g_ctot[i].used && ieq(g_ctot[i].cs, cs)) return &g_ctot[i];
    return 0;
}
static int NcOf(const char *cs, int *tx = 0); static int NcHm(const char *p); static const char *KvGet(const char *k); static void KvSet(const char *k, const char *v); static const char *KvCs(char a, const char *cs);
static bool g_zMe = true;                                                // as horas calculadas aqui valem para todos (ha outro controlador a calcular: valem as dele, tower/strip_sync.h)
static int CtotMin(const char *cs) {                                     // v220: o CTOT de um voo, em minutos do dia; -1 = nao tem. Primeiro o da rede (tower/ctot_network.h), depois o das slots de Faro, daqui ou de outro controlador (chave Z)
    const int n = NcOf(cs); if (n >= 0) return n; if (M(MD_SLOT) && g_zMe) { const CtotRec *r = CtotFind(cs); return r ? r->ctot : -1; } const char *v = KvGet(KvCs('Z', cs)); return NcHm(v);
}
static void CtotSet(const char *cs, int t) {
    CtotRec *r = CtotFind(cs);
    if (!r) for (int i = 0; i < 64; i++) if (!g_ctot[i].used) { r = &g_ctot[i]; break; }
    if (!r) return;
    int v = ((t % 1440) + 1440) % 1440;
    if (!r->used || r->ctot != v || !ieq(r->cs, cs)) r->warned = false;
    scpy(r->cs, cs, 12); r->ctot = v; r->used = true;
}
// minutos que faltam para fechar a janela do CTOT (CTOT+10); 999 = sem CTOT
static int CtotLeft(const char *cs) {
    const int c = CtotMin(cs); return c < 0 ? 999 : RelMin(c, NowSecOfDay() / 60) + 10;
}
// v221: a cor do CTOT nas calhas, para nao ser preciso fazer contas: 2 = ainda e cedo (amarelo), 1 = esta na hora (verde), 3 = esta a passar ou ja passou (vermelho)
//  Na pista conta a descolagem: de CTOT-5 a CTOT+10. No stand conta o push, que e antes: menos os minutos de rolagem. Vermelho a partir dos ultimos 3 minutos.
static int CtotHue(const char *cs, bool stand) {
    int tx = SLOT_TAXI; NcOf(cs, &tx); const int c = CtotMin(cs), d = RelMin(c, NowSecOfDay() / 60) - (stand ? tx : 0); return d > 5 ? 2 : d >= -7 ? 1 : 3;
}
// aviso quando faltam 5 min para acabar a janela do CTOT e o aviao ainda nao descolou
static void CtotWarn(CPlugIn *pl) {
    for (int i = 0; i < 64; i++) {
        CtotRec &r = g_ctot[i];
        if (!r.used || r.warned) continue;
        int left = RelMin(r.ctot, NowSecOfDay() / 60) + 10;
        if (left > 5 || left < 0) continue;
        r.warned = true;
        char m[96]; int k = 0; const char *a;
        for (a = r.cs; *a; a++) m[k++] = *a;
        for (a = ": CTOT "; *a; a++) m[k++] = *a;
        int e = r.ctot; m[k++] = (char)('0' + e / 600); m[k++] = (char)('0' + (e / 60) % 10); m[k++] = (char)('0' + (e % 60) / 10); m[k++] = (char)('0' + e % 10);
        for (a = " - slot window closes in "; *a; a++) m[k++] = *a;
        k += itos(left, m + k);
        for (a = " min (CTOT+10)"; *a; a++) m[k++] = *a;
        m[k] = 0;
        LfrSay(pl, LFR_NAME, "CTOT", m, true, true, true, true, false);
    }
}
static void CtotClear(const char *cs) { CtotRec *r = CtotFind(cs); if (r) r->used = false; }
// CTOT de um voo em "hhmm" (vazio se nao tem)
static bool CtotText(const char *cs, char *o) {
    o[0] = 0; const int m = CtotMin(cs); if (m < 0) return false;
    o[0] = (char)('0' + m / 600); o[1] = (char)('0' + (m / 60) % 10); o[2] = (char)('0' + (m % 60) / 10); o[3] = (char)('0' + m % 10); o[4] = 0;
    return true;
}

// capacidade em minutos (0..239 a partir de agora): no maximo 1 movimento por minuto e,
// em qualquer janela de 30 min, no maximo cap/2 movimentos (30/h -> 15) e capArr/2 chegadas (20/h -> 10)
static const int SLOT_H = 240, SLOT_W = 30;
static unsigned char g_bT[SLOT_H], g_bA[SLOT_H];
static bool SlotFree(int m, bool arr) {
    if (m < 0) m = 0;
    if (m >= SLOT_H) return true;                 // para alem de 4 h: nao conta
    if (g_bT[m]) return false;
    int s0 = m - SLOT_W + 1, tot = 0, ta = 0;
    for (int i = s0; i < s0 + SLOT_W; i++) if (i >= 0 && i < SLOT_H) { tot += g_bT[i]; ta += g_bA[i]; }
    for (int s = s0; s <= m; s++) {               // todas as janelas [s, s+30) que contem m
        if ((tot + 1) * 60 > g_effT * SLOT_W) return false;
        if (arr && (ta + 1) * 60 > g_effA * SLOT_W) return false;
        if (s >= 0 && s < SLOT_H) { tot -= g_bT[s]; ta -= g_bA[s]; }
        int e = s + SLOT_W; if (e >= 0 && e < SLOT_H) { tot += g_bT[e]; ta += g_bA[e]; }
    }
    return true;
}
static void SlotTake(int m, bool arr) { if (m >= 0 && m < SLOT_H) { g_bT[m] = 1; if (arr) g_bA[m] = 1; } }
static int SlotPlace(int m, bool arr) {          // primeiro minuto livre a partir de m
    if (m < 0) m = 0;
    while (m < SLOT_H && !SlotFree(m, arr)) m++;
    SlotTake(m, arr); return m;
}

static void CtotTell();                                                  // core/shared_values.h: as horas daqui passam para os outros controladores
static void SlotUpdate(CPlugIn *pl) {
    if (g_capRate <= 0 || (g_capDef && !g_faro)) { for (int i = 0; i < 64; i++) g_ctot[i].used = false; g_nSl = 0; for (int i = 0; i < SLOT_H; i++) g_bT[i] = g_bA[i] = 0; return; }
    if (g_capArr <= 0 || g_capArr > g_capRate) g_capArr = g_capRate;
    g_bravo = BravoClosedNow();
    g_effT = g_bravo ? (g_capRate + 1) / 2 : g_capRate; g_effA = g_bravo ? (g_capArr + 1) / 2 : g_capArr;
    if (g_effT < 1) g_effT = 1; if (g_effA < 1) g_effA = 1;
    const int now = NowSecOfDay() / 60;
    for (int i = 0; i < SLOT_H; i++) { g_bT[i] = 0; g_bA[i] = 0; }
    CPosition t10 = P(THR10_LA, THR10_LO), t28 = P(THR28_LA, THR28_LO);
    static int arrs[96]; int na = 0;              // minutos ate aterrar
    struct Dep { char cs[12]; int plan; int keep; };   // minutos a partir de agora; keep = -1000: sem CTOT
    static Dep deps[64]; int nd = 0;
    for (CFlightPlan fp = pl->FlightPlanSelectFirst(); fp.IsValid(); fp = pl->FlightPlanSelectNext(fp)) {
        CFlightPlanData fd = fp.GetFlightPlanData();
        const char *cs = fp.GetCallsign(); if (!cs || !*cs) continue;
        CRadarTarget rt = pl->RadarTargetSelect(cs);
        bool hasPos = rt.IsValid() && rt.GetPosition().IsValid();
        int agl = 0, gs = 0; double dmin = 99;
        if (hasPos) {
            CRadarTargetPositionData pos = rt.GetPosition(); CPosition ac = pos.GetPosition();
            agl = pos.GetPressureAltitude() - g_elev; gs = pos.GetReportedGS();
            double a = t10.DistanceTo(ac), b = t28.DistanceTo(ac); dmin = a < b ? a : b;
        }
        if (ieq(fd.GetDestination(), g_apt) && hasPos && agl > 300 && gs > 60) {   // chegada no ar
            int mins = -1;
            CFlightPlanExtractedRoute er = fp.GetExtractedRoute(); int np = er.GetPointsNumber();
            if (np > 0) mins = er.GetPointDistanceInMinutes(np - 1);
            if (mins < 0) mins = (int)(dmin / gs * 60.0 + 0.5);
            if (mins >= 0 && mins < 180 && na < 96) arrs[na++] = mins;
            continue;
        }
        if (!ieq(fd.GetOrigin(), g_apt)) continue;
        if (hasPos && (agl > 300 || (gs > 60 && dmin < 3.0))) { CtotClear(cs); continue; }   // ja descolou
        if (hasPos && dmin > 5.0) continue;                 // nao esta em Faro
        const char *g = fp.GetGroundState(); if (!g) g = "";
        int plan;
        if (ieq(g, "DEPA") || ieq(g, "LINEUP") || ieq(g, "LINE UP")) plan = 1;
        else if (ieq(g, "TAXI")) plan = 6;
        else if (ieq(g, "PUSH") || ieq(g, "ST-UP") || ieq(g, "STUP")) plan = SLOT_TAXI;
        else {
            int e = stoi(fd.GetEstimatedDepartureTime());
            if (e < 0) continue;
            int r = RelMin((e / 100) * 60 + e % 100, now);
            if (r > 170) continue;                          // ainda falta muito
            if (r < 0) r = 0;
            plan = r + SLOT_TAXI;
        }
        if (nd < 64) {
            Dep &d = deps[nd++]; scpy(d.cs, cs, 12); d.plan = plan; d.keep = -1000;
            CtotRec *c = CtotFind(cs); const int nt = NcOf(cs); if (nt >= 0) { const int r = RelMin(nt, now); d.keep = r < 0 ? 0 : r > SLOT_H - 1 ? SLOT_H - 1 : r; d.plan = d.keep; if (c) c->used = false; c = 0; }      // tem CTOT da rede: fica com esse minuto
            if (c) {
                int r = RelMin(c->ctot, now);               // minutos ate ao CTOT
                // so muda se ja nao consegue descolar ate CTOT+10 (pushar 10-15 min antes do CTOT e normal)
                if (r < -10 || plan > r + 10) c->used = false;
                else d.keep = r < 0 ? 0 : r;
            }
        }
    }
    for (int i = 0; i < g_nTrf && na < 96; i++) {   // chegadas ainda fora do alcance (dados da rede)
        int m = TrfEta(g_trf[i], 179); if (m >= 0 && !pl->RadarTargetSelect(g_trf[i].cs).IsValid()) arrs[na++] = m;
    }
    g_nSl = nd; for (int i = 0; i < nd; i++) { int j = i; for (; j && g_sl[j - 1].want > deps[i].plan; j--) g_sl[j] = g_sl[j - 1]; scpy(g_sl[j].cs, deps[i].cs, 12); g_sl[j].want = deps[i].plan; }
    // 1) chegadas, por ordem da hora de aterragem
    for (int i = 1; i < na; i++) for (int j = i; j > 0 && arrs[j - 1] > arrs[j]; j--) { int t = arrs[j]; arrs[j] = arrs[j - 1]; arrs[j - 1] = t; }
    for (int i = 0; i < na; i++) SlotPlace(arrs[i], true);
    // 2) os CTOT ja dados ficam, se ainda couberem
    for (int i = 0; i < nd; i++) {
        Dep &d = deps[i]; if (d.keep == -1000) continue;
        if (SlotFree(d.keep, false)) { SlotTake(d.keep, false); d.plan = -999999; }
        else { CtotClear(d.cs); d.keep = -1000; }
    }
    // 3) as outras partidas, por ordem da hora prevista
    for (int i = 1; i < nd; i++) for (int j = i; j > 0 && deps[j - 1].plan > deps[j].plan; j--) { Dep t = deps[j]; deps[j] = deps[j - 1]; deps[j - 1] = t; }
    for (int i = 0; i < nd; i++) {
        Dep &d = deps[i]; if (d.plan == -999999) continue;
        int t = SlotPlace(d.plan, false); if (NcOf(d.cs) >= 0) { CtotClear(d.cs); continue; }
        if (t - d.plan >= 5) CtotSet(d.cs, now + t);       // 5 min ou mais de atraso: leva CTOT
        else CtotClear(d.cs);
    }
    // 4) limpar CTOT de voos que ja nao existem
    for (int i = 0; i < 64; i++) if (g_ctot[i].used && !pl->FlightPlanSelect(g_ctot[i].cs).IsValid()) g_ctot[i].used = false;
    CtotTell();
}
