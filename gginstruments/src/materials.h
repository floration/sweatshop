// materials.h - the numbers that can't be looked up in a table: how lossy this wood is, how hard that felt is, where the pick lands.
// Each has a plausible physical range. "gginstruments.exe --fit" searches inside those ranges for the closest match to real
// recordings; the values it found are in fitted.h.
#pragma once
#include "base.h"

#define MATS(X) \
 X(AG_QTE, 1.0e-3f, 1.0e-4f, 1.0e-2f, 1) X(AG_COUPLE, 0.3f, 0.04f, 1.2f, 1) X(AG_AIR, 0.6f, 0.05f, 2.0f, 1) X(AG_QVE, 4.5e-3f, 5.0e-4f, 6.0e-2f, 1) X(AG_POS, 0.18f, 0.06f, 0.32f, 0) X(AG_WIDTH, 0.0016f, 0.0003f, 0.006f, 1) X(AG_BODYQ, 32, 12, 70, 1) X(AG_TILT, 0.4f, -1.0f, 2.0f, 0) X(AG_NOISE, 1, 0.05f, 6, 1) X(AG_GAIN, 1, 1, 1, 0) \
 X(EG_QTE, 2.0e-3f, 1.0e-4f, 1.5e-2f, 1) X(EG_DRIVE, 0.15f, 0.0f, 0.8f, 0) X(EG_QVE, 4.5e-3f, 5.0e-4f, 6.0e-2f, 1) X(EG_POS, 0.14f, 0.05f, 0.30f, 0) X(EG_WIDTH, 0.0014f, 0.0003f, 0.006f, 1) X(EG_PUP, 0.09f, 0.045f, 0.25f, 0) X(EG_LOW, 0, -8, 8, 0) X(EG_PRES, 5, -6, 12, 0) X(EG_ROLL, 4800, 2500, 9000, 1) X(EG_GAIN, 1, 1, 1, 0) \
 X(BG_QTE, 3.0e-3f, 1.0e-4f, 2.5e-2f, 1) X(BG_DRIVE, 0.15f, 0.0f, 0.8f, 0) X(BG_QVE, 6.0e-3f, 5.0e-4f, 9.0e-2f, 1) X(BG_POS, 0.17f, 0.06f, 0.32f, 0) X(BG_WIDTH, 0.006f, 0.001f, 0.020f, 1) X(BG_PUP, 0.14f, 0.05f, 0.25f, 0) X(BG_LOW, 0, -8, 8, 0) X(BG_PRES, 2, -8, 10, 0) X(BG_ROLL, 3800, 1200, 8000, 1) X(BG_GAIN, 1, 1, 1, 0) \
 X(PN_B1, 0.30f, 0.05f, 1.2f, 1) X(PN_B3, 1, 0.1f, 12, 1) X(PN_HARD, 1, 0.05f, 12, 1) X(PN_BOARDQ, 32, 14, 40, 1) X(PN_TILT, 0, -1.5f, 1.0f, 0) X(PN_COUPLE, 0.6f, 0.2f, 1.4f, 0) X(PN_KNOCK, 1, 0.02f, 3, 1) X(PN_MISTUNE, 0.35f, 0.1f, 0.9f, 0) X(PN_GAIN, 1, 1, 1, 0) \
 X(RH_DEC, 0.4f, 0.05f, 3, 1) X(RH_GAP, 0.0012f, 0.0003f, 0.003f, 1) X(RH_BELL, 1, 0.1f, 2.0f, 0) X(RH_HARD, 1, 0.02f, 30, 1) X(RH_OFF, 0.0007f, 0.0001f, 0.003f, 1) X(RH_LOW, 0, -8, 8, 0) X(RH_PRES, 2, -8, 10, 0) X(RH_ROLL, 5500, 2500, 10000, 1) X(RH_GAIN, 1, 1, 1, 0) \
 X(KD_TUNE, 46, 28, 75, 0) X(KD_DAMP, 12, 2, 45, 1) X(KD_DAMPF, 0.06f, 0.004f, 0.8f, 1) X(KD_HARD, 1, 0.02f, 40, 1) X(KD_TILT, 0, -2.0f, 1.2f, 0) X(KD_CLICK, 1, 0.05f, 12, 1) X(KD_GAIN, 1, 1, 1, 0) \
 X(SN_TUNE, 185, 130, 270, 0) X(SN_DAMP, 10, 1, 45, 1) X(SN_DAMPF, 0.02f, 0.003f, 0.2f, 1) X(SN_HARD, 1, 0.05f, 30, 1) X(SN_TILT, 0, -1.2f, 1.2f, 0) X(SN_WIRE, 4, 0.05f, 100, 1) X(SN_WLOSS, 1, 0.1f, 8, 1) X(SN_CLICK, 1, 0.05f, 12, 1) X(SN_GAIN, 1, 1, 1, 0) \
 X(TM_TUNE, 1, 0.75f, 1.35f, 0) X(TM_DAMP, 3, 0.5f, 20, 1) X(TM_DAMPF, 0.02f, 0.003f, 0.2f, 1) X(TM_HARD, 1, 0.05f, 30, 1) X(TM_TILT, 0, -2.0f, 1.2f, 0) X(TM_CLICK, 1, 0.05f, 12, 1) X(TM_GAIN, 1, 1, 1, 0) \
 X(HH_THICK, 1.0f, 0.65f, 1.6f, 0) X(HH_LOSS, 1, 0.1f, 12, 1) X(HH_LOSSF, 1, 0.1f, 8, 1) X(HH_HARD, 1, 0.02f, 30, 1) X(HH_TILT, 0, -1.2f, 2.0f, 0) X(HH_NL, 1, 0.02f, 20, 1) X(HH_GAIN, 1, 1, 1, 0) \
 X(CR_THICK, 0.85f, 0.55f, 1.4f, 0) X(CR_LOSS, 1, 0.1f, 12, 1) X(CR_LOSSF, 1, 0.1f, 8, 1) X(CR_HARD, 1, 0.02f, 30, 1) X(CR_TILT, 0, -1.2f, 2.0f, 0) X(CR_NL, 1, 0.02f, 400, 1) X(CR_GAIN, 1, 1, 1, 0) \
 X(RD_THICK, 1.5f, 0.9f, 2.3f, 0) X(RD_LOSS, 1, 0.1f, 12, 1) X(RD_LOSSF, 1, 0.1f, 8, 1) X(RD_HARD, 1, 0.02f, 30, 1) X(RD_TILT, 0, -1.2f, 2.0f, 0) X(RD_NL, 1, 0.02f, 20, 1) X(RD_GAIN, 1, 1, 1, 0)

enum MatId {
#define X(n, d, lo, hi, lg) n,
    MATS(X)
#undef X
    MAT_N
};
struct MatInfo { const char* name; float def, lo, hi; bool log; };
static const MatInfo MATI[MAT_N] = {
#define X(n, d, lo, hi, lg) { #n, d, lo, hi, lg != 0 },
    MATS(X)
#undef X
};
struct Mat { float v[MAT_N]; float operator[](int i) const { return v[i]; } float& operator[](int i) { return v[i]; } Mat() { for (int i = 0; i < MAT_N; i++) v[i] = MATI[i].def; } };
static Mat fittedMat() {
    Mat m;
#define FIT(n, x) m[n] = x;
#include "fitted.h"
#undef FIT
    for (int i = 0; i < MAT_N; i++) if (MATI[i].hi > MATI[i].lo) m[i] = clampf(m[i], MATI[i].lo, MATI[i].hi); return m;
}
