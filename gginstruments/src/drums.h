// drums.h - Mylar heads over an air cavity, steel snare wires that really bounce, and bronze plates that go chaotic when hit hard.
#pragma once
#include "strings.h"

static const std::vector<Zero>& besselZeros() {
    static std::vector<Zero> z = [] { std::vector<Zero> o; const double X = 78; for (int m = 0; m < 72; m++) { double x = m ? m + 0.5 : 0.5, p = _jn(m, x); int n = 0; for (double y = x + 0.1; y < X; y += 0.1) { double q = _jn(m, y); if (p * q < 0) { double a = y - 0.1, b = y, fa = p; for (int i = 0; i < 24; i++) { double c = (a + b) / 2, fc = _jn(m, c); if (fa * fc <= 0) b = c; else { a = c; fa = fc; } } Zero k = { m, ++n, (float)((a + b) / 2) }; o.push_back(k); } p = q; } } std::sort(o.begin(), o.end(), [](const Zero& a, const Zero& b) { return a.j < b.j; }); return o; }(); return z;
}
// radial mode shapes on a grid, computed once
static const int RG = 33, PG = 81;   // points along the radius: drum heads, cymbals
struct RadTab { std::vector<float> v; std::vector<float> n2, i0; int cnt = 0; };   // n2: mean square over the disc, i0: mean over the disc
static const RadTab& memTab() { static RadTab t = [] { RadTab o; const auto& z = besselZeros(); o.cnt = 0; for (auto& q : z) if (q.j < 46) o.cnt++; o.v.resize(o.cnt * RG); for (int k = 0; k < o.cnt; k++) { for (int i = 0; i < RG; i++) o.v[k * RG + i] = (float)_jn(z[k].m, z[k].j * i / (RG - 1.0)); double a = _jn(z[k].m + 1, z[k].j); o.n2.push_back((float)(a * a * (z[k].m ? 0.5 : 1))); o.i0.push_back(z[k].m ? 0 : (float)(2 * a / z[k].j)); } return o; }(); return t; }
static float radAt(const RadTab& t, int k, float r) { float x = clampf(r, 0, 1) * (RG - 1); int i = tmin((int)x, RG - 2); return lerpf(t.v[k * RG + i], t.v[k * RG + i + 1], x - i); }

struct HitForce { float F[1024]; int n = 0, p = 0; float next() { return p < n ? F[p++] : 0; } bool busy() const { return p < n; } };

