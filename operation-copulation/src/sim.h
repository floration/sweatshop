// sim.h - the physics: sky model, optics, sensor, tracking, and the frame simulator.
// Everything is computed in photo-electrons per native pixel. Display frames are a software-binned view of the
// whole sensor (mean of k x k native pixels, so noise drops by k); the "loupe" is a 1:1 crop of native pixels.
#pragma once
#include "catalog.h"
#include <array>

static const int SIM_MAXW = 480, SIM_MAXH = 320, LOUPE = 100, MAXFRAMES = 48, LMARG = 64, LM = LOUPE + 2 * LMARG;

struct DiyState { bool built[16]; float param[16]; float quality[16]; float bp[16]; };   // param = workbench slider, bp = as built

// ============================================================ rig
struct Rig {
    int mount = 0, optic = 0, camera = 0, filter = 0, gain = 1; bool acc[NACC] = {};
    float D, FL, N, obs, thr, plate, fovW, fovH, weight, payload, diagMM;
    int W, H, C; float k, scale;
    float rn, fw, bias, d25, sensorT, hotFrac, ampGlow; bool mono, dslr;
    float resp[3][NB];      // e- per photon, per output channel, per band (QE x filter x Bayer)
    float skyResp[3][3];    // same for sky continuum (filters notch sky differently)
    float coma, curv, ca, blur, vignette, thermal; bool spikes; int otype, mtype;
    float peltierDT, dewWatts, barnErr, bahtQ, flatUnev, flatTime, afStep, modFocusErr;
};

static float tecCooling(float I) { return 9.0f * I - 1.1f * I * I; }   // deltaT of a 12706 TEC on a modest heatsink

static Rig buildRig(int mount, int optic, int camera, int filter, const bool* acc, int gain, const DiyState& diy, float ambientT) {
    Rig r; r.mount = mount; r.optic = optic; r.camera = camera; r.filter = filter; r.gain = gain;
    for (int i = 0; i < NACC; i++) r.acc[i] = acc[i];
    const OpticDef& o = OPTICS[optic]; const CameraDef& c = CAMERAS[camera]; const FilterDef& f = FILTERS[filter]; const MountDef& m = MOUNTS[mount];
    r.otype = o.type; r.mtype = m.type;
    r.D = o.D; r.FL = o.FL;
    if (o.type == OT_SCT && acc[ACC_REDUCER]) r.FL *= 0.63f;
    r.N = r.FL / r.D; r.obs = o.obstruction; r.thr = o.throughput;
    r.plate = (float)(ARCSEC_PER_RAD * c.pix * 1e-3 / r.FL);
    r.fovW = r.plate * c.wPx; r.fovH = r.plate * c.hPx;
    r.diagMM = c.pix * 1e-3f * sqrtf((float)c.wPx * c.wPx + (float)c.hPx * c.hPx);
    float aspect = (float)c.wPx / c.hPx;
    r.W = (int)tmin((float)SIM_MAXW, roundf(SIM_MAXH * aspect)); r.H = (int)roundf(r.W / aspect);
    r.k = (float)c.wPx / r.W; r.scale = r.plate * r.k;
    r.mono = c.mono; r.dslr = c.dslr; r.C = c.mono ? 1 : 3;
    r.rn = c.rn * (1 - 0.17f * gain); r.fw = c.fw * powf(0.5f, (float)gain); r.bias = 0.05f * c.fw;
    r.d25 = c.d25; r.hotFrac = c.hotFrac; r.ampGlow = c.ampGlow;
    r.peltierDT = 0;
    if (acc[ACC_PELTIER] && diy.built[4] && c.cooled == 0) r.peltierDT = tmax(0.0f, tecCooling(diy.bp[4]));
    r.sensorT = c.cooled < 0 ? tmax(c.cooled, ambientT - 35) : ambientT + c.selfHeat - r.peltierDT;
    float haT = 1.0f, rT = 1.0f;
    if (c.dslr && !(acc[ACC_ASTROMOD] && diy.built[5])) { haT = 0.22f; rT = 0.85f; }
    float bayer[3][NB] = { { 0.04f, 0.10f, 0.95f, 0.95f, 0.04f }, { 0.12f, 0.95f, 0.12f, 0.05f, 0.70f }, { 0.92f, 0.14f, 0.03f, 0.02f, 0.45f } };
    float ft[NB] = { f.cont[0], f.cont[1], f.cont[2], f.line[0], f.line[1] };
    float camT[NB] = { 1, 1, rT, haT, 1 };
    memset(r.resp, 0, sizeof r.resp); memset(r.skyResp, 0, sizeof r.skyResp);
    for (int ch = 0; ch < r.C; ch++) for (int b = 0; b < NB; b++) {
        float bm = r.mono ? 1.0f : bayer[ch][b] * 0.5f;
        r.resp[ch][b] = c.qe[b] * ft[b] * camT[b] * bm;
        if (b < 3) r.skyResp[ch][b] = c.qe[b] * f.sky[b] * camT[b] * bm;
    }
    // optics, with correctors
    r.coma = o.coma * (r.diagMM / 28.0f); r.curv = o.curv * (r.diagMM / 28.0f); r.ca = o.ca; r.blur = o.blur; r.vignette = o.vignette * tmin(1.5f, sq(r.diagMM / 28.0f));
    if (acc[ACC_COMA] && o.type == OT_NEWT) r.coma *= 0.08f;
    if (acc[ACC_FLATTENER] && (o.type == OT_ACHRO || o.type == OT_ED || o.type == OT_APO)) { r.curv *= 0.1f; r.vignette *= 0.8f; }
    if (o.type == OT_SCT && acc[ACC_REDUCER]) { r.curv *= 0.4f; r.vignette *= 1.4f; }
    r.thermal = o.thermal; r.spikes = o.spikes;
    // weight on the mount
    r.weight = o.weight + c.weight + (acc[ACC_GUIDER] ? 0.9f : 0) + (acc[ACC_WHEEL] ? 0.5f : 0) + (o.type == OT_LENS ? 0 : 0.3f);
    r.payload = m.payload;
    // DIY-derived properties
    r.barnErr = 0; if (m.type == MT_BARNDOOR) r.barnErr = 228.55f / tmax(1.0f, diy.bp[0]) - 1.0f;     // fractional rate error
    r.bahtQ = 0;
    if (acc[ACC_BAHTINOV] && diy.built[1]) { float ideal = r.FL / 175.0f; r.bahtQ = clampf(1.0f - fabsf(diy.bp[1] - ideal) / (ideal * 0.6f), 0.15f, 1.0f); }
    r.flatUnev = 0.06f * powf(0.5f, diy.bp[2]); r.flatTime = 0;
    r.dewWatts = (acc[ACC_DEW] && diy.built[3]) ? 144.0f / tmax(1.0f, diy.bp[3]) : 0;
    r.afStep = (acc[ACC_AUTOFOCUS] && diy.built[6]) ? 0.040f / tmax(1.0f, diy.bp[6]) : 0;
    r.modFocusErr = (c.dslr && acc[ACC_ASTROMOD] && diy.built[5]) ? fabsf(diy.bp[5] - 1.0f) * 0.34f : 0;
    return r;
}

static float darkRate(const Rig& r, float T) { return r.d25 * powf(2.0f, (T - 25.0f) / 6.3f); }
static float airyFWHM(float D, float nm) { return (float)(1.03 * nm * 1e-9 / (D * 1e-3) * ARCSEC_PER_RAD); }
static float cfzMM(float N) { return 4.88f * 0.00055f * N * N; }   // critical focus zone, total width, mm
static float effArea(const Rig& r) { return PI * sq(r.D * 0.05f) * (1 - sq(r.obs)) * r.thr; }

