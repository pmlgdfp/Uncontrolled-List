// ======================================================================
//  v208: ao ligar, a frequencia da minha posicao fica logo como principal, como se marcasse Prim na janela Voice Communication Setup.
//  So uma vez por ligacao, e so se ainda nao houver nenhuma marcada (ou se tiver ficado a de outra posicao do mesmo aeroporto).
// ======================================================================
static bool PrCs(const char *n, const char *cs, bool same) {            // o canal n ("LPFR_U_APP Faro TMA") e da posicao cs? same = indicativo igual; senao, mesmo aeroporto e mesmo fim (LPFR_M_TWR -> LPFR_TWR)
    int a = 0; while (n[a] > ' ') a++; const int b = slen(cs); if (a < 7 || b < 7 || (same ? a != b : TmaCs(n) != TmaCs(cs))) return false;
    for (int i = 0; i < (same ? a : 5); i++) if ((n[i] | 32) != (cs[i] | 32)) return false; for (int i = 1; i <= 4; i++) if ((n[a - i] | 32) != (cs[b - i] | 32)) return false; return true;
}
static void PrimTick(CPlugIn *pl) {
    static int st = 0; const int ct = pl->GetConnectionType(); if (ct == CONNECTION_TYPE_NO || ct == CONNECTION_TYPE_PLAYBACK) { st = 0; return; } if (st < 0) return;
    CController me = pl->ControllerMyself(); const char *q = me.IsValid() && me.IsController() ? me.GetCallsign() : 0; if (!q || !*q || isAtis(q) || hasSub(q, "_OBS")) return; char cs[16]; scpy(cs, q, 16);
    if (++st < 2) return; CGrountToAirChannel own, near_; bool has = false, keep = false; int n = 0;
    for (CGrountToAirChannel k = pl->GroundToArChannelSelectFirst(); k.IsValid() && n < 600; k = pl->GroundToArChannelSelectNext(k), n++) {
        char nm[40]; { const char *t = k.GetName(); if (!t) continue; scpy(nm, t, 40); } const bool a = PrCs(nm, cs, true), b = PrCs(nm, cs, false);
        if (k.GetIsPrimary()) { has = true; keep = a || b || (nm[0] != cs[0] || nm[1] != cs[1] || nm[2] != cs[2] || nm[3] != cs[3]); } const double f = k.GetFrequency(); if (f < 117 || f > 137) continue; if (a && !own.IsValid()) own = k; if (b && !near_.IsValid()) near_ = k;
    }
    if (has && keep) { st = -1; return; } if (own.IsValid()) own.TogglePrimary(); else if (near_.IsValid()) near_.TogglePrimary(); if (st > 8) st = -1;
}