struct DrumSpec { float dia, depth, tune, resoRatio, damp, dampF, hard, tilt, click, tipM, tipK, tipP, r0, wire, wloss, gain, v0; bool kick; float pre = 6.0e-5f, wcut = 3600, skin = 0, fizz = 0, fzdec = 200, damp2 = 0; };   // skin: kg/m2 of a single hide over an open shell, played by hand; 0 for a two-headed drum
static DrumSpec kickSpec(const Mat& m) { return { 22, 16, m[KD_TUNE], m[KD_RESO], m[KD_DAMP], m[KD_DAMPF], m[KD_HARD], m[KD_TILT], m[KD_CLICK], 0.13f, 6.0e5f, 1.7f, m[KD_R0], 0, 0, m[KD_GAIN], 5.0f, true, 0, 0, 0, m[KD_FIZZ], m[KD_FZDEC], m[KD_DMP2] }; }
static DrumSpec snareSpec(const Mat& m, bool side = false) { const int o = side ? S2_TUNE - SN_TUNE : 0; return { side ? 13.0f : 14.0f, 5.5f, m[SN_TUNE + o], m[SN_RESO + o], m[SN_DAMP + o], m[SN_DAMPF + o], m[SN_HARD + o], m[SN_TILT + o], m[SN_CLICK + o], 0.022f, 3.0e7f, 1.5f, m[SN_R0 + o], m[SN_WIRE + o], m[SN_WLOSS + o], m[SN_GAIN + o], 8.0f, false, m[SN_TENS + o], m[SN_WCUT + o] }; }   // side: the smaller second snare, a different drum with its own heads and wires
static DrumSpec tomSpec(const Mat& m, int i) { static const float D[3][3] = { { 10, 7, 158 }, { 12, 8, 122 }, { 16, 14, 78 } }; return { D[i][0], D[i][1], D[i][2] * m[TM_T1 + i], clampf(m[TM_RESO] * powf(D[i][0] / 12, m[TM_RHI]), 0.6f, 2.0f), m[TM_DAMP] * powf(D[i][0] / 12, m[TM_DHI]), m[TM_DAMPF], m[TM_HARD], m[TM_TILT], m[TM_CLICK], 0.022f, 3.0e7f, 1.5f, m[TM_R0], 0, 0, m[TM_GAIN], 7.5f, false, 0, 0, 0, m[TM_FIZZ], m[TM_FZDEC], m[TM_DMP2] }; }
static DrumSpec skinSpec(const Mat& m, int i) { static const float D[4][3] = { { 11, 30, 208 }, { 12.25f, 30, 208 }, { 7, 6.5f, 400 }, { 8.5f, 6.5f, 400 } }; const int o = i < 2 ? 0 : BO_TUNE - CG_TUNE; return { D[i][0], D[i][1], D[i][2] * m[CG_TUNE + o] * (i & 1 ? m[CG_SPLIT + o] : 1), 1.3f, m[CG_DAMP + o], m[CG_DAMPF + o], m[CG_HARD + o], m[CG_TILT + o], m[CG_CLICK + o], i < 2 ? 0.10f : 0.035f, 2.0e6f, 1.6f, m[CG_R0 + o], 0, 0, m[CG_GAIN + o], 4.5f, false, 0, 0, i < 2 ? 1.5f : 0.9f, m[CG_FIZZ + o], m[CG_FZDEC + o], m[CG_DMP2 + o] }; }   // high conga, low conga, high bongo, low bongo
struct Drum : Part {
    DrumSpec d; ProbeBank b; std::vector<float> pb, pr; std::vector<int> zi; std::vector<float> ang, wsk; HitForce hit; int idle = 1000, clock = 0; float D[8] = {}, Fw[8] = {}, wu[8][2] = {}, wv[8][2] = {}; int nMem = 0; float wireDrive = 0, tens = 0; float rimHit = 0; OnePole wh, wl; Biquad whp, wtop; float bendK = 0, give[8] = {};   // give: how far the head moves in one sample per newton, so the wire contact can be solved without overshooting

