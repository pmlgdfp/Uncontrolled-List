// ======================================================================
//  v190: tudo o que se muda aqui passa para os outros controladores que tem o plugin (pelo mesmo caminho da RWY Sequence, ver tower/strip_sync.h). Cada coisa = uma chave e um valor:
//   C = slots (total/chegadas/TWY B);  a0 = ATIS: pista, aproximacao, LVP;  o0-o9 = ATIS: campos escritos a mao;  i0-i5, j0-j5 = ATIS: linhas acrescentadas e tiradas;
//   T<voo> = TOBT, arranque e REA das listas CDM;  N<voo> = OP_TEXT do APP Screen;  V<voo> = fim do vetor (a proa ja passa pelo EuroScope)
//   H<voo> = RWY HDG em vez da SID;  G<voo> = proa ("230") ou ponto ("EVURA") para depois de descolar;  F<voo> = o que se escreveu na calha de um VFR (tower/sid_menu.h)
//   S<voo> = 1: autorizado a descolar, dado por quem nao tem o voo assumido (tower/ground_states.h)
//   Z<voo> = CTOT das slots de Faro, para quem nao as calcula (so manda um: g_zMe, tower/slots.h)
//  Quem entra depois recebe tudo ao ligar-se. A ultima mudanca e a que vale.
// ======================================================================
struct KvR { char k[14], v[60]; DWORD t; bool send; }; enum { KV_N = 140 };
static KvR g_kv[KV_N]; static DWORD g_kvAt = 0, g_kvTx = 0;
static KvR *KvFind(const char *k) { for (int i = 0; i < KV_N; i++) if (g_kv[i].k[0] && scmp(g_kv[i].k, k) == 0) return &g_kv[i]; return 0; }
static const char *KvGet(const char *k) { const KvR *r = KvFind(k); return r ? r->v : ""; }
static void KvPut(const char *k, const char *v, bool send) {
    const DWORD n = GetTickCount(); KvR *r = KvFind(k); if (!r && !*v) return; if (r && scmp(r->v, v) == 0) { r->t = n; return; }
    if (!r) { r = &g_kv[0]; for (int i = 0; i < KV_N; i++) { if (!g_kv[i].k[0]) { r = &g_kv[i]; break; } if (n - g_kv[i].t > n - r->t) r = &g_kv[i]; } scpy(r->k, k, 14); }
    scpy(r->v, v, 60); r->t = n; r->send = send && g_syOn; if (r->send) g_kvAt = Nz(n);
}
static void KvSet(const char *k, const char *v) { KvPut(k, v, true); }                       // mudou aqui: guarda e manda
static const char *Kv2(char a, int i) { static char k[3]; k[0] = a; k[1] = (char)('0' + i); k[2] = 0; return k; }
static const char *KvCs(char a, const char *cs) { static char k[14]; k[0] = a; scpy(k + 1, cs, 12); return k; }
static bool SdOn(const char *cs) { return *KvGet(KvCs('H', cs)) != 0; }                  // esta com RWY HDG em vez da SID (tower/sid_menu.h)
static const char *SdAft(const char *cs, bool pt) { const char *g = KvGet(KvCs('G', cs)); return *g && (*g > '9') == pt ? g : ""; }   // proa (ou ponto) dada no chao para depois de descolar, enquanto o EuroScope nao a tem aqui
static void SdTxt(CPlugIn *pl, CFlightPlan &f, bool arr, char *o, bool vp = false);     // o que se escreve na casa da SID (ou da STAR), ate 11 letras; vp = nas calhas: num VFR sem nada escrito, o ponto do plano de voo
static int SdDir(const char *cs);                                                       // e a proa da pista; 0 = nao esta com RWY HDG
static void CtotTell() {
    if (!g_zMe) return; char t[8]; for (int i = 0; i < 64; i++) if (g_ctot[i].used) { const int m = g_ctot[i].ctot; t[0] = (char)('0' + m / 600); t[1] = (char)('0' + m / 60 % 10); t[2] = (char)('0' + m % 60 / 10); t[3] = (char)('0' + m % 10); t[4] = 0; KvSet(KvCs('Z', g_ctot[i].cs), t); }
    for (int i = 0; i < KV_N; i++) if (g_kv[i].k[0] == 'Z' && g_kv[i].v[0] && !CtotFind(g_kv[i].k + 1)) { char k[14]; scpy(k, g_kv[i].k, 14); KvSet(k, ""); }
}