// ============================================================ calendar and sky geometry
static const char* MONTHS[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
static std::string dateStr(int day) {
    static const int ml[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    int d = ((day % 365) + 365) % 365, m = 0; while (d >= ml[m]) { d -= ml[m]; m++; }
    return fmt("%s %d", MONTHS[m], d + 1);
}
static float nightLenH(int day) { return 8.25f + 2.25f * cosf(2 * PI * ((day % 365) - 355) / 365.0f); }
static float lstMidnight(int day) { float l = fmodf(6.6f + 0.06571f * (day % 365), 24.0f); return l < 0 ? l + 24 : l; }
static float lstAt(int day, float tSec) { float l = lstMidnight(day) - nightLenH(day) * 0.5f + tSec / 3600.0f * 1.0027379f; l = fmodf(l, 24); return l < 0 ? l + 24 : l; }
static float clockHour(int day, float tSec) { float h = 24 - nightLenH(day) * 0.5f + tSec / 3600.0f; return fmodf(h, 24); }
static float moonAge(int day) { float a = fmodf(day - 6.0f + 29.53f * 40, 29.53f); return a; }
static float moonIllum(int day) { return 0.5f * (1 - cosf(2 * PI * moonAge(day) / 29.53f)); }
static void moonRaDec(int day, float tSec, float& ra, float& dec) {
    float sunRa = fmodf(((day % 365) - 79) / 365.25f * 24.0f + 48, 24.0f);
    ra = fmodf(sunRa + (moonAge(day) + tSec / 86400.0f) / 29.53f * 24.0f, 24.0f);
    dec = 23.4f * sinf(2 * PI * ra / 24.0f) + 5.1f * sinf(day * 0.23f);
}
static float altitude(float ra, float dec, float lst, float lat, float* az = 0) {
    float H = (lst - ra) * 15.0f; float h = deg2rad(H), d = deg2rad(dec), p = deg2rad(lat);
    float sa = sinf(p) * sinf(d) + cosf(p) * cosf(d) * cosf(h);
    float alt = asinf(clampf(sa, -1, 1));
    if (az) *az = atan2f(-sinf(h) * cosf(d), cosf(p) * sinf(d) - sinf(p) * cosf(d) * cosf(h));
    return rad2deg(alt);
}
static float airmass(float altDeg) { float a = tmax(altDeg, 1.0f); return 1.0f / (sinf(deg2rad(a)) + 0.50572f * powf(a + 6.07995f, -1.6364f)); }
static float angSep(float ra1, float d1, float ra2, float d2) {
    float a = deg2rad(d1), b = deg2rad(d2), dr = deg2rad((ra1 - ra2) * 15);
    return rad2deg(acosf(clampf(sinf(a) * sinf(b) + cosf(a) * cosf(b) * cosf(dr), -1, 1)));
}
static void targetRaDec(const TargetDef& T, int day, float tSec, float& ra, float& dec) {
    if (T.kind == TK_MOON) moonRaDec(day, tSec, ra, dec); else { ra = T.ra; dec = T.dec; }
}

// ============================================================ weather
struct NightCond { float cloud, seeing, wind, T0, dewSpread, transp; float slot[80]; };
static NightCond makeNight(int day, int site, bool forecast = false) {
    const SiteDef& s = SITES[site];
    RNG rng((u64)day * 7919 + site * 104729 + 17);
    NightCond n;
    float season = 0.5f + 0.5f * cosf(2 * PI * ((day % 365) - 20) / 365.0f);   // winters a bit cloudier
    n.cloud = clampf(s.cloud * (0.6f + 0.8f * season) * (rng.f() < 0.5f ? rng.f(0, 0.8f) : rng.f(0.6f, 2.2f)), 0, 1);
    n.seeing = s.seeing * expf(0.28f * rng.gauss());
    n.wind = s.wind * rng.f(0.3f, 1.6f);
    n.T0 = s.temp + 10 * (season - 0.5f) * -1.0f + rng.f(-3, 3);
    n.dewSpread = s.dewSpread * rng.f(0.5f, 1.4f);
    n.transp = rng.f(0, 0.12f);
    // cloud timeline in 10-minute slots: smoothed noise thresholded so about n.cloud of the night is covered
    float ph = rng.f(0, 100);
    for (int i = 0; i < 80; i++) {
        float v = fbm(i * 0.18f + ph, ph * 0.3f, (u32)(day * 31 + site), 3);
        float thr = 1.0f - n.cloud;
        float cov = smooth(thr - 0.06f, thr + 0.06f, v * 1.0f);
        n.slot[i] = 1.0f - 0.92f * cov;
    }
    if (forecast) n.cloud = clampf(n.cloud + rng.f(-0.15f, 0.15f), 0, 1);
    return n;
}
static float cloudTrans(const NightCond& n, float tSec) {
    float s = tSec / 600.0f; int i = clampi((int)s, 0, 78); float f = clampf(s - i, 0, 1);
    return lerpf(n.slot[i], n.slot[i + 1], f);
}
static float nightTemp(const NightCond& n, float tSec, int day) { float L = nightLenH(day) * 3600; return n.T0 - 5.0f * powf(clampf(tSec / L, 0, 1), 0.7f); }

// sky surface brightness, photons/s/cm^2/arcsec^2 per continuum band
static void skyFlux(int site, int day, float tSec, float alt, float ra, float dec, float trans, float out[3]) {
    const SiteDef& s = SITES[site];
    float base = F0 * powf(10.0f, -0.4f * s.skyMag);
    float X = airmass(alt);
    float lp = s.bortle >= 5 ? 1.0f : (s.bortle - 1) / 4.0f;
    float shape[3] = { lerpf(0.75f, 0.8f, lp), 1.0f, lerpf(1.1f, 1.4f, lp) };
    float glowX = 1 + 0.5f * (X - 1);
    for (int b = 0; b < 3; b++) out[b] = base * shape[b] * glowX;
    float mra, mdec; moonRaDec(day, tSec, mra, mdec);
    float lst = lstAt(day, tSec), malt = altitude(mra, mdec, lst, s.lat);
    if (malt > 0) {
        float sep = angSep(mra, mdec, ra, dec);
        float m = F0 * powf(10.0f, -0.4f * 18.0f) * powf(moonIllum(day), 1.5f) * (0.35f + 0.65f * sinf(deg2rad(malt))) * (1 + 2.0f * powf(clampf(1 - sep / 90.0f, 0, 1), 3));
        out[0] += m * 1.2f; out[1] += m; out[2] += m * 0.85f;
    }
    // clouds reflect the town's light back down
    float cg = (1 - trans) * 2.5f * sq(s.bortle / 9.0f);
    for (int b = 0; b < 3; b++) out[b] *= (1 + cg);
}

// ============================================================ target appearance
// Surface brightness per band at (x, y) arcsec from the target centre (x to the right = west, y up = north).
static float sbLin(float mag) { return F0 * powf(10.0f, -0.4f * mag); }

static void galaxyShape(float u, float v, float R, float q, float arms, float pitch, u32 seed, float& bulge, float& disk, float& hii) {
    float vq = v / q; float r = sqrtf(u * u + vq * vq) / R; float th = atan2f(vq, u);
    bulge = expf(-r / 0.035f) + 0.25f * expf(-r / 0.09f);
    float d = expf(-r / 0.21f);
    if (arms > 0) {
        float a = 0.5f + 0.5f * cosf(2 * (th - logf(r + 0.03f) / tanf(pitch)));
        float n = fbm(u / R * 8 + 3, v / R * 8, seed, 4);
        a = powf(a, 2.5f) * (0.6f + 0.8f * n);
        d *= (1 - 0.65f * arms) + 0.65f * arms * a * 2.2f;
        float k = fbm(u / R * 25, vq / R * 25, seed + 9, 2);
        hii = d * a * smooth(0.62f, 0.8f, k) * smooth(0.12f, 0.3f, r) * 3.0f;
    } else {
        // inclined disk: rings, dust lanes on one side
        float n = fbm(u / R * 6, v / R * 12, seed, 4);
        float rings = 0.75f + 0.25f * sinf(r * 28 + n * 3);
        d *= rings;
        float lane = expf(-sq((v + R * 0.035f * (1 - r)) / (R * q * 0.06f + 1))) * smooth(0.08f, 0.2f, r) * (1 - smooth(0.7f, 1.0f, r));
        d *= 1 - 0.55f * lane * (0.6f + 0.6f * n);
        bulge *= 1 - 0.35f * lane;
        float k = fbm(u / R * 30, vq / R * 30, seed + 9, 2);
        hii = d * smooth(0.7f, 0.85f, k) * smooth(0.3f, 0.6f, r) * 1.5f;
    }
    disk = d * (1 - smooth(0.85f, 1.25f, r));
    hii *= (1 - smooth(0.85f, 1.1f, r));
}

static void targetSB(const TargetDef& T, float x, float y, int day, float out[NB]) {
    for (int b = 0; b < NB; b++) out[b] = 0;
    float R = T.majA * 30.0f;   // semi-major axis, arcsec
    u32 seed = (u32)(T.ra * 1000 + T.dec * 100 + 7);
    float pk = sbLin(T.sb);
    switch (T.kind) {
    case TK_MOON: {
        float r = sqrtf(x * x + y * y) / 930.0f;
        if (r > 1) return;
        float age = moonAge(day), ph = 2 * PI * age / 29.53f;
        float nx = x / 930.0f, nz = sqrtf(tmax(0.0f, 1 - r * r));
        // sun direction: lights the limb that faces it; terminator is an ellipse
        float sx = -sinf(ph), sz = -cosf(ph);
        float lit = nx * sx + nz * sz;
        float shade = smooth(-0.04f, 0.08f, lit);
        float maria = fbm(x / 400.0f + 3, y / 400.0f, 77, 4);
        float alb = 0.55f + 0.45f * smooth(0.42f, 0.6f, maria);
        float cr = 0;
        for (int i = 0; i < 3; i++) { float sc = 60.0f * (i + 1); float c = vnoise(x / sc, y / sc, 900 + i); cr += (c > 0.82f ? -0.25f : 0) + (c > 0.78f && c < 0.82f ? 0.25f : 0); }
        float relief = 1 + cr * (1 - shade * 0.7f) * 0.6f;
        float v = pk * shade * alb * relief * (0.75f + 0.25f * nz) * tmax(0.02f, lit + 0.3f) / 1.3f;
        for (int b = 0; b < 3; b++) out[b] = v * T.col[b];
        return;
    }
    case TK_GALAXY: {
        float pa = deg2rad(T.pa); float u = x * cosf(pa) + y * sinf(pa), v = -x * sinf(pa) + y * cosf(pa);
        float q = T.minA / T.majA; float bul, dsk, hii;
        galaxyShape(u, v, R, q, T.arms, T.pitch, seed, bul, dsk, hii);
        float bc[3] = { 0.62f, 1.0f, 1.25f }, dc[3] = { 1.2f, 1.0f, 0.85f };
        for (int b = 0; b < 3; b++) out[b] = pk * (bul * 0.7f * bc[b] + dsk * 0.3f * dc[b]) * T.col[b];
        out[BHA] = pk * (hii * 0.6f + dsk * 0.02f) * T.col[BHA] * 2;
        for (int i = 0; i < T.ncomp; i++) {
            const Companion& c = T.comp[i];
            float cx = x - c.dx * 60, cy = y - c.dy * 60; float cp = deg2rad(c.pa);
            float cu = cx * cosf(cp) + cy * sinf(cp), cv = -cx * sinf(cp) + cy * cosf(cp);
            float cr = sqrtf(cu * cu + sq(cv / c.q)) / (c.r * 30);
            if (c.kind == 0) {
                float s = expf(-cr / 0.12f) * (1 - smooth(0.8f, 1.2f, cr)) * c.rel;
                for (int b = 0; b < 3; b++) out[b] += pk * s * bc[b] * T.col[b];
            } else {
                // starburst cigar with H-alpha plumes along the minor axis
                float n = fbm(cu / 60, cv / 60, seed + 3, 4);
                float s = expf(-cr / 0.2f) * (0.6f + 0.7f * n) * (1 - smooth(0.8f, 1.1f, cr)) * c.rel;
                float lane = 1 - 0.6f * expf(-sq(cv / (c.r * 30 * c.q * 0.25f))) * (n > 0.5f);
                for (int b = 0; b < 3; b++) out[b] += pk * s * lane * 0.8f * dc[b] * T.col[b];
                float plume = expf(-sq(cu / (c.r * 30 * 0.3f))) * expf(-fabsf(cv) / (c.r * 30 * 0.6f)) * smooth(0.45f, 0.75f, fbm(cu / 25, cv / 25, seed + 5, 4));
                out[BHA] += pk * plume * 1.6f;
            }
        }
        return;
    }
    case TK_EMISSION: {   // M42 + M43
        float r = sqrtf(x * x + y * y) / R;
        float wx = x / R * 3 + 1.5f * fbm(x / R * 2, y / R * 2, seed, 3), wy = y / R * 3 + 1.5f * fbm(x / R * 2 + 5, y / R * 2, seed + 1, 3);
        float n = fbm(wx, wy, seed + 2, 6);
        float core = expf(-r / 0.07f) * (0.7f + 0.3f * n);
        float env = expf(-powf(r / 0.55f, 2.0f)) * powf(n, 2.2f) * 2.2f;
        float mouth = 1 - 0.9f * expf(-sq((y / R - 0.12f + 0.4f * x / R) / 0.05f)) * smooth(-0.1f, 0.05f, x / R) * (1 - smooth(0.1f, 0.3f, x / R));
        float wings = expf(-sq((x / R + 0.5f * y / R) / 0.25f) - sq(y / R / 0.9f)) * powf(n, 1.5f) * 0.6f;
        float s = (core * 1.0f + env * 0.22f + wings * 0.12f) * mouth;
        const Companion& c = T.comp[0];
        float cr = sqrtf(sq(x - c.dx * 60) + sq(y - c.dy * 60)) / (c.r * 30);
        float m43 = expf(-cr * cr * 3) * (0.5f + 0.5f * n) * c.rel * (1 - 0.8f * expf(-sq((x - c.dx * 60) / (c.r * 6))) * (y - c.dy * 60 < 0));
        s += m43;
        float o3 = (core * 1.2f + env * 0.12f) * mouth;
        for (int b = 0; b < 3; b++) out[b] = pk * s * T.col[b];
        out[BHA] = pk * s * T.col[BHA]; out[BO3] = pk * o3 * T.col[BO3];
        return;
    }
    case TK_PLANETARY: {  // M27, the apple core
        float pa = deg2rad(T.pa); float u = x * cosf(pa) + y * sinf(pa), v = -x * sinf(pa) + y * cosf(pa);
        float ru = u / R, rv = v / (T.minA * 30);
        float r = sqrtf(ru * ru + rv * rv);
        float n = fbm(u / 25, v / 25, seed, 4);
        float disk = (1 - smooth(0.85f, 1.05f, r)) * (0.45f + 0.55f * n);
        float lobes = expf(-sq(rv / 0.55f)) * (1 - smooth(0.6f, 0.95f, r));
        float o3 = disk * (0.35f + 0.9f * lobes);
        float ha = disk * (0.3f + 0.4f * smooth(0.5f, 0.95f, r)) + (1 - smooth(1.0f, 1.35f, r)) * smooth(0.85f, 1.05f, r) * 0.25f * n;
        for (int b = 0; b < 3; b++) out[b] = pk * (o3 * 0.3f + ha * 0.3f) * T.col[b];
        out[BHA] = pk * ha * T.col[BHA]; out[BO3] = pk * o3 * T.col[BO3];
        return;
    }
    case TK_RING: {
        float pa = deg2rad(T.pa); float u = x * cosf(pa) + y * sinf(pa), v = -x * sinf(pa) + y * cosf(pa);
        float r = sqrtf(sq(u / R) + sq(v / (T.minA * 30)));
        float n = fbm(u / 6, v / 6, seed, 3);
        float ring = expf(-sq((r - 0.62f) / 0.2f)) * (0.75f + 0.4f * n);
        float inner = (1 - smooth(0.3f, 0.6f, r)) * 0.35f;
        float outer = expf(-sq((r - 0.85f) / 0.18f));
        float halo = expf(-r * 2.2f) * 0.04f;
        for (int b = 0; b < 3; b++) out[b] = pk * (ring * 0.3f + inner * 0.2f) * T.col[b];
        out[BO3] = pk * (inner * 1.6f + ring * 0.8f) * T.col[BO3];
        out[BHA] = pk * (outer * 1.0f + ring * 0.4f + halo) * T.col[BHA];
        return;
    }
    case TK_GLOBULAR: {
        float r = sqrtf(x * x + y * y) / R;
        float s = 1.0f / (1 + sq(r / 0.07f)) * (1 - smooth(0.6f, 1.2f, r));
        for (int b = 0; b < 3; b++) out[b] = pk * s * T.col[b];
        return;
    }
    case TK_PLEIADES: {
        float tot = 0;
        for (auto& st : PLEIADES_STARS) {
            float sx = -(st.ra - T.ra) * 15 * 3600 * cosf(deg2rad(T.dec)), sy = (st.dec - T.dec) * 3600;
            float d2 = sq(x - sx) + sq(y - sy); float w = powf(10.0f, -0.4f * (st.mag - 3)); tot += w * expf(-d2 / (2 * sq(420.0f)));
        }
        float n = fbm(x / 500 + 1.3f, y / 260 - 0.7f * x / 500, seed, 5);
        float streaks = 0.5f + 0.8f * powf(n, 2.0f);
        float s = tot * streaks;
        for (int b = 0; b < 3; b++) out[b] = pk * s * T.col[b];
        return;
    }
    case TK_HORSEHEAD: {
        float X_ = x / 60, Y_ = y / 60;   // arcmin
        float n = fbm(X_ / 6, Y_ / 6, seed, 5);
        float edge = 2.0f + 3.5f * (fbm(Y_ / 5, 3, seed + 4, 4) - 0.5f);
        float curtain = smooth(edge - 1.5f, edge + 3.5f, -X_) ;   // glows east (left) of the edge
        float glow = curtain * expf(-sq((X_ + 12) / 18)) * (0.55f + 0.6f * n) * expf(-sq(Y_ / 26));
        // the horse: neck rising from the dark cloud, head tilted, snout to the north-west
        auto ell = [&](float cx, float cy, float rx, float ry, float a) { float ca = cosf(a), sa = sinf(a); float dx = X_ - cx, dy = Y_ - cy; float u = (dx * ca + dy * sa) / rx, v = (-dx * sa + dy * ca) / ry; return 1 - smooth(0.75f, 1.05f, u * u + v * v); };
        float horse = tmax(tmax(ell(edge - 0.6f, -3.2f, 1.6f, 4.0f, 0.2f), ell(edge - 2.3f, 0.6f, 2.0f, 1.4f, -0.5f)), ell(edge - 3.8f, -0.4f, 1.2f, 0.75f, 0.6f));
        horse = tmax(horse, ell(edge - 1.6f, 1.6f, 0.5f, 0.9f, 0.2f));
        float dark = 1 - 0.93f * horse;
        float s = glow * dark;
        // Flame nebula near Alnitak (north-east), orange with dark lanes; NGC 2023 blue reflection below it
        float fx = X_ + 15, fy = Y_ - 15;
        float flame = expf(-(fx * fx + fy * fy) / 18) * smooth(0.35f, 0.65f, fbm(fx / 2, fy / 2, seed + 8, 4)) * 1.4f;
        float r23x = X_ + 6, r23y = Y_ + 4; float refl = expf(-(r23x * r23x + r23y * r23y) / 3) * 0.6f;
        for (int b = 0; b < 3; b++) out[b] = pk * (s * T.col[b] + flame * (b == 2 ? 1.0f : b == 1 ? 0.55f : 0.2f) + refl * (b == 0 ? 1.4f : b == 1 ? 0.9f : 0.5f));
        out[BHA] = pk * (s * T.col[BHA] + flame * 0.8f); out[BO3] = pk * s * T.col[BO3];
        return;
    }
    case TK_VEIL: {
        float pa = deg2rad(T.pa); float u = x * cosf(pa) + y * sinf(pa), v = -x * sinf(pa) + y * cosf(pa);
        float Rr = R * 1.4f; float cx = u + Rr * 0.85f, cy = v;   // centre of the blast wave lies to the west
        float r = sqrtf(cx * cx + cy * cy) / Rr; float th = atan2f(cy, cx);
        float ha = 0, o3 = 0;
        for (int i = 0; i < 5; i++) {
            float off = 0.05f * (fbm(th * 4 + i * 7, i * 1.3f, seed + i, 4) - 0.5f) + i * 0.012f;
            float w = 0.004f + 0.006f * vnoise(th * 9, (float)i, seed + 20 + i);
            float f = expf(-sq((r - 0.86f - off) / w)) * (0.5f + 0.8f * fbm(th * 30, (float)i, seed + 40 + i, 3));
            if (i % 2) ha += f; else o3 += f * 0.9f;
            ha += 0.3f * f * (i % 2 == 0); o3 += 0.25f * f * (i % 2 == 1);
        }
        float span = smooth(-1.1f, -0.75f, th) * (1 - smooth(0.75f, 1.1f, th));
        ha *= span; o3 *= span;
        for (int b = 0; b < 3; b++) out[b] = pk * (ha * 0.25f + o3 * 0.25f) * T.col[b];
        out[BHA] = pk * ha * T.col[BHA]; out[BO3] = pk * o3 * T.col[BO3];
        return;
    }
    case TK_NAMERICA: {
        float X_ = x / R, Y_ = y / R;
        float n = fbm(X_ * 3 + 2, Y_ * 3, seed, 6);
        float env = expf(-powf(sqrtf(X_ * X_ * 0.8f + Y_ * Y_) / 0.75f, 3.0f));
        // the dark "Gulf of Mexico" and the lane separating the Pelican on the west
        float gulf = expf(-(sq((X_ - 0.05f) / 0.22f) + sq((Y_ + 0.32f) / 0.3f)));
        float lane = expf(-sq((X_ - 0.32f - 0.25f * Y_) / 0.08f)) * smooth(-0.7f, -0.2f, Y_) * (1 - smooth(0.4f, 0.8f, Y_));
        float s = env * powf(n, 1.7f) * 2.2f * (1 - 0.92f * tmax(gulf, lane));
        float coast = expf(-sq((X_ + 0.08f) / 0.05f + 0.6f * (n - 0.5f))) * smooth(-0.6f, -0.1f, Y_) * 0.6f * (1 - gulf);
        s += coast;
        for (int b = 0; b < 3; b++) out[b] = pk * s * T.col[b];
        out[BHA] = pk * s * T.col[BHA]; out[BO3] = pk * s * T.col[BO3] * (0.5f + 0.5f * coast);
        return;
    }
    case TK_WIDE_ORION: case TK_WIDE_CYGNUS: {
        // Milky Way band + diffuse H-alpha (Barnard's Loop / Cygnus clouds)
        float deg = 1.0f / 3600.0f; float X_ = x * deg, Y_ = y * deg;
        bool cyg = T.kind == TK_WIDE_CYGNUS;
        float ang = cyg ? 0.95f : -0.4f; float off = cyg ? 0 : 9;
        float across = (X_ * sinf(ang) + Y_ * cosf(ang)) - off;
        float along = X_ * cosf(ang) - Y_ * sinf(ang);
        float n = fbm(along / 4, across / 2, seed, 6);
        float band = expf(-sq(across / (cyg ? 6.0f : 5.0f))) * (0.4f + 0.9f * n);
        float rift = cyg ? (1 - 0.8f * expf(-sq((across + 1.5f + 2 * (fbm(along / 3, 1, seed + 2, 3) - 0.5f)) / 1.3f)) * smooth(-14, -2, along)) : 1;
        float mw = band * rift * (cyg ? 1.0f : 0.5f);
        float ha = 0;
        if (!cyg) {
            float bx = X_ + 1.0f, by = Y_ + 3.0f; float r = sqrtf(bx * bx + by * by);
            ha = expf(-sq((r - 7.5f) / 0.7f)) * smooth(-0.3f, 0.6f, -bx / 7.5f) * (0.5f + 0.7f * fbm(X_ / 1.5f, Y_ / 1.5f, seed + 3, 4));
            float mx = X_ - 0.0f * 1, my = Y_ + 3.9f; ha += 2.5f * expf(-(mx * mx + my * my) / 0.15f);
            ha += 0.6f * expf(-sq(X_ + 2.2f) / 0.2f - sq(Y_ + 0.95f) / 2.0f) * fbm(X_ * 3, Y_ * 3, seed + 6, 3);
        } else {
            float nx = X_ + 4.6f, ny = Y_ - 4.8f; ha = expf(-(nx * nx + ny * ny) / 2.0f) * (0.4f + 0.8f * fbm(X_, Y_, seed + 7, 4)) * 1.4f;
            ha += 0.6f * band * smooth(0.5f, 0.8f, fbm(X_ / 2, Y_ / 2, seed + 9, 4));
        }
        for (int b = 0; b < 3; b++) out[b] = pk * (mw * T.col[b] + ha * 0.15f);
        out[BHA] = pk * ha * 1.8f + pk * mw * 0.1f;
        return;
    }
    }
}

// ============================================================ star field
struct Star { float x, y, mag, bv; };
static float starsBrighterThan(float m) { return 0.22f * powf(10.0f, 0.32f * (m - 6.5f)); }   // per square degree

static void starPhotons(float mag, float bv, float out[NB]) {
    // simple colour model: B-V spreads flux between bands
    float f = F0 * powf(10.0f, -0.4f * mag);
    out[BB] = f * powf(10.0f, -0.4f * (bv * 0.95f)); out[BG] = f; out[BR] = f * powf(10.0f, 0.4f * (bv * 0.55f));
    out[BHA] = out[BR] * 0.012f; out[BO3] = (out[BB] + out[BG]) * 0.008f;
}

static void addNamed(const NamedStar* s, int n, const TargetDef& T, std::vector<Star>& out) {
    float cd = cosf(deg2rad(T.dec));
    for (int i = 0; i < n; i++) out.push_back({ -(s[i].ra - T.ra) * 15 * 3600 * cd, (s[i].dec - T.dec) * 3600, s[i].mag, s[i].bv });
}

// Stars within a box of half-size (hw, hh) arcsec around (cx, cy), deterministic per target.
static void makeStars(const TargetDef& T, float cx, float cy, float hw, float hh, float magLimit, std::vector<Star>& out) {
    out.clear();
    float areaDeg = (2 * hw) * (2 * hh) / (3600.0f * 3600.0f);
    // cap the count so huge fields stay fast: lower the limit until the expected count fits
    float lim = magLimit;
    while (lim > 4 && starsBrighterThan(lim) * T.mw * areaDeg > 1500) lim -= 0.25f;
    float cell = tmax(120.0f, sqrtf((2 * hw) * (2 * hh) / 900.0f));
    cell = powf(2.0f, ceilf(log2f(cell)));       // power-of-two cells so the same stars appear at any framing
    int x0 = (int)floorf((cx - hw) / cell), x1 = (int)floorf((cx + hw) / cell), y0 = (int)floorf((cy - hh) / cell), y1 = (int)floorf((cy + hh) / cell);
    float cellDeg = sq(cell / 3600.0f);
    u32 tseed = (u32)(T.ra * 977 + T.dec * 131 + 3) ^ (u32)(cell);
    for (int j = y0; j <= y1; j++) for (int i = x0; i <= x1; i++) {
        RNG r(((u64)hash3(i, j, tseed) << 1) | 1);
        for (int m = 3; m < (int)ceilf(lim); m++) {
            float mtop = tmin((float)(m + 1), lim);
            float lam = (starsBrighterThan(mtop) - starsBrighterThan((float)m)) * cellDeg * T.mw;
            int n = (int)r.poisson(lam);
            for (int s = 0; s < n; s++) {
                Star st; st.x = (i + r.f()) * cell; st.y = (j + r.f()) * cell; st.mag = m + r.f() * (mtop - m);
                st.bv = clampf(0.65f + 0.45f * r.gauss(), -0.3f, 1.9f);
                if (fabsf(st.x - cx) < hw && fabsf(st.y - cy) < hh) out.push_back(st);
            }
        }
    }
    if (T.kind == TK_WIDE_ORION) addNamed(ORION_STARS, sizeof(ORION_STARS) / sizeof(NamedStar), T, out);
    if (T.kind == TK_WIDE_CYGNUS) addNamed(CYGNUS_STARS, sizeof(CYGNUS_STARS) / sizeof(NamedStar), T, out);
    if (T.kind == TK_PLEIADES) addNamed(PLEIADES_STARS, sizeof(PLEIADES_STARS) / sizeof(NamedStar), T, out);
    if (T.kind == TK_EMISSION) {   // Trapezium
        float tp[4][3] = { { 0, 0, 5.1f }, { 8, 6, 6.7f }, { -6, 9, 6.7f }, { 10, -8, 5.4f } };
        for (auto& t : tp) out.push_back({ t[0], t[1] + 30, t[2], -0.2f });
    }
    if (T.kind == TK_HORSEHEAD) { out.push_back({ -15 * 60.f, 17 * 60.f, 1.77f, -0.2f }); out.push_back({ -6 * 60.f, -4 * 60.f, 7.8f, -0.1f }); }
    if (T.kind == TK_RING) out.push_back({ 0, 0, 15.7f, -0.4f });
    if (T.kind == TK_GLOBULAR) {
        RNG r(4242);
        float R = T.majA * 30;
        for (int i = 0; i < 2500; i++) {
            float u = r.f(); float rr = R * 0.07f * sqrtf(u / (1.0001f - u)) ; if (rr > R * 1.3f) continue;
            float a = r.f() * 2 * PI; float mg = 11.8f + 4.5f * powf(r.f(), 0.6f);
            out.push_back({ cosf(a) * rr, sinf(a) * rr, mg, clampf(0.9f + 0.4f * r.gauss(), 0.2f, 1.8f) });
        }
    }
    if (T.kind == TK_MOON) out.clear();
}

// ============================================================ frames, projects
struct Frame {
    int filter = 0, night = 0, nsub = 1; float t = 0, exp = 0;
    std::vector<float> d, L;               // display (C*W*H) and loupe (C*LOUPE*LOUPE), e- per native pixel
    float regX = 0, regY = 0, regRot = 0, pivX = 0, pivY = 0;   // where the sky sat on the sensor at mid-exposure: shift (display px), rotation about pivot
    int lsx = 0, lsy = 0;                  // loupe crop shift on the sensor (native px) so the crop follows the sky
    float fwhm = 0, ecc = 0, bg = 0, trans = 1, temp = 0, dew = 0, defocus = 0, alt = 0;
    float sEval = 0, varEval = 0;          // per-sub signal and variance at the evaluation point (analytic, luminance)
    bool sat = false, plane = false, satCore = false; int cosmics = 0; bool rejected = false;
};
struct NightCal {
    int nDark = 0, nFlat = 0, nBias = 0; float darkT = 0, lightT = 0, exp = 0; bool skyFlat = false;
    std::vector<float> dark, darkL, flat, flatL, bias, biasL; float darkNoise = 0;
};
struct ProjectGeom { float fx = 0, fy = 0; float loupeX = 0, loupeY = 0; };

// ============================================================ simulation context for one night
struct SimCtx {
    Rig rig; int target = 0, site = 0, day = 0; NightCond cond; ProjectGeom g;
    int W = 0, H = 0, C = 0; float scale = 1;
    std::vector<float> ext, extL;          // e-/s per native px at zenith, no clouds (C planes)
    std::vector<float> flat, flatL;        // vignetting x dust shadows, x PRNU
    std::vector<float> hot, hotL, glow, glowL, grad;
    std::vector<Star> stars; std::vector<std::array<float, 3>> starE;
    float evalX = 0, evalY = 0; float evalRate[3] = {};
    float paErr = 0, paDir = 0; float focusPos = 0, focusT = 0;   // focus set at temperature focusT
    float peAmp = 0, pePhase = 0, driftX = 0, driftY = 0;          // arcsec/s
    float altazRate = 0; bool tracking = true;
    float lastAF = -1e9f; int dustSeed = 0; float gradDir = 0; float trackStart = 0;   // night time when tracking began
};

static float hashUnit(u32 a, u32 b, u32 c) { return (hash3((int)a, (int)b, c) >> 8) * (1.0f / 16777216.0f); }

// fixed-pattern maps live on the sensor and are hashed from native pixel coordinates, so the loupe and the
// binned view agree and the pattern is the same camera every night
static float hotNative(int x, int y, u32 camSeed, float frac) {
    float h = hashUnit((u32)x, (u32)y, camSeed);
    if (h < frac) return 40.0f + 3000.0f * powf(hashUnit((u32)y, (u32)x, camSeed + 1), 3.0f);
    return 1.0f;
}

static float vignetteAt(const Rig& r, float nx, float ny) {   // nx, ny in -1..1 across the sensor
    float aspect = (float)CAMERAS[r.camera].wPx / CAMERAS[r.camera].hPx;
    float rr = (nx * nx * aspect * aspect + ny * ny) / (aspect * aspect + 1);
    return 1.0f - r.vignette * powf(rr, 1.3f);
}
static float dustAt(const Rig& r, float sx, float sy, u32 seed) {   // sx, sy in native px
    // dust on the sensor window: shadows are out-of-focus images of the aperture, diameter = window distance / f-ratio
    RNG d(seed); float v = 1;
    float diam = 3.5f / tmax(1.5f, r.N) / (CAMERAS[r.camera].pix * 1e-3f);
    int n = 3 + (int)(d.f() * 4);
    for (int i = 0; i < n; i++) {
        float x = d.f() * CAMERAS[r.camera].wPx, y = d.f() * CAMERAS[r.camera].hPx, a = d.f(0.03f, 0.09f), s = diam * d.f(0.7f, 1.3f);
        float dist = sqrtf(sq(sx - x) + sq(sy - y)) / (s * 0.5f);
        float ring = smooth(1.08f, 0.92f, dist) * (1 - (r.obs > 0 ? 0.7f * smooth(r.obs + 0.08f, r.obs - 0.08f, dist) : 0));
        v *= 1 - a * ring;
    }
    return v;
}

static void blurPlane(float* img, int W, int H, float sigma) {
    if (sigma < 0.3f) return;
    int R = (int)ceilf(sigma * 3); std::vector<float> k(2 * R + 1); float s = 0;
    for (int i = -R; i <= R; i++) { k[i + R] = expf(-0.5f * i * i / (sigma * sigma)); s += k[i + R]; }
    for (auto& v : k) v /= s;
    std::vector<float> tmp(W * H);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { float a = 0; for (int i = -R; i <= R; i++) a += img[y * W + clampi(x + i, 0, W - 1)] * k[i + R]; tmp[y * W + x] = a; }
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { float a = 0; for (int i = -R; i <= R; i++) a += tmp[clampi(y + i, 0, H - 1) * W + x] * k[i + R]; img[y * W + x] = a; }
}

// convert sky surface brightness to e-/s per native pixel for each channel
// characteristic surface brightness used for grading SNR: typical of the target body, not a single pixel
static void charSB(const TargetDef& T, int day, float out[NB]) {
    if (T.kind == TK_MOON) { targetSB(T, 0, 0, day, out); return; }
    // wide fields and the Pleiades are judged on their brightest nebulosity (sword, star clouds, Merope's nebula)
    bool wide = T.kind == TK_WIDE_ORION || T.kind == TK_WIDE_CYGNUS || T.kind == TK_PLEIADES;
    float pk = sbLin(T.sb + (wide ? -1.5f : 1.5f));
    for (int b = 0; b < NB; b++) out[b] = pk * T.col[b];
}
static void sbToRate(const Rig& r, const float sb[NB], float out[3]) {
    float A = effArea(r) * r.plate * r.plate;
    for (int c = 0; c < r.C; c++) { float s = 0; for (int b = 0; b < NB; b++) s += sb[b] * r.resp[c][b]; out[c] = s * A; }
}
static void skyRate(const Rig& r, const float sky[3], float out[3]) {
    float A = effArea(r) * r.plate * r.plate;
    for (int c = 0; c < r.C; c++) { float s = 0; for (int b = 0; b < 3; b++) s += sky[b] * r.skyResp[c][b]; out[c] = s * A; }
}

// display-pixel centre -> sky arcsec (no tracking error)
static inline void dispToSky(const SimCtx& S, float px, float py, float& x, float& y) { x = S.g.fx + (px + 0.5f - S.W * 0.5f) * S.scale; y = S.g.fy - (py + 0.5f - S.H * 0.5f) * S.scale; }

static void prepareCtx(SimCtx& S) {
    const Rig& r = S.rig; const TargetDef& T = TARGETS[S.target];
    S.W = r.W; S.H = r.H; S.C = r.C; S.scale = r.scale;
    int W = S.W, H = S.H, C = S.C, N = W * H;
    S.ext.assign(C * N, 0);
    // supersample 2x2 for the binned view
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        float acc[3] = { 0, 0, 0 };
        for (int s = 0; s < 4; s++) {
            float sx, sy; dispToSky(S, x + ((s & 1) ? 0.25f : -0.25f), y + ((s & 2) ? 0.25f : -0.25f), sx, sy);
            float sb[NB]; targetSB(T, sx, sy, S.day, sb); float rt[3]; sbToRate(r, sb, rt);
            for (int c = 0; c < C; c++) acc[c] += rt[c] * 0.25f;
        }
        for (int c = 0; c < C; c++) S.ext[c * N + y * W + x] = acc[c];
    }
    // nominal seeing blur in display px (usually sub-pixel)
    float fw = sqrtf(sq(S.cond.seeing) + sq(r.blur) + sq(airyFWHM(r.D, 550)));
    for (int c = 0; c < C; c++) blurPlane(&S.ext[c * N], W, H, fw / 2.355f / S.scale);
    // loupe: native 1:1 around the loupe centre (display coords)
    S.extL.assign(C * LOUPE * LOUPE, 0);
    float lcx, lcy; dispToSky(S, S.g.loupeX - 0.5f, S.g.loupeY - 0.5f, lcx, lcy);
    for (int y = 0; y < LOUPE; y++) for (int x = 0; x < LOUPE; x++) {
        float sx = lcx + (x + 0.5f - LOUPE * 0.5f) * r.plate, sy = lcy - (y + 0.5f - LOUPE * 0.5f) * r.plate;
        float sb[NB]; targetSB(T, sx, sy, S.day, sb); float rt[3]; sbToRate(r, sb, rt);
        for (int c = 0; c < C; c++) S.extL[c * LOUPE * LOUPE + y * LOUPE + x] = rt[c];
    }
    // sensor fixed patterns
    const CameraDef& cam = CAMERAS[r.camera];
    u32 camSeed = 1000 + r.camera * 77;
    u32 dustSeed = (u32)(r.camera * 131 + r.optic * 17 + 5);
    S.flat.assign(N, 1); S.hot.assign(N, 1); S.glow.assign(N, 0);
    int k = (int)roundf(r.k); float kk = r.k * r.k;
    RNG hr(camSeed);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        float nx = (x + 0.5f) / W * 2 - 1, ny = (y + 0.5f) / H * 2 - 1;
        float sxn = (x + 0.5f) * r.k, syn = (y + 0.5f) * r.k;
        S.flat[y * W + x] = vignetteAt(r, nx, ny) * dustAt(r, sxn, syn, dustSeed);
        // hot pixels: expected k^2 * frac per display pixel
        float lam = kk * r.hotFrac; float extra = 0;
        int n = (int)hr.poisson(lam);
        for (int i = 0; i < n; i++) extra += 40.0f + 3000.0f * powf(hr.f(), 3.0f);
        S.hot[y * W + x] = 1 + extra / kk;
        if (r.ampGlow > 0) { float d = sqrtf(sq(1 - (x + 0.5f) / W) * 1.8f + sq((y + 0.5f) / H)); S.glow[y * W + x] = r.ampGlow * 100.0f * expf(-d / 0.12f); }
    }
    (void)k; (void)cam;
    // loupe fixed patterns cover a margin around the crop, because the crop follows the sky as it drifts
    S.flatL.assign(LM * LM, 1); S.hotL.assign(LM * LM, 1); S.glowL.assign(LM * LM, 0);
    for (int y = 0; y < LM; y++) for (int x = 0; x < LM; x++) {
        float sxn = S.g.loupeX * r.k + (x - LM * 0.5f), syn = S.g.loupeY * r.k + (y - LM * 0.5f);
        float nx = sxn / CAMERAS[r.camera].wPx * 2 - 1, ny = syn / CAMERAS[r.camera].hPx * 2 - 1;
        S.flatL[y * LM + x] = vignetteAt(r, nx, ny) * dustAt(r, sxn, syn, dustSeed) * (1 + 0.01f * (hashUnit((u32)(sxn + 9999), (u32)(syn + 9999), camSeed + 9) - 0.5f));
        S.hotL[y * LM + x] = hotNative((int)(sxn + 9999), (int)(syn + 9999), camSeed, r.hotFrac);
        if (r.ampGlow > 0) { float d = sqrtf(sq(1 - sxn / CAMERAS[r.camera].wPx) * 1.8f + sq(syn / CAMERAS[r.camera].hPx)); S.glowL[y * LM + x] = r.ampGlow * 100.0f * expf(-d / 0.12f); }
    }
    // light-pollution gradient across the frame: stronger for wide fields and bright sites
    RNG gr((u64)S.site * 31 + S.target * 7 + 1);
    S.gradDir = gr.f() * 2 * PI;
    float fovDeg = sqrtf(sq(r.fovW) + sq(r.fovH)) / 3600.0f;
    float G = (0.02f + 0.20f * sq(SITES[S.site].bortle / 9.0f)) * clampf(fovDeg / 6.0f, 0.15f, 1.6f);
    S.grad.assign(N, 1);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        float nx = (x + 0.5f) / W - 0.5f, ny = (y + 0.5f) / H - 0.5f;
        S.grad[y * W + x] = 1 + G * (nx * cosf(S.gradDir) + ny * sinf(S.gradDir)) * 2;
    }
    // stars: cover the frame plus drift margin
    float hw = r.fovW * 0.5f * 1.15f + 120, hh = r.fovH * 0.5f * 1.15f + 120;
    makeStars(T, S.g.fx, S.g.fy, tmax(hw, hh), tmax(hw, hh), 17.5f, S.stars);
    S.starE.resize(S.stars.size());
    float A = effArea(r);
    for (size_t i = 0; i < S.stars.size(); i++) {
        float ph[NB]; starPhotons(S.stars[i].mag, S.stars[i].bv, ph);
        std::array<float, 3> e = { 0, 0, 0 };
        for (int c = 0; c < C; c++) { float s = 0; for (int b = 0; b < NB; b++) s += ph[b] * r.resp[c][b]; e[c] = s * A; }
        S.starE[i] = e;
    }
    // evaluation point for SNR
    float R = T.majA * 30;
    S.evalX = cosf(T.evalAng) * R * T.evalR; S.evalY = sinf(T.evalAng) * R * T.evalR;
    if (T.kind == TK_MOON) { S.evalX = 0; S.evalY = 0; }
    float sb[NB]; charSB(T, S.day, sb); sbToRate(r, sb, S.evalRate);
    S.dustSeed = (int)dustSeed;
}

