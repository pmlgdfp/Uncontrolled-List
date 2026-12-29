// ======================================================================
//  Sequencia de pista (fitas eletronicas) - lista vertical unica com linha vermelha
//  Acima da linha: aterragens (e descolagens ja alinhadas). Abaixo: rolagens (partidas e chegadas no chao).
//  Regras:
//   - entrada automatica: partidas em baixo com PUSH (ou quando a TWR as assume no chao); em cima, por ordem
//     de ETO, tudo o que a TWR assume no ar: finais, circuitos e VFR.
//   - saida automatica: quando o APP (ou outro orgao que nao a TWR/GND/DEL de Faro) assume, ou quando
//     a chegada entra na stand.
//   - o ATC muda a ordem arrastando e tira qualquer fita a mao (botao direito): PUSH cancelado, partida
//     que o APP ainda nao assumiu, borrego... A fita tirada a mao so volta se a situacao mudar
//     (ex.: borrego que o APP leva e a TWR volta a assumir na final).
// ======================================================================
// rwy = fita na pista (ficam sempre no fim de g_above, junto da linha); seen = ja se viu o aviao na pista; fl = V (1) e L (2) acesos; g = estado no chao; atd = hora a que descolou;
// act = ja mexeu (PUSH, TAXI...) ou e uma chegada; hand = posta neste sitio a mao; key = ordem das que estao paradas (hora de saida); pos = quando se viu no radar pela ultima vez
struct Strip { char cs[12] = ""; char stand[8] = ""; char box[4] = ""; bool arr = false; bool standManual = false; DWORD still = 0; bool aut = false; bool rwy = false, seen = false, act = false, hand = false; unsigned char fl = 0, g = 0; bool out = false; DWORD in = 0, hold = 0; short atd = -1, key = 0; DWORD pos = 0; };
enum { SQ_N = 48 };                                      // fitas de cada lado da linha
static char g_editCs[12] = "";   // fita a ser editada (caixa ou stand)
static Strip g_above[SQ_N]; static int g_na = 0;   // [0] = topo ... [na-1] = junto a linha
static Strip g_below[SQ_N]; static int g_nb = 0;   // [0] = junto a linha ... [nb-1] = fundo
struct Dismiss { char cs[12]; DWORD t; bool used; char lastGs[8]; bool man; };   // man = tirada a mao
static Dismiss g_dismiss[32];
struct StandMap { char cs[12]; char st[8]; bool used; };
static StandMap g_standOf[64];
struct StandPoly { char name[8]; int n; double la[8], lo[8]; double span; char use[10]; int prio; };
static StandPoly *g_stands = 0; static int g_nStands = 0;
static int g_rowsA = 5, g_rowsB = 15;   // fitas visiveis: acima da linha (chegadas) e abaixo (partidas)
static int SeqHeight();   // fitas visiveis de cada lado da linha
// v152: tamanho das duas listas do solo (RWY Sequence e ARR / DEP Timer), em % do desenho base. Muda-se a puxar pelo canto de baixo
static int g_sk = 100;
static int Sk(int v) { return (v * g_sk + 50) / 100; }
#define SQ_WB 264                                        // v164: menos largas, para a lista das chegadas caber ao lado
#define TM_WB 196
#define SQ_W Sk(SQ_WB)
#define SQ_TB Sk(13)
#define SQ_ROW Sk(26)
#define SQ_SH (Sk(26) - 2)
#define TM_W Sk(TM_WB)
#define AR_W Sk(150)
static bool ArGone(const char *cs);                      // labels/entry_triangle.h: chegada que ja parou na stand
static char g_dragCs[12] = ""; static int g_dragY = 0; static void *g_dragScr = 0;

extern "C" {
__declspec(dllimport) BOOL WINAPI ReadFile(HANDLE, void *, DWORD, DWORD *, void *);
__declspec(dllimport) BOOL WINAPI CloseHandle(HANDLE);
__declspec(dllimport) DWORD WINAPI GetFileSize(HANDLE, DWORD *);
__declspec(dllimport) DWORD WINAPI GetModuleFileNameA(HANDLE, char *, DWORD);
struct LFR_SYSTEMTIME { unsigned short wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds; };
__declspec(dllimport) void WINAPI GetSystemTime(LFR_SYSTEMTIME *);
}

