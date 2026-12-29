// ======================================================================
//  v225: a stand de uma chegada pode ser mudada por qualquer controlador, mesmo com o aviao assumido por outro.
//   . O EuroScope so deixa escrever no scratch pad de um voo que ninguem tem ou que e nosso, e e por ai que o Ground Radar passa as stands ("GRP/S/201"). Quem muda a stand de um voo de outro manda-a
//     por isso na chave P (core/shared_values.h); quem tem o voo recebe-a e passa-a ao Ground Radar de todos. Se ninguem o tiver, passa-a logo quem a mudou.
//   . O Ground Radar nem abria o menu Stand Assignment num voo de outro. So na pergunta que ele faz antes de o abrir ("este voo e meu?") a resposta passa a ser sim tambem nesses; o que la se escolher vai pela chave P.
//   . Vale a ultima mudanca. Uma stand que o Ground Radar ponha sozinho antes de saber da que foi escolhida nao conta: diz-se-lhe outra vez a escolhida.
//  Se o Ground Radar for outra versao e a pergunta nao estiver onde se espera, nao se mexe em nada: fica o menu das calhas e o da janela APP.
// ======================================================================
struct SgT { char cs[12]; bool ok, mine; DWORD at, tr; }; static SgT g_sg[32];                          // stands escolhidas a mao: ok = o Ground Radar ja a sabe; mine = fui eu que a mudei; tr = ultima tentativa
static SgT *SgFind(const char *cs, bool mk) {
    SgT *o = 0; for (SgT &q : g_sg) { if (q.cs[0] && ieq(q.cs, cs)) return &q; if (!o || (o->cs[0] && (!q.cs[0] || (int)(q.at - o->at) < 0))) o = &q; } if (!mk) return 0; scpy(o->cs, cs, 12); o->ok = o->mine = false; o->tr = 0; return o;
}
static bool SgTry(CPlugIn *pl, SgT &q, const char *v) { q.tr = Nz(GetTickCount()); if (StandTell(pl, q.cs, v)) q.ok = true; return q.ok; }
static void SgP(const char *cs, const char *v) {                         // chave P, mandada mesmo que o valor seja o mesmo; vazio = tirar (e tem de seguir tambem se nao havia chave)
    char k[14], s[8]; scpy(k, KvCs('P', cs), 14); scpy(s, v, 8); if (!s[0] && !KvFind(k)) { const char *o = StandOf(cs); if (!*o) return; KvPut(k, o, false); } KvSet(k, s); if (KvR *r = KvFind(k)) if (g_syOn) { r->send = true; g_kvAt = Nz(GetTickCount()); }
}
static void SgNew(CPlugIn *pl, const char *cs, const char *v) { char c[12], s[8]; scpy(c, cs, 12); scpy(s, v, 8); SgP(c, s); SgT *q = SgFind(c, true); q->ok = false; q->mine = true; q->at = GetTickCount(); SgTry(pl, *q, s); }   // mudei-a eu, nas calhas ou na janela APP
static void SgGot(const char *cs) { SgT *q = SgFind(cs, true); q->ok = q->mine = false; q->tr = 0; q->at = GetTickCount(); }                                     // mudou-a outro controlador
static void SgLay(const char *cs, const char *v, bool man) { SetStandOf(cs, v); int sd, ix; if (SeqFind(cs, sd, ix)) { Strip &s = sd ? g_below[ix] : g_above[ix]; if (s.arr) { scpy(s.stand, v, 8); s.standManual = man; } } }
static bool SgIn(const char *cs, const char *v) {                        // chegou do Ground Radar. false = nao conta
    char k[14]; scpy(k, KvCs('P', cs), 14); const char *p = KvGet(k); if (!*p) return true; SgT *q = SgFind(cs, false); if (ieq(p, v)) { if (q) q->ok = true; return true; } if (q && !q->ok) return false; KvPut(k, v, false); return true;
}
static void SgTick(CPlugIn *pl) {                                       // 1 vez por segundo
    const DWORD n = GetTickCount(); for (SgT &q : g_sg) {
        if (!q.cs[0] || q.ok || n - q.at > 10800000 || (q.tr && n - q.tr < 4000)) continue; CFlightPlan f = pl->FlightPlanSelect(q.cs); if (!f.IsValid()) continue; if (!StillComing(pl, q.cs)) { q.ok = true; continue; }
        const char *t = f.GetTrackingControllerCallsign(); if (!f.GetTrackingControllerIsMe() && ((t && *t) || (!q.mine && n - q.at < 12000u + 4000u * AuRank(pl->ControllerMyself().GetCallsign())))) continue; SgTry(pl, q, KvGet(KvCs('P', q.cs)));
    }
}
static void SgWarn(CPlugIn *pl) {                                       // a stand que mudei ainda nao seguiu: todos os voos por aqui estao assumidos por outros. Diz-se uma vez por mudanca
    static char last[24] = ""; for (const KvR &r : g_kv) if (r.k[0] == 'P' && r.k[1] && r.send) {
        char t[24]; int k = 0; for (const char *p = r.k + 1; *p && k < 12; p++) t[k++] = *p; t[k++] = ' '; for (const char *p = r.v; *p && k < 22; p++) t[k++] = *p; t[k] = 0; if (scmp(t, last) == 0) return; scpy(last, t, 24);
        char m[160]; k = 0; for (const char *q[4] = { "Stand change (", t, ") not passed to the others yet: every flight here is assumed by another controller. ", "It goes as soon as one is free." }, **w = q; w < q + 4; w++) for (const char *p = *w; *p && k < 158; p++) m[k++] = *p; m[k] = 0; LfrSay(pl, "Message", LFR_NAME, m, true, true, false, false, false); return;
    }
}
// ---- o menu do Ground Radar
typedef bool (__fastcall *SGSET)(void *, void *, const char *); typedef bool (__fastcall *SGMINE)(void *, void *);
static IaH g_iaSgr; static unsigned char *g_sgP = 0, *g_sgA = 0, *g_sgB = 0; static void *g_sgMod = 0, **g_sgSl = 0; static bool g_sgNo = false;   // a pergunta (4 bytes), a funcao onde esta, de onde ele le a resposta
static bool __fastcall SgSet(void *a, void *e, const char *s) {          // ele escreve no scratch pad; so conta o que se escolhe nos menus dele (as automaticas sao noutra funcao)
    char v[8] = ""; const bool st = s && istarts(s, "GRP/S/"); if (st) scpy(v, s + 6, 8); const unsigned char *r = (const unsigned char *)__builtin_return_address(0); const bool ok = ((SGSET)g_iaSgr.old)(a, e, s);
    if (st && g_msgPl && g_sgA && r > g_sgA && r < g_sgB) { CFlightPlan f; *(void **)&f = *(void **)a; if (f.IsValid()) { char c[12]; scpy(c, f.GetCallsign(), 12); SgP(c, v); SgT *q = SgFind(c, true); q->ok = ok; q->mine = true; q->at = GetTickCount(); SgLay(c, v, v[0] != 0); RefreshAllLfr(); } }
    return ok;
}
static bool __fastcall SgMine(void *a, void *e) {
    if (((SGMINE)*g_sgSl)(a, e)) return true; CFlightPlan f; *(void **)&f = *(void **)a; const char *t = f.GetTrackingControllerCallsign(); return t && *t && g_msgPl && g_msgPl->ControllerMyself().IsController();
}
static void *g_sgFn = (void *)SgMine;
static void **IaAt(unsigned char *m, const char *fn) {                   // de onde esse plugin le o endereco de uma funcao importada
    unsigned char *nt = m + *(DWORD *)(m + 0x3c); const DWORD rva = *(DWORD *)(nt + 24 + 104); if (!rva) return 0;
    for (DWORD *d = (DWORD *)(m + rva); d[3]; d += 5) { if (!d[0]) continue; DWORD *n = (DWORD *)(m + d[0]); void **a = (void **)(m + d[4]); for (; *n; n++, a++) if (!(*n & 0x80000000UL) && scmp((const char *)(m + *n + 2), fn) == 0) return a; } return 0;
}
static void SgHook() {                                                  // ate o Ground Radar estar aberto; depois, uma vez
    if (g_sgP || g_sgNo) return; unsigned char *m = (unsigned char *)GetModuleHandleA("GRplugin.dll"); if (!m) return; g_sgNo = true; if (m[0] != 'M' || m[1] != 'Z') return; unsigned char *nt = m + *(DWORD *)(m + 0x3c); if (nt[0] != 'P' || nt[1] != 'E' || *(unsigned short *)(nt + 24) != 0x10b) return;
    void **sl = IaAt(m, "?GetTrackingControllerIsMe@CFlightPlan@EuroScopePlugIn@@QBE_NXZ"); if (!sl) return; const int ns = *(unsigned short *)(nt + 6); unsigned char *sh = nt + 24 + *(unsigned short *)(nt + 20), *t0 = 0, *t1 = 0; DWORD sv = 0; static const char T[] = "Stand Assignment";
    for (int i = 0; i < ns; i++) { const unsigned char *h = sh + 40 * i; unsigned char *a = m + *(DWORD *)(h + 12), *b = a + *(DWORD *)(h + 8); const DWORD c = *(DWORD *)(h + 36); if ((c & 0x20000000) && !t0) { t0 = a; t1 = b; } else if ((c & 0x40000000) && !(c & 0x20000000) && !sv) for (unsigned char *q = a; q + sizeof(T) <= b; q++) if (q[0] == 'S' && q[1] == 't') { unsigned k = 0; while (k < sizeof(T) && q[k] == (unsigned char)T[k]) k++; if (k == sizeof(T)) { sv = (DWORD)(size_t)q; break; } } }
    if (!t0 || !sv) return; unsigned char *g = 0; for (unsigned char *q = t0 + 0x400; q + 8 < t1; q++) if (q[0] == 0x68 && *(DWORD *)(q + 1) == sv) { if (g) return; g = q; } if (!g) return;                                                    // onde ele poe o titulo do menu
    unsigned char *c = 0; for (unsigned char *q = g - 0x200; q < g && !c; q++) if (q[0] == 0xff && q[1] == 0x15 && *(DWORD *)(q + 2) == (DWORD)(size_t)sl) c = q; if (!c || c[6] != 0x84 || c[7] != 0xc0 || c[8] != 0x75) return;                      // a primeira pergunta antes disso: call, test al,al, jne
    const auto pro = [](const unsigned char *q) { return q[0] == 0x55 && q[1] == 0x8b && q[2] == 0xec && q[3] == 0x6a && q[4] == 0xff; }; unsigned char *a = (unsigned char *)((size_t)c & ~(size_t)15), *b = (unsigned char *)(((size_t)g + 15) & ~(size_t)15);
    while (a > t0 && !pro(a)) a -= 16; while (b + 8 < t1 && !pro(b)) b += 16; g_sgA = a; g_sgB = b; g_sgSl = sl; g_sgMod = m; if (!TsPut((void **)(c + 2), (void *)&g_sgFn)) return; g_sgP = c + 2; g_sgNo = false;
}
static void SgStop() {
    if (g_sgP && GetModuleHandleA("GRplugin.dll") == g_sgMod && *(void **)g_sgP == (void *)&g_sgFn) TsPut((void **)g_sgP, (void *)g_sgSl); g_sgP = 0; IaOff(g_iaSgr, "GRplugin.dll");
}
static void SgGr() { SgHook(); IaSet(g_iaSgr, "GRplugin.dll", "?SetScratchPadString@CFlightPlanControllerAssignedData@EuroScopePlugIn@@QAE_NPBD@Z", (void *)SgSet); }