// ============================================================ per-sub conditions
struct SubCond {
    float alt, X, trans, temp, sky[3], extn[3], fwhm[3], jitter, defocus, dark, dew, seeing; float az;
    int K; float dx[8], dy[8], rot[8]; float pivotX, pivotY;   // pivot in display px
};

static float targetAltAt(const SimCtx& S, float t, float* az = 0) {
    float ra, dec; targetRaDec(TARGETS[S.target], S.day, t, ra, dec);
    return altitude(ra, dec, lstAt(S.day, t), SITES[S.site].lat, az);
}

// arcsec offset of the sky on the sensor at time t (relative to session start), for mounts that track
static void trackOffset(const SimCtx& S, float t, float& dx, float& dy) {
    const Rig& r = S.rig; dx = dy = 0;
    if (r.mtype == MT_TRIPOD) return;
    bool guided = r.mtype == MT_EQ && r.acc[ACC_GUIDER];
    if (guided) return;   // the guider removes the slow errors; what's left is jitter (in fwhm)
    const MountDef& m = MOUNTS[r.mount];
    if (m.pe > 0) dx += m.pe * 0.5f * sinf(2 * PI * t / m.period + S.pePhase) * (1 + 0.8f * tmax(0.0f, r.weight / r.payload - 1));
    dx += S.driftX * t; dy += S.driftY * t;
    if (r.mtype == MT_BARNDOOR) {
        // rate error from the hinge distance plus tangent error; rewound every 40 minutes
        float tr = fmodf(t, 2400.0f); float w = 2 * PI / 86164.0f;
        float tangent = (w * tr - atanf(w * tr)) * (float)ARCSEC_PER_RAD;   // straight rod falls behind
        dx += r.barnErr * SIDEREAL * tr - tangent;
    }
}