static bool hasSub(const char *s, const char *sub) {
    if (!s) return false;
    for (; *s; s++) if (istarts(s, sub)) return true;
    return false;
}
static double parseCoord(const char *s) {   // N037.01.03.679
    if (!s || !*s) return 0;
    char h = upc(*s); s++;
    double v[4] = {0, 0, 0, 0}; int k = 0; double frac = 0, div = 1; bool infrac = false;
    for (; *s && *s != ':' && *s != '\r' && *s != '\n' && k < 4; s++) {
        if (*s == '.') { if (k < 3) { k++; } else infrac = true; continue; }
        if (*s < '0' || *s > '9') continue;
        if (k == 3 && infrac) { div *= 10; frac += (*s - '0') / div; }
        else v[k] = v[k] * 10 + (*s - '0');
    }
    double r = v[0] + v[1] / 60.0 + (v[2] + v[3] / 1000.0) / 3600.0;
    (void)frac;
    return (h == 'S' || h == 'W') ? -r : r;
}
// le os poligonos das stands de Faro do ficheiro do Ground Radar
static void LoadStands() {
    char path[300]; DWORD n = GetModuleFileNameA(0, path, 260);
    int k = (int)n; while (k > 0 && path[k - 1] != '\\') k--;
    path[k] = 0;
    const char *rel = "LPPC\\Plugins\\GroundRadar\\GRpluginStands.txt";
    int j = 0; while (rel[j] && k + j < 298) { path[k + j] = rel[j]; j++; } path[k + j] = 0;
    HANDLE h = CreateFileA(path, 0x80000000 /*GENERIC_READ*/, 1 /*SHARE_READ*/, 0, 3 /*OPEN_EXISTING*/, 0x80, 0);
    if (h == (HANDLE)(long)-1 || !h) return;
    DWORD sz = GetFileSize(h, 0);
    if (sz == 0xFFFFFFFF || sz > 4000000) { CloseHandle(h); return; }
    char *buf = (char *)HeapAlloc(GetProcessHeap(), 0, sz + 1);
    DWORD rd = 0; ReadFile(h, buf, sz, &rd, 0); CloseHandle(h); buf[rd] = 0;
    g_stands = (StandPoly *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(StandPoly) * 200);
    StandPoly *cur = 0;
    for (char *p = buf; *p;) {
        char *e = p; while (*e && *e != '\n') e++;
        if (istarts(p, "STAND:") && istarts(p + 6, g_apt) && p[10] == ':') {
            cur = 0;
            if (g_nStands < 200) {
                cur = &g_stands[g_nStands++]; cur->n = 0;
                int q = 0; const char *s = p + 11;
                while (*s && *s != ':' && *s != '\r' && *s != '\n' && q < 7) cur->name[q++] = *s++;
                cur->name[q] = 0;
                if (*s == ':') {                                        // o formato com o centro e o raio (STAND:LPFR:201:N037...:W007...:20): fica com oito lados
                    const char *b = s + 1; while (*b && *b != ':' && *b != '\n') b++; const char *r = *b == ':' ? b + 1 : b; while (*r && *r != ':' && *r != '\n') r++; int m = 0; if (*r == ':') for (r++; *r >= '0' && *r <= '9'; r++) m = m * 10 + (*r - '0');
                    if (m > 2 && m < 200) { const double la = parseCoord(s + 1), lo = parseCoord(b + 1), co = sind(90.0 - la); for (int i = 0; i < 8; i++) { const double g = 22.5 + 45.0 * i; cur->la[i] = la + m * 1.05 * sind(90.0 - g) / 111132.0; cur->lo[i] = lo + m * 1.05 * sind(g) / 111132.0 / (co > 0.1 ? co : 0.1); } cur->n = 8; }
                }
            }
        } else if (istarts(p, "STAND:")) cur = 0;
        else if (cur && istarts(p, "WINGSPAN:")) {   // envergadura maxima (m)
            double v = 0, d = 0; for (const char *s = p + 9; (*s >= '0' && *s <= '9') || *s == '.'; s++) { if (*s == '.') d = 1; else if (d) { d *= 10; v += (*s - '0') / d; } else v = v * 10 + (*s - '0'); }
            cur->span = v;
        }
        else if (cur && istarts(p, "USE:")) { int q = 0; for (const char *s = p + 4; *s > ' ' && q < 9; s++) cur->use[q++] = upc(*s); cur->use[q] = 0; }
        else if (cur && istarts(p, "PRIORITY:")) { const char *s = p + 9; int sg = 1; if (*s == '-') { sg = -1; s++; } int v = 0; while (*s >= '0' && *s <= '9') v = v * 10 + (*s++ - '0'); cur->prio = sg * v; }
        else if (cur && istarts(p, "COORD:") && cur->n < 8) {
            const char *a = p + 6; const char *b = a; while (*b && *b != ':') b++;
            if (*b == ':') { cur->la[cur->n] = parseCoord(a); cur->lo[cur->n] = parseCoord(b + 1); cur->n++; }
        }
        p = *e ? e + 1 : e;
    }
    HeapFree(GetProcessHeap(), 0, buf);
}
static const char *StandAt(CPosition ac) {
    double la = ac.m_Latitude, lo = ac.m_Longitude;
    const char *best = ""; double bd = 1e9;
    for (int i = 0; i < g_nStands; i++) {
        StandPoly &s = g_stands[i];
        if (s.n < 3) continue;
        bool in = false;
        for (int a = 0, b = s.n - 1; a < s.n; b = a++)
            if (((s.la[a] > la) != (s.la[b] > la)) &&
                (lo < (s.lo[b] - s.lo[a]) * (la - s.la[a]) / (s.la[b] - s.la[a]) + s.lo[a])) in = !in;
        if (in) return s.name;
        double cla = 0, clo = 0; for (int a = 0; a < s.n; a++) { cla += s.la[a]; clo += s.lo[a]; }
        CPosition c; c.m_Latitude = cla / s.n; c.m_Longitude = clo / s.n;
        double d = c.DistanceTo(ac);
        if (d < bd) { bd = d; best = s.name; }
    }
    return bd < 0.025 ? best : "";   // ate ~45 m do centro da stand
}
// ultima ETA de cada chegada (para continuar a mostrar depois de aterrar)
struct EtaMap { char cs[12]; char eta[6]; bool used; };
static EtaMap g_etaOf[64];
static const char *EtaOf(const char *cs) {
    for (int i = 0; i < 64; i++) if (g_etaOf[i].used && ieq(g_etaOf[i].cs, cs)) return g_etaOf[i].eta;
    return "";
}
static void SetEtaOf(const char *cs, const char *eta) {
    int f = -1;
    for (int i = 0; i < 64; i++) {
        if (g_etaOf[i].used && ieq(g_etaOf[i].cs, cs)) { f = i; break; }
        if (!g_etaOf[i].used && f < 0) f = i;
    }
    if (f < 0) f = 0;
    scpy(g_etaOf[f].cs, cs, 12); scpy(g_etaOf[f].eta, eta, 6); g_etaOf[f].used = true;
}
static const char *StandOf(const char *cs) {
    for (int i = 0; i < 64; i++) if (g_standOf[i].used && ieq(g_standOf[i].cs, cs)) return g_standOf[i].st;
    return "";
}
static void SetStandOf(const char *cs, const char *st) {
    int f = -1;
    for (int i = 0; i < 64; i++) {
        if (g_standOf[i].used && ieq(g_standOf[i].cs, cs)) { f = i; break; }
        if (!g_standOf[i].used && f < 0) f = i;
    }
    if (f < 0) f = 0;
    scpy(g_standOf[f].cs, cs, 12); scpy(g_standOf[f].st, st, 8); g_standOf[f].used = true;
}
// stand ocupada (avião parado la dentro) ou ja atribuida a outro? devolve o indicativo, ou ""
static bool StillComing(CPlugIn *pl, const char *cs) {   // chegada a Faro que ainda nao estacionou?
    CFlightPlan fp = pl->FlightPlanSelect(cs);
    if (!fp.IsValid() || !ieq(fp.GetFlightPlanData().GetDestination(), g_apt)) return false;
    CRadarTarget rt = pl->RadarTargetSelect(cs);
    if (!rt.IsValid() || !rt.GetPosition().IsValid()) return true;
    CRadarTargetPositionData p = rt.GetPosition();
    if (p.GetPressureAltitude() - g_elev > 300 || p.GetReportedGS() > 3) return true;
    return !*StandAt(p.GetPosition());                      // parado fora de uma stand (ex.: a rolar com paragem)
}
static const char *StandBusy(CPlugIn *pl, const char *stand, const char *except) {
    for (int i = 0; i < 64; i++)
        if (g_standOf[i].used && ieq(g_standOf[i].st, stand) && !ieq(g_standOf[i].cs, except) && StillComing(pl, g_standOf[i].cs)) return g_standOf[i].cs;
    for (int i = 0; i < g_na; i++) if (g_above[i].arr && ieq(g_above[i].stand, stand) && !ieq(g_above[i].cs, except) && StillComing(pl, g_above[i].cs)) return g_above[i].cs;
    for (int i = 0; i < g_nb; i++) if (g_below[i].arr && ieq(g_below[i].stand, stand) && !ieq(g_below[i].cs, except) && StillComing(pl, g_below[i].cs)) return g_below[i].cs;
    for (CRadarTarget rt = pl->RadarTargetSelectFirst(); rt.IsValid(); rt = pl->RadarTargetSelectNext(rt)) {
        if (ieq(rt.GetCallsign(), except)) continue;
        CRadarTargetPositionData p = rt.GetPosition();
        if (!p.IsValid() || p.GetReportedGS() > 3 || p.GetPressureAltitude() - g_elev > 300) continue;
        if (ieq(StandAt(p.GetPosition()), stand)) return rt.GetCallsign();
    }
    return "";
}
// stand das partidas: a stand onde o aviao esta parado (fica memorizada depois do push) ou a escrita a mao
struct DepStand { char cs[12]; char st[8]; bool man; bool used; };
static DepStand g_depSt[64];
static DepStand *DepStandGet(const char *cs, bool make) {
    int f = -1;
    for (int i = 0; i < 64; i++) {
        if (g_depSt[i].used && ieq(g_depSt[i].cs, cs)) return &g_depSt[i];
        if (!g_depSt[i].used && f < 0) f = i;
    }
    if (!make) return 0;
    if (f < 0) f = 0;
    scpy(g_depSt[f].cs, cs, 12); g_depSt[f].st[0] = 0; g_depSt[f].man = false; g_depSt[f].used = true;
    return &g_depSt[f];
}
static char g_depEditCs[12] = "";
static char g_txtEditCs[12] = "";   // voo a quem se esta a escrever o TEXT2
// estado no chao (STS) como o Ground Radar o mostra: os estados proprios do GR (READY = "On Freq", DEICE,
// LINE UP) so chegam pela mensagem no scratch pad; os do EuroScope vem do proprio plano
struct GsRec { char cs[12]; char t[10]; bool used; };
static GsRec g_gs[64];
static const char *GsMap(const char *s) {
    if (!s || !*s) return 0;
    if (ieq(s, "ONFREQ")) return "READY";
    if (ieq(s, "DE-ICE") || ieq(s, "DEICE")) return "DEICE";
    if (ieq(s, "LINEUP")) return "LINE UP";
    if (ieq(s, "STUP") || ieq(s, "ST-UP")) return "START UP";
    if (ieq(s, "PUSH")) return "PUSH";
    if (ieq(s, "TAXI") || ieq(s, "TXIN")) return "TAXI";
    if (ieq(s, "DEPA")) return "TAKE OFF";
    if (ieq(s, "PARK")) return "PARKED";
    if (ieq(s, "NSTS") || ieq(s, "NOSTATE")) return "";
    return 0;
}
static void GsSet(const char *cs, const char *raw) {
    const char *t = GsMap(raw); if (!t) return;
    int f = -1;
    for (int i = 0; i < 64; i++) { if (g_gs[i].used && ieq(g_gs[i].cs, cs)) { f = i; break; } if (!g_gs[i].used && f < 0) f = i; }
    if (f < 0) f = 0;
    scpy(g_gs[f].cs, cs, 12); scpy(g_gs[f].t, t, 10); g_gs[f].used = true;
}
static const char *GsText(CFlightPlan &fp) {
    for (int i = 0; i < 64; i++) if (g_gs[i].used && ieq(g_gs[i].cs, fp.GetCallsign())) return g_gs[i].t;
    const char *t = GsMap(fp.GetGroundState()); return t ? t : "";
}
static int standCmp(const char *a, const char *b) {   // ordem numerica (201 < 1001)
    int la = slen(a), lb = slen(b);
    if (la != lb) return la - lb;
    for (; *a && *b; a++, b++) if (upc(*a) != upc(*b)) return upc(*a) - upc(*b);
    return 0;
}
// stand automatica quando o Ground Radar ainda nao partilhou nenhuma: como o GR faz - so stands livres que
// servem o aviao (categoria e envergadura), primeiro as de prioridade mais alta, depois a mais justa
static const char *AutoStand(CPlugIn *pl, const char *cs) {
    CFlightPlan fp = pl->FlightPlanSelect(cs); if (!fp.IsValid()) return "";
    char wtc = fp.GetFlightPlanData().GetAircraftWtc();
    double need = (wtc == 'H' || wtc == 'J') ? 47.0 : (wtc == 'M' ? 30.0 : 0.0);
    bool airline = slen(cs) > 3;
    for (int i = 0; i < 3 && airline; i++) if (upc(cs[i]) < 'A' || upc(cs[i]) > 'Z') airline = false;
    if (airline && (cs[3] < '0' || cs[3] > '9')) airline = false;
    char cat = airline ? 'A' : 'P';
    int best = -1;
    for (int i = 0; i < g_nStands; i++) {
        StandPoly &s = g_stands[i];
        if (s.n < 3) continue;
        if (s.use[0]) { bool ok = false; for (const char *u = s.use; *u; u++) if (*u == cat) ok = true; if (!ok) continue; }
        if (s.span > 0 && s.span < need) continue;
        if (*StandBusy(pl, s.name, cs)) continue;
        if (best < 0) { best = i; continue; }
        StandPoly &b = g_stands[best];
        if (s.prio > b.prio || (s.prio == b.prio && (s.span < b.span || (s.span == b.span && standCmp(s.name, b.name) < 0)))) best = i;
    }
    return best >= 0 ? g_stands[best].name : "";
}
static bool IsDismissed(const char *cs) {
    for (int i = 0; i < 32; i++) if (g_dismiss[i].used && ieq(g_dismiss[i].cs, cs)) return true;
    return false;
}
static void DoDismiss(const char *cs, const char *gs = "", bool man = false) {
    int f = 0; DWORD old = 0xFFFFFFFF;
    for (int i = 0; i < 32; i++) {
        if (!g_dismiss[i].used) { f = i; break; }
        if (g_dismiss[i].t < old) { old = g_dismiss[i].t; f = i; }
    }
    scpy(g_dismiss[f].cs, cs, 12); g_dismiss[f].t = GetTickCount(); g_dismiss[f].used = true; g_dismiss[f].man = man;
    scpy(g_dismiss[f].lastGs, gs ? gs : "", 8);
}
static Dismiss *FindDismiss(const char *cs) {
    for (int i = 0; i < 32; i++) if (g_dismiss[i].used && ieq(g_dismiss[i].cs, cs)) return &g_dismiss[i];
    return 0;
}
static bool SeqFind(const char *cs, int &side, int &idx) {
    for (int i = 0; i < g_na; i++) if (ieq(g_above[i].cs, cs)) { side = 0; idx = i; return true; }
    for (int i = 0; i < g_nb; i++) if (ieq(g_below[i].cs, cs)) { side = 1; idx = i; return true; }
    return false;
}
static Strip SeqTake(int side, int idx) {
    Strip *v = side ? g_below : g_above; int &n = side ? g_nb : g_na;
    Strip s = v[idx];
    for (int i = idx; i < n - 1; i++) v[i] = v[i + 1];
    n--;
    return s;
}
static void SeqPut(int side, int idx, const Strip &s) {
    Strip *v = side ? g_below : g_above; int &n = side ? g_nb : g_na;
    if (n >= SQ_N) return;
    if (idx < 0) idx = 0; if (idx > n) idx = n;
    if (!side) { int a = 0; while (a < n && !v[a].rwy) a++; if (s.rwy ? idx < a : idx > a) idx = a; }
    for (int i = n; i > idx; i--) v[i] = v[i - 1];
    v[idx] = s; n++;
}
// v134: chegada estabelecida na final da 28 ou da 10 (alinhada com a pista, a descer na ladeira ou abaixo dela)? Serve para
// a fita entrar sozinha quando a TWR e outro controlador e nao assume o aviao. .LFRFINAL 10 = a 10 NM; 0 = so quando a TWR assume
static int g_finNm = 10;
static bool OnFinal(CRadarTarget &rt, double maxNm) {
    if (!rt.IsValid() || !rt.GetPosition().IsValid()) return false;
    CRadarTargetPositionData pos = rt.GetPosition(); CPosition ac = pos.GetPosition();
    int agl = pos.GetPressureAltitude() - g_elev, gs = pos.GetReportedGS();
    if (agl < 0 || gs < 50 || gs > 260) return false;
    CPosition t10 = P(THR10_LA, THR10_LO), t28 = P(THR28_LA, THR28_LO);
    double crs = t10.DirectionTo(t28);                               // rumo verdadeiro da pista 10
    for (int r = 0; r < 2; r++) {
        CPosition &th = r ? t10 : t28; double out = r ? crs + 180.0 : crs;   // da pista para fora, pela final (28: para leste)
        double d = th.DistanceTo(ac), b = th.DirectionTo(ac) - out;
        double along = d * sind(b + 90.0), xt = absd(d * sind(b));
        if (along < 0.0 || along > maxNm || xt > 0.25 + 0.07 * along) continue;
        if (agl > 1500 + along * 400.0) continue;                    // muito acima: esta so a passar por cima
        double h = TrkOf(rt) - (out + 180.0);
        if (sind(h + 90.0) < 0.82) continue;                         // rumo a mais de 35 graus da pista
        return true;
    }
    return false;
}
// ainda fora da final, mas a virar para ela: chega ao eixo da pista em menos de sec segundos, entre 3 e 13 NM da cabeceira
static bool Joins(CRadarTarget &rt, double sec) {
    if (!rt.IsValid() || !rt.GetPosition().IsValid()) return false; CRadarTargetPositionData pos = rt.GetPosition(); const CPosition ac = pos.GetPosition(); const int agl = pos.GetPressureAltitude() - g_elev, gs = pos.GetReportedGS(); if (agl < 500 || gs < 60 || gs > 300) return false;
    CPosition t10 = P(THR10_LA, THR10_LO), t28 = P(THR28_LA, THR28_LO); const double crs = t10.DirectionTo(t28), trk = TrkOf(rt);
    for (int r = 0; r < 2; r++) {
        CPosition &th = r ? t10 : t28; const double out = r ? crs + 180.0 : crs, d = th.DistanceTo(ac), b = th.DirectionTo(ac) - out, x = d * sind(b), vx = gs * sind(trk - out), va = gs * sind(trk - out + 90.0);   // x = ao lado do eixo; out = da cabeceira para fora
        if (x * vx >= 0 || absd(x) > 7.0) continue; const double t = absd(x / vx) * 3600.0, al = d * sind(b + 90.0) + va * t / 3600.0; if (t <= sec && al > 3.0 && al < 13.0 && agl < 1500 + al * 400.0) return true;
    }
    return false;
}
// a aeronave e seguida pela TWR de Faro?
static bool TwrTracked(CPlugIn *pl, CFlightPlan &fp, bool twrOnline, double distNm) {
    const char *t = fp.GetTrackingControllerCallsign();
    if (t && *t && istarts(t, g_apt) && hasSub(t, "TWR")) return true;
    if (fp.GetTrackingControllerIsMe()) {
        const char *me = pl->ControllerMyself().GetCallsign();
        if (me && istarts(me, g_apt) && hasSub(me, "TWR")) return true;
        if (!twrOnline && distNm < 12.0) return true;   // sem TWR ligada: quem controla Faro faz de TWR
    }
    return false;
}
// assumida por outro orgao que nao a TWR/GND/DEL de Faro (ex.: APP, CTR)?
static bool TrackedByOther(CFlightPlan &fp) {
    if (fp.GetTrackingControllerIsMe()) return false;
    const char *t = fp.GetTrackingControllerCallsign();
    if (!t || !*t) return false;
    if (istarts(t, g_apt) && (hasSub(t, "TWR") || hasSub(t, "GND") || hasSub(t, "DEL"))) return false;
    return true;
}
static void Undismiss(const char *cs) {
    for (int i = 0; i < 32; i++) if (g_dismiss[i].used && ieq(g_dismiss[i].cs, cs)) g_dismiss[i].used = false;
}
static bool IsDepState(const char *g) {
    return g && (ieq(g, "PUSH") || ieq(g, "TAXI") || ieq(g, "DEPA") || ieq(g, "LINEUP") || ieq(g, "LINE UP"));
}

