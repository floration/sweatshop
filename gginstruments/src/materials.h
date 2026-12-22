// materials.h - the numbers that can't be looked up in a table: how lossy this wood is, how hard that felt is, where the pick lands.
// Each has a plausible physical range. "gginstruments.exe --fit" searches inside those ranges for the closest match to real
// recordings; the values it found are in fitted.h.
#pragma once
#include "base.h"

// families that share a model share the order of their values: the models find them by offset
#define BOXY(X, p, qte, cpl, air, qve, pos, wid, bq, tilt) \
 X(p##_QTE, qte, 1.0e-4f, 2.0e-2f, 1) X(p##_COUPLE, cpl, 0.08f, 2.0f, 1) X(p##_AIR, air, 0.15f, 3.0f, 1) X(p##_QVE, qve, 3.0e-4f, 3.0e-1f, 1) X(p##_POS, pos, 0.05f, 0.40f, 0) X(p##_WIDTH, wid, 0.0003f, 0.020f, 1) X(p##_BODYQ, bq, 4, 70, 1) X(p##_TILT, tilt, -2.0f, 3.0f, 0) X(p##_NOISE, 0.5f, 0.02f, 6, 1) X(p##_GAIN, 1, 1, 1, 0)
#define BOWED(X, p, hillf) \
 X(p##_LOSS, 1, 0.1f, 12, 1) X(p##_BETA, 0.10f, 0.05f, 0.20f, 0) X(p##_FORCE, 0.35f, 0.10f, 0.90f, 0) X(p##_NOISE, 0.15f, 0.04f, 1.0f, 1) X(p##_COUPLE, 0.5f, 0.05f, 3.0f, 1) X(p##_BODYQ, 28, 8, 70, 1) X(p##_HILL, 2, 0.1f, 14, 1) X(p##_HILLF, hillf, hillf * 0.45f, hillf * 1.9f, 1) X(p##_TILT, 0, -2.5f, 1.5f, 0) X(p##_ATT, 0.05f, 0.012f, 0.30f, 1) X(p##_GAIN, 1, 1, 1, 0)
#define BLOWN(X, p, pr, prl, prh, ze, zel, zeh, re, rel, reh, cut, rad, top, st) \
 X(p##_PRESS, pr, prl, prh, 0) X(p##_ZETA, ze, zel, zeh, 0) X(p##_RES, re, rel, reh, 1) X(p##_BOREQ, 36, 10, 70, 1) X(p##_CUT, cut, cut * 0.4f, cut * 3.0f, 1) X(p##_RAD, rad, rad * 0.15f, rad * 5.0f, 1) X(p##_TOP, top, 1500, 18000, 1) X(p##_STEEP, st, 0.05f, 24, 1) X(p##_BREATH, 0.02f, 0.001f, 0.4f, 1) X(p##_ATT, 0.025f, 0.004f, 0.16f, 1) X(p##_GAIN, 1, 1, 1, 0)
#define BARS(X, p, dec, hard) \
 X(p##_HARD, hard, 0.01f, 60, 1) X(p##_DEC, dec, dec * 0.12f, dec * 9, 1) X(p##_DECF, 1, 0.1f, 12, 1) X(p##_TUBE, 1, 0.05f, 6, 1) X(p##_BELL, 1, 0.02f, 8, 1) X(p##_SLOPE, 0, -2.0f, 3.0f, 0) X(p##_KNOCK, 0.3f, 0.01f, 8, 1) X(p##_GAIN, 1, 1, 1, 0)

#define MATS(X) \
 BOXY(X, AG, 1.0e-3f, 0.3f, 0.6f, 4.5e-3f, 0.18f, 0.0016f, 32, 0.4f) \
 X(EG_QTE, 2.0e-3f, 1.0e-4f, 1.5e-2f, 1) X(EG_DRIVE, 0.15f, 0.0f, 0.8f, 0) X(EG_QVE, 4.5e-3f, 3.0e-4f, 6.0e-2f, 1) X(EG_POS, 0.14f, 0.05f, 0.30f, 0) X(EG_WIDTH, 0.0014f, 0.0003f, 0.006f, 1) X(EG_PUP, 0.09f, 0.045f, 0.25f, 0) X(EG_LOW, 0, -16, 8, 0) X(EG_PRES, 5, -6, 18, 0) X(EG_ROLL, 4800, 2500, 9000, 1) X(EG_DEAD, 6.0e-4f, 5.0e-5f, 2.0e-2f, 1) X(EG_BASS, 0.45f, 0, 1, 0) X(EG_MID, 0.55f, 0, 1, 0) X(EG_TREB, 0.55f, 0, 1, 0) X(EG_GAIN, 1, 1, 1, 0) \
 X(BG_QTE, 3.0e-3f, 1.0e-4f, 2.5e-2f, 1) X(BG_DRIVE, 0.15f, 0.0f, 0.9f, 0) X(BG_QVE, 6.0e-3f, 3.0e-4f, 9.0e-2f, 1) X(BG_POS, 0.17f, 0.04f, 0.32f, 0) X(BG_WIDTH, 0.006f, 0.0005f, 0.020f, 1) X(BG_PUP, 0.14f, 0.05f, 0.25f, 0) X(BG_LOW, 0, -16, 8, 0) X(BG_PRES, 2, -8, 18, 0) X(BG_ROLL, 3800, 1200, 8000, 1) X(BG_DEAD, 6.0e-4f, 5.0e-5f, 2.0e-2f, 1) X(BG_BASS, 0.6f, 0, 1, 0) X(BG_MID, 0.6f, 0, 1, 0) X(BG_TREB, 0.4f, 0, 1, 0) X(BG_GAIN, 1, 1, 1, 0) \
 X(PN_B1, 0.30f, 0.05f, 2.5f, 1) X(PN_B3, 1, 0.02f, 12, 1) X(PN_HARD, 1, 0.05f, 12, 1) X(PN_BOARDQ, 32, 14, 60, 1) X(PN_TILT, 0, -1.5f, 1.5f, 0) X(PN_COUPLE, 0.6f, 0.1f, 1.4f, 0) X(PN_KNOCK, 1, 0.02f, 12, 1) X(PN_MISTUNE, 0.35f, 0.1f, 0.9f, 0) X(PN_SLOPE, 0.8f, 0, 5, 0) X(PN_CORNER, 210, 90, 700, 1) X(PN_GAIN, 1, 1, 1, 0) \
 X(RH_DEC, 0.4f, 0.05f, 3, 1) X(RH_GAP, 0.0012f, 0.0003f, 0.006f, 1) X(RH_BELL, 1, 0.05f, 4.0f, 1) X(RH_HARD, 1, 0.02f, 200, 1) X(RH_OFF, 0.0007f, 0.0001f, 0.006f, 1) X(RH_LOW, 0, -14, 8, 0) X(RH_PRES, 2, -12, 10, 0) X(RH_ROLL, 5500, 2000, 10000, 1) X(RH_BELLHI, 0, -4, 6, 0) X(RH_ODEC, 1, 0.05f, 8, 1) X(RH_OFFHI, 0, -3, 3, 0) X(RH_BASS, 0.5f, 0, 1, 0) X(RH_MID, 0.5f, 0, 1, 0) X(RH_TREB, 0.5f, 0, 1, 0) X(RH_GAIN, 1, 1, 1, 0) \
 X(KD_TUNE, 46, 28, 75, 0) X(KD_DAMP, 12, 0.5f, 45, 1) X(KD_DAMPF, 0.06f, 0.004f, 0.8f, 1) X(KD_HARD, 1, 0.02f, 300, 1) X(KD_TILT, 0, -3.0f, 1.2f, 0) X(KD_CLICK, 1, 0.05f, 60, 1) X(KD_GAIN, 1, 1, 1, 0) \
 X(SN_TUNE, 185, 130, 270, 0) X(SN_DAMP, 10, 0.5f, 45, 1) X(SN_DAMPF, 0.02f, 0.001f, 0.2f, 1) X(SN_HARD, 1, 0.05f, 100, 1) X(SN_TILT, 0, -2.0f, 1.2f, 0) X(SN_WIRE, 25, 15, 150, 1) X(SN_WLOSS, 1, 0.02f, 8, 1) X(SN_CLICK, 1, 0.05f, 12, 1) X(SN_TENS, 6.0e-5f, 5.0e-7f, 3.0e-4f, 1) X(SN_WCUT, 3600, 900, 7000, 1) X(SN_GAIN, 1, 1, 1, 0) \
 X(TM_TUNE, 1, 0.75f, 1.35f, 0) X(TM_DAMP, 3, 0.2f, 20, 1) X(TM_DAMPF, 0.02f, 0.001f, 0.2f, 1) X(TM_HARD, 1, 0.05f, 30, 1) X(TM_TILT, 0, -2.5f, 1.2f, 0) X(TM_CLICK, 1, 0.05f, 60, 1) X(TM_GAIN, 1, 1, 1, 0) \
 X(HH_THICK, 1.0f, 0.65f, 1.6f, 0) X(HH_LOSS, 1, 0.1f, 12, 1) X(HH_LOSSF, 1, 0.1f, 12, 1) X(HH_HARD, 1, 0.02f, 100, 1) X(HH_TILT, 0, -2.0f, 2.0f, 0) X(HH_NL, 1, 0.02f, 20, 1) X(HH_FC, 1, 0.25f, 3, 1) X(HH_CHOKE, 14, 2, 300, 1) X(HH_K, 2.2e5f, 1.0e4f, 6.0e5f, 1) X(HH_GAIN, 1, 1, 1, 0) \
 X(CR_THICK, 0.85f, 0.55f, 1.4f, 0) X(CR_LOSS, 1, 0.05f, 12, 1) X(CR_LOSSF, 1, 0.05f, 8, 1) X(CR_HARD, 1, 0.02f, 100, 1) X(CR_TILT, 0, -1.2f, 2.0f, 0) X(CR_NL, 1, 0.02f, 400, 1) X(CR_FC, 1, 0.25f, 4, 1) X(CR_GAIN, 1, 1, 1, 0) \
 X(RD_THICK, 1.5f, 0.9f, 2.3f, 0) X(RD_LOSS, 1, 0.05f, 12, 1) X(RD_LOSSF, 1, 0.05f, 8, 1) X(RD_HARD, 1, 0.02f, 100, 1) X(RD_TILT, 0, -1.2f, 2.0f, 0) X(RD_NL, 1, 0.02f, 60, 1) X(RD_FC, 1, 0.25f, 4, 1) X(RD_GAIN, 1, 1, 1, 0) \
 BOXY(X, NG, 1.5e-3f, 0.4f, 0.6f, 3.0e-2f, 0.20f, 0.0040f, 26, 0.4f) BOXY(X, UB, 4.0e-3f, 0.5f, 0.6f, 3.0e-2f, 0.22f, 0.0100f, 18, 0.2f) BOXY(X, BJ, 1.0e-3f, 0.4f, 0.4f, 4.5e-3f, 0.12f, 0.0012f, 14, 0.4f) \
 BOWED(X, VN, 2500.0f) BOWED(X, VC, 1200.0f) \
 BLOWN(X, SX, 0.58f, 0.42f, 0.90f, 0.80f, 0.2f, 1.6f, 2200, 1000, 5000, 1300.0f, 900.0f, 7000, 0.5f) BLOWN(X, TP, 0.80f, 0.25f, 2.5f, 1.00f, 0.15f, 2.5f, 0.80f, 0.50f, 1.05f, 1500.0f, 1200.0f, 9000, 6.0f) BLOWN(X, FL, 6.0f, 2.0f, 30.0f, 0.35f, 0.0f, 1.5f, 1.0f, 0.55f, 1.6f, 3000.0f, 700.0f, 8000, 0.2f) \
 X(OR_B16, 0.8f, 0, 1, 0) X(OR_B5, 0.6f, 0, 1, 0) X(OR_B8, 1.0f, 0.05f, 1, 0) X(OR_B4, 0.4f, 0, 1, 0) X(OR_B3, 0.2f, 0, 1, 0) X(OR_B2, 0.2f, 0, 1, 0) X(OR_B17, 0.05f, 0, 1, 0) X(OR_B13, 0.05f, 0, 1, 0) X(OR_B1, 0.15f, 0, 1, 0) X(OR_DRIVE, 0.10f, 0, 0.6f, 0) X(OR_CLICK, 1, 0.1f, 6, 1) X(OR_LEAK, 0.004f, 0.0003f, 0.05f, 1) X(OR_LOW, 0, -14, 8, 0) X(OR_PRES, 0, -12, 12, 0) X(OR_ROLL, 6000, 2500, 11000, 1) X(OR_GAIN, 1, 1, 1, 0) \
 BARS(X, VB, 0.9f, 1.0f) BARS(X, MR, 9.0f, 0.3f) \
 X(CG_TUNE, 1, 0.6f, 1.6f, 0) X(CG_DAMP, 6, 0.5f, 40, 1) X(CG_DAMPF, 0.03f, 0.002f, 0.4f, 1) X(CG_HARD, 1, 0.02f, 60, 1) X(CG_TILT, 0, -2.5f, 1.5f, 0) X(CG_CLICK, 0.5f, 0.02f, 30, 1) X(CG_GAIN, 1, 1, 1, 0) \
 X(CB_TUNE, 1, 0.6f, 1.7f, 0) X(CB_HARD, 1, 0.02f, 60, 1) X(CB_DAMP, 12, 1, 80, 1) X(CB_DAMPF, 0.008f, 0.0005f, 0.1f, 1) X(CB_TILT, 0, -2.5f, 2.5f, 0) X(CB_SPLIT, 1.5f, 1.25f, 1.75f, 0) X(CB_GAIN, 1, 1, 1, 0) \
 X(TB_TUNE, 1, 0.5f, 1.8f, 0) X(TB_DAMP, 30, 3, 200, 1) X(TB_DAMPF, 0.004f, 0.0003f, 0.05f, 1) X(TB_BOUNCE, 0.6f, 0.2f, 0.93f, 0) X(TB_TILT, 0, -2.5f, 2.5f, 0) X(TB_HAND, 0.5f, 0.01f, 8, 1) X(TB_GAIN, 1, 1, 1, 0)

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
