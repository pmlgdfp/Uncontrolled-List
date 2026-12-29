// ======================================================================
//   - A fita na pista poe a barra vermelha. Poe-se la a arrastar, ou sozinha: com LINE UP ou TAKE OFF, e quando o aviao aterra.
//   - Sai sozinha: livrou a pista = On Ground; descolou ou borregou = Airborne.
//   - Aviso (linha a piscar e som): alguem entrou na pista sem a fita la, ou aterra com ela ocupada sem ter o L ligado. Acaba quando a fita vai para a pista, quando a pista fica livre ou ao clicar na barra.
// ======================================================================
static bool g_sqVL = false;                                               // botoes V e L nas chegadas (.LFRVL)
static bool g_rwOcc = false, g_rwOn = true; static char g_rwWho[12] = ""; static DWORD g_rwT = 0;   // ocupada; avisos ligados; quem fez o aviso e desde quando
struct RwR { char cs[12]; DWORD t; bool on, ok, mute; }; static RwR g_rwR[24];
static int g_sqk = 100, g_sqe = 100, g_sqA = 6, g_sqB = 14;              // tamanho das fitas (%): o escolhido, e o que se usa agora; quantas cabem acima e abaixo da linha
static int Qk(int v) { return (v * g_sqe + (v < 0 ? -50 : 50)) / 100; }
// metros ao eixo da pista (d) e ao longo dela, para fora das pontas (o; 0 = entre elas)
static void RwPos(const CPosition &a, double &d, double &o) {
    const double c = sind(90.0 - THR10_LA) * 111320.0, bx = (THR28_LO - THR10_LO) * c, by = (THR28_LA - THR10_LA) * 111132.0, px = (a.m_Longitude - THR10_LO) * c, py = (a.m_Latitude - THR10_LA) * 111132.0, L2 = bx * bx + by * by;
    if (L2 < 1) { d = o = 1e9; return; } double L = L2; for (int i = 0; i < 40; i++) L = 0.5 * (L + L2 / L); const double t = (px * bx + py * by) / L; d = (px * by - py * bx) / L; if (d < 0) d = -d; o = t < 0 ? -t : t > L ? t - L : 0;
}
static bool SqLow(CRadarTargetPositionData &p) { return p.GetPressureAltitude() - g_elev < 300; }
static int SqAir() { int n = 0; while (n < g_na && !g_above[n].rwy) n++; return n; }                 // quantas fitas ha em Airborne
static void SqGo(const char *cs, int sec, int idx) {                      // sec: 0 Airborne, 1 pista, 2 On Ground
    int sd, ix; if (!SeqFind(cs, sd, ix)) return; Strip s = SeqTake(sd, ix); if (sec != 1 || !s.rwy) s.seen = false; s.rwy = sec == 1; if (sec != 2) s.hand = false; if (sec == 0) s.fl &= ~2; const int a = SqAir(); SeqPut(sec == 2 ? 1 : 0, sec == 1 ? a + idx : idx, s);
}
static unsigned char SqGs(CFlightPlan &fp) { const char *t = GsText(fp); return ieq(t, "LINE UP") || ieq(t, "TAKE OFF") ? 2 : *t ? 1 : 0; }
static int SqNow() { LFR_SYSTEMTIME t; GetSystemTime(&t); return t.wHour * 60 + t.wMinute; }
static void PlayMem(const void *w) { typedef BOOL(__stdcall * PS)(const char *, HINSTANCE, DWORD); static PS f = 0; static bool no = false; if (!f && !no) { void *m = GetModuleHandleA("winmm.dll"); if (!m) m = LoadLibraryA("winmm.dll"); f = m ? (PS)GetProcAddress(m, "PlaySoundA") : 0; no = !f; } if (f) f((const char *)w, 0, 7); }
static void RwPlay() {                                                    // dois tons alternados, meio segundo; feito aqui para nao depender de ficheiros
    static unsigned char b[44 + 8000]; static bool rdy = false; if (!rdy) {
        rdy = true; const char *h = "RIFF....WAVEfmt "; for (int i = 0; i < 16; i++) b[i] = (unsigned char)h[i]; const auto p4 = [&](int o, unsigned v) { for (int i = 0; i < 4; i++) b[o + i] = (unsigned char)(v >> (8 * i)); };
        p4(4, 36 + 8000); p4(16, 16); p4(20, 0x00010001); p4(24, 8000); p4(28, 8000); p4(32, 0x00080001); b[36] = 'd'; b[37] = 'a'; b[38] = 't'; b[39] = 'a'; p4(40, 8000);
        for (int i = 0; i < 8000; i++) { const double f = i / 1000 % 2 ? 990.0 : 740.0; double v = sind(360.0 * f * i / 8000.0); const int e = i % 1000; double g = e < 60 ? e / 60.0 : e > 940 ? (1000 - e) / 60.0 : 1.0; b[44 + i] = (unsigned char)(128 + (int)(v * g * 70)); }
    }
    PlayMem(b);
}
// os avisos sao para quem faz de torre: a TWR deste aeroporto ou, sem ela ligada, outra posicao dele
static bool RwMine(CPlugIn *pl) {
    CController me = pl->ControllerMyself(); if (!me.IsValid() || !me.IsController() || !istarts(me.GetCallsign(), g_apt)) return false; if (hasSub(me.GetCallsign(), "TWR")) return true;
    for (CController c = pl->ControllerSelectFirst(); c.IsValid(); c = pl->ControllerSelectNext(c)) if (c.IsController() && istarts(c.GetCallsign(), g_apt) && hasSub(c.GetCallsign(), "TWR")) return false; return true;
}
static bool SqLnd(const Strip &s) { return (s.fl & 2) != 0 || (s.arr && s.box[0] == 'L'); }   // autorizada a aterrar: o botao L, ou a letra L
static void RwTick(CPlugIn *pl, bool open) {                              // 1 vez por segundo, a seguir ao SeqUpdate; open = as fitas estao abertas
    const DWORD now = GetTickCount(); bool ch = false;
    // 1) o que mudou nas fitas que ja existem
    for (int side = 0; side < 2; side++) for (int i = 0; i < (side ? g_nb : g_na); i++) {
        Strip &s = side ? g_below[i] : g_above[i]; CFlightPlan fp = pl->FlightPlanSelect(s.cs); if (!fp.IsValid()) continue; CRadarTarget rt = pl->RadarTargetSelect(s.cs);
        const unsigned char g = SqGs(fp), g0 = s.g; s.g = g; char cs[12]; scpy(cs, s.cs, 12);
        if (rt.IsValid() && rt.GetPosition().IsValid()) {
            CRadarTargetPositionData p = rt.GetPosition(); const int agl = p.GetPressureAltitude() - g_elev, gs = p.GetReportedGS(); double d, o; RwPos(p.GetPosition(), d, o);
            if ((s.rwy || side) && agl > (s.arr ? 450 : 250) && gs > 60 && (s.seen || side)) { if (!s.arr) s.atd = (short)SqNow(); if (side && s.arr) continue; SqGo(cs, 0, 0); ch = true; break; }      // descolou, ou borregou
            if (s.rwy && SqLow(p)) { if (d < 60 && o < 150) s.seen = true; else if (s.seen && (d > 85 || o > 220)) { const bool a = s.arr; SqGo(cs, 2, a ? SqAct() : 0); int sd, ix; if (SeqFind(cs, sd, ix) && sd) { g_below[ix].act = true; if (!a) g_below[ix].hand = true; } ch = true; break; } }                    // livrou
        }
        if (side && !s.arr && g == 2 && g0 != 2) { SqGo(cs, 1, 99); ch = true; break; }                                                                                            // LINE UP / TAKE OFF
    }
    // 2) quem esta na pista
    for (RwR &r : g_rwR) if (r.cs[0] && now - r.t > 20000) r.cs[0] = 0; const char *who = "";
    for (CRadarTarget t = pl->RadarTargetSelectFirst(); t.IsValid(); t = pl->RadarTargetSelectNext(t)) {
        CRadarTargetPositionData p = t.GetPosition(); const char *cs = t.GetCallsign(); if (!cs || !*cs || !p.IsValid() || !SqLow(p)) continue; double d, o; RwPos(p.GetPosition(), d, o); if (d > 400 || o > 2500) continue;
        RwR *r = 0, *f = 0; bool nw = false; for (RwR &q : g_rwR) { if (q.cs[0] && ieq(q.cs, cs)) r = &q; else if (!q.cs[0] && !f) f = &q; } if (!r) { if (!f) continue; r = f; nw = true; scpy(r->cs, cs, 12); r->on = r->ok = r->mute = false; } r->t = now;
        const int gs = p.GetReportedGS(); int sd = 0, ix = 0; const bool has = SeqFind(cs, sd, ix), mine = has && !sd && g_above[ix].rwy; CFlightPlan fp = pl->FlightPlanSelect(cs);
        const bool arr = has ? (sd ? g_below[ix] : g_above[ix]).arr : fp.IsValid() && ieq(fp.GetFlightPlanData().GetDestination(), g_apt), land = arr && gs > 45 && !(has && sd), cl = has && SqLnd(sd ? g_below[ix] : g_above[ix]);
        const bool in = r->on ? d < 85 && o < 220 : d < 60 && o < 150;
        if (in && !r->on) {                                               // acabou de entrar (ou de passar a cabeceira)
            r->on = true; r->mute = false; bool other = false; for (int i = 0; i < g_na; i++) if (g_above[i].rwy && !ieq(g_above[i].cs, cs)) other = true; r->ok = nw || mine || (land && (!other || cl));   // ja la estava quando apareceu: nao se sabe como entrou; com o L ligado, foi autorizado com o outro ainda na pista
            if (has && land && !mine) { SqGo(cs, 1, 99); ch = true; } if (SeqFind(cs, sd, ix) && !sd && g_above[ix].rwy) g_above[ix].seen = true;
        } else if (!in) { r->on = r->ok = r->mute = false; }
        else if (!r->ok && ((mine && !land) || (land && cl))) r->ok = true;                   // puseram a fita na pista: esta autorizado
        if (r->on && !r->ok && !r->mute) who = r->cs;
    }
    if (*who && (!open || !g_rwOn || !RwMine(pl))) who = "";
    if (*who) { if (!ieq(who, g_rwWho)) { scpy(g_rwWho, who, 12); g_rwT = 0; } if (!g_rwT || now - g_rwT > 2600) { g_rwT = Nz(now); RwPlay(); } ch = true; } else if (g_rwWho[0]) { g_rwWho[0] = 0; ch = true; }
    bool oc = false; for (int i = 0; i < g_na; i++) if (g_above[i].rwy) oc = true; if (oc != g_rwOcc) { g_rwOcc = oc; ch = true; } if (ch) RefreshAllLfr();
}
static void RwMute() { for (RwR &r : g_rwR) if (r.cs[0] && r.on && !r.ok) r.mute = true; g_rwWho[0] = 0; }   // clicar na barra: visto
static bool SqArrEta(CPlugIn *pl, const char *cs, char *o);