// v209: partida ainda parada ou a rolar neste aeroporto, com o plano de voo ja enviado: entra sozinha na lista, para dar a autorizacao daqui
static bool SqHere(CFlightPlanData &fd, bool hasPos, double dmin, int agl, int gs) { return hasPos && fd.IsReceived() && ieq(fd.GetOrigin(), g_apt) && dmin < 5.0 && gs < 50 && agl < 1500; }
static bool SqStill(CRadarTarget &r) { if (!r.IsValid() || !r.GetPosition().IsValid()) return false; CRadarTargetPositionData p = r.GetPosition(); return p.GetReportedGS() < 50 && p.GetPressureAltitude() - g_elev < 1500; }   // no chao
static int SqAct() { return g_nb; }                                     // aqui estao so as que ja mexeram
// dentro do contorno de um stand (o StandAt tambem aceita quem esta perto dele)
static bool StandIn(CPosition ac) {
    const double la = ac.m_Latitude, lo = ac.m_Longitude;
    for (int i = 0; i < g_nStands; i++) {
        const StandPoly &s = g_stands[i]; bool in = false; if (s.n < 3) continue;
        for (int a = 0, b = s.n - 1; a < s.n; b = a++) if (((s.la[a] > la) != (s.la[b] > la)) && (lo < (s.lo[b] - s.lo[a]) * (la - s.la[a]) / (s.la[b] - s.la[a]) + s.lo[a])) in = !in;
        if (in) return true;
    }
    return false;
}
enum { SQ_OUT = 5000 };                                                 // sai da lista 5 s depois de entrar no stand
static bool SqParks(CPosition ac, int gs) { return gs < 3 ? *StandAt(ac) != 0 : gs < 10 && StandIn(ac); }
// partida que ja mexeu: PUSH, TAXI, LINE UP ou TAKE OFF; sem estado, se a TWR a tem e ja saiu do stand
static bool SqMoved(CFlightPlan &fp, bool twr, bool hasPos, CPosition ac, int agl, int gs) {
    const char *g = fp.GetGroundState(); if (g && ieq(g, "PARK")) return false; if (IsDepState(g)) return true;
    return twr && hasPos && (gs >= 5 || agl > 300 || !*StandAt(ac));
}