    Drum(const DrumSpec& s, u32 seed) : d(s) {
        u32 me = seedOf(seed, (u32)(s.dia * 1000)); rs = seedOf(4242, (u32)(s.dia * 1000));   /* one design; copies differ a little */ const auto& z = besselZeros(); const RadTab& t = memTab(); const float a = d.dia * 0.5f * 0.0254f, S = PI * a * a, V = S * d.depth * 0.0254f, sig = d.skin > 0 ? d.skin : d.kick ? 0.40f : 0.35f, sigR = d.wire > 0 ? 0.11f : d.kick ? 0.35f : 0.30f; const float kap = AIR_RHO * AIR_C * AIR_C / V * (d.kick ? 0.12f : 0.6f);
        int cnt = 0; for (int k = 0; k < t.cnt; k++) if (z[k].j < 44) cnt++; std::vector<float> f, sg, B, R, rad; const float cav = AIR_C / (2 * d.depth * 0.0254f);
        auto surf = [&](float sm, float k) { return sm + 2 * AIR_RHO / k * 0.85f; };   // each head drags a layer of air along
        float k01 = 2.405f / a, T = sq(TAU * d.tune) * surf(sig, k01) / (k01 * k01), TR = sq(TAU * d.tune * d.resoRatio) * surf(sigR, k01) / (k01 * k01);
        auto eff = [&](int m, float fr) { float ka = TAU * fr / AIR_C * a, lx = logf(0.25f) + (2.0f * m + 2) * logf(ka); for (int i = 1; i <= m; i++) lx -= logf((2.0f * i) * (2.0f * i) * 0.9f); float x = expf(clampf(lx, -40, 40)); return x / (1 + x) + 0.002f; };
        auto add = [&](float fr, float psiB, float psiR, int zk, float an, float e, float loss, float sm) { float s = d.damp * (0.8f + 0.4f * rnd01(rs)) + d.dampF * fr + d.damp2 * sq(fr / 1000) + loss + 412 * e / (2 * sm); f.push_back(fr); sg.push_back(s); B.push_back(psiB); R.push_back(psiR); zi.push_back(zk); ang.push_back(an); rad.push_back(AIR_RHO * AIR_C * sqrtf(e * S * t.n2[zk] / (4 * PI)) * powf(fr / 500, d.tilt)); };
        for (int k = 0; k < cnt; k++) {
            float kk = z[k].j / a, fb = sqrtf(T * kk * kk / surf(sig, kk)) / TAU, fr = sqrtf(TR * kk * kk / surf(sigR, kk)) / TAU, mb = surf(sig, kk) * S * t.n2[k], mr = surf(sigR, kk) * S * t.n2[k];
            if (z[k].m == 0 && d.skin > 0) add(fb, 1 / sqrtf(mb), 0, k, 0, eff(0, fb), 0, sig);
            else if (z[k].m == 0) {   // the air between the heads ties their symmetric modes together
                float I = S * t.i0[k], kp = kap / (1 + sq(fb / cav)), A = sq(TAU * fb) + kp * I * I / mb, C = sq(TAU * fr) + kp * I * I / mr, O = -kp * I * I / sqrtf(mb * mr), av = (A + C) / 2, df = sqrtf(sq((A - C) / 2) + O * O);
                for (int j = 0; j < 2; j++) { float l = j ? av + df : av - df, x = O, y = l - A, n = sqrtf(x * x + y * y); if (n < 1e-6f) { x = 1; y = 0; n = 1; } x /= n; y /= n; float ff = sqrtf(tmax(l, 1.0f)) / TAU, vol = fabsf(x / sqrtf(mb) - y / sqrtf(mr)) / (fabsf(x) / sqrtf(mb) + fabsf(y) / sqrtf(mr) + 1e-9f); float far_ = 0.12f + 0.88f * vol * vol; add(ff, x / sqrtf(mb), y / sqrtf(mr), k, 0, eff(0, ff) * far_, 0, sig); rad.back() *= sqrtf((0.8f + 0.2f * vol * vol) / far_); }   // up close the struck head is heard more than the pair
            } else for (int p = 0; p < 2; p++) { float sp = 1 + (p ? 1 : -1) * 0.004f * (0.4f + rnd01(rs)), an = p * PI / (2 * z[k].m) + rnd01(rs) * 0.3f; add(fb * sp, 1 / sqrtf(mb), 0, k, an, eff(z[k].m, fb), 0, sig); if (d.wire > 0 && z[k].j < 34) add(fr * sp * 1.003f, 0, 1 / sqrtf(mr), k, an + 0.4f, eff(z[k].m, fr) * 0.8f, 6, sigR); }
        }
        // sound comes from the skin's acceleration, not its speed: at a mode's own pitch the two agree, below it the sound falls away twice as fast. chunk() does the other half
        nMem = (int)f.size(); static const float SH[7] = { 2.3f, 3.9f, 6.1f, 8.7f, 12.3f, 17.1f, 23.0f }; int extra = 14; b.init(nMem + extra, d.wire > 0 ? 8 : 0); pb.assign(b.n, 0); pr.assign(b.n, 0);
        for (int k = 0; k < nMem; k++) { b.setMode(k, f[k] * (1 + 0.002f * rndG(me)), sg[k]); pb[k] = B[k]; pr[k] = R[k]; b.rad[k] = rad[k] * (B[k] != 0 ? B[k] : R[k] * 0.8f); }
        // hickory stick (or felt beater) and shell: short, quiet, but it is what makes the edge of the hit
        for (int k = 0; k < extra; k++) { bool stick = k < 7; float fr = stick ? 190 * SH[k] * (d.kick ? 0.5f : 1) : 420 * 14 / d.dia * powf((float)(k - 5), 1.25f) * (1 + 0.05f * rndG(rs)); b.setMode(nMem + k, fr, stick ? 90 + fr * 0.10f : 25 + fr * 0.03f); wsk.push_back((stick ? 1 / sqrtf(0.03f) : 1 / sqrtf(2.5f))); b.rad[nMem + k] = AIR_RHO * AIR_C * sqrtf((stick ? 0.0009f : 0.06f) / (4 * PI) * tmin(1.0f, sq(fr / 4000) + 0.02f)) * wsk[k] * d.click * (stick ? (d.skin > 0 ? 0.0f : 0.8f) : 0.5f); }
        for (int k = 0; k < b.n; k++) b.rad[k] /= b.w[k];
        if (d.wire > 0) for (int p = 0; p < 8; p++) { float x = -0.82f + 1.64f * (p + 0.5f) / 8, r = fabsf(x), th = x < 0 ? PI : 0; for (int k = 0; k < nMem; k++) { if (pr[k] == 0) continue; float ph = pr[k] * radAt(t, zi[k], r) * cosf(z[zi[k]].m * th + ang[k]); b.pd[p][k] = ph / b.w[k]; b.pi[p][k] = ph * TS; give[p] += ph * ph * TS * TS; } wu[p][0] = wu[p][1] = 0; }
        bendK = 5.0e9f * 0.00025f / 0.7f / (4 * T * T * S) * 0.1f; whp.hp(d.wcut > 0 ? d.wcut : 3600, 0.6f); wl.set(5500); wtop.bp(3200, 0.45f);   /* a coil a couple of millimetres thick throws sound out best in the middle: it is too thin for the lows and too limp for the very top */ rs = me;
        { float top = 0; for (float x : f) top = tmax(top, x); top = clampf(top * 0.8f, 400, 6000); fz0.hp(top, 0.7f); fz1.lp(clampf(top * 6, 6000, 16000), 0.6f); fzR = expf(-d.fzdec * TS); }
    }
    float mute = 0, wasV = 0, fzE = 0, fzF = 0, fzR = 0; Biquad fz0, fz1;
    void ev(const Ev& e) override {
        if (e.type == EV_PANIC) { b.clear(); hit.n = 0; fzE = wasV = 0; memset(wu, 0, sizeof wu); memset(wv, 0, sizeof wv); return; } if (e.type != EV_ON) return; float v = clampf(e.b, 0.02f, 1); int kind = (int)e.a;   // 0 normal, 1 rimshot, 2 side stick; by hand: 0 open tone, 3 slap, 4 muted
        const bool hand = d.skin > 0, slap = kind == 3; mute = kind == 4 ? 34.0f : 0; if (kind >= 3) kind = 0;
        const RadTab& t = memTab(); const auto& z = besselZeros(); float r = clampf(d.r0 + 0.045f * rndG(rs), 0, 0.93f), th = 0.7f + 0.25f * rndG(rs); if (kind == 2) r = 0.9f; if (slap) r = 0.84f; std::vector<float> g(b.n, 0.0f); float hd = kind == 2 ? 0.05f : 1; const float patch = (d.kick ? 0.032f : hand ? (slap ? 0.010f : 0.026f) : 0.005f) / (d.dia * 0.0127f);   // the beater or tip covers an area, so it can't excite waves shorter than itself
        for (int k = 0; k < nMem; k++) { float ph = pb[k] == 0 ? 0 : pb[k] * radAt(t, zi[k], r) * cosf(z[zi[k]].m * th + ang[k]) * hd * expf(-sq(z[zi[k]].j * patch) * 0.25f); b.strike[k] = ph * TS; g[k] = ph * ph; } for (int k = nMem; k < nMem + 14; k++) { bool stick = k < nMem + 7; float w = wsk[k - nMem] * (0.8f + 0.4f * rnd01(rs)) * (stick ? 1 : kind ? 9.0f : 0.6f) * (kind == 2 && stick ? 2.2f : 1); b.strike[k] = w * TS; g[k] = sq(w) * (stick ? 0.1f : 1); }
        Tip tp = { d.tipM, d.tipK * d.hard * powf(v / 0.7f, d.kick ? 0.6f : 0.9f) * (1 + 0.1f * rndG(rs)) * (kind ? 6 : slap ? 12 : 1), d.tipP, -0.05f }; if (slap) tp.M *= 0.35f; float v0 = d.v0 * (0.06f + 0.94f * powf(v, 1.6f)) * (1 + 0.03f * rndG(rs)); hit.n = contactSolve(b.w.data(), b.sig.data(), g.data(), b.n, tp, v0, hit.F, 1024, d.wire > 0 ? 4 : 2); hit.p = 0; idle = 0;
    }
    bool chunk(float* const* o, int N) override {
        clock += N; if (idle > 60) return false; const bool wires = d.wire > 0; const float mw = 0.0011f; const float w1 = sq(TAU * 110), /* a strand's own pull is slower than the head, so the head throws it off even when struck softly */ Kc = mw * sq(TAU * 5200); static const float TW[8] = { 0.9f, 0.02f, 0.35f, 0.0004f, 1.3f, 0.004f, 0.6f, 0.10f };   // no strainer pulls every strand equally: the loose ones already buzz under a ghost note, the tight ones need a real hit
        float pre[8]; for (int p = 0; p < 8; p++) pre[p] = d.pre * TW[p];
        float e = 0; for (int k = 0; k < nMem; k++) if (pb[k] != 0) e += b.s[k] * b.s[k]; b.retune(tmin(0.06f, e * bendK), mute);   // a hard hit stretches the head and the note starts sharp
        float pk = 0; for (int i = 0; i < N; i++) {
            float F = hit.next(), vel = b.step(F, Fw, D), y = (vel - wasV) * SR; wasV = vel; if (wires) { float bz = 0; for (int p = 0; p < 8; p++) { // each wire bundle is pulled against the head, thrown off, and lands again
                // solved at the end of the step, where the push has already moved both sides: a landing can only lose energy, never gain it
                const float tr = (3.0e-5f + 3.0e-5f * d.wloss) * SR, was = wu[p][1] - wu[p][0], vf = (wv[p][0] - w1 * (wu[p][0] + pre[p]) * TS) / (1 + 60 * d.wloss * TS), free = 2 * D[p] - wu[p][1] - (wu[p][0] + vf * TS), C = give[p] * 1.5f + TS * TS / mw;
                const float f = free > 0 ? tmax(0.0f, Kc * ((1 + tr) * free - tr * was) / (1 + Kc * C * (1 + tr))) : 0; wu[p][1] = D[p]; wv[p][0] = vf + f / mw * TS; wu[p][0] += wv[p][0] * TS; Fw[p] = -f; bz += f * (0.8f + 0.05f * p) * ((p & 1) ? 1.0f : -1.0f); }
                y += wl.lp(wtop.run(whp.run(bz))) * 0.60f * d.wire; }
            if (d.fizz > 0) {   // the crowd of modes above the simulated ones: each push or release of the tip feeds it, the head's losses drain it
                fzE = (fzE + fabsf(F - fzF)) * fzR; fzF = F; if (fzE > 1e-5f) y += fz1.run(fz0.run(rndS(rs))) * fzE * d.fizz * 0.02f; }
            o[0][i] = y * d.gain; pk = tmax(pk, fabsf(y)); }
        if (hit.busy() || pk > 3e-6f) idle = 0; else idle++; return true;
    }
};