static SubCond subConditions(SimCtx& S, float t0, float exp, RNG& rng) {
    const Rig& r = S.rig; SubCond c; float tm = t0 + exp * 0.5f;
    c.alt = targetAltAt(S, tm, &c.az); c.X = airmass(c.alt);
    c.trans = cloudTrans(S.cond, tm);
    c.temp = nightTemp(S.cond, tm, S.day);
    float ra, dec; targetRaDec(TARGETS[S.target], S.day, tm, ra, dec);
    float sky[3]; skyFlux(S.site, S.day, tm, c.alt, ra, dec, c.trans, sky); skyRate(r, sky, c.sky);
    for (int ch = 0; ch < 3; ch++) {
        int band = r.C == 1 ? 1 : 2 - ch;   // channel 0 = R uses R extinction etc.
        if (r.C == 3) band = ch == 0 ? 2 : ch == 1 ? 1 : 0;
        c.extn[ch] = powf(10.0f, -0.4f * (EXTINCTION[band] + S.cond.transp) * c.X) * c.trans;
    }
    // seeing and blur
    c.seeing = S.cond.seeing * powf(c.X, 0.6f) * expf(0.12f * rng.gauss());
    float wind = SITES[S.site].pier ? S.cond.wind * 0.25f : S.cond.wind;
    float load = tmax(0.0f, r.weight / r.payload - 0.6f);
    c.jitter = 0.05f * wind * sqrtf(r.FL / 400.0f) * (1 + 3 * load) * fabsf(1 + 0.5f * rng.gauss());
    if (r.mtype == MT_EQ && r.acc[ACC_GUIDER]) c.jitter = sqrtf(sq(c.jitter) + sq(MOUNTS[r.mount].guideRms * 2.355f * (1 + load)) + sq(0.2f * c.seeing));
    // focus: thermal drift since last focus; autofocuser refocuses when it drifts
    c.defocus = S.focusPos + r.thermal * (c.temp - S.focusT) + r.modFocusErr;
    // dew: the objective cools below the air; under the dew point it fogs unless heated
    float dewPoint = S.cond.T0 - S.cond.dewSpread;
    float need = r.D / 25.0f; float heat = r.dewWatts;
    float glassT = c.temp - 1.5f + 2.5f * clampf(heat / need, 0, 1.5f);
    c.dew = clampf((dewPoint - glassT) * 0.35f, 0, 1);
    if (r.otype == OT_LENS) c.dew *= 0.6f;   // lens hood helps
    c.dark = darkRate(r, r.sensorT + (CAMERAS[r.camera].cooled < 0 ? 0 : (c.temp - S.cond.T0)));
    float tube = heat > need * 1.4f ? 0.6f * (heat / need - 1.4f) : 0;   // too much heat: tube currents
    float defBlur = (float)(fabsf(c.defocus) / r.N / r.FL * ARCSEC_PER_RAD);
    float base2 = sq(c.seeing) + sq(r.blur) + sq(c.jitter) + sq(tube) + sq(c.dew * 6);
    for (int ch = 0; ch < 3; ch++) {
        float nm = r.C == 1 ? 550 : (ch == 0 ? 650 : ch == 1 ? 550 : 450);
        float caExtra = (r.C == 3 && ch == 2) || (r.C == 1 && FILTERS[r.filter].cont[0] > 0.5f && FILTERS[r.filter].cont[1] < 0.5f) ? r.ca : (r.C == 1 && r.filter == 0 ? r.ca * 0.5f : 0);
        c.fwhm[ch] = sqrtf(base2 + sq(airyFWHM(r.D, nm)) + sq(caExtra) + sq(defBlur * 0.85f));
    }
    // tracking path through the exposure
    c.K = 8; c.pivotX = S.W * 0.5f; c.pivotY = S.H * 0.5f;
    float maxMove = 0;
    for (int i = 0; i < c.K; i++) {
        float ti = t0 - S.trackStart + exp * (i + 0.5f) / c.K; float dx, dy; trackOffset(S, ti, dx, dy);
        c.dx[i] = dx / S.scale; c.dy[i] = -dy / S.scale; c.rot[i] = 0;
        if (r.mtype == MT_TRIPOD) {
            // the whole sky turns about the celestial pole; aim is reset before each frame
            float tl = exp * (i + 0.5f) / c.K; c.rot[i] = -(2 * PI / 86164.0f) * tl; c.dx[i] = c.dy[i] = 0;
        } else if (r.mtype == MT_ALTAZ) {
            c.rot[i] = S.altazRate * ti;
        }
        maxMove = tmax(maxMove, sqrtf(sq(c.dx[i] - c.dx[0]) + sq(c.dy[i] - c.dy[0])));
    }
    if (r.mtype == MT_TRIPOD) {
        float ra2, dec2; targetRaDec(TARGETS[S.target], S.day, tm, ra2, dec2);
        c.pivotX = S.W * 0.5f - S.g.fx / S.scale; c.pivotY = S.H * 0.5f - ((90 - dec2) * 3600 - S.g.fy) / S.scale;
    }
    (void)maxMove;
    return c;
}