static DWORD g_pkAt = 0; static void SyMark(); static void PkMark() { g_pkAt = Nz(GetTickCount()); }   // mudou-se a DEP Sequence a mao: segue para os outros controladores (tower/strip_sync.h)
static void PkTake(const char *cs, char *box);                           // tower/dep_sequence.h: a letra que a calha ja tinha na DEP Sequence
static void SeqUpdate(CPlugIn *pl) {
    DWORD now = GetTickCount();
    for (int i = 0; i < 64; i++) {   // esquecer stands de voos que ja nao existem
        if (g_standOf[i].used && !pl->FlightPlanSelect(g_standOf[i].cs).IsValid()) g_standOf[i].used = false;
        if (g_depSt[i].used && !pl->FlightPlanSelect(g_depSt[i].cs).IsValid()) g_depSt[i].used = false;
        if (g_gs[i].used && !pl->FlightPlanSelect(g_gs[i].cs).IsValid()) g_gs[i].used = false;
    }
    CPosition t10 = P(THR10_LA, THR10_LO), t28 = P(THR28_LA, THR28_LO);
    bool twrOnline = false;
    for (CController c = pl->ControllerSelectFirst(); c.IsValid(); c = pl->ControllerSelectNext(c))
        if (c.IsController() && istarts(c.GetCallsign(), g_apt) && hasSub(c.GetCallsign(), "TWR")) twrOnline = true;
    { CController me = pl->ControllerMyself();
      if (me.IsValid() && istarts(me.GetCallsign(), g_apt) && hasSub(me.GetCallsign(), "TWR")) twrOnline = true; }
    for (int i = 0; i < 32; i++) if (g_dismiss[i].used && now - g_dismiss[i].t > 3 * 3600000) g_dismiss[i].used = false;

    // 1) entradas novas (pelos planos de voo: as partidas entram com PUSH mesmo sem modo C)
    for (CFlightPlan fp = pl->FlightPlanSelectFirst(); fp.IsValid(); fp = pl->FlightPlanSelectNext(fp)) {
        const char *cs = fp.GetCallsign();
        int sd, ix;
        if (!cs || !*cs || SeqFind(cs, sd, ix)) continue;
        bool dism = IsDismissed(cs);
        CFlightPlanData fd = fp.GetFlightPlanData();
        CRadarTarget rt = pl->RadarTargetSelect(cs);
        bool hasPos = rt.IsValid() && rt.GetPosition().IsValid();
        CRadarTargetPositionData pos; CPosition ac; int agl = 0, gs = 0; double dmin = 0;
        if (hasPos) {
            pos = rt.GetPosition(); ac = pos.GetPosition();
            agl = pos.GetPressureAltitude() - g_elev; gs = pos.GetReportedGS();
            double d10 = t10.DistanceTo(ac), d28 = t28.DistanceTo(ac); dmin = d10 < d28 ? d10 : d28;
        }
        bool twr = TwrTracked(pl, fp, twrOnline, hasPos ? dmin : 0.0);
        bool vfr = fp.GetFlightPlanData().GetPlanType() && upc(fp.GetFlightPlanData().GetPlanType()[0]) == 'V';
        bool depCond = ieq(fd.GetOrigin(), g_apt) && SqMoved(fp, twr, hasPos, ac, agl, gs) &&
                       (!hasPos || (dmin < 3.0 && (agl < 300 || gs < 50)));
        const bool near = g_finNm > 0 && hasPos && (OnFinal(rt, g_finNm + 2.0) || (ieq(fd.GetDestination(), g_apt) && Joins(rt, 90.0))); bool fin = !twr && near; if (twr && !vfr && g_finNm > 0 && !near) fin = false;   // a TWR nao assumiu, mas ja esta na final
        bool arrCond = hasPos && agl > 150 && gs > 60 && dmin < 40.0 && ((twr && (vfr || !g_finNm)) || near) &&
                       (ieq(fd.GetDestination(), g_apt) || vfr || ieq(fd.GetOrigin(), fd.GetDestination()));
        if (dism) {   // tirada (a mao ou na stand): so volta se a situacao mudar
            Dismiss *d = FindDismiss(cs); const char *cg = fp.GetGroundState(); if (!cg) cg = "";
            bool newDep = IsDepState(cg) && d && !ieq(cg, d->lastGs);   // ex.: voltou a pedir PUSH
            if ((!depCond && !arrCond) || newDep) Undismiss(cs);
            else { if (d) scpy(d->lastGs, cg, 8); continue; }
        }
        if (depCond) {
            Strip s; scpy(s.cs, cs, 12); scpy(s.stand, hasPos ? StandAt(ac) : "", 8); s.box[0] = 0; s.aut = false;
            s.arr = false; s.standManual = false; s.still = s.pos = now; PkTake(cs, s.box); if (s.box[0] && g_pkAt) SyMark();
            SeqPut(1, g_nb, s);                       // partida: entra no fundo
        } else if (arrCond) {   // final, circuito ou VFR assumido pela TWR
            Strip s; scpy(s.cs, cs, 12); scpy(s.stand, StandOf(cs), 8); s.box[0] = 0; s.aut = fin;
            s.arr = true; s.standManual = false; s.still = s.pos = s.in = now;
            // chegada: entra por ordem de ETO, de cima para baixo (a mais longe fica em cima)
            double eto = dmin / (double)gs;
            int at = 0;
            for (int j = 0; j < g_na && !g_above[j].rwy; j++) {                    // v228: pode haver partidas pelo meio (line up behind)
                if (!g_above[j].arr) continue;
                CRadarTarget o = pl->RadarTargetSelect(g_above[j].cs);
                if (!o.IsValid()) break;
                CRadarTargetPositionData op = o.GetPosition();
                CPosition oa = op.GetPosition();
                double od = t10.DistanceTo(oa); double o2 = t28.DistanceTo(oa); if (o2 < od) od = o2;
                int og = op.GetReportedGS(); if (og < 60) break;
                if (od / (double)og > eto) at = j + 1; else break;
            }
            SeqPut(0, at, s);
        }
    }
    // 2) saidas
    for (int side = 0; side < 2; side++) {
        Strip *v = side ? g_below : g_above; int &n = side ? g_nb : g_na;
        for (int i = 0; i < n; i++) {
            Strip &s = v[i];
            CFlightPlan fp = pl->FlightPlanSelect(s.cs);
            CRadarTarget rt = pl->RadarTargetSelect(s.cs);
            bool rem = false, back = false;
            if (!fp.IsValid()) rem = true;                                   // desligou
            else if (TrackedByOther(fp) && !(side && !s.arr && SqStill(rt))) {   // o APP (ou outro orgao) assumiu; enquanto esta no chao, a partida nao sai da lista
                rem = true;
                // entrou sozinha na final e o APP continua com ela: fica ate borregar e ir embora (ou ate a stand)
                if (s.arr && s.aut && rt.IsValid() && rt.GetPosition().IsValid()) {
                    CRadarTargetPositionData q = rt.GetPosition(); CPosition qa = q.GetPosition();
                    int ag = q.GetPressureAltitude() - g_elev; double q1 = t10.DistanceTo(qa), q2 = t28.DistanceTo(qa); if (q2 < q1) q1 = q2;
                    if (OnFinal(rt, g_finNm + 5.0) || Joins(rt, 150.0)) s.in = now; if (now - s.in < 60000 || ag < 600 || (q1 < 2.0 && rt.GetVerticalSpeed() < 300)) rem = false;
                }
                if (s.arr && ieq(fp.GetGroundState(), "PARK")) rem = true;
            }
            else if (s.arr) {
                if (s.aut && TwrTracked(pl, fp, twrOnline, 99.0)) s.aut = false;   // a TWR acabou por assumir: passa a ser como as outras
                if (ieq(fp.GetGroundState(), "PARK")) rem = true;             // chegou a stand
            } else {
                const char *g = fp.GetGroundState();
                bool twr = TwrTracked(pl, fp, twrOnline, 0.0);
                if (rt.IsValid() && rt.GetPosition().IsValid()) s.pos = now;
                if ((!g || !*g || ieq(g, "NSTS")) && !twr && !(s.hold && now - s.hold < 5000)) rem = true;       // tiraram o PUSH (e a TWR nao a tem)
                else if (g && ieq(g, "PARK")) rem = true;
            }
            if (!rem && rt.IsValid() && rt.GetPosition().IsValid()) {
                CRadarTargetPositionData pos = rt.GetPosition();
                CPosition ac = pos.GetPosition();
                int agl = pos.GetPressureAltitude() - g_elev;
                double d10 = t10.DistanceTo(ac), d28 = t28.DistanceTo(ac), dmin = d10 < d28 ? d10 : d28;
                int gs = pos.GetReportedGS(); int cg = CalcSpeed(rt, pos); if (cg >= 0 && cg < gs) gs = cg;
                if (gs >= 3) s.still = now;
                if (!s.arr && !s.standManual) { const DepStand *ds = DepStandGet(s.cs, false); if (ds && ds->st[0]) scpy(s.stand, ds->st, 8); }   // partida: a mesma da Departure List
                if (!s.stand[0] && !s.standManual) {   // stand: atribuida pelo Ground Radar ou, parado, a stand onde esta
                    const char *st = s.arr ? StandOf(s.cs) : "";
                    if (!*st && gs < 3 && agl < 300) st = StandAt(ac);
                    if (!*st && s.arr) st = AutoStand(pl, s.cs);           // AUTO tambem mostra a stand
                    scpy(s.stand, st, 8);
                }
                if (s.arr && ArGone(s.cs)) rem = true;   // entrou na stand
                if (!s.arr && agl < 300) {               // partida (ou circuito) que ja tinha saido e voltou a entrar num stand
                    if (!*StandAt(ac)) { s.out = true; s.in = 0; } else if (!s.out || !SqParks(ac, gs)) s.in = 0; else if (!s.in) s.in = Nz(now); else if (now - s.in >= SQ_OUT) rem = back = true;
                }
                if (dmin > 30.0) rem = true;                                     // ja muito longe (seguranca)
                {   // no ar, ja ninguem a segue e a mais de 10 NM (ex.: VFR que saiu da CTR)
                    const char *t = fp.GetTrackingControllerCallsign();
                    if (agl > 500 && dmin > 10.0 && !fp.GetTrackingControllerIsMe() && !(t && *t) && !(s.aut && (now - s.in < 60000 || OnFinal(rt, g_finNm + 5.0) || Joins(rt, 150.0)))) rem = true;
                }
            }
            if (rem) {
                // chegada que entrou na stand: nao volta a entrar como partida enquanto la estiver (so com novo PUSH)
                if (back || (s.arr && fp.IsValid() && !TrackedByOther(fp))) DoDismiss(s.cs, fp.GetGroundState());
                SeqTake(side, i); i--;
            }
        }
    }
}
static bool SpHid(const char *s) { return istarts(s, "GRP/") || istarts(s, "LFR/"); }   // recados entre plugins (Ground Radar e este): nao sao texto do controlador
static bool g_syOn = true; static DWORD g_syAt = 0; static void SyMark() { g_syAt = Nz(GetTickCount()); }   // v187: mudou-se uma fita a mao: a lista segue para os outros controladores (tower/strip_sync.h)
