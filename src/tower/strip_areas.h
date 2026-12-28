// ======================================================================
//  v215: cada posicao mexe so nas suas calhas, quando ha mais do que uma com o plugin
//   GND: na DEP Sequence e por baixo da linha vermelha; nunca poe nada por cima.
//   TWR: por cima da linha vermelha; manda as chegadas para baixo e puxa as partidas para cima. Sem GND, mexe em tudo.
//   Sem TWR faz de TWR a APP; sem ela, a TMA; sem ela, o centro. Cada uma mexe em tudo o que nao tiver ninguem abaixo dela.
//  So contam as posicoes que disseram que tem as listas abertas (o recado H, em tower/strip_sync.h): com quem nao as tem nao ha nada a dividir. .LFRSYNC desligado, ou sem ligacao: tudo livre, so no proprio ecra.
// ======================================================================
enum { AR_PK = 1, AR_LO = 2, AR_UP = 4, AR_DN = 8, AR_ALL = 15 };       // DEP Sequence; por baixo; por em cima, e a ordem la; tirar de cima
static int g_may = AR_ALL; static char g_ownU[16] = "", g_ownL[16] = "";    // o que posso fazer; quem mexe em cima e em baixo, quando nao sou eu
struct SyPeer { char id[3]; int lv; DWORD t; }; static SyPeer g_syP[12];
static int SqLvl(const char *cs) { const int r = AuRank(cs); return r ? r : TmaCs(cs) ? 5 : cs && (hasSub(cs, "_CTR") || hasSub(cs, "_FSS")) ? 6 : 7; }   // 1 DEL, 2 GND, 3 TWR, 4 APP, 5 TMA, 6 centro
static bool SyMeet(const char *id, int lv) {                            // o que tem estas duas letras esta na posicao lv (0 = fechou as listas); true = ainda nao se sabia
    if (lv < 0 || lv > 7) return false; if (!lv) { for (SyPeer &p : g_syP) if (p.id[0] == id[0] && p.id[1] == id[1]) p.id[0] = 0; return true; } SyPeer *f = &g_syP[0]; const DWORD now = GetTickCount(); for (SyPeer &p : g_syP) { if (p.id[0] == id[0] && p.id[1] == id[1]) { const bool n = p.lv != lv; p.lv = lv; p.t = now; return n; } if (f->id[0] && (!p.id[0] || now - p.t > now - f->t)) f = &p; }
    f->id[0] = id[0]; f->id[1] = id[1]; f->id[2] = 0; f->lv = lv; f->t = now; return true;
}
static void SqRole(CPlugIn *pl) {                                        // 1 vez por segundo
    int k = AR_ALL; char u[16] = "", l[16] = ""; CController me = pl->ControllerMyself(); const int ct = pl->GetConnectionType(); const DWORD now = GetTickCount();
    if (g_syOn && ct != CONNECTION_TYPE_NO && ct != CONNECTION_TYPE_PLAYBACK && me.IsValid() && me.IsController()) {
        static char w[8][16]; for (auto &q : w) q[0] = 0; const char *mc = me.GetCallsign(); const int m = SqLvl(mc);
        for (CController c = pl->ControllerSelectFirst(); c.IsValid(); c = pl->ControllerSelectNext(c)) { const char *q = c.GetCallsign(); if (!c.IsController() || !q || ieq(q, mc) || isAtis(q)) continue; const int v = SqLvl(q); for (SyPeer &p : g_syP) if (p.id[0] && p.lv == v) { p.t = now; if (!w[v][0]) scpy(w[v], q, 16); } }
        for (SyPeer &p : g_syP) if (p.id[0] && now - p.t > 30000) p.id[0] = 0;                     // desligou-se
        int a = 0, b = 0; for (int i = 6; i >= 2; i--) if (w[i][0] && (m > 2 ? i < m : i < 6)) { if (i >= 3) a = i; b = i; }   // a = quem tem a pista, b = quem tem o chao (a posicao mais baixa que estiver ligada)
        if (m > 2) k = (b ? 0 : AR_PK | AR_LO) | (a ? 0 : AR_UP | AR_DN); else k = AR_PK | (m == 2 || !b ? AR_LO : 0) | (a || (m == 1 && b) ? 0 : AR_DN);
        if (a) scpy(u, w[a], 16); if (b) scpy(l, w[b], 16);
    }
    if (k != g_may || !ieq(u, g_ownU) || !ieq(l, g_ownL)) { g_may = k; scpy(g_ownU, u, 16); scpy(g_ownL, l, 16); RefreshAllLfr(); }
}
static bool SqEdit(int side) { return (g_may & (side ? AR_LO : AR_DN)) != 0; }                      // side: 0 por cima, 1 por baixo. Letra, stand e tirar da lista
static bool SqGrab(int side) { return (g_may & (side ? AR_LO | AR_UP : AR_UP | AR_DN)) != 0; }      // arrastar
static const char *SqTip(int side) {                                    // o que diz o rato em cima de uma calha
    static char t[2][64]; const bool g = SqGrab(side); if (g && SqEdit(side)) return "Drag: move  |  Right-click: remove"; if (g) return "Drag above the red line"; const char *o = side ? g_ownL : g_ownU; scpy(t[side], o[0] ? o : side ? "GND" : "TWR", 16); scpy(t[side] + slen(t[side]), " moves these strips", 24); return t[side];
}
