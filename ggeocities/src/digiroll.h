// digiroll.h - which knobs do something for a digicam picture, and the dice for them. Included by gen.h.
#pragma once

// the years each camera was around, and how often it turned up; in the order of CAMS
static const struct { int y0, y1; float w; } CAM_AGE[] = { { 1997, 1999, 5 }, { 1997, 2001, 3 }, { 1999, 2002, 4 }, { 2000, 2003, 5 }, { 2001, 2005, 5 }, { 2003, 2007, 4 }, { 2005, 2007, 5 }, { 1997, 2005, 2.5f }, { 2004, 2007, 1.6f }, { 2002, 2006, 1 }, { 1997, 2005, 1.3f }, { 1998, 2006, .7f }, { 1998, 2007, .25f }, { 1997, 2001, 2 }, { 2004, 2007, 2.5f }, { 1997, 2004, 1 }, { 1999, 2006, .4f }, { 1997, 2007, .2f }, { 2002, 2006, .5f }, { 1997, 2003, 1.2f }, { 2002, 2005, 3 }, { 1997, 2007, .8f }, { 2000, 2004, .5f }, { 1997, 2002, .8f }, { 1999, 2005, .25f }, { 2005, 2007, 1.2f }, { 1999, 2002, 1.2f } };
static_assert(sizeof CAM_AGE / sizeof *CAM_AGE == sizeof dg::CAMS / sizeof *dg::CAMS, "a camera has no years");
static float camWeight(int k) { switch (k) { case KD_C_LANDMARK: return 3; case KD_C_GROUP: case KD_C_PARTY: case KD_C_BIRTHDAY: case KD_C_BEACH: return 1.7f; case KD_C_SCHOOL: case KD_C_PORTRAIT: case KD_C_SOFA: case KD_C_CITY: return 1.3f; case KD_C_ACCIDENT: return .5f; case KD_C_PLANE: case KD_C_MUSEUM: case KD_C_SALE: return .7f; } return 1; }
static bool camUsed(const Recipe& r, int f) {
    const int u = dgDef(r[R_KIND]).use; switch (f) { case R_KIND: case R_LAYOUT: case R_SIZE: case R_FLASH: case R_CAM: case R_YEAR: case R_GOOF: case R_STAMP: case R_SEED: return true; case R_ZOOM: return r[R_KIND] != KD_C_ACCIDENT; case R_PEOPLE: return (u & Q_P) != 0; case R_WHO: case R_POSE: case R_WEAR: return (u & Q_P) != 0 && r[R_PEOPLE] != 1; case R_LAND: return (u & Q_L) != 0; case R_TIME: return (u & Q_T) != 0; case R_SKYW: return (u & Q_S) != 0; } return false;
}
static int camCount(int f) { switch (f) { case R_PEOPLE: return cnt(PEOPLE_NAMES); case R_WHO: return cnt(WHO_NAMES); case R_POSE: return PO_COUNT; case R_WEAR: return dg::WE_COUNT; case R_LAND: return dg::LM_COUNT; case R_TIME: return DT_COUNT; case R_SKYW: return SK_COUNT; case R_FLASH: return cnt(FLASH_NAMES); case R_ZOOM: return cnt(ZOOM_NAMES); case R_CAM: return dg::NCAM; case R_YEAR: return YEARS; case R_GOOF: return dg::GF_COUNT; case R_STAMP: return dg::STAMPS + 1; } return 1; }
static std::string camValue(int f, int v) { switch (f) { case R_PEOPLE: return PEOPLE_NAMES[v]; case R_WHO: return WHO_NAMES[v]; case R_POSE: return POSE_NAMES[v]; case R_WEAR: return dg::WE_NAMES[v]; case R_LAND: return dg::LAND_NAMES[v]; case R_TIME: return TIME_NAMES[v]; case R_SKYW: return SKY_NAMES[v]; case R_FLASH: return FLASH_NAMES[v]; case R_ZOOM: return ZOOM_NAMES[v]; case R_CAM: return dg::CAMS[v].name; case R_YEAR: return std::to_string(YEAR0 + v); case R_GOOF: return dg::GF_NAMES[v]; case R_STAMP: return dg::STAMP_NAMES[v]; } return ""; }
static_assert(sizeof dg::STAMP_NAMES / sizeof *dg::STAMP_NAMES == dg::STAMPS + 1, "a date stamp has no name");
static void rollCamField(Recipe& r, int f, const RollOpts& o, Rng& g) {
    const int k = r[R_KIND]; switch (f) {
    case R_LAYOUT: case R_LAND: case R_SEED: r[f] = g.i(fieldCount(r, f)); break;
    case R_SIZE: { static const int A[] = { 0, 0, 0, 0, 1, 1, 1, 2, 2, 3, 4, 4, 5, 6 }; r[f] = k == KD_C_SCHOOL && r[R_LAYOUT] == 0 ? 4 + g.i(2) : A[g.i(cnt(A))]; if (k == KD_C_PLANE && r[f] > 3 && r[f] < 7) r[f] = 1; break; }
    case R_PEOPLE: r[f] = o.people ? o.people : g.ch(.84f) ? 0 : 1 + g.i(6); break;
    case R_WHO: r[f] = g.ch(.85f) ? 0 : 1 + g.i(cnt(WHO_NAMES) - 1); break; case R_POSE: r[f] = g.ch(.66f) ? 0 : 1 + g.i(PO_COUNT - 1); break; case R_WEAR: r[f] = g.ch(.93f) ? 0 : 1 + g.i(dg::WE_COUNT - 1); break;
    case R_TIME: r[f] = g.ch(.6f) ? 0 : 1 + g.i(DT_COUNT - 1); break; case R_SKYW: r[f] = g.ch(.72f) ? 0 : 1 + g.i(SK_COUNT - 1); break; case R_FLASH: r[f] = g.ch(.86f) ? 0 : 1 + g.i(2); break; case R_ZOOM: r[f] = g.ch(.86f) ? 0 : 1 + g.i(3); break;
    case R_YEAR: if (o.year) r[f] = o.year - 1; else if (o.camera) { auto& a = CAM_AGE[o.camera - 1]; r[f] = a.y0 - YEAR0 + g.i(a.y1 - a.y0 + 1); } else r[f] = g.i(YEARS); break;
    case R_CAM: { if (o.camera) { r[f] = o.camera - 1; break; } int y = YEAR0 + r[R_YEAR]; float w[dg::NCAM], sum = 0; for (int i = 0; i < dg::NCAM; i++) { w[i] = y >= CAM_AGE[i].y0 && y <= CAM_AGE[i].y1 ? CAM_AGE[i].w : 0; if (i == 12 && (k == KD_C_SELFIE || k == KD_C_COMPUTER)) w[i] *= 8; if (k == KD_C_SCHOOL && dg::CAMS[i].res < .9f) w[i] = 0; sum += w[i]; } if (sum <= 0) { r[f] = 3; break; } float x = g.f() * sum; int i = 0; while (i < dg::NCAM - 1 && (x -= w[i]) >= 0) i++; while (w[i] <= 0) i = (i + 1) % dg::NCAM; r[f] = i; break; }
    case R_GOOF: if (o.mishap == 1) r[f] = 0; else if (o.mishap == 2) r[f] = 1 + g.i(dg::GF_COUNT - 1); else r[f] = k == KD_C_SCHOOL || g.ch(.72f) ? 0 : 1 + g.i(dg::GF_COUNT - 1); break;
    case R_STAMP: r[f] = g.ch(.5f) ? 0 : g.ch(.8f) ? 1 : 2 + g.i(dg::STAMPS - 1); break; default: r[f] = 0;
    }
}
static void rollCamText(Recipe& r, const RollOpts& o, Rng& g) { r.text = !o.words.empty() ? any(o.words, g) : g.ch(.75f) ? "" : any(TR[g.i(NWEB)].words, g); r.text2 = ""; }