// ---- cymbals: a thin dished bronze plate. Bending modes follow (m,n); curvature lifts the ones that must stretch the metal. Cubic
// springs at a few points stand in for the stretching force of a real plate, which is what turns a hit into a rising wash.
struct Plate {
    ProbeBank b; int nm = 0; std::vector<float> rtab, ang; std::vector<int> mm; float mass = 0, a = 0; float nlK = 0;
    float shape(int k, float r, float th) const { float x = clampf(r, 0, 1) * (PG - 1); int i = tmin((int)x, PG - 2); return lerpf(rtab[k * PG + i], rtab[k * PG + i + 1], x - i) * cosf(mm[k] * th + ang[k]); }
    void init(float diaIn, float hmm, float curveR, float loss, float lossF, float tilt, float nl, int probes, bool edge, float fmax, u32& me, float fcMul) {   u32 rs = seedOf(4242, (u32)(diaIn * 100 + hmm * 7));   /* one design; copies differ a little */ // fcMul: hammering and lathing move the pitch above which the plate throws sound out well
        const float E = 1.1e11f, rho = 8700, h = hmm * 1e-3f; a = diaIn * 0.0254f / 2; float S = PI * a * a; mass = rho * h * S; const float D = sqrtf(E * h * h / (12 * rho * 0.88f)) / (TAU * a * a), fR = sqrtf(E / rho) / (TAU * curveR) * 0.45f, fc = fcMul * AIR_C * AIR_C / (1.8f * h * 3700); struct Q { int m, n; float ka, f; }; std::vector<Q> q;
        for (int m = 2; m < 58; m++) { float ka = 1.12f * m + 0.1f; Q x = { m, 0, ka, ka * ka * D }; if (x.f < fmax) q.push_back(x); } for (auto& z : besselZeros()) { float ka = z.j + 0.7f; float f = sqrtf(sq(ka * ka * D) + sq(fR * (0.25f + 0.75f * rnd01(rs)) * tmin(1.0f, 3.0f / (z.m + 1)))); if (f < fmax) { Q x = { z.m, z.n, ka, f }; q.push_back(x); } }
        std::sort(q.begin(), q.end(), [](const Q& x, const Q& y) { return x.f < y.f; }); if (q.size() > 840) q.resize(840); std::vector<Q> all; for (auto& x : q) { all.push_back(x); if (x.m) { all.push_back(x); } }
        nm = (int)all.size(); b.init(nm, probes); rtab.resize(nm * PG); mm.resize(b.n, 0); ang.resize(b.n, 0); std::vector<float> n2(nm);
        for (int k = 0; k < nm; k++) { const Q& x = all[k]; bool second = k && all[k - 1].f == x.f && all[k - 1].m == x.m && all[k - 1].n == x.n; mm[k] = x.m; if (second) { memcpy(&rtab[k * PG], &rtab[(k - 1) * PG], PG * 4); n2[k] = n2[k - 1]; ang[k] = ang[k - 1] + PI / (2 * x.m); }
            else { double s = 0; for (int i = 0; i < PG; i++) { float r = i / (PG - 1.0f), v = x.n ? (float)_jn(x.m, x.ka * r) + 0.5f * (float)fabs(_jn(x.m, x.ka)) * expf(-(1 - r) * x.ka) : powf(r, (float)x.m); rtab[k * PG + i] = v; s += v * v * r * (i == PG - 1 ? 0.5 : 1); } n2[k] = (float)(2 * s / (PG - 1)) * (x.m ? 0.5f : 1); ang[k] = rnd01(rs) * TAU; }
            float f = x.f * (1 + 0.010f * rndG(rs) + 0.002f * rndG(me)) * (second ? 1.004f : 1); float kac = TAU * f * a / AIR_C, ef = (0.012f + tmin(1.0f, powf(f / fc, 2.6f))) / (1 + powf(1.3f / kac, 4.0f)) / (1 + powf(x.m / (kac * 1.2f), 2.0f * tmin(x.m, 3)));   // lobes smaller than the wavelength cancel each other out
 float psi = 1 / sqrtf(mass * n2[k]); float s = (0.35f + 1.3f * powf(f / 5000, 1.0f) * lossF) * loss + AIR_RHO * AIR_C * ef / (rho * h) * 0.5f + (x.n && x.m < 2 ? 16.0f : 0.15f); b.setMode(k, f, s);   // the felt on the stand holds every shape that moves the middle
 b.rad[k] = AIR_RHO * AIR_C * sqrtf(ef * S * n2[k] / (4 * PI)) * psi * powf(f / 4000, tilt) * (rnd01(rs) < 0.5f ? 1.0f : -1.0f); b.sig[k] = s; b.strike[k] = psi; }
        psi.assign(b.strike.begin(), b.strike.end());
        for (int p = 0; p < probes; p++) { float r = edge ? 0.965f : 0.35f + 0.6f * rnd01(rs), th = edge ? TAU * (p + 0.3f * rnd01(rs)) / probes : rnd01(rs) * TAU; for (int k = 0; k < nm; k++) { float ph = psi[k] * shape(k, r, th); b.pd[p][k] = ph / b.w[k]; b.pi[p][k] = ph * TS; } }
        nlK = nl * E * h / (a * a) * 3.0f;
    }
    std::vector<float> psi;
    int strike(float r, float th, Tip t, float v0, HitForce& hf) { std::vector<float> g(b.n, 0.0f); for (int k = 0; k < nm; k++) { float ph = psi[k] * shape(k, r, th); b.strike[k] = ph * TS; g[k] = ph * ph; } hf.n = contactSolve(b.w.data(), b.sig.data(), g.data(), b.n, t, v0, hf.F, 1024, 8); hf.p = 0;   /* wood on bronze is stiff and the plate has modes up to 18 kHz: coarser steps rattle on their own */ return hf.n; }
};
struct Cymbal : Part {
    Plate p; HitForce hit; float D[8] = {}, F[8] = {}, gain, hard, baseR; int idle = 1000; bool choke = false; int slow = 0; bool ride; OnePole dcx;
    Cymbal(bool isRide, float dia, u32 seed, const Mat& m) : ride(isRide) { rs = seedOf(seed, isRide ? 71 : 72 + (u32)dia); int o = isRide ? RD_THICK - CR_THICK : 0; p.init(dia, m[CR_THICK + o], isRide ? 1.3f : 0.95f, m[CR_LOSS + o], m[CR_LOSSF + o], m[CR_TILT + o], m[CR_NL + o], 6, false, 18000, rs, m[CR_FC + o]); gain = m[CR_GAIN + o]; hard = m[CR_HARD + o]; baseR = isRide ? 0.68f : 0.94f; dcx.set(60); }
    void ev(const Ev& e) override { if (e.type == EV_PANIC) { p.b.clear(); hit.n = 0; return; } if (e.type == EV_OFF) return; if (e.type != EV_ON) return; int kind = (int)e.a; float v = clampf(e.b, 0.02f, 1), r = kind == 1 ? 0.2f : baseR; Tip t = { ride && kind == 0 ? 0.006f : 0.012f, (ride ? 1.5e8f : 1.0e8f) * hard * powf(v / 0.7f, 0.8f), 1.5f, -0.05f }; idle = 0; p.b.retune(0, 0); p.strike(clampf(r + 0.02f * rndG(rs), 0.1f, 0.99f), rnd01(rs) * TAU, t, (ride ? 3.5f : 5.0f) * (0.08f + 0.92f * powf(v, 1.5f)), hit); }
    bool chunk(float* const* o, int N) override {
        if (idle > 200) return false; float pk = 0; for (int i = 0; i < N; i++) { float y = p.b.step(hit.next(), F, D); for (int k = 0; k < 6; k++) { float u = D[k]; F[k] = -clampf(p.nlK * u * u * u, -60.0f, 60.0f); } y = dcx.hp(y) * gain; o[0][i] = y; pk = tmax(pk, fabsf(y)); } if (hit.busy() || pk > 4e-6f) idle = 0; else idle++; return true;
    }
};
// ---- hi-hat: two plates; closing them is a matter of moving one onto the other. Chick, tight tick, half-open sizzle and open ring
// are all the same contact at eight points round the edge.
struct Hat : Part {
    Plate top, bot; HitForce hit; float Dt[8] = {}, Db[8] = {}, Ft[8] = {}, Fb[8] = {}, gapN[8], gap = 0, want = 0, gain, hard, pd[8] = {}; int idle = 1000; OnePole dcx; float press = 0, choke = 14, Kt = 2.2e5f;
    Hat(u32 seed, const Mat& m) { rs = seedOf(seed, 73); top.init(14, m[HH_THICK], 0.9f, m[HH_LOSS], m[HH_LOSSF], m[HH_TILT], m[HH_NL], 8, true, 17500, rs, m[HH_FC]); choke = m[HH_CHOKE]; Kt = m[HH_K]; bot.init(14, m[HH_THICK] * 1.25f, 0.85f, m[HH_LOSS] * 1.1f, m[HH_LOSSF], m[HH_TILT], 0, 8, true, 17500, rs, m[HH_FC]); gain = m[HH_GAIN]; hard = m[HH_HARD]; for (float& g : gapN) g = 0.00006f * (0.2f + rnd01(rs)); gap = want = -0.00002f; dcx.set(120); }
    void ev(const Ev& e) override { if (e.type == EV_PANIC) { top.b.clear(); bot.b.clear(); hit.n = 0; return; } if (e.type != EV_ON) return; int kind = (int)e.a; float v = clampf(e.b, 0.02f, 1); idle = 0;   // 0 closed, 1 open, 2 pedal, 3 half open
        want = kind == 1 ? 0.0045f : kind == 3 ? 0.00025f : -0.00002f; if (kind == 1 || kind == 3) gap = tmax(gap, want); if (kind == 2) { gap = tmax(gap, 0.0035f); press = 0.25f + 0.9f * v; return; } press = 1; if (kind == 0) gap = tmin(gap, 0.0004f); Tip t = { 0.008f, 1.0e8f * hard * powf(v / 0.7f, 0.8f), 1.5f, -0.05f }; top.strike(clampf((kind ? 0.97f : 0.80f) + 0.03f * rndG(rs), 0.3f, 0.99f), rnd01(rs) * TAU, t, 3.6f * (0.07f + 0.93f * powf(v, 1.5f)), hit); }
    bool chunk(float* const* o, int N) override {
        if (idle > 120) return false; float cl = gap < 0.0002f ? 1.0f - clampf(gap / 0.0002f, 0, 1) : 0; top.b.retune(0, choke * cl); bot.b.retune(0, choke * cl); const float K = Kt; float pk = 0;
        for (int i = 0; i < N; i++) { float sp = 0.32f * press; if (gap > want) gap = tmax(want, gap - sp * TS); else gap = tmin(want, gap + 0.6f * TS); float yt = top.b.step(hit.next(), Ft, Dt), yb = bot.b.step(0, Fb, Db);
            for (int k = 0; k < 8; k++) { float pen = Db[k] - Dt[k] - (gap + gapN[k]), f = 0; if (pen > 0) { float dv = (pen - pd[k]) * SR; f = K * pen * clampf(1 + 0.6f * dv, 0.1f, 2); f = tmin(f, 40.0f); } pd[k] = pen; float u = Dt[k]; Ft[k] = f - clampf(top.nlK * u * u * u, -30.0f, 30.0f); Fb[k] = -f; } float y = dcx.hp(yt + yb * 0.7f) * gain; o[0][i] = y; pk = tmax(pk, fabsf(y)); }
        if (hit.busy() || pk > 4e-6f || gap != want) idle = 0; else idle++; return true;
    }
};
