// ======================================================================
//  v141: Message Window - todas as mensagens de texto numa so janela (frequencia, ATC, privadas, servidor e avisos do plugin)
//  e resposta na mesma janela. A resposta segue pela linha de comandos do EuroScope, como se fosse escrita la:
//    privada -> ".msg CALLSIGN texto" + Enter      ATC -> "/texto" + Enter      frequencia -> texto + tecla FREQ (* do teclado numerico)
// ======================================================================
extern "C" {
typedef BOOL (__stdcall *ENUMPROC)(HWND, LPARAM);
typedef void (__stdcall *TIMERPROC)(HWND, UINT, UINT, DWORD);
__declspec(dllimport) BOOL WINAPI EnumThreadWindows(DWORD, ENUMPROC, LPARAM);
__declspec(dllimport) BOOL WINAPI EnumChildWindows(HWND, ENUMPROC, LPARAM);
__declspec(dllimport) int WINAPI GetClassNameA(HWND, char *, int);
__declspec(dllimport) BOOL WINAPI IsWindowVisible(HWND);
__declspec(dllimport) BOOL WINAPI GetWindowRect(HWND, RECT *);
__declspec(dllimport) LRESULT WINAPI SendMessageA(HWND, UINT, WPARAM, LPARAM);
__declspec(dllimport) HWND WINAPI SetFocus(HWND);
__declspec(dllimport) HWND WINAPI GetFocus(void);
__declspec(dllimport) UINT WINAPI SetTimer(HWND, UINT, UINT, TIMERPROC);
__declspec(dllimport) BOOL WINAPI KillTimer(HWND, UINT);
__declspec(dllimport) BOOL WINAPI GetTextExtentExPointA(HDC, const char *, int, int, int *, int *, SIZE *);
}
enum { MSG_N = 160, MSG_T = 480 };
// tipo: F frequencia, A canal ATC, P privada, S servidor, B broadcast, U supervisor, Y aviso do plugin
struct MsgRec { int hm; char kind; bool own, unread, bad; char who[16], to[16], txt[MSG_T]; short ln, lw; };
static MsgRec g_msg[MSG_N]; static int g_msgH = 0, g_msgC = 0;      // proximo lugar / quantas ha
static int g_msgSeq = 0;                                            // numero da mais recente (nunca volta atras)
static char g_toK = 'F', g_toC[16] = ""; static RECT g_msgEd;       // para quem vai a resposta / sitio onde se escreve
static CPlugIn *g_msgPl = 0; static UINT g_sndT = 0;
struct MsgPend { char kind, to[16], txt[MSG_T]; DWORD at; };
static MsgPend g_pend;                                              // enviada daqui, a espera do eco do EuroScope
static MsgRec *MsgAt(int i) { return i < 0 || i >= g_msgC ? 0 : &g_msg[(g_msgH - g_msgC + i + 2 * MSG_N) % MSG_N]; }   // 0 = a mais antiga
static bool MsgHas(const char *s, const char *f) {                  // "f" aparece em "s"? (sem ligar a maiusculas)
    for (; *s; s++) { int k = 0; while (f[k] && upc(s[k]) == upc(f[k])) k++; if (!f[k]) return true; }
    return !*f;
}
// ---- v148: uma conversa de cada vez, em separadores: FREQ | ATC | um por cada privada | INFO (servidor e avisos). O separador aberto e para onde se escreve
enum { PT_N = 8 };
static char g_pt[PT_N][16]; static int g_ptN = 0;                   // privadas abertas, pela ordem em que apareceram (nao trocam de sitio)
static char MsgTabOf(const MsgRec &m) { return m.kind == 'S' || m.kind == 'Y' || m.kind == 'B' ? 'I' : m.kind == 'U' ? 'P' : m.kind; }
static const char *MsgWith(const MsgRec &m) { return m.kind == 'U' ? "SUP" : m.own ? m.to : m.who; }
static bool MsgIn(const MsgRec &m, char k, const char *c) { return MsgTabOf(m) == k && (k != 'P' || ieq(MsgWith(m), c)); }
static int MsgNew(char k, const char *c) { int n = 0; for (int i = 0; i < g_msgC; i++) { MsgRec *m = MsgAt(i); if (m->unread && MsgIn(*m, k, c)) n++; } return n; }
static void MsgRead(char k, const char *c) { for (int i = 0; i < g_msgC; i++) { MsgRec *m = MsgAt(i); if (MsgIn(*m, k, c)) m->unread = false; } }
static void PtDel(int i) { if (i < 0 || i >= g_ptN) return; for (; i + 1 < g_ptN; i++) scpy(g_pt[i], g_pt[i + 1], 16); g_ptN--; }
static void PtAdd(const char *c) {
    if (!c || !*c) return; for (int i = 0; i < g_ptN; i++) if (ieq(g_pt[i], c)) return;
    if (g_ptN == PT_N) { int k = -1; for (int i = 0; i < g_ptN && k < 0; i++) if (!(g_toK == 'P' && ieq(g_toC, g_pt[i])) && !MsgNew('P', g_pt[i])) k = i; PtDel(k < 0 ? (g_toK == 'P' && ieq(g_toC, g_pt[0]) ? 1 : 0) : k); }
    scpy(g_pt[g_ptN++], c, 16);
}
static void MsgOpen(char k, const char *c) { char n[16]; scpy(n, c ? c : "", 16); g_toK = k; scpy(g_toC, k == 'P' ? n : "", 16); if (k == 'P') PtAdd(n); MsgRead(g_toK, g_toC); }
static void MsgClose(const char *c) { for (int i = 0; i < g_ptN; i++) if (ieq(g_pt[i], c)) { MsgRead('P', g_pt[i]); bool a = g_toK == 'P' && ieq(g_toC, g_pt[i]); PtDel(i); if (a) MsgOpen('F', ""); return; } }
static void MsgAdd(char kind, const char *who, const char *to, const char *txt, bool own, bool unread, bool bad = false) {
    LFR_SYSTEMTIME st; GetSystemTime(&st); int hm = st.wHour * 60 + st.wMinute;
    char t[MSG_T]; int k = 0; bool sp = true;
    for (const char *p = txt ? txt : ""; *p && k < MSG_T - 1; p++) { char c = (unsigned char)*p < 32 ? ' ' : *p; if (c == ' ' && sp) continue; sp = c == ' '; t[k++] = c; }
    while (k && t[k - 1] == ' ') k--; t[k] = 0; if (!k) return;
    if (kind == 'F') for (int i = g_msgC - 1; i >= 0 && i >= g_msgC - 6; i--) {   // a mesma mensagem em varias frequencias chega repetida
        MsgRec *m = MsgAt(i); if (m->kind == 'F' && hm == m->hm && ieq(m->who, who) && scmp(m->txt, t) == 0 && !ieq(m->to, to)) return;
    }
    MsgRec &r = g_msg[g_msgH]; r.bad = bad; r.hm = hm; r.kind = kind; r.own = own; r.unread = unread && !own; r.ln = 0; r.lw = 0;
    scpy(r.who, who ? who : "", 16); scpy(r.to, to ? to : "", 16); scpy(r.txt, t, MSG_T);
    g_msgH = (g_msgH + 1) % MSG_N; if (g_msgC < MSG_N) g_msgC++; g_msgSeq++; if (MsgTabOf(r) == 'P') PtAdd(MsgWith(r));
    RefreshAllLfr();
}
// ---- v201: na frequencia escreve-se para o aviao em que se clicou, como no EuroScope de origem. Fica esse ate se clicar noutro, mesmo que o EuroScope deixe de o ter selecionado.
// Clicar num aviao abre o separador FREQ, a nao ser que se esteja a meio de uma mensagem; e a meio de uma so muda com um clique (ou NUM +), nunca sozinho. ALL = para todos.
static char g_rcC[16] = "", g_rcL[16] = "?"; static bool g_rcAll = false; extern char g_cmdTxt[MSG_T + 32]; static HWND g_cmdH = 0;
static bool RcAt(const char *c);                                    // routes/vectors.h: o clique foi neste aviao?
static bool RcIs(const char *c) { return g_msgPl && c && *c && (g_msgPl->FlightPlanSelect(c).IsValid() || g_msgPl->RadarTargetSelect(c).IsValid()); }
static const char *RcAsel() { if (!g_msgPl) return ""; CFlightPlan a = g_msgPl->FlightPlanSelectASEL(); const char *c = a.IsValid() ? a.GetCallsign() : 0; if (c && *c) return c; CRadarTarget r = g_msgPl->RadarTargetSelectASEL(); c = r.IsValid() ? r.GetCallsign() : 0; return c ? c : ""; }
static const char *RcOf() { return g_rcAll ? "" : g_rcC[0] ? g_rcC : RcAsel(); }                                // para quem vai ("" = todos)
static void RcSet(const char *c) { char n[16]; scpy(n, c ? c : "", 16); scpy(g_rcC, n, 16); g_rcAll = !n[0]; RefreshAllLfr(); }
static bool RcTyping() { if (g_cmdTxt[0]) return true; HWND f = GetFocus(); if (!f || f == g_cmdH) return false; char c[24]; c[0] = 0; GetClassNameA(f, c, 24); return istarts(c, "Edit"); }   // na linha de comandos ou numa caixa aberta
static void RcGo(const char *c) { char n[16]; scpy(n, c, 16); scpy(g_rcC, n, 16); g_rcAll = false; if (g_toK != 'F' && !RcTyping()) MsgOpen('F', ""); RefreshAllLfr(); }
static void RcPick(const char *c) { if (M(MD_MSG) && RcIs(c)) { g_rcClk = 0; RcGo(c); } }                         // clicado numa lista ou numa fita
static void RcSel(const char *c) {                                  // selecionar no EuroScope: e ele que poe o indicativo na mensagem
    if (!g_msgPl || !c || !*c || ieq(RcAsel(), c)) return; CFlightPlan f = g_msgPl->FlightPlanSelect(c); if (f.IsValid()) g_msgPl->SetASELAircraft(f); else { CRadarTarget r = g_msgPl->RadarTargetSelect(c); if (r.IsValid()) g_msgPl->SetASELAircraft(r); } scpy(g_rcL, c, 16);
}
static void RcTick() {
    const char *c = RcAsel(); const DWORD now = GetTickCount(); const bool first = g_rcL[0] == '?', ty = RcTyping(), clk = g_rcClk && now - g_rcClk < 2500, key = g_rcKey && now - g_rcKey < 2000;
    if (!ty && g_rcC[0] && !RcIs(g_rcC)) { g_rcC[0] = 0; RefreshAllLfr(); }                                       // saiu da rede
    if (scmp(c, g_rcL) != 0) {
        if (!*c) { if (!first) g_rcL[0] = 0; return; }               // o EuroScope deixou de ter um aviao selecionado: fica o ultimo
        if (ty && !clk && !key && (g_rcAll || g_rcC[0])) return;     // mudou sozinho a meio de uma mensagem: so conta depois de ela seguir
        scpy(g_rcL, c, 16); g_rcClk = g_rcKey = 0; if (first) scpy(g_rcC, g_rcL, 16); else RcGo(g_rcL); return;
    }
    if (g_rcClk && now - g_rcClk > 150 && !(GetKeyState(1) & 0x8000)) { g_rcClk = 0; if (clk && *c && RcAt(c)) RcGo(c); }   // clicou outra vez no que ja estava selecionado
}
static bool MsgWinOn() { if (!M(MD_MSG)) return false; int v = 1; JanGet(false, "LFR_G_on", v); return v != 0; }
static char g_sndK = 'F', g_sndC[16] = "";
static void MsgBad(const char *t) { MsgAdd(g_sndK, "", g_sndC, t, true, false, true); }   // nao seguiu: aparece a vermelho na mesma conversa
// avisos do LPPC Tools: vao para a Message Window; no chat do EuroScope so se a janela estiver fechada (ou se for importante)
static void LfrSay(CPlugIn *pl, const char *h, const char *s, const char *m, bool a, bool b, bool c, bool d, bool e) {
    MsgAdd('Y', LFR_NAME, "", m, false, b);
    if (d || e || !MsgWinOn()) pl->DisplayUserMessage(h, s, m, a, b, c, d, e);
}
static const char *MsgMe() { static char me[16]; me[0] = 0; if (g_msgPl) { CController c = g_msgPl->ControllerMyself(); if (c.IsValid() && c.GetCallsign()) scpy(me, c.GetCallsign(), 16); } return me; }
static void MsgEcho(char kind, const char *txt) { if (g_pend.kind == kind && MsgHas(txt, g_pend.txt)) g_pend.kind = 0; }
// v151: so as frequencias que tenho (a principal e as que tem o "text receive" ligado), como no chat do EuroScope. Ele entrega ao plugin as de toda a gente
static bool FrEq(double a, double b) { const double d = a - b; return d < 0.004 && d > -0.004; }
static bool MsgMine(double f) {
    if (!g_msgPl) return true; bool any = false; CController c = g_msgPl->ControllerMyself(); const double q = c.IsValid() ? c.GetPrimaryFrequency() : 0;
    if (q > 100 && q < 199) { if (FrEq(q, f)) return true; any = true; }
    int n = 0; for (CGrountToAirChannel k = g_msgPl->GroundToArChannelSelectFirst(); k.IsValid() && n < 400; k = g_msgPl->GroundToArChannelSelectNext(k), n++)
        if (k.GetIsPrimary() || k.GetIsTextReceiveOn()) { any = true; if (FrEq(k.GetFrequency(), f)) return true; }
    return !any;                                                    // sem frequencia nenhuma escolhida: mostra tudo
}
static void MsgFreqIn(const char *who, double f, const char *txt) {
    if (!who || !txt) return; char fr[12]; int khz = (int)(f * 1000 + 0.5); int k = itos(khz / 1000, fr); fr[k++] = '.'; { int z = khz % 1000; fr[k] = (char)('0' + z / 100); fr[k + 1] = (char)('0' + z / 10 % 10); fr[k + 2] = (char)('0' + z % 10); fr[k + 3] = 0; }
    const char *me = MsgMe(); bool own = !*who || (*me && ieq(who, me)); if (own) MsgEcho('F', txt); else if (!MsgMine(f)) return;
    MsgAdd('F', own ? me : who, fr, txt, own, true);
}
static void MsgPrivIn(const char *who, const char *to, const char *txt) {
    if (!who || !to || !txt) return; const char *me = MsgMe(); bool own = !*who || (*me && ieq(who, me));
    char k = ieq(to, "server") || ieq(who, "server") ? 'S' : ieq(to, "ATC") ? 'A' : ieq(to, "Broadcast") ? 'B' : ieq(to, "SUP") ? 'U' : 'P';
    if (own) MsgEcho(k, txt);
    MsgAdd(k, own ? me : who, to, txt, own, k != 'S');
}
// ---- enviar
static HWND g_cmdRoot = 0; static LONG g_cmdY = 0;
static BOOL __stdcall CmdChild(HWND h, LPARAM) {
    char c[24]; c[0] = 0; GetClassNameA(h, c, 24); if (!istarts(c, "Edit") && !istarts(c, "RichEdit")) return 1;
    RECT r, q; if (!IsWindowVisible(h) || !GetWindowRect(h, &r) || !GetWindowRect(g_cmdRoot, &q)) return 1;
    if (r.right - r.left < 150 || r.bottom - r.top > 50 || r.bottom < q.bottom - 70) return 1;       // a linha de comandos: em baixo, comprida e baixa
    if (r.bottom > g_cmdY) { g_cmdY = r.bottom; g_cmdH = h; }
    return 1;
}
static BOOL __stdcall CmdTop(HWND h, LPARAM) {
    RECT r; if (!IsWindowVisible(h) || !GetWindowRect(h, &r) || r.right - r.left < 700) return 1;
    g_cmdRoot = h; EnumChildWindows(h, CmdChild, 0); return 1;
}
static HWND CmdLine() { g_cmdH = 0; g_cmdY = -100000; EnumThreadWindows(GetCurrentThreadId(), CmdTop, 0); return g_cmdH; }
static char g_sndTxt[MSG_T + 32], g_sndOld[MSG_T + 32]; static int g_sndSt = 0; static bool g_sndFreq = false; static DWORD g_sndAt = 0;
static void CmdSet(HWND h, const char *s) { SendMessageA(h, 0x000C, 0, (LPARAM)s); int n = slen(s); SendMessageA(h, 0x00B1, (WPARAM)n, (LPARAM)n); }
static bool SndStill(HWND h);
static void SndEnd(HWND h, bool typed = false) {                     // typed: o que se escreveu entretanto continua la, a seguir ao que estava a meio
    if (h) { char b[MSG_T + 40]; b[0] = 0; if (typed) { SendMessageA(h, 0x000D, sizeof(b), (LPARAM)b); const int n = SndStill(h) ? slen(g_sndTxt) : 0; int k = slen(g_sndOld); for (int i = n; b[i] && k < MSG_T + 30; i++) g_sndOld[k++] = b[i]; g_sndOld[k] = 0; } CmdSet(h, g_sndOld); }
    g_sndOld[0] = 0; g_sndSt = 0; if (g_sndT) { KillTimer(0, g_sndT); g_sndT = 0; }
}
static bool g_sndAll = false;                                        // para todos, com um aviao selecionado: * abre a conversa da frequencia e Enter envia sem indicativo
static bool SndStill(HWND h) {                                     // o texto continua na linha de comandos = nao foi enviado
    char b[MSG_T + 40]; b[0] = 0; SendMessageA(h, 0x000D, sizeof(b), (LPARAM)b); int n = slen(g_sndTxt), i = 0;
    while (i < n && b[i] == g_sndTxt[i]) i++; return n > 0 && i == n;
}
// ---- atalhos (alias): ".clr" so passa a texto quando se carrega em ESPACO na linha de comandos do EuroScope. Faz-se isso primeiro, palavra a palavra.
static char g_alT[MSG_T + 32], g_alTo[16]; static int g_alPos = 0, g_alEnd = 0, g_alTry = 0; static char g_alK = 0; static bool g_alAny = false; static int g_alN = 0;
static void MsgGo(char kind, const char *to, const char *txt);
static int AlFind(const char *s, int p) { for (; s[p]; p++) if (s[p] == '.' && (p == 0 || s[p - 1] == ' ') && ((s[p + 1] >= 'a' && s[p + 1] <= 'z') || (s[p + 1] >= 'A' && s[p + 1] <= 'Z'))) return p; return -1; }
static void AlKey(HWND h, int vk, int sc, bool real) {
    if (real) { SetFocus(h); keybd_event((unsigned char)vk, (unsigned char)sc, 0, 0); keybd_event((unsigned char)vk, (unsigned char)sc, 2, 0); }
    else { PostMessageA(h, 0x0100, vk, (LPARAM)(1 | (sc << 16))); PostMessageA(h, 0x0101, vk, (LPARAM)(0xC0000001UL | (DWORD)(sc << 16))); }
}
static void AlStep(HWND h, DWORD now) {
    static char b[MSG_T + 64]; char pre[MSG_T + 32];
    if (g_sndSt == 10) {
        int p = g_alN < 5 ? AlFind(g_alT, g_alPos) : -1;
        if (p < 0) { char k = g_alK; static char t[MSG_T + 32]; scpy(t, g_alT, sizeof(t)); SndEnd(h); MsgGo(k, g_alTo, t); return; }     // ja nao ha atalhos: enviar
        g_alEnd = p; while (g_alT[g_alEnd] && g_alT[g_alEnd] != ' ') g_alEnd++; scpy(pre, g_alT, g_alEnd + 1); CmdSet(h, pre); g_alTry = 0; AlKey(h, 0x20, 0x39, false); g_sndSt = 11; g_sndAt = now; g_alPos = p; return;
    }
    if (now - g_sndAt < 180) return; b[0] = 0; SendMessageA(h, 0x000D, sizeof(b), (LPARAM)b); int n = slen(b); while (n && b[n - 1] == ' ') b[--n] = 0;
    if (g_sndSt == 11) {
        scpy(pre, g_alT, g_alEnd + 1);
        if (scmp(b, pre) != 0) {                                    // o EuroScope trocou o atalho pelo texto
            int k = n; if (k > MSG_T - 1) k = MSG_T - 1; static char r[MSG_T + 32]; scpy(r, g_alT + g_alEnd, sizeof(r)); for (int i = 0; i < k; i++) g_alT[i] = b[i]; scpy(g_alT + k, r, MSG_T + 31 - k); g_alPos = k; g_alAny = true; g_alN++; g_sndSt = 10; return;
        }
        HWND fg = GetForegroundWindow(); DWORD pid = 0; if (fg) GetWindowThreadProcessId(fg, &pid);
        if (g_alTry == 0 && pid == GetCurrentProcessId()) { g_alTry = 1; CmdSet(h, pre); AlKey(h, 0x20, 0x39, true); g_sndAt = now; return; }
        if (g_alPos == 0 && !g_alAny) { CmdSet(h, g_alT); g_alTry = 0; AlKey(h, 0x0D, 0x1C, false); g_sndSt = 12; g_sndAt = now; return; }   // nao e um atalho: e um comando (.lfrdep, .metar...)
        g_alPos = g_alEnd; g_alN++; g_sndSt = 10; return;
    }
    if (now - g_sndAt < 300) return; scpy(pre, g_alT, sizeof(pre)); { int k = slen(pre); while (k && pre[k - 1] == ' ') pre[--k] = 0; }
    if (scmp(b, pre) == 0) {
        if (g_alTry == 0) { g_alTry = 1; CmdSet(h, g_alT); AlKey(h, 0x0D, 0x1C, true); g_sndAt = now; return; }
        char t[MSG_T]; scpy(t, "unknown command ", 32); scpy(t + 16, pre, MSG_T - 18); SndEnd(h); MsgBad(t); return;
    }
    SndEnd(h);
}
static void __stdcall SndTimer(HWND, UINT, UINT, DWORD) {
    HWND h = CmdLine(); DWORD now = GetTickCount(); const int vk = g_sndFreq && !g_sndAll ? 0x6A : 0x0D, sc = g_sndFreq && !g_sndAll ? 0x37 : 0x1C;
    if (!h) { g_pend.kind = 0; SndEnd(0); MsgBad("EuroScope command line not found"); return; }
    if (g_sndSt == 10 && !g_alAny && !g_alN) SendMessageA(h, 0x000D, sizeof(g_sndOld), (LPARAM)g_sndOld);   // o que la estava a meio
    if (g_sndSt >= 10) { AlStep(h, now); return; }
    if (g_sndSt == 1 && g_sndAll) { SendMessageA(h, 0x000D, sizeof(g_sndOld), (LPARAM)g_sndOld); CmdSet(h, ""); AlKey(h, 0x6A, 0x37, false); g_sndSt = 5; g_sndAt = now; return; }
    if (g_sndSt == 1 || g_sndSt == 5) {
        if (g_sndSt == 5 && now - g_sndAt < 150) return; if (g_sndFreq && !g_sndAll) RcSel(g_sndC);                      // o aviao certo, mesmo que o selecionado tenha mudado
        { const int k = g_sndSt == 5 ? slen(g_sndOld) : 0; SendMessageA(h, 0x000D, sizeof(g_sndOld) - k, (LPARAM)(g_sndOld + k)); } CmdSet(h, g_sndTxt);   // guarda o que la estava a meio
        PostMessageA(h, 0x0100, vk, (LPARAM)(1 | (sc << 16))); PostMessageA(h, 0x0101, vk, (LPARAM)(0xC0000001UL | (DWORD)(sc << 16)));
        g_sndSt = 2; g_sndAt = now; return;
    }
    if (!SndStill(h)) { SndEnd(h, true); return; }
    if (now - g_sndAt < 300) return;
    HWND fg = GetForegroundWindow(); DWORD pid = 0; if (fg) GetWindowThreadProcessId(fg, &pid);
    if (g_sndSt == 2 && pid == GetCurrentProcessId()) {              // nao aceitou: carregar mesmo na tecla
        SetFocus(h); CmdSet(h, g_sndTxt); keybd_event((unsigned char)vk, (unsigned char)sc, 0, 0); keybd_event((unsigned char)vk, (unsigned char)sc, 2, 0);
        g_sndSt = 3; g_sndAt = now; return;
    }
    char t[MSG_T]; scpy(t, g_pend.kind ? g_pend.txt : g_sndTxt, MSG_T); g_pend.kind = 0; SndEnd(h); MsgBad(t);
}
static struct { char k, to[16], t[MSG_T]; } g_mq[6]; static int g_mqN = 0;   // a espera: escreveu-se outra enquanto a anterior seguia
static void MsgSend(char kind, const char *to, const char *txt) {
    while (*txt == ' ') txt++; if (!*txt) return; if (g_sndSt) { if (g_mqN < 6) { g_mq[g_mqN].k = kind; char n[16]; scpy(n, to, 16); scpy(g_mq[g_mqN].to, n, 16); scpy(g_mq[g_mqN++].t, txt, MSG_T); } return; } if (kind == 'F' && to[0] && !RcIs(to)) { scpy(g_sndC, to, 16); g_sndK = kind; char t[MSG_T]; scpy(t, to, 16); int n = slen(t); scpy(t + n, " is not connected: ", 24); n = slen(t); scpy(t + n, txt, MSG_T - n); MsgBad(t); return; } if (kind == 'F' && to[0]) RcSel(to); g_sndK = kind; { char n[16]; scpy(n, to, 16); scpy(g_sndC, n, 16); } if (AlFind(txt, 0) < 0) { MsgGo(kind, to, txt); return; }
    scpy(g_alT, txt, MSG_T); scpy(g_alTo, to, 16); g_alK = kind; g_alPos = 0; g_alAny = false; g_alN = 0; g_sndSt = 10; if (g_sndT) KillTimer(0, g_sndT); g_sndT = SetTimer(0, 0, 60, SndTimer);
}
static void MsgGo(char kind, const char *to, const char *txt) {
    if (!g_msgPl || g_msgPl->GetConnectionType() == CONNECTION_TYPE_NO) { MsgBad("not connected to VATSIM"); return; }
    char *o = g_sndTxt; int k = 0; const int M = MSG_T - 24;
    if (kind == 'P') { scpy(o, ".msg ", 8); k = 5; scpy(o + k, to, 16); k = slen(o); o[k++] = ' '; }
    else if (kind == 'A') o[k++] = '/';
    else if (kind == 'U') { scpy(o, ".wallop ", 10); k = 8; }
    int k0 = k; for (const char *p = txt; *p && k - k0 < M; p++) o[k++] = (unsigned char)*p < 32 ? ' ' : *p; o[k] = 0;
    g_pend.kind = kind; scpy(g_pend.to, to, 16); scpy(g_pend.txt, o + k0, MSG_T); g_pend.at = GetTickCount();
    g_sndFreq = kind == 'F'; g_sndAll = g_sndFreq && !to[0] && *RcAsel(); g_sndSt = 1; if (g_sndT) KillTimer(0, g_sndT); g_sndT = SetTimer(0, 0, 60, SndTimer);
}
static void MqTick() { if (g_sndSt || !g_mqN) return; const char k = g_mq[0].k; char to[16]; static char t[MSG_T]; scpy(to, g_mq[0].to, 16); scpy(t, g_mq[0].t, MSG_T); g_mqN--; for (int i = 0; i < g_mqN; i++) g_mq[i] = g_mq[i + 1]; MsgSend(k, to, t); }
static void MsgTick() {                                             // o EuroScope nao devolveu a mensagem: mostrar na mesma a que foi enviada
    if (!g_pend.kind || g_sndSt || GetTickCount() - g_pend.at < 1500) return;
    char k = g_pend.kind; g_pend.kind = 0; if (k == 'F' && g_pend.to[0]) { char t[MSG_T]; scpy(t, g_pend.to, 16); int n = slen(t); t[n++] = ','; t[n++] = ' '; scpy(t + n, g_pend.txt, MSG_T - n); MsgAdd(k, MsgMe(), g_pend.to, t, true, false); return; } MsgAdd(k, MsgMe(), g_pend.to, g_pend.txt, true, false);
}
static void MsgOutTo(char k, const char *c, const char *t) { MsgRead(k, k == 'F' ? "" : c); if (k == 'P' && ieq(c, "SUP")) MsgSend('U', "", t); else MsgSend(k, c, t); }
static void MsgOut(const char *t) { if (g_toK == 'I') MsgOpen('F', ""); char n[16]; scpy(n, g_toK == 'F' ? RcOf() : g_toC, 16); MsgOutTo(g_toK, n, t); }   // para o separador aberto (na INFO nao se escreve: vai para a frequencia, como diz a caixa)
static char g_popK = 'F', g_popC[16] = "";                          // para quem era quando a caixa de escrever abriu
static void MsgPop(CPlugIn *pl) { if (g_toK == 'I') MsgOpen('F', ""); char n[16]; scpy(n, g_toK == 'F' ? RcOf() : g_toC, 16); g_popK = g_toK; scpy(g_popC, n, 16); pl->OpenPopupEdit(g_msgEd, 7121, ""); }
// v201: com a barra do EuroScope escondida nenhum texto passa por ele: mandava-o para a conversa que ele tem aberta por tras. A tecla do proprio envio passa
static char *MsgLineTxt(HWND &h) {
    static char b[MSG_T + 32]; h = CmdLine(); if (!h || GetFocus() != h) return 0; b[0] = 0; SendMessageA(h, 0x000D, sizeof(b), (LPARAM)b); char *p = b; while (*p == ' ') p++; return p;
}
static bool MsgOwn(const char *p) { return g_sndSt && g_sndSt < 10 && scmp(p, g_sndTxt) == 0; }
static bool MsgEnter() {                                            // escreveu logo no teclado e carregou em Enter: vai para o separador que esta aberto na janela
    if ((GetKeyState(0x11) & 0x8000) || (GetKeyState(0x12) & 0x8000)) return false; HWND h; const char *p = MsgLineTxt(h);
    if (!p || !*p || *p == '.' || *p == '/' || MsgOwn(p)) return false; if (g_sndSt >= 10) return true;           // comandos e /ATC: como sempre no EuroScope
    RcTick(); CmdSet(h, ""); if (!MsgWinOn()) MsgOutTo('F', RcOf(), p); else MsgOut(p); return true;
}
static bool MsgStar() {                                             // NUM *: sempre para a frequencia, ao aviao, qualquer que seja o separador aberto (sem texto: abre a FREQ)
    if ((GetKeyState(0x11) & 0x8000) || (GetKeyState(0x12) & 0x8000)) return false; HWND h; const char *p = MsgLineTxt(h); if (!p || *p == '.' || *p == '/' || MsgOwn(p)) return false;
    if (g_sndSt >= 10) return *p != 0; if (*p) { RcTick(); CmdSet(h, ""); MsgOutTo('F', RcOf(), p); } if (MsgWinOn()) MsgOpen('F', ""); RefreshAllLfr(); return *p != 0;
}
static void MsgFn(CPlugIn *pl, int id, const char *s) {
    char v[MSG_T]; int k = 0; for (const char *p = s ? s : ""; *p && k < MSG_T - 1; p++) v[k++] = *p; while (k && v[k - 1] == ' ') k--; v[k] = 0;
    if (id == 7121) { if (k) MsgOutTo(g_popK, g_popC, v); return; }
    if (id == 7123) { pl->OpenPopupEdit(g_msgEd, 7124, ""); return; }   // escrever o indicativo
    if (id == 7122 || id == 7124) {
        char c[16]; int j = 0; for (int i = 0; v[i] && j < 15; i++) if (v[i] != ' ') c[j++] = upc(v[i]); c[j] = 0; if (!j) return;
        if (ieq(c, "FREQ")) MsgOpen('F', ""); else if (ieq(c, "ATC")) MsgOpen('A', ""); else MsgOpen('P', c);
        RefreshAllLfr(); MsgPop(pl);
    }
}
