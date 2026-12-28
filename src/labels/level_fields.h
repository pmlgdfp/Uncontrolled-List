// campos do TopSky (core/topsky_hooks.h): CFL / PEL 19 (etiqueta) e 51 (detalhada), XFL 53
static void EvTag(void *fv, int code, char *s, int *col, COLORREF *rgb) {
    CFlightPlan f; *(void **)&f = fv; if (!s || !f.IsValid() || !g_evHi || !TgBell()) return; if (code == 53) { EvPut(f, s, true); return; }
    if (f.GetState() == FLIGHT_PLAN_STATE_NOTIFIED && !CLfrScreen::CpdlcFl(f)) {
        const int p = EvPel(f); if (p) { const bool e = !s[0]; CLfrScreen::Pad((p + 50) / 100, 3, s); if (e && col && rgb) { CFlightPlanData fd = f.GetFlightPlanData(); *col = TAG_COLOR_RGB_DEFINED; *rgb = CLfrScreen::AcCol(FLIGHT_PLAN_STATE_NOTIFIED, CLfrScreen::AcInf(fd.GetDestination(), fd.GetRoute())); } }
    }
    EvPut(f, s, false);
}

