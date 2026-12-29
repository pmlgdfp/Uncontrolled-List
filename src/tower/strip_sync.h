// ======================================================================
//  v187: a RWY Sequence e a mesma para todos os que tem o plugin. Quando se muda uma fita a mao (arrastar, tirar, letra do quadrado, stand escolhida) a lista segue para os
//  outros controladores e eles ficam com ela igual. Quem entra depois pede a lista e recebe-a. As entradas e saidas automaticas ja sao iguais em todos (as regras sao as mesmas).
//  Vai pelo scratch pad, como o Ground Radar faz com as stands ("GRP/S/201"): poe-se o texto num voo e logo a seguir o que la estava. O EuroScope so deixa faze-lo num voo que
//  ninguem tem ou que e meu; por isso escolhe-se primeiro um das fitas, no chao e sem texto. .LFRSYNC liga / desliga.
//   LFR/Q<quem 2><conta 1><parte 1><partes 1>/<texto>     LFR/R<quem 2> = "mandem-me a lista"
//   v209: fora de Faro vai em minusculas e com o aeroporto, LFR/q<ICAO>...: cada um so liga ao que e do seu aeroporto. Cada parte do plugin so aplica o que e dela.
//   v215: LFR/H<quem 2><posicao>[!] = "tenho o plugin e estou nesta posicao" (! = resposta); LFR/D... = DEP Sequence: letras, ordem das que se arrastaram e tiradas. No fim de Q e D: o que pode mexer (tower/strip_areas.h),
//     a posicao e, numa resposta, para quem e. De quem so mexe numa parte, so essa parte e que vale: assim a GND e a TWR podem mexer ao mesmo tempo. As versoes anteriores nao ligam a nada disto.
//   texto = acima da linha, de cima para baixo / abaixo / tiradas a mao. Fita = indicativo [=letras do quadrado] [#stand escolhida a mao] [! = partida acima da linha, chegada abaixo]
// ======================================================================
// g_syLv = a minha posicao, 1 a 7 (tower/strip_areas.h); 0 = nao tenho as listas abertas
static char g_zBy[3] = ""; static DWORD g_zAt = 0; static char g_syTo[3] = ""; static bool g_syHi = false, g_pkPn = false; static char g_syLv = '0'; static DWORD g_syHiT = 0; static char g_pkPend[520] = "";
static struct PkIt { char cs[12], bx[4]; bool hd; short mk, ms; } g_pkIn[SQ_N]; static int g_nPkIn = 0; static DWORD g_pkInAt = 0;    // a DEP Sequence como estava da ultima vez que se mandou ou recebeu
static bool g_syTx = false, g_syPn = false; static char g_syMe[3] = "", g_syPend[520] = ""; static int g_syN = 0; static DWORD g_syRe = 0, g_syHave = 0; static bool g_syMine = false;
static struct { char w[2], q, ty; int tot; unsigned got; char b[9][56]; DWORD t; } g_syIn;
static const char SyA[37] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
static const char *SyMe() {                                             // duas letras ao acaso por EuroScope aberto (nao o indicativo: com dois abertos no mesmo PC cada um tem as suas)
    if (!g_syMe[0]) { DWORD h = GetTickCount(); for (int i = 0; i < 24; i++) h = h * 33 + (DWORD)(size_t)g_screens[i]; h = h * 1664525u + 1013904223u; g_syMe[1] = SyA[(h >> 20) % 36]; g_syMe[0] = SyA[(h >> 8) % 36]; } return g_syMe;
}
static bool SyVia(CFlightPlan &f, char m[][72], int n, bool empty) {   // por este voo; false = nao deu
    if (!f.IsValid()) return false; const char *t = f.GetTrackingControllerCallsign(); if (!f.GetTrackingControllerIsMe() && t && *t) return false;
    CFlightPlanControllerAssignedData ad = f.GetControllerAssignedData(); const char *p = ad.GetScratchPadString(); if (!p) p = ""; if ((empty && *p) || slen(p) > 120) return false; char o[128]; scpy(o, p, 128); if (istarts(o, "LFR/")) o[0] = 0;
    for (int i = 0; i < n; i++) if (!ad.SetScratchPadString(m[i])) { if (i) ad.SetScratchPadString(o); return false; } ad.SetScratchPadString(o); return true;
}
static bool SyOut(CPlugIn *pl, char m[][72], int n) {
    g_syTx = true; bool ok = false; const CPosition arp = P(ARP_LA, ARP_LO);
    for (int e = 1; e >= 0 && !ok; e--) {                                // primeiro os que nao tem texto
        for (int i = 0; i < g_nb && !ok; i++) { CFlightPlan f = pl->FlightPlanSelect(g_below[i].cs); ok = SyVia(f, m, n, e != 0); }
        for (int i = 0; i < g_na && !ok; i++) { CFlightPlan f = pl->FlightPlanSelect(g_above[i].cs); ok = SyVia(f, m, n, e != 0); }
        for (int far = 0; far < 3 && !ok; far++) for (CFlightPlan f = pl->FlightPlanSelectFirst(); f.IsValid() && !ok; f = pl->FlightPlanSelectNext(f)) {   // os de Faro; depois outro qualquer a menos de 100 NM; so se nao houver nenhum desses livre, um mais longe
            CFlightPlanData d = f.GetFlightPlanData(); const bool lf = ieq(d.GetOrigin(), g_apt) || ieq(d.GetDestination(), g_apt); CRadarTarget r = f.GetCorrelatedRadarTarget(); const double q = r.IsValid() && r.GetPosition().IsValid() ? arp.DistanceTo(r.GetPosition().GetPosition()) : 9999;
            if (far == 2 ? !lf && q >= 100 && q < 400 : far ? !lf && q < 100 : lf && (ieq(d.GetOrigin(), g_apt) || q < 100)) ok = SyVia(f, m, n, e != 0);
        }
    }
    g_syTx = false; return ok;
}
static int SyMax() { return ieq(g_apt, "LPFR") ? 405 : 365; }           // para caber sempre o fim
static void SyTail(char *o, int &k, const char *to) { o[k++] = '/'; o[k++] = "0123456789ABCDEF"[g_may & 15]; o[k++] = g_syLv; if (to[0]) { o[k++] = to[0]; o[k++] = to[1]; } o[k] = 0; }
static void SyItem(char *o, int &k, const Strip &s, bool below) {
    if (k > SyMax()) return; if (k && o[k - 1] != '/') o[k++] = ','; for (const char *p = s.cs; *p; p++) o[k++] = *p; if (s.box[0]) { o[k++] = '='; for (const char *p = s.box; *p; p++) o[k++] = *p; }
    if (s.standManual) { o[k++] = '#'; for (const char *p = s.stand; *p; p++) o[k++] = *p; } if (s.arr == below) o[k++] = '!';
    if (s.rwy) o[k++] = '*'; if (s.fl || s.hand) { o[k++] = '^'; o[k++] = (char)('0' + s.fl); if (s.hand) o[k++] = 'h'; }   // na pista; V e L; posta a mao neste sitio
}
static int SyHead(char *z, char ty) { int j = 0; for (const char *p = "LFR/"; *p; p++) z[j++] = *p; const bool f = ieq(g_apt, "LPFR"); z[j++] = f ? ty : (char)(ty + 32); if (!f) for (int i = 0; i < 4; i++) z[j++] = g_apt[i]; return j; }
static int SyPack(char ty, const char *o, int k, char m[][72]) {     // parte o texto em recados de 50 letras
    const int C = ieq(g_apt, "LPFR") ? 50 : 46; int n = (k + C - 1) / C; if (n > 9) n = 9; const char q = SyA[g_syN % 36];
    for (int i = 0; i < n; i++) { char *z = m[i]; int j = SyHead(z, ty); z[j++] = SyMe()[0]; z[j++] = SyMe()[1]; z[j++] = q; z[j++] = (char)('1' + i); z[j++] = (char)('0' + n); z[j++] = '/'; for (int c = i * C; c < k && c < (i + 1) * C; c++) z[j++] = o[c]; z[j] = 0; } return n;
}
static bool SySend(CPlugIn *pl, const char *to = "") {
    static char o[520], m[9][72]; int k = 0; const DWORD now = GetTickCount(); for (int i = 0; i < g_na; i++) SyItem(o, k, g_above[i], false); o[k++] = '/'; { const int a = SqAct(); for (int i = 0; i < g_nb; i++) { const Strip &z = g_below[i]; if (i < a || z.box[0] || z.standManual || z.fl) SyItem(o, k, z, true); } } o[k++] = '/';   // as paradas sao iguais em todos: nao e preciso manda-las
    for (int i = 0; i < 32; i++) { const Dismiss &d = g_dismiss[i]; if (!d.used || !d.man || now - d.t > 1800000 || k > SyMax() + 20) continue; if (o[k - 1] != '/') o[k++] = ','; for (const char *p = d.cs; *p; p++) o[k++] = *p; } SyTail(o, k, to);
    const int n = SyPack('Q', o, k, m); if (!SyOut(pl, m, n)) return false; g_syN++; return true;
}
static bool SyHi(CPlugIn *pl, bool re) { static char m[1][72]; int j = SyHead(m[0], 'H'); m[0][j++] = SyMe()[0]; m[0][j++] = SyMe()[1]; m[0][j++] = g_syLv; if (re) m[0][j++] = '!'; m[0][j] = 0; return SyOut(pl, m, 1); }
// ---- DEP Sequence
static bool PkAny() { for (int i = 0; i < g_npk; i++) if (g_pk[i].hand || g_pk[i].box[0]) return true; for (const auto &o : g_pkOff) if (o[0]) return true; return false; }
static bool PkSend(CPlugIn *pl, const char *to = "") {
    static char o[520], m[9][72]; int k = 0, w = 0; for (int i = 0; i < g_npk; i++) {
        Park &p = g_pk[i]; if (!p.hand && !p.box[0]) continue; if (k > SyMax()) break; if (k) o[k++] = ','; for (const char *q = p.cs; *q; q++) o[k++] = *q; if (p.box[0]) { o[k++] = '='; for (const char *q = p.box; *q; q++) o[k++] = *q; } 
        PkIt &t = g_pkIn[w++]; scpy(t.cs, p.cs, 12); scpy(t.bx, p.box, 4); t.hd = p.hand; t.mk = p.mk; t.ms = p.ms; }
    g_nPkIn = w; g_pkInAt = Nz(GetTickCount()); o[k++] = '/'; for (const auto &q : g_pkOff) if (q[0] && k <= SyMax() + 20) { if (o[k - 1] != '/') o[k++] = ','; for (const char *c = q; *c; c++) o[k++] = *c; }
    for (int i = 0; i < g_npk; i++) if (g_pk[i].hand && k <= SyMax() + 10) { const Park &p = g_pk[i]; if (o[k - 1] != '/') o[k++] = ','; const int v = p.mk + 1; o[k++] = '+'; o[k++] = SyA[v / 36 / 36 % 36]; o[k++] = SyA[v / 36 % 36]; o[k++] = SyA[v % 36]; o[k++] = SyA[(p.ms + 36) % 36]; for (const char *c = p.cs; *c; c++) o[k++] = *c; }   // as arrastadas: +<hora 3><antes ou depois 1><indicativo>
    SyTail(o, k, to);
    if (!SyOut(pl, m, SyPack('D', o, k, m))) return false; g_syN++; return true;
}
static void PkLate(Park &p) { if (g_pkInAt && GetTickCount() - g_pkInAt < 1800000) for (int i = 0; i < g_nPkIn; i++) if (ieq(g_pkIn[i].cs, p.cs)) { scpy(p.box, g_pkIn[i].bx, 4); p.hand = g_pkIn[i].hd; p.mk = g_pkIn[i].mk; p.ms = g_pkIn[i].ms; p.key = (short)PkRel(p.hand ? p.mk : p.eo); } }
static bool SyEnd(const char *t, int &F) {                               // o fim do texto: o que quem mandou pode mexer, a posicao, para quem e. false = nao e para mim
    F = AR_ALL; if (!t[0]) return true; F = t[0] >= 'A' ? t[0] - 'A' + 10 : t[0] - '0'; if (!t[1] || !t[2]) return true; if ((t[2] == SyMe()[0] && t[3] == SyMe()[1]) || t[2] == '_') { F = AR_ALL; return true; } return false;
}
static void PkGot() {                                                    // ficar com o que chegou
    g_pkPn = false; static PkIt I[SQ_N]; static char H[32][12]; int n = 0, nh = 0, sec = 0; char tl[8] = "";
    for (const char *p = g_pkPend;;) {
        PkIt t; t.cs[0] = t.bx[0] = 0; t.hd = false; t.mk = t.ms = 0; int k = 0; bool b = false; if (sec == 1 && *p == '+') {               // arrastada
            int v[4]; bool ok = true; for (int i = 0; i < 4; i++) { const char c = p[1 + i]; v[i] = c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'Z' ? c - 'A' + 10 : -1; if (v[i] < 0) { ok = false; break; } } if (ok) p += 5;
            for (; *p && *p != ',' && *p != '/'; p++) if (k < 11) { t.cs[k++] = *p; t.cs[k] = 0; } if (ok) { int q = 0; while (q < n && !ieq(I[q].cs, t.cs)) q++; if (q == n && n < SQ_N) { I[n] = t; n++; } if (q < n) { I[q].hd = true; I[q].mk = (short)(v[0] * 1296 + v[1] * 36 + v[2] - 1); I[q].ms = (short)(v[3] > 18 ? v[3] - 36 : v[3]); } } t.cs[0] = 0;
        } else for (; *p && *p != ',' && *p != '/'; p++) { const char c = *p; if (c == '=') { b = true; k = 0; } else if (c != '!') { char *d = b ? t.bx : t.cs; if (k < (b ? 3 : 11)) { d[k++] = c; d[k] = 0; } } }
        if (t.cs[0]) { if (sec == 0) { if (n < SQ_N) I[n++] = t; } else if (sec == 1) { if (nh < 32) scpy(H[nh++], t.cs, 12); } else scpy(tl, t.cs, 8); } if (!*p) break; if (*p == '/') sec++; p++;
    }
    int F; if (!SyEnd(tl, F) || !(F & AR_PK)) return; g_nPkIn = n; for (int i = 0; i < n; i++) g_pkIn[i] = I[i]; g_pkInAt = Nz(GetTickCount());
    for (int i = 0; i < g_npk; i++) { Park &p = g_pk[i]; if (g_bxCs[0] && ieq(g_bxCs, p.cs)) continue; p.box[0] = 0; p.hand = false; p.key = (short)PkRel(p.eo); PkLate(p); }
    for (auto &o : g_pkOff) if (o[0]) { bool in = false; for (int i = 0; i < nh; i++) if (ieq(H[i], o)) in = true; if (!in) o[0] = 0; } for (int i = 0; i < nh; i++) PkHide(H[i]); PkSort(); RefreshAllLfr();
}
static bool SqFrom(CPlugIn *pl, const char *cs, bool arr) {              // uma fita que ha no outro e aqui nao: pode entrar?
    CFlightPlan f = pl->FlightPlanSelect(cs); if (!f.IsValid()) return false; if (arr) return !ArGone(cs); CRadarTarget r = pl->RadarTargetSelect(cs); CPosition ac; int agl = 0, gs = 0; double d = 0; const bool h = r.IsValid() && r.GetPosition().IsValid();
    if (h) { CRadarTargetPositionData p = r.GetPosition(); ac = p.GetPosition(); agl = p.GetPressureAltitude() - g_elev; gs = p.GetReportedGS(); const double a = P(THR10_LA, THR10_LO).DistanceTo(ac), b = P(THR28_LA, THR28_LO).DistanceTo(ac); d = a < b ? a : b; }
    bool on = false; for (CController c = pl->ControllerSelectFirst(); c.IsValid(); c = pl->ControllerSelectNext(c)) if (c.IsController() && istarts(c.GetCallsign(), g_apt) && hasSub(c.GetCallsign(), "TWR")) on = true;
    return SqMoved(f, TwrTracked(pl, f, on, d), h, ac, agl, gs);
}
struct SyIt { char cs[12], bx[4], st[8], tx[24]; bool fl, sm, rw, vh, hd; int vl; };
static bool SyNew(CPlugIn *pl, const SyIt &t, int s, Strip &r) {         // ha no outro e aqui nao
    if (!SqFrom(pl, t.cs, (s == 0) != t.fl)) return false; Undismiss(t.cs); scpy(r.cs, t.cs, 12); r.stand[0] = r.box[0] = 0; r.arr = (s == 0) != t.fl; r.standManual = false; r.still = r.pos = GetTickCount(); r.aut = r.arr; return true;
}
static void SyWrite(CPlugIn *pl, Strip &r, const SyIt &t, int s) {       // o que esta escrito na fita
    r.rwy = s == 0 && t.rw; if (!r.rwy) r.seen = false; r.fl = (unsigned char)t.vl; r.hand = s == 1 && t.hd; scpy(r.box, t.bx, 4); if (t.sm) { scpy(r.stand, t.st, 8); r.standManual = true; if (!r.arr) { DepStand *d = DepStandGet(r.cs, true); if (d) { scpy(d->st, t.st, 8); d->man = true; } } } else if (r.standManual) { r.standManual = false; scpy(r.stand, r.arr ? StandOf(r.cs) : "", 8); if (!r.stand[0] && r.arr) scpy(r.stand, AutoStand(pl, r.cs), 8); }
}
static void SySide(CPlugIn *pl, int s, const SyIt *L, int n) {           // um dos lados fica pela ordem que chegou; as que estao do outro lado nao mudam
    static Strip O[SQ_N], N[SQ_N]; Strip *v = s ? g_below : g_above; int &c = s ? g_nb : g_na, on = c, nn = 0, sd, ix; for (int i = 0; i < on; i++) O[i] = v[i];
    for (int i = 0; i < n && nn < SQ_N; i++) { Strip r; if (SeqFind(L[i].cs, sd, ix)) { if (sd != s) continue; r = SeqTake(sd, ix); } else if (!SyNew(pl, L[i], s, r)) continue; SyWrite(pl, r, L[i], s); N[nn++] = r; }
    for (int i = 0; i < on; i++) {                                       // as que so ha aqui: a seguir a que tinham antes
        if (!SeqFind(O[i].cs, sd, ix) || sd != s || nn >= SQ_N) continue; int at = 0; for (int j = i - 1; j >= 0 && !at; j--) for (int q = 0; q < nn && !at; q++) if (ieq(N[q].cs, O[j].cs)) at = q + 1;
        const Strip r = SeqTake(sd, ix); for (int q = nn; q > at; q--) N[q] = N[q - 1]; N[at] = r; nn++;
    }
    int w = 0; for (int z = 0; z < 2; z++) for (int i = 0; i < nn; i++) if ((!s && N[i].rwy) == (z == 1)) v[w++] = N[i]; c = w;
}
static void SyPart(CPlugIn *pl, int F, const SyIt (*L)[SQ_N], const int *n, const char (*X)[12], int nx) {     // de quem so mexe numa parte
    int sd, ix; for (int i = 0; i < nx; i++) { const bool in = SeqFind(X[i], sd, ix); if (in && !(F & (sd ? AR_LO : AR_DN))) continue; CFlightPlan f = pl->FlightPlanSelect(X[i]); if (in) SeqTake(sd, ix); if (!IsDismissed(X[i])) DoDismiss(X[i], f.IsValid() ? f.GetGroundState() : "", true); }
    if (F & AR_UP) for (int i = 0; i < n[0]; i++) if (SeqFind(L[0][i].cs, sd, ix) && sd) { const Strip s = SeqTake(1, ix); SeqPut(0, g_na, s); }                                  // puxou-as para cima
    if (F & AR_DN) for (int i = 0; i < n[1]; i++) if (SeqFind(L[1][i].cs, sd, ix) && !sd) {                                                                                          // mandou-as para baixo: a seguir a que esta antes dela na lista dele
        Strip s = SeqTake(0, ix); int at = 0, a, b; for (int j = i - 1; j >= 0 && !at; j--) if (SeqFind(L[1][j].cs, a, b) && a) at = b + 1; SyWrite(pl, s, L[1][i], 1); SeqPut(1, at, s); }
    if (F & AR_UP) SySide(pl, 0, L[0], n[0]); if (F & AR_LO) SySide(pl, 1, L[1], n[1]);
}
static void SyApply(CPlugIn *pl) {                                      // ficar com a lista que chegou
    static SyIt L[2][SQ_N]; static char X[16][12]; char tl[8] = ""; int n[2] = { 0, 0 }, nx = 0, sec = 0; g_syPn = false; const DWORD now = GetTickCount();
    for (const char *p = g_syPend;;) {
        SyIt t; t.cs[0] = t.bx[0] = t.st[0] = t.tx[0] = 0; t.fl = t.sm = t.rw = t.vh = t.hd = false; t.vl = 0; int k = 0, md = 0; for (; *p && *p != ',' && *p != '/'; p++) {
            const char c = *p; if (c == '=') { md = 1; k = 0; } else if (c == '#') { md = 2; k = 0; t.sm = true; } else if (c == '!') t.fl = true; else if (c == '*') t.rw = true; else if (c == '%') { md = 3; k = 0; t.vh = true; } else if (c == '^') md = 4; else if (md == 4) { if (c >= '0' && c <= '3') t.vl = c - '0'; else if (c == 'h') t.hd = true; }
            else if (c > ' ' && c < 127) { char *d = md == 0 ? t.cs : md == 1 ? t.bx : md == 2 ? t.st : t.tx; if (k < (md == 0 ? 11 : md == 1 ? 3 : md == 2 ? 7 : 23)) { d[k++] = md == 3 && c == '_' ? ' ' : c; d[k] = 0; } }
        }
        if (t.cs[0] && !t.vh) { if (sec < 2) { if (n[sec] < SQ_N) L[sec][n[sec]++] = t; } else if (sec == 3) scpy(tl, t.cs, 8); else if (nx < 16) scpy(X[nx++], t.cs, 12); } if (!*p) break; if (*p == '/') sec++; p++;
    }
    int F; if (!SyEnd(tl, F)) return; if ((F & (AR_LO | AR_UP | AR_DN)) != (AR_LO | AR_UP | AR_DN)) { SyPart(pl, F, L, n, X, nx); g_syHave = Nz(now); g_syMine = false; RefreshAllLfr(); return; }
    static Strip O[2][SQ_N], N[2][SQ_N]; int on[2] = { g_na, g_nb }, nn[2] = { 0, 0 }, sd, ix; for (int i = 0; i < g_na; i++) O[0][i] = g_above[i]; for (int i = 0; i < g_nb; i++) O[1][i] = g_below[i];
    for (int i = 0; i < nx; i++) { CFlightPlan f = pl->FlightPlanSelect(X[i]); if (SeqFind(X[i], sd, ix)) SeqTake(sd, ix); if (!IsDismissed(X[i])) DoDismiss(X[i], f.IsValid() ? f.GetGroundState() : "", true); }
    for (int s = 0; s < 2; s++) for (int i = 0; i < n[s]; i++) {
        const SyIt &t = L[s][i]; Strip r; if (SeqFind(t.cs, sd, ix)) r = SeqTake(sd, ix); else if (!SyNew(pl, t, s, r)) continue;
        SyWrite(pl, r, t, s);
        if (nn[s] < SQ_N) N[s][nn[s]++] = r;
    }
    for (int s = 0; s < 2; s++) for (int i = 0; i < on[s]; i++) {        // as que so ha aqui (ainda nao entraram no outro): a seguir a fita que tinham antes
        if (!SeqFind(O[s][i].cs, sd, ix) || nn[s] >= SQ_N) continue; int at = 0; for (int j = i - 1; j >= 0 && !at; j--) for (int q = 0; q < nn[s] && !at; q++) if (ieq(N[s][q].cs, O[s][j].cs)) at = q + 1;
        const Strip r = SeqTake(sd, ix); for (int q = nn[s]; q > at; q--) N[s][q] = N[s][q - 1]; N[s][at] = r; nn[s]++;
    }
    { int w = 0; static Strip T[SQ_N]; for (int z = 0; z < 2; z++) for (int i = 0; i < nn[0]; i++) if (N[0][i].rwy == (z == 1)) T[w++] = N[0][i]; for (int i = 0; i < w; i++) N[0][i] = T[i]; }   // as da pista no fim
    g_na = nn[0]; g_nb = nn[1]; for (int i = 0; i < g_na; i++) g_above[i] = N[0][i]; for (int i = 0; i < g_nb; i++) g_below[i] = N[1][i];
    g_syHave = Nz(now); g_syMine = false; RefreshAllLfr();
}
// ---- v190: as outras mudancas (core/shared_values.h): "chave=valor;chave=valor;..." com _ em vez de espaco
static void KvApply(const char *k, const char *v) {                    // chegou uma mudanca de outro controlador
    if (!M(k[0] == 'H' || k[0] == 'G' || k[0] == 'F' ? MD_SEQ | MD_DEP | MD_SEC | MD_ETW | MD_EXT | MD_RTE | MD_LAB | MD_S2 | MD_TRF | MD_APPS : k[0] == 'Z' ? MD_SEQ | MD_DEP | MD_SLOT : k[0] == 'C' ? MD_SLOT : k[0] == 'V' ? MD_RTE : k[0] == 'P' ? MD_SEQ | MD_ARR | MD_APPW | MD_DEP : k[0] == 'S' ? MD_SEQ : k[0] == 'T' || k[0] == 'N' ? MD_APPS : MD_ATIS)) return;
    if (k[0] == 'Z' && M(MD_SLOT) && g_zMe) return;                      // valem as minhas
    const bool sm = k[0] == 'P' && KvFind(k) && ieq(KvGet(k), v); KvPut(k, v, false);
    if (k[0] == 'C' && !k[1]) { int a[3] = { -1, -1, -1 }, i = 0; for (const char *p = v; *p && i < 3; i++) { a[i] = stoi(p); while (*p && *p != '/') p++; if (*p) p++; } if (a[0] >= 0 && a[0] <= 60) g_capRate = a[0]; if (a[1] >= 1 && a[1] <= 60) g_capArr = a[1]; if (a[2] >= 0 && a[2] <= 2) g_bravoMode = a[2]; }
    else if (k[0] == 'V') { for (int i = g_nVc - 1; i >= 0; i--) if (ieq(g_vc[i].cs, k + 1)) VcDel(i); }
    else if (k[0] == 'P' && k[1]) { SgLay(k + 1, v, v[0] != 0); if (!sm) SgGot(k + 1); }   // stand escolhida por outro controlador: se o voo for meu, passo-a ao Ground Radar de todos (tower/stand_for_all.h)
    else if (k[0] == 'S' && k[1]) { if (!v[0]) SqGot(k + 1); }          // T/O dado ou anulado por quem nao tem o voo (tower/ground_states.h)
    else if (k[0] == 'T' || k[0] == 'N') g_cmAt = GetTickCount();        // janelas a parte: escrever ja o dados.js
    else if (k[1] >= '0' && k[1] <= '9' && !k[2]) AtKvIn(k[0], k[1] - '0', v);
}
static void KvTake(char *p) {
    while (*p) { char *k = p; while (*p && *p != '=' && *p != ';') p++; if (*p != '=') { if (*p) p++; continue; } *p++ = 0; char *v = p; while (*p && *p != ';') { if (*p == '_') *p = ' '; else if (*p == '~') *p = '_'; p++; } if (*p) *p++ = 0; if (*k && slen(k) < 14 && slen(v) < 60) KvApply(k, v); } RefreshAllLfr();
}
static bool SyAll() { return MA() || M(MD_SEQ | MD_ATIS | MD_RTE | MD_APPS | MD_APPW | MD_SLW); }   // v224: as outras partes (listas e etiquetas soltas) so passam aos outros o RWY HDG (e a DEP ARR List a stand)
static bool KvFlush(CPlugIn *pl) {                                      // ate 440 letras de cada vez; true = ja nao ha nada para mandar
    static char o[470], m[9][72]; KvR *u[60]; int k = 0, n = 0; bool more = false;
    for (int i = 0; i < KV_N; i++) { KvR &r = g_kv[i]; if (!r.k[0] || !r.send) continue; if (r.k[0] != 'H' && r.k[0] != 'G' && r.k[0] != 'F' && !(r.k[0] == 'P' && M(MD_ARR)) && !SyAll()) { r.send = false; continue; } if (n == 60 || k + slen(r.k) + slen(r.v) + 2 > 440) { more = true; continue; } for (const char *p = r.k; *p; p++) o[k++] = *p; o[k++] = '='; for (const char *p = r.v; *p; p++) o[k++] = *p == ' ' ? '_' : *p == '_' ? '~' : *p == ';' || *p == ':' ? '.' : *p; o[k++] = ';'; u[n++] = &r; }
    if (!k) return true; if (!SyOut(pl, m, SyPack('K', o, k, m))) return false; g_syN++; for (int i = 0; i < n; i++) u[i]->send = false; return !more;
}
static bool KvAny() { for (int i = 0; i < KV_N; i++) if (g_kv[i].k[0] && g_kv[i].v[0]) return true; return false; }
static void KvAll(CPlugIn *pl) {                                        // para quem acabou de entrar: tudo o que ainda vale
    const DWORD n = GetTickCount(); for (int i = 0; i < KV_N; i++) { KvR &r = g_kv[i]; if (!r.k[0] || !r.v[0] || n - r.t > 21600000) continue; if (r.k[0] == 'V') { CFlightPlan f = pl->FlightPlanSelect(r.k + 1); if (!f.IsValid() || f.GetControllerAssignedData().GetAssignedHeading() != stoi(r.v)) continue; } r.send = true; g_kvAt = Nz(n); }
}
static void KvScan() {                                                  // slots mudados por comando ou no menu
    char v[24]; int k = AtI(v, 0, g_capRate, 24); k = AtC(v, k, "/", 24); k = AtI(v, k, g_capArr, 24); k = AtC(v, k, "/", 24); AtI(v, k, g_bravoMode, 24); if (!KvFind("C")) KvPut("C", v, false); else KvSet("C", v);
}
static void SyIn(CPlugIn *pl, const char *s) {                         // s = o que vem depois de "LFR/"
    char z0[80]; if (s[0] >= 'a' && s[0] <= 'z') { if (ieq(g_apt, "LPFR")) return; for (int i = 0; i < 4; i++) if (upc(s[1 + i]) != g_apt[i]) return; z0[0] = (char)(s[0] - 32); scpy(z0 + 1, s + 5, 78); s = z0; } else if (!ieq(g_apt, "LPFR")) return;
    if (g_syTx || !g_syOn || (s[0] != 'Q' && s[0] != 'R' && s[0] != 'K' && s[0] != 'H' && s[0] != 'D') || !s[1] || !s[2] || (s[1] == SyMe()[0] && s[2] == SyMe()[1])) return; const DWORD now = GetTickCount();
    if ((s[0] == 'Q' || s[0] == 'D') && !M(MD_SEQ)) return;
    if (s[0] == 'H' || s[0] == 'R') { const int lv = s[3] - '0'; if (lv >= 0 && lv <= 7) { const bool nw = SyMeet(s + 1, lv); if (g_syLv != '0' && (s[0] == 'R' || (nw && lv && s[4] != '!'))) g_syHiT = Nz(now + 300 + 400 * AuRank(pl->ControllerMyself().GetCallsign())); } if (s[0] == 'H') { SqRole(pl); return; } }
    if (s[0] == 'R') { if (!g_syRe) g_syTo[0] = 0; if (s[3] && (!g_syRe || !g_syTo[0])) { g_syTo[0] = s[1]; g_syTo[1] = s[2]; } else if (g_syRe) g_syTo[0] = g_syTo[1] = '_'; g_syTo[2] = 0; if ((g_syHave && g_na + g_nb > 0) || PkAny() || KvAny()) g_syRe = Nz(now + (g_syMine ? 200 : 2500 + 900 * AuRank(pl->ControllerMyself().GetCallsign()))); return; }   // responde quem mudou a lista por ultimo; se ja ca nao estiver, outro
    const int p = s[3] ? s[4] - '1' : -1, n = p >= 0 ? s[5] - '0' : 0; if (p < 0 || p > 8 || n < 1 || n > 9 || p >= n || s[6] != '/') return;
    if (g_syIn.ty != s[0] || g_syIn.w[0] != s[1] || g_syIn.w[1] != s[2] || g_syIn.q != s[3] || g_syIn.tot != n || now - g_syIn.t > 15000) { g_syIn.ty = s[0]; g_syIn.w[0] = s[1]; g_syIn.w[1] = s[2]; g_syIn.q = s[3]; g_syIn.tot = n; g_syIn.got = 0; }
    g_syIn.t = now; scpy(g_syIn.b[p], s + 7, 56); g_syIn.got |= 1u << p; if (g_syIn.got != (1u << n) - 1) return;
    if (s[0] == 'K') { static char z[520]; int k = 0; for (int i = 0; i < n; i++) for (const char *q = g_syIn.b[i]; *q && k < 518; q++) z[k++] = *q; z[k] = 0; g_syIn.got = 0; if (M(MD_SLOT) && ((z[0] == 'Z') || NcFind(z, z + slen(z), ";Z"))) { const int a = s[1] * 256 + s[2], b = SyMe()[0] * 256 + SyMe()[1]; if (a < b) { g_zMe = false; g_zBy[0] = s[1]; g_zBy[1] = s[2]; g_zAt = Nz(now); } } KvTake(z); return; }   // dois a calcular slots: manda o que tem as letras mais baixas
    if (s[0] == 'D') { int k = 0; for (int i = 0; i < n; i++) for (const char *q = g_syIn.b[i]; *q && k < 518; q++) g_pkPend[k++] = *q; g_pkPend[k] = 0; g_syIn.got = 0; g_pkPn = true; if (!g_dragCs[0]) PkGot(); return; }
    int k = 0; for (int i = 0; i < n; i++) for (const char *q = g_syIn.b[i]; *q && k < 518; q++) g_syPend[k++] = *q; g_syPend[k] = 0; { int c = 0; const char *q = g_syPend; for (; *q && c < 3; q++) if (*q == '/') c++; if (c == 3 && q[0] && q[1] > '0') SyMeet(s + 1, q[1] - '0'); } g_syIn.got = 0; g_syPn = true; g_syRe = 0; if (!g_dragCs[0]) SyApply(pl);
}
static void SyTick(CPlugIn *pl) {                                       // 1 vez por segundo
    if (!g_zMe && GetTickCount() - g_zAt > 600000) { bool on = false; for (const SyPeer &p : g_syP) if (p.id[0] == g_zBy[0] && p.id[1] == g_zBy[1]) on = true; if (!on) g_zMe = true; }     // o outro desligou-se
    SqRole(pl); SdTick(pl); static DWORD hiAt = 0, opAt = 0; static bool told = false;
    static DWORD since = 0, askAt = 0; static int ask = 0; static char ap[5] = ""; if (!ieq(ap, g_apt)) { if (ap[0]) { for (int i = 0; i < KV_N; i++) g_kv[i].k[0] = 0; g_kvAt = g_syHave = 0; g_syMine = false; since = g_syAt = g_syRe = 0; ask = 0; g_syPn = g_pkPn = g_syHi = told = false; g_pkAt = 0; g_nPkIn = 0; for (auto &p : g_syP) p.id[0] = 0; } scpy(ap, g_apt, 5); }   // mudou de aeroporto: o que havia era do outro
    CController me = pl->ControllerMyself(); const DWORD now = GetTickCount(); const int ct = pl->GetConnectionType();
    if (!g_syOn || ct == CONNECTION_TYPE_NO || ct == CONNECTION_TYPE_PLAYBACK || !me.IsValid() || !me.IsController()) { since = g_syAt = g_syRe = g_syHiT = g_pkAt = 0; ask = 0; g_syPn = g_pkPn = g_syHi = told = false; for (auto &p : g_syP) p.id[0] = 0; return; } if (!since) since = Nz(now);
    { for (int i = 0; i < 24; i++) if (g_screens[i] && (g_screens[i]->sOn || g_screens[i]->kOn)) opAt = Nz(now); const char l = M(MD_SEQ) && opAt && now - opAt < 20000 ? (char)('0' + SqLvl(me.GetCallsign())) : '0'; if (l != g_syLv) { g_syLv = l; g_syHi = false; } if (l == '0' && !told) g_syHi = true; }   // so conto para os outros com as listas abertas
    if (g_pkPn && !g_dragCs[0]) PkGot();                                  // chegou enquanto se arrastava uma calha
    if (g_syPn && !g_dragCs[0]) SyApply(pl);
    if (ask < 4 && now - since > 12000 && now - askAt > 5000) { askAt = now; static char m[1][72]; int j = SyHead(m[0], 'R'); m[0][j++] = SyMe()[0]; m[0][j++] = SyMe()[1]; m[0][j++] = g_syLv; m[0][j] = 0; if (g_syAt || g_syHave) ask = 4; else if (SyOut(pl, m, 1)) { ask = 4; g_syHi = true; told = g_syLv != '0'; } else ask++; }   // acabei de entrar: peco a lista (se ainda nao a tenho)
    if (!g_syHi && now - since > 12000 && now - hiAt > 10000) { hiAt = now; g_syHi = SyHi(pl, false); if (g_syHi) told = g_syLv != '0'; } if (g_syHiT && (int)(now - g_syHiT) >= 0) g_syHiT = SyHi(pl, true) ? 0 : Nz(now + 5000);   // digo que tenho o plugin
    if (g_syRe && (int)(now - g_syRe) >= 0) { g_syRe = 0; if (g_na + g_nb > 0) SySend(pl, g_syTo); if (PkAny()) PkSend(pl, g_syTo); g_syTo[0] = 0; KvAll(pl); g_kvTx = now - 1500; }
    if (M(MD_SLOT) && (g_std || KvFind("C") || (g_capRate > 0 && !(g_capDef && !g_faro)))) KvScan(); if (g_kvAt && now - g_kvAt > 700 && now - g_kvTx > 2500) { g_kvTx = now; if (KvFlush(pl)) g_kvAt = 0; else { if (now - g_kvAt > 10000) SgWarn(pl); if (now - g_kvAt > 900000) g_kvAt = 0; } }   // sem nenhum voo por onde mandar: tenta durante um quarto de hora
    if (g_syAt && !g_dragCs[0] && !g_bxCs[0]) { if (SySend(pl)) { g_syAt = 0; g_syHave = Nz(now); g_syMine = true; } else if (now - g_syAt > 60000) g_syAt = 0; }
    if (g_pkAt && !g_dragCs[0] && !g_bxCs[0] && (PkSend(pl) || now - g_pkAt > 60000)) g_pkAt = 0;   // sem nenhum voo por onde mandar: tenta durante um minuto
}