// position of a sky point (display px, unshifted) at path sample i
static inline void pathPos(const SubCond& c, int i, float px, float py, float& ox, float& oy) {
    if (c.rot[i] != 0) {
        float cs = cosf(c.rot[i]), sn = sinf(c.rot[i]); float ux = px - c.pivotX, uy = py - c.pivotY;
        px = c.pivotX + ux * cs - uy * sn; py = c.pivotY + ux * sn + uy * cs;
    }
    ox = px + c.dx[i]; oy = py + c.dy[i];
}

static inline void erfWeights(float center, float sigma, int x0, int n, float* w) {
    float inv = 1.0f / (sigma * 1.41421356f);
    float prev = erff((x0 - center) * inv);
    for (int i = 0; i < n; i++) { float nx = erff((x0 + i + 1 - center) * inv); w[i] = 0.5f * (nx - prev); prev = nx; }
}

// ------------------------------------------------------------ render one (group of) sub-exposure(s)
// nsub > 1 renders the average of nsub identical subs (noise / sqrt(nsub)); keeps the frame count manageable.
static void renderFrame(SimCtx& S, Frame& F, float t0, float exp, int nsub, RNG& rng, bool dither) {
    const Rig& r = S.rig; int W = S.W, H = S.H, C = S.C, N = W * H;
    SubCond c = subConditions(S, t0, exp, rng);
    if (dither) { float ddx = rng.f(-1, 1) * 12 / r.k, ddy = rng.f(-1, 1) * 12 / r.k; for (int i = 0; i < c.K; i++) { c.dx[i] += ddx; c.dy[i] += ddy; } }
    F.t = t0; F.exp = exp; F.nsub = nsub; F.trans = c.trans; F.temp = c.temp; F.dew = c.dew; F.defocus = c.defocus; F.alt = c.alt;
    F.d.assign(C * N, 0); F.L.assign(C * LOUPE * LOUPE, 0);
    float extn[3] = { c.extn[0], c.extn[1], c.extn[2] };
    // registration: where the frame centre went, middle of the exposure
    int mid = c.K / 2;
    F.regX = c.dx[mid]; F.regY = c.dy[mid]; F.regRot = c.rot[mid]; F.pivX = c.pivotX; F.pivY = c.pivotY;
    F.lsx = clampi((int)roundf(c.dx[mid] * r.k), -LMARG, LMARG); F.lsy = clampi((int)roundf(c.dy[mid] * r.k), -LMARG, LMARG);
    // trail length within one sub, for elongation
    float trail = 0;
    { float ax, ay, bx, by; pathPos(c, 0, W * 0.5f + W * 0.3f, H * 0.5f + H * 0.3f, ax, ay); pathPos(c, c.K - 1, W * 0.5f + W * 0.3f, H * 0.5f + H * 0.3f, bx, by); trail = sqrtf(sq(bx - ax) + sq(by - ay)) * S.scale * (c.K) / (c.K - 1); }
    float fw = c.fwhm[r.C == 1 ? 0 : 1];
    float fwEff = sqrtf(sq(fw) + sq(r.plate * 0.9f));    // pixels sample the star
    F.fwhm = sqrtf(sq(fwEff) + sq(trail * 0.35f));
    float aax = sqrtf(sq(fwEff) + sq(0.68f * trail)), bax = fwEff; F.ecc = sqrtf(tmax(0.0f, 1 - sq(bax / aax)));
    // --- extended emission, averaged over the tracking path (bilinear)
    bool moving = false; for (int i = 1; i < c.K; i++) if (fabsf(c.dx[i] - c.dx[0]) > 0.3f || fabsf(c.dy[i] - c.dy[0]) > 0.3f || fabsf(c.rot[i] - c.rot[0]) * W > 0.3f) moving = true;
    int KS = moving ? c.K : 1; int ks0 = moving ? 0 : mid;
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        float acc[3] = { 0, 0, 0 };
        for (int ii = 0; ii < KS; ii++) {
            int i = ks0 + ii;
            // inverse: sensor pixel -> unshifted position
            float px = x + 0.5f - c.dx[i], py = y + 0.5f - c.dy[i];
            if (c.rot[i] != 0) { float cs = cosf(-c.rot[i]), sn = sinf(-c.rot[i]); float ux = px - c.pivotX, uy = py - c.pivotY; px = c.pivotX + ux * cs - uy * sn; py = c.pivotY + ux * sn + uy * cs; }
            px -= 0.5f; py -= 0.5f; int ix = (int)floorf(px), iy = (int)floorf(py); float fx = px - ix, fy = py - iy;
            if (ix < -1 || iy < -1 || ix >= W || iy >= H) continue;
            int x0 = clampi(ix, 0, W - 1), x1 = clampi(ix + 1, 0, W - 1), y0 = clampi(iy, 0, H - 1), y1 = clampi(iy + 1, 0, H - 1);
            for (int ch = 0; ch < C; ch++) {
                const float* e = &S.ext[ch * N];
                acc[ch] += lerpf(lerpf(e[y0 * W + x0], e[y0 * W + x1], fx), lerpf(e[y1 * W + x0], e[y1 * W + x1], fx), fy);
            }
        }
        for (int ch = 0; ch < C; ch++) F.d[ch * N + y * W + x] = acc[ch] / KS * exp * extn[ch];
    }
    // --- stars (binned view): pixel-integrated Gaussians along the path
    float wx[64], wy[64];
    bool satAny = false;
    for (size_t si = 0; si < S.stars.size(); si++) {
        const Star& st = S.stars[si];
        float px0 = W * 0.5f + (st.x - S.g.fx) / S.scale, py0 = H * 0.5f - (st.y - S.g.fy) / S.scale;
        for (int ch = 0; ch < C; ch++) {
            float E = S.starE[si][ch] * exp * extn[ch];
            if (E < 1) continue;
            float sigN = c.fwhm[ch] / 2.355f / r.plate; float sig = tmax(0.28f, sigN / r.k);
            float peakN = E / (2 * PI * tmax(0.5f, sigN * sigN));
            if (peakN > r.fw) { E = r.fw * 2 * PI * tmax(0.5f, sigN * sigN) * (1 + logf(peakN / r.fw)); satAny = true; }
            int R = (int)ceilf(sig * 3.2f + 1); if (R > 30) R = 30;
            for (int i = 0; i < c.K; i++) {
                float px, py; pathPos(c, i, px0, py0, px, py);
                if (px < -R || py < -R || px > W + R || py > H + R) continue;
                int x0 = (int)floorf(px) - R, y0 = (int)floorf(py) - R, n = 2 * R + 1;
                erfWeights(px, sig, x0, n, wx); erfWeights(py, sig, y0, n, wy);
                float e = E / c.K;
                for (int yy = 0; yy < n; yy++) { int Y = y0 + yy; if (Y < 0 || Y >= H) continue; float ey = e * wy[yy]; if (ey < 1e-3f) continue;
                    float* row = &F.d[ch * N + Y * W];
                    for (int xx = 0; xx < n; xx++) { int X_ = x0 + xx; if (X_ >= 0 && X_ < W) row[X_] += ey * wx[xx]; } }
            }
            // halos (dew, achromat blue) and spider spikes for bright stars, mid-path only
            float bright = E / (r.k * r.k);
            if (bright > 200) {
                float px, py; pathPos(c, mid, px0, py0, px, py);
                if (c.dew > 0.05f || (r.ca > 4 && (r.C == 1 || ch == 2))) {
                    float hs = (c.dew * 30 + (r.ca > 4 ? r.ca * 0.6f : 0)) / r.plate / r.k + 1.5f; int HR = (int)tmin(40.0f, hs * 2.5f);
                    float frac = c.dew * 0.35f + (r.ca > 4 && (r.C == 1 || ch == 2) ? 0.25f : 0);
                    float norm = E * frac / (2 * PI * hs * hs);
                    for (int yy = -HR; yy <= HR; yy++) for (int xx = -HR; xx <= HR; xx++) {
                        int X_ = (int)px + xx, Y = (int)py + yy; if (X_ < 0 || Y < 0 || X_ >= W || Y >= H) continue;
                        F.d[ch * N + Y * W + X_] += norm * expf(-(xx * xx + yy * yy) / (2 * hs * hs));
                    }
                }
                if (r.spikes) {
                    int L = (int)tmin(80.0f, sqrtf(bright) * 0.35f);
                    float base = E * 0.012f;
                    for (int d = 1; d < L; d++) {
                        float v = base / (d * 1.2f + 2) * (1 - (float)d / L);
                        int X_ = (int)px, Y = (int)py;
                        auto addp = [&](int ax, int ay) { if (ax >= 0 && ay >= 0 && ax < W && ay < H) F.d[ch * N + ay * W + ax] += v; };
                        addp(X_ + d, Y); addp(X_ - d, Y); addp(X_, Y + d); addp(X_, Y - d);
                    }
                }
            }
        }
    }
    // --- satellites, aircraft, cosmic rays
    float fovDeg2 = r.fovW * r.fovH / (3600.0f * 3600.0f);
    float L = nightLenH(S.day) * 3600; float edge = 1.0f + 2.5f * (expf(-t0 / 3600.0f) + expf(-(L - t0) / 3600.0f));
    float satRate = 1.5e-4f * edge;
    float pSat = 1 - expf(-satRate * fovDeg2 * exp * nsub);
    if (rng.f() < tmin(0.9f, pSat)) {
        F.sat = true;
        float ang = rng.f() * PI, ox = rng.f() * W, oy = rng.f() * H;
        float smag = rng.f(4, 7); float ph[NB]; starPhotons(smag, 0.6f, ph);
        float speed = 1800.0f;   // arcsec/s
        for (int ch = 0; ch < C; ch++) {
            float s = 0; for (int b = 0; b < NB; b++) s += ph[b] * r.resp[ch][b]; s *= effArea(r);
            float perArcsec = s / speed; float perDispPx = perArcsec * S.scale / (r.k * r.k) / nsub;   // averaged over the group
            float sig = tmax(0.5f, c.fwhm[ch] / 2.355f / S.scale);
            for (float t = -1.5f * W; t < 1.5f * W; t += 0.5f) {
                float lx = ox + cosf(ang) * t, ly = oy + sinf(ang) * t; int X_ = (int)lx, Y = (int)ly;
                if (X_ < 0 || Y < 0 || X_ >= W || Y >= H) continue;
                float flick = 1 + 0.3f * sinf(t * 0.05f);
                for (int o = -1; o <= 1; o++) {
                    int xx = X_ + (int)(-sinf(ang) * o * 1.0f), yy = Y + (int)(cosf(ang) * o * 1.0f);
                    if (xx >= 0 && yy >= 0 && xx < W && yy < H) F.d[ch * N + yy * W + xx] += perDispPx * 0.5f * flick * expf(-o * o / (2 * sig * sig));
                }
            }
        }
    }
    if (rng.f() < 0.012f * exp / 60.0f * nsub * tmin(1.0f, fovDeg2 / 2.0f + 0.2f)) {
        F.plane = true;
        float ang = rng.f() * PI, ox = rng.f() * W, oy = rng.f() * H; float v = 60.0f * r.k / nsub;
        for (float t = -1.5f * W; t < 1.5f * W; t += 0.5f) {
            bool on = fmodf(t + 3 * W, 14.0f) < 3.0f;
            for (int side = -1; side <= 1; side += 2) {
                float lx = ox + cosf(ang) * t - sinf(ang) * side * 2.5f, ly = oy + sinf(ang) * t + cosf(ang) * side * 2.5f;
                int X_ = (int)lx, Y = (int)ly; if (X_ < 0 || Y < 0 || X_ >= W || Y >= H) continue;
                for (int ch = 0; ch < C; ch++) F.d[ch * N + Y * W + X_] += v * (on ? 1.0f : 0.15f) * (side < 0 && ch == 0 ? 1.5f : 1.0f);
            }
        }
    }
    // --- sky, dark, glow, flat, noise
    float kk = r.k * r.k; float nsf = (float)nsub;
    float satLevel = r.fw;
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        int p = y * W + x;
        float darkE = c.dark * exp * S.hot[p] + S.glow[p] * exp;
        for (int ch = 0; ch < C; ch++) {
            float lam = (F.d[ch * N + p] + c.sky[ch] * exp * (extn[ch] / tmax(0.05f, c.trans)) * S.grad[p]) * S.flat[p] + darkE;
            if (lam > satLevel) { lam = satLevel; if (S.ext[ch * N + p] * exp > satLevel * 0.5f) F.satCore = true; }
            float sigma = sqrtf((lam + r.rn * r.rn) / (kk * nsf));
            F.d[ch * N + p] = lam + r.bias + sigma * rng.gauss();
        }
    }
    int ncr = (int)rng.poisson(0.03f * exp * (CAMERAS[r.camera].wPx * CAMERAS[r.camera].hPx * sq(CAMERAS[r.camera].pix * 1e-4f)));
    F.cosmics = ncr;
    for (int i = 0; i < ncr && i < 400; i++) { int X_ = rng.i(W), Y = rng.i(H); float v = rng.f(800, 6000) / kk / nsf; for (int ch = 0; ch < C; ch++) F.d[ch * N + Y * W + X_] += v; }
    // --- loupe: native pixels, sky-anchored, full PSF model
    {
        int LL = LOUPE * LOUPE;
        float lcxD = S.g.loupeX, lcyD = S.g.loupeY;   // display coords of loupe centre
        // ext with per-sub blur
        std::vector<float> tmp(LL);
        for (int ch = 0; ch < C; ch++) {
            memcpy(tmp.data(), &S.extL[ch * LL], LL * sizeof(float));
            float base = sqrtf(tmax(0.0f, sq(c.fwhm[ch]) - 0.0f)) / 2.355f / r.plate;
            blurPlane(tmp.data(), LOUPE, LOUPE, base);
            for (int p = 0; p < LL; p++) F.L[ch * LL + p] = tmp[p] * exp * extn[ch];
        }
        // radial position of the loupe in the field (for coma/curvature): -1..1 normalised to the corner
        float nxl = (lcxD / W) * 2 - 1, nyl = (lcyD / H) * 2 - 1;
        float rad = sqrtf((nxl * nxl + nyl * nyl) / 2.0f);
        float radAng = atan2f(nyl, nxl);
        float comaLen = r.coma * rad / r.plate, curvBlur = r.curv * rad * rad;
        float defR = (float)(fabsf(c.defocus) / r.N / r.FL * ARCSEC_PER_RAD) * 0.5f / r.plate;   // defocus disc radius, native px
        // stars that land in the loupe
        float lcx, lcy; dispToSky(S, lcxD - 0.5f, lcyD - 0.5f, lcx, lcy);
        for (size_t si = 0; si < S.stars.size(); si++) {
            const Star& st = S.stars[si];
            float sxp = (st.x - lcx) / r.plate + LOUPE * 0.5f, syp = -(st.y - lcy) / r.plate + LOUPE * 0.5f;
            if (sxp < -60 || syp < -60 || sxp > LOUPE + 60 || syp > LOUPE + 60) continue;
            for (int ch = 0; ch < C; ch++) {
                float E = S.starE[si][ch] * exp * extn[ch]; if (E < 0.5f) continue;
                float sig = sqrtf(sq(c.fwhm[ch]) + sq(curvBlur)) / 2.355f / r.plate; sig = tmax(0.35f, sig);
                float sigR = sqrtf(sig * sig + sq(comaLen * 0.45f));
                float dr = defR;
                for (int i = 0; i < c.K; i++) {
                    // path offsets are in display px; native = x k
                    float ox = (c.dx[i] - c.dx[mid]) * r.k, oy = (c.dy[i] - c.dy[mid]) * r.k;
                    if (c.rot[i] != c.rot[mid]) {
                        float pxD = W * 0.5f + (st.x - S.g.fx) / S.scale, pyD = H * 0.5f - (st.y - S.g.fy) / S.scale; float ax, ay, bx, by;
                        pathPos(c, i, pxD, pyD, ax, ay); pathPos(c, mid, pxD, pyD, bx, by); ox = (ax - bx) * r.k; oy = (ay - by) * r.k;
                    }
                    float cx_ = sxp + ox, cy_ = syp + oy;
                    float e = E / c.K;
                    int Rr = (int)ceilf(tmax(sigR, sig) * 3.5f + dr + comaLen + 2); if (Rr > 45) Rr = 45;
                    int x0 = (int)cx_ - Rr, x1 = (int)cx_ + Rr, y0 = (int)cy_ - Rr, y1 = (int)cy_ + Rr;
                    if (x1 < 0 || y1 < 0 || x0 >= LOUPE || y0 >= LOUPE) continue;
                    float ca = cosf(radAng), sa = sinf(radAng);
                    float normG = 1.0f / (2 * PI * sig * sigR);
                    float ringArea = dr > 0.8f ? PI * dr * dr * (1 - sq(r.obs)) : 0;
                    for (int yy = tmax(0, y0); yy <= tmin(LOUPE - 1, y1); yy++) for (int xx = tmax(0, x0); xx <= tmin(LOUPE - 1, x1); xx++) {
                        float dx = xx + 0.5f - cx_, dy = yy + 0.5f - cy_;
                        float v;
                        if (dr > sig * 1.2f && dr > 0.8f) {
                            float rr = sqrtf(dx * dx + dy * dy);
                            float in = smooth(dr + sig, dr - sig, rr) * (r.obs > 0 ? smooth(dr * r.obs - sig, dr * r.obs + sig, rr) : 1.0f);
                            v = in / ringArea;
                        } else {
                            float u = dx * ca + dy * sa - comaLen * 0.5f, w = -dx * sa + dy * ca;
                            v = normG * expf(-0.5f * (u * u / (sigR * sigR) + w * w / (sig * sig)));
                        }
                        F.L[ch * LL + yy * LOUPE + xx] += e * v;
                    }
                }
                if (r.spikes && E > 2e4f) {
                    int Lp = (int)tmin(48.0f, sqrtf(E) * 0.08f); float base = E * 0.01f;
                    for (int d = 2; d < Lp; d++) {
                        float v = base / (d * 1.5f + 2) * (1 - (float)d / Lp);
                        int X_ = (int)sxp, Y = (int)syp;
                        auto addp = [&](int ax, int ay) { if (ax >= 0 && ay >= 0 && ax < LOUPE && ay < LOUPE) F.L[ch * LL + ay * LOUPE + ax] += v; };
                        addp(X_ + d, Y); addp(X_ - d, Y); addp(X_, Y + d); addp(X_, Y - d);
                    }
                }
            }
        }
        // sky, dark, noise (Poisson for small counts), saturation
        float glx = lcxD / W, gly = lcyD / H;
        float gradL = 1 + (S.grad.empty() ? 0 : (S.grad[clampi((int)lcyD, 0, H - 1) * W + clampi((int)lcxD, 0, W - 1)] - 1));
        (void)glx; (void)gly;
        for (int p = 0; p < LL; p++) {
            int q = (p / LOUPE + LMARG + F.lsy) * LM + (p % LOUPE + LMARG + F.lsx);
            float darkE = c.dark * exp * S.hotL[q] + S.glowL[q] * exp;
            for (int ch = 0; ch < C; ch++) {
                float lam = (F.L[ch * LL + p] + c.sky[ch] * exp * (extn[ch] / tmax(0.05f, c.trans)) * gradL) * S.flatL[q] + darkE;
                float v;
                if (nsub == 1) v = rng.poisson(lam) + r.rn * rng.gauss(); else v = lam + sqrtf((lam + r.rn * r.rn) / nsf) * rng.gauss();
                if (v > satLevel) v = satLevel;
                F.L[ch * LL + p] = v + r.bias;
            }
        }
    }
    // --- bookkeeping for analysis
    int g = r.C == 1 ? 0 : 1;
    float bgSum = 0; for (int ch = 0; ch < C; ch++) bgSum += c.sky[ch] * (extn[ch] / tmax(0.05f, c.trans));
    F.bg = bgSum * exp;
    float S_ = 0, B_ = 0; for (int ch = 0; ch < C; ch++) { S_ += S.evalRate[ch] * extn[ch] * exp; B_ += c.sky[ch] * (extn[ch] / tmax(0.05f, c.trans)) * exp; }
    float D_ = c.dark * exp * C;
    F.sEval = S_; F.varEval = S_ + B_ + D_ + C * r.rn * r.rn;
    F.sat = F.sat; (void)g; (void)satAny;
}
