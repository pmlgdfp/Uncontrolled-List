// ======================================================================
//  v188: alerta de conflito para todos os avioes, estejam onde estiverem
//   . IFR/IFR ao alcance do EuroScope: continua a ser o TopSky a calcular.
//   . VFR/IFR, e IFR/IFR so com os dados da rede: menos de 1000 ft e de 3 NM (5 NM a partir de FL095), agora ou nos proximos 80 s (no caso real de Faro o alerta veio 76 s antes).
//   . VFR/VFR: menos de 500 ft e de 1 NM, agora ou nos proximos 40 s. (Com mais de 1 NM o circuito estava sempre a vermelho.)
//   . sem plano de voo = VFR. Nao contam os que estao no chao, a aterrar ou a descolar.
//   . quem desenha e o TopSky: quando ele pergunta se um voo esta em alerta, os daqui tambem contam. O simbolo, o rasto e a linha de 1 minuto ficam iguais aos dele.
// ======================================================================
struct CfA { char cs[12]; double la, lo, vx, vy; float h, vz; bool vfr, mine, net; };   // posicao, velocidade (NM/s), nivel (ft) e razao (ft/s)
struct CfP { char a[12], b[12]; DWORD t0, t; bool snd; };
static const int CFMAX = 1000; static CfA *g_cfA = 0; static int g_cfN = 0; static CfP g_cfP[64]; static char g_cfL[64][12]; static int g_cfK = 0; static bool g_cfOn = true;
static bool CfOn(const char *cs) { for (int i = 0; i < g_cfK; i++) if (scmp(g_cfL[i], cs) == 0) return true; return false; }
static bool CfHit(const CfA &a, const CfA &b) {
    double y = (b.la - a.la) * 60; if (y > 25 || y < -25) return false; const double m = (a.la + b.la) / 2; double x = (b.lo - a.lo) * 60 * sind(90 - (m < 0 ? -m : m)); if (x > 25 || x < -25) return false;
    const bool vv = a.vfr && b.vfr; const double s = vv ? 1.0 : a.h < 9500 && b.h < 9500 ? 3.0 : 5.0, s2 = s * s, ux = b.vx - a.vx, uy = b.vy - a.vy; const float hm = vv ? 450.f : 900.f, uz = b.vz - a.vz; float z = b.h - a.h;   // 100 ft de folga do modo C (50 nos VFR)
    if (x * ux + y * uy > 0 && x * x + y * y > s2 / 4 && ux * ux + uy * uy > 0.0001) return false;                       // ja se estao a afastar (mais de 36 kt)
    for (int t = 0; t <= (vv ? 40 : 80); t += 5) { if (x * x + y * y < s2 && z < hm && z > -hm) return true; x += ux * 5; y += uy * 5; z += uz * 5; }
    return false;
}
static CfA *CfNew(const char *cs, double la, double lo, int gs, double trk, int fl, int vs) {
    if (g_cfN >= CFMAX) return 0; CfA &a = g_cfA[g_cfN++]; scpy(a.cs, cs, 12); a.la = la; a.lo = lo; a.vx = gs / 3600.0 * sind(trk); a.vy = gs / 3600.0 * sind(90 - trk); a.h = (float)fl; a.vz = vs > 250 || vs < -250 ? vs / 60.f : 0; a.vfr = a.mine = a.net = false; return &a;
}
static void CfPlay() {                                               // o mesmo som do aviso do TopSky
    static DWORD at = 0; const DWORD n = GetTickCount(); if (at && n - at < 8000) return; at = Nz(n); typedef BOOL(__stdcall * PS)(const char *, HINSTANCE, DWORD); void *w = GetModuleHandleA("winmm.dll"), *m = GetModuleHandleA("TopSky.dll"); PS f = w ? (PS)GetProcAddress(w, "PlaySoundA") : 0; if (!f || !m) return;
    char p[300]; int k = (int)GetModuleFileNameA((HINSTANCE)m, p, 260); while (k > 0 && p[k - 1] != '\\') k--; if (k) { scpy(p + k, "TopSkySoundSTCA.wav", 40); f(p, 0, 0x20003); }   // ficheiro, em segundo plano, sem o "ding" se faltar
}
static CFlightPlan FpOf(CPlugIn *pl, CRadarTarget &rt);
static void CfTick(CPlugIn *pl) {                                    // de 2 em 2 segundos
    if (!g_cfOn) { for (int i = 0; i < g_cfK; i++) StSet(g_cfL[i], false, false); g_cfK = 0; return; } if (!g_cfA && !(g_cfA = (CfA *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(CfA) * CFMAX))) return;
    g_cfN = 0; const DWORD now = GetTickCount();
    for (CRadarTarget t = pl->RadarTargetSelectFirst(); t.IsValid(); t = pl->RadarTargetSelectNext(t)) {
        CRadarTargetPositionData p = t.GetPosition(); if (!p.IsValid() || !p.GetTransponderC() || p.GetReportedGS() < 40) continue; const CPosition c = p.GetPosition(); const int alt = p.GetPressureAltitude(); if (alt < 400 || GndAt(c.m_Latitude, c.m_Longitude, alt)) continue;
        CFlightPlan fp = FpOf(pl, t); CfA *a = CfNew(fp.IsValid() ? fp.GetCallsign() : t.GetCallsign(), c.m_Latitude, c.m_Longitude, p.GetReportedGS(), TrkOf(t), p.GetFlightLevel(), t.GetVerticalSpeed()); if (!a) break;
        const char *pt = fp.IsValid() ? fp.GetFlightPlanData().GetPlanType() : "V"; a->vfr = !pt || upc(pt[0]) == 'V'; a->mine = fp.IsValid() && fp.GetTrackingControllerIsMe();
    }
    const int nr = g_cfN; for (int i = 0; i < g_nTrf; i++) {
        const Trf &r = g_trf[i]; double la, lo; if (r.gs < 40 || r.alt < 400 || now - r.f[0].t >= 90000 || !TrfPos(r, now, la, lo) || GndAt(la, lo, r.alt)) continue; bool es = false; for (int j = 0; j < nr && !es; j++) es = scmp(g_cfA[j].cs, r.cs) == 0; if (es || pl->RadarTargetSelect(r.cs).IsValid()) continue;
        CfA *a = CfNew(r.cs, la, lo, r.gs, r.hdg, r.fl, r.rate); if (!a) break; a->net = true; a->vfr = upc(r.rul) == 'V' || !r.dep[0]; a->vy = r.vla * 60; a->vx = r.vlo * 60 * sind(90 - (la < 0 ? -la : la));
    }
    for (int i = 0; i < g_cfN; i++) for (int j = i + 1; j < g_cfN; j++) {
        const CfA &a = g_cfA[i], &b = g_cfA[j]; const double d = a.la - b.la; if (d > 0.45 || d < -0.45 || (!a.vfr && !b.vfr && !a.net && !b.net) || scmp(a.cs, b.cs) == 0 || !CfHit(a, b)) continue;
        int e = -1, f = -1; for (int k = 0; k < 64; k++) { if (!g_cfP[k].t) { if (f < 0) f = k; } else if ((scmp(g_cfP[k].a, a.cs) == 0 && scmp(g_cfP[k].b, b.cs) == 0) || (scmp(g_cfP[k].a, b.cs) == 0 && scmp(g_cfP[k].b, a.cs) == 0)) { e = k; break; } }
        if (e < 0) { if (f < 0) continue; CfP &p = g_cfP[e = f]; scpy(p.a, a.cs, 12); scpy(p.b, b.cs, 12); p.t0 = Nz(now); p.snd = false; } CfP &p = g_cfP[e]; p.t = Nz(now); if (now - p.t0 >= 1500 && !p.snd) { p.snd = true; if (a.mine || b.mine) CfPlay(); }
    }
    char old[64][12]; const int no = g_cfK; for (int i = 0; i < no; i++) scpy(old[i], g_cfL[i], 12); g_cfK = 0;
    for (int k = 0; k < 64; k++) { CfP &p = g_cfP[k]; if (!p.t) continue; if (now - p.t > 4500) { p.t = 0; continue; } if (p.t - p.t0 < 1500) continue; for (int q = 0; q < 2; q++) { const char *c = q ? p.b : p.a; if (!CfOn(c) && g_cfK < 64) scpy(g_cfL[g_cfK++], c, 12); } }   // duas vezes seguidas para comecar, 4,5 s para acabar
    for (int i = 0; i < g_cfK; i++) StSet(g_cfL[i], false, true); for (int i = 0; i < no; i++) if (!CfOn(old[i])) { StSet(old[i], false, false); RefreshAllLfr(); }
}
// ---- o TopSky tem uma lista com os indicativos em alerta STCA e consulta-a para pintar o simbolo, o rasto, a linha e a etiqueta. So se liga se a funcao e a lista forem exatamente as desta versao dele
struct StdS { union { char b[16]; const char *p; }; unsigned n, c; };    // std::string
typedef bool(__thiscall *CONTF)(void *, const StdS *);
unsigned char *g_cfAt = 0; static unsigned char g_cfTr[16]; static void *g_cfSet = 0, *g_cfMod = 0; static bool g_cfNo = false;
static bool __fastcall CfCont(void *set, void *, const StdS *s) {
    if (((CONTF)(void *)g_cfTr)(set, s)) return true; if (set != g_cfSet || !s || !s->n || s->n > 11 || !g_cfK) return false; return CfOn(s->c > 15 ? s->p : s->b);
}
static bool CfAsk(const char *cs) { StdS s; s.n = 0; s.c = 15; while (cs[s.n] && s.n < 15) { s.b[s.n] = cs[s.n]; s.n++; } s.b[s.n] = 0; return ((CONTF)(void *)g_cfTr)(g_cfSet, &s); }   // so os alertas dele
static void CfHook() {
    if (g_cfAt || g_cfNo) return; unsigned char *m = (unsigned char *)GetModuleHandleA("TopSky.dll"); if (!m) return; g_cfNo = true;
    static const unsigned char S[] = { 0x55, 0x8b, 0xec, 0x83, 0xec, 0x10, 0x8b, 0x55, 0x08, 0x8b, 0xc1, 0x53, 0x56, 0x57, 0x83, 0x7a, 0x14, 0x0f, 0x8b, 0xfa, 0x8b, 0x5a, 0x10, 0x89 };
    if (m[0] != 'M' || m[1] != 'Z' || *(DWORD *)(m + *(DWORD *)(m + 0x3c) + 24 + 56) < 0x6e5200) return; unsigned char *f = m + 0x17970, *r = m + 0x3c7afa; for (unsigned i = 0; i < sizeof(S); i++) if (f[i] != S[i]) return;
    if (r[0] != 0xb9 || r[5] != 0xe8 || r + 10 + *(int *)(r + 6) != f || *(unsigned char **)(r + 1) != m + 0x6e5144) return;
    for (int i = 0; i < 6; i++) g_cfTr[i] = f[i]; g_cfTr[6] = 0xe9; *(int *)(g_cfTr + 7) = (int)(f + 6 - (g_cfTr + 11)); DWORD a = 0, b = 0; if (!VirtualProtect(g_cfTr, 16, 0x40, &a) || !VirtualProtect(f, 6, 0x40, &a)) return;
    g_cfSet = m + 0x6e5144; g_cfMod = m; f[0] = 0xe9; *(int *)(f + 1) = (int)((unsigned char *)&CfCont - (f + 5)); f[5] = 0x90; VirtualProtect(f, 6, a, &b); g_cfAt = f; g_cfNo = false;
}
static void CfStop() {
    if (g_cfAt && GetModuleHandleA("TopSky.dll") == g_cfMod && g_cfAt[0] == 0xe9 && g_cfAt + 5 + *(int *)(g_cfAt + 1) == (unsigned char *)&CfCont) { DWORD a = 0, b = 0; if (VirtualProtect(g_cfAt, 6, 0x40, &a)) { for (int i = 0; i < 6; i++) g_cfAt[i] = g_cfTr[i]; VirtualProtect(g_cfAt, 6, a, &b); } } g_cfAt = 0;
}
