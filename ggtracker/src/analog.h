// analog.h - the melodic trap voices, included inside Voice::render's switch in voice.h.
// What they share: every note gets its own small errors (var[], rolled when it starts), pitch wanders by a few cents while it
// rings (wob), filters are never quite still, and everything passes a soft saturation that rounds it off instead of clipping it.
        case K_ANA: {
            // two oscillators and a sub into a saturating four-pole ladder. With width there are two ladders, one leaning to each oscillator
            const float ak = 1 - expf(-DT * 1.35f / tmax(p.a * oct(k[1], 6) * (1 + 0.07f * var[5]), 0.001f)), dk = ek(p.d * oct(k[2], 3) * (1 + 0.06f * var[1])), rk = ek(tmax(p.r * oct(k[3], 4) * (1 + 0.08f * var[3]), 0.006f)), res = bend01(p.res, k[5]), kf = 3.85f * res;
            const int w1 = (int)q[0], w2 = (int)q[1]; const float mix2 = bend01(q[2], k[6]), pw0 = q[6] + (k[6] - 0.5f) * 0.5f, pwm = q[7] * 2 * k[8], det = k[7] < 0.02f ? 0 : q[4] * oct(k[7], 1.6f) + tmax(0.0f, k[7] - 0.5f) * 16, sub = q[5], lfoO = q[9] * 2 * k[8] + tmax(0.0f, k[8] - 0.5f) * 0.8f;
            const float dr = q[12] * oct(k[9], 2), dra = q[14] * 2 * k[10] + tmax(0.0f, k[10] - 0.5f) * 5, wd = bend01(q[13], k[11]), track = powf(F / 220, 0.45f), fd = p.fd * oct(k[2], 2), fa = q[18], fs = q[19], norm = 0.85f / sqrtf(1 + mix2 * mix2 + sub * sub * 0.7f), in_ = dr * (1 + 0.40f * kf), out_ = 1.25f / powf(tmax(dr, 0.4f), 0.75f); const bool two = q[17] > 0;
            const SvfC hc = svfc(tmax(q[16], 12.0f), 0.35f); st = wd > 0.001f; const float pan = var[2] * 0.35f * wd; float i1 = 0, i2 = 0, pw = 0.5f, G = 0;
            for (int i = 0; i < n; i++) {
                if ((i & 15) == 0) {
                    const float vib = q[11] * clampf(t * 2.2f - 0.35f, 0, 1) * sinf(TAU * (5.2f + 0.3f * var[1]) * t), fb = F * exp2f((vib + wob(dra)) / 1200 + q[15] * expf(-t * 24) / 12) * DT;
                    i1 = tmin(fb * exp2f(-det * 0.5f / 1200), 0.4f); i2 = tmin(fb * exp2f(q[3] / 12 + (det * 0.5f + dra * (1.6f * var[4] + 1.2f * sinf(TAU * 0.43f * t + 5 * var[0]))) / 1200), 0.4f);
                    const float fe = t < fa ? t / fa : fs + (1 - fs) * expf(-(t - fa) / fd), lf = 0.72f * sinf(TAU * q[10] * t + 3 * var[1]) + 0.28f * sinf(TAU * q[10] * 2.37f * t + 3 * var[3]);
                    pw = clampf(pw0 + pwm * 0.4f * sinf(TAU * (q[10] * 1.27f + 0.05f) * t + 3 * var[0]), 0.07f, 0.93f);
                    const float g = tanf(PI * clampf(p.cut * 1.4f * oct(k[4], 4) * track * exp2f(p.fe * fe * (0.4f + 0.6f * vel) + lfoO * lf + 0.07f * var[4]), 20, SR * 0.4f) * DT); G = g / (1 + g);
                }
                ph[0] += i1; if (ph[0] >= 1) ph[0] -= 1; float a = osc(w1, ph[0], i1, pw), b = 0, s = 0; if (mix2 > 0.001f) { ph[1] += i2; if (ph[1] >= 1) ph[1] -= 1; b = osc(w2, ph[1], i2, pw) * mix2; }
                if (sub > 0) { const float is = i1 * 0.5f; ph[2] += is; if (ph[2] >= 1) ph[2] -= 1; s = (0.75f * fsin(ph[2]) + 0.25f * osc(1, ph[2], is, 0.5f)) * sub; } if (q[8] > 0) s += noise() * q[8];
                const float e = aenv(ak, dk, p.s, rk), ge = e * out_; float l = ladder(x, (a + b * (1 - wd) + s) * norm * in_, G, kf, two), r = 0; if (q[16] > 0) { f[0].run(l, hc); l = f[0].hp(l, hc); } l = sat(l * ge);
                if (st) { r = ladder(x + 4, (a * (1 - wd) + b + s) * norm * in_, G * (1 + 0.02f * var[5]), kf, two); if (q[16] > 0) { f[1].run(r, hc); r = f[1].hp(r, hc); } r = sat(r * ge); }
                bl[i] = l * (1 - pan); br[i] = r * (1 + pan); t += DT;
            } } break;
        case K_EP: {
            // a struck tine or reed: a sine bent by a second one, a short high ping, then a pickup that's closer on one side than on the other,
            // so a hard hit barks and a soft one is nearly pure. With the right ratios it's also the FM pianos and the glass bells
            const float dec = p.d * oct(k[2], 2.5f) * powf(261 / F, 0.3f) * (1 + 0.06f * var[1]), at = tmax(p.a * oct(k[1], 6) + tmax(0.0f, k[1] - 0.5f) * 0.3f, 0.001f), rk = ek(tmax(p.r * oct(k[3], 4), 0.008f)), dr = q[7] * oct(k[5], 2), pk = q[6] * tmin(1.5f, 2 * k[5]) / tmax(1.0f, dr * 0.5f), hi = clampf(2800 / F, 0.2f, 1), idx = q[1] * oct(k[6], 2) * hi * (0.35f + 0.65f * vel) / TAU * (1 + 0.08f * var[3]), tn = q[4] * 2 * k[7] * tmin(1.0f, 6000 / (F * tmax(q[3], 1.0f)));
            const float tr = tmin(q[8] * 2 * k[8] + tmax(0.0f, k[8] - 0.5f) * 0.5f, 0.95f), det = k[9] < 0.02f ? 0 : q[10] * oct(k[9], 1.6f) + tmax(0.0f, k[9] - 0.5f) * 14, dra = q[13] * 2 * k[10] + tmax(0.0f, k[10] - 0.5f) * 5, wd = bend01(q[12], k[11]), it = q[2] * oct(k[2], 1.5f), base = sat(pk * dr), norm = 1.1f / tmax(sat(dr), 0.35f);
            const int nc = det > 0.01f ? 2 : 1; const SvfC lc = svfc(p.cut * oct(k[4], 3) * powf(F / 440, 0.35f) * exp2f(p.fe * expf(-t / tmax(p.fd, 0.01f)) * vel), 0.15f + p.res), hc = svfc(35, 0.3f), nf = svfc(900, 0.2f); st = true; if (t == 0) env = 1; float inc[2] = {};
            for (int i = 0; i < n; i++) {
                if ((i & 15) == 0) { const float w = wob(dra); for (int c2 = 0; c2 < nc; c2++) inc[c2] = F * exp2f((w + (nc > 1 ? (c2 ? 0.5f : -0.5f) * det : 0)) / 1200) * DT; }
                const float e = 0.38f * expf(-t / (dec * 0.22f)) + 0.62f * expf(-t / dec), ie = q[14] + (1 - q[14]) * expf(-t / it), te = tn * expf(-t / q[5]), ge = e * tmin(1.0f, t / at); float o[2]; f[4].run(noise(), nf); const float kn = f[4].lp * q[11] * expf(-t * 150);
                for (int c2 = 0; c2 < nc; c2++) {
                    float* P_ = ph + c2 * 3; P_[0] = fract(P_[0] + inc[c2]); P_[1] = fract(P_[1] + inc[c2] * q[0]); P_[2] = fract(P_[2] + inc[c2] * q[3]);
                    float y = (fsin(fract(P_[0] + idx * ie * fsin(P_[1]) + 4)) + te * fsin(P_[2])) * ge + kn; y = (sat((y + pk) * dr) - base) * norm; f[c2].run(y, lc); y = f[c2].lp; f[2 + c2].run(y, hc); o[c2] = f[2 + c2].hp(y, hc);
                }
                if (nc < 2) o[1] = o[0]; if (t >= gate) { env -= env * rk; if (env < 2e-4f) live = false; } const float m = (o[0] + o[1]) * 0.5f, d = (o[0] - o[1]) * 0.5f * (0.3f + 1.2f * wd), lf = sinf(TAU * q[9] * t + var[2]) * 0.5f, side = q[15] > 0 ? 1.0f : -1.0f;
                bl[i] = (m + d) * env * (1 - tr * (0.5f + lf)) * (1 - 0.2f * wd * var[4]); br[i] = (m - d) * env * (1 - tr * (0.5f + lf * side)) * (1 + 0.2f * wd * var[4]); t += DT;
            }
            if (t > at + dec * 9) live = false; } break;
        case K_STRUCK: {
            // pianos, bars, tines and combs: two banks of ringing partials a few cents apart, a soft hammer and a body. Reversed ones
            // grow for as long as the note is held and stop there
            const PartTab& T = PARTS[(int)q[0]]; const float dec = p.d * oct(k[2], 2.5f) * powf(261 / F, 0.35f) * (1 + 0.06f * var[1]), rk = ek(tmax(p.r * oct(k[3], 4), 0.006f)), det = k[7] < 0.02f ? 0 : q[3] * oct(k[7], 1.6f) + tmax(0.0f, k[7] - 0.5f) * 14, wd = bend01(q[6], k[11]), dra = q[7] * 2 * k[10] + tmax(0.0f, k[10] - 0.5f) * 5; const bool rev = q[8] > 0; const float turn = rev ? tmax(gate, 0.2f) : 0; const int nb = NPART;
            if (np < 0) {
                np = 0; env = 1; const bool str = q[0] == 0 || q[0] == 8;
                for (int j = 0; j < NPART && T.ratio[j] > 0; j++) {
                    float r = T.ratio[j]; if (str) r *= sqrtf(1 + 0.00035f * r * r); r = powf(r, 1 + (k[6] - 0.5f) * 0.6f); if (F * r > 15000) continue; float a = T.amp[j] * powf(r, -q[4]) * (j ? 0.3f + 0.7f * vel : 1) * (1 + 0.12f * (rnd01(rng) - 0.5f)); if (rev) a *= expf(-turn / (dec * T.dec[j]));
                    px[np] = r; pd[np] = T.dec[j]; ay[np] = a; ay[nb + np] = a; np++;
                }
            }
            const float w = wob(dra); const bool grow = rev && t < turn; for (int j = 0; j < np; j++) for (int b = 0; b < 2; b++) { const float th = TAU * F * px[j] * exp2f((w + (b ? 0.5f : -0.5f) * det) / 1200) * DT, g = expf((grow ? DT : -DT) / (dec * pd[j])); ac[b * nb + j] = cosf(th) * g; as[b * nb + j] = sinf(th) * g; }
            const float dr = q[5] * oct(k[9], 2), norm = 1.1f / tmax(sat(dr), 0.35f), sh = tmin(0.8f, q[9] * 2 * k[8] + tmax(0.0f, k[8] - 0.5f) * 0.6f), hn = rev ? 0 : q[1] * 2 * k[5], at = tmax(p.a * oct(k[1], 6) + tmax(0.0f, k[1] - 0.5f) * 0.2f, 0.0006f), stopAt = rev ? turn : gate;
            const SvfC nf = svfc(q[2], 0.3f), bc = svfc(tmax(q[10], 40.0f), 0.55f), lc = svfc(p.cut * oct(k[4], 3) * powf(F / 440, 0.3f) * exp2f(p.fe * expf(-t / tmax(p.fd, 0.01f)) * vel), 0.15f + p.res); st = true;
            for (int i = 0; i < n; i++) {
                float o[2] = { 0, 0 }; for (int b = 0; b < 2; b++) for (int j = 0; j < np; j++) { const int z = b * nb + j; const float a = ax[z] * ac[z] + ay[z] * as[z], c2 = ay[z] * ac[z] - ax[z] * as[z]; ax[z] = a; ay[z] = c2; o[b] += a; }
                f[0].run(noise(), nf); const float h = f[0].bp * hn * expf(-t * 95); float m = (o[0] + o[1]) * 0.36f, d = (o[0] - o[1]) * 0.36f * wd; f[1].run(m + h, bc); m += f[1].bp * bc.k * q[11] + h; const float g = tmin(1.0f, t / at) * (1 - sh * (0.5f + 0.5f * sinf(TAU * 5.1f * t + var[0])));
                float l = sat((m + d) * dr) * norm, r = sat((m - d) * dr) * norm; f[2].run(l, lc); f[3].run(r, lc); if (t >= stopAt) { env -= env * rk; if (env < 2e-4f) live = false; } bl[i] = f[2].lp * env * g; br[i] = f[3].lp * env * g; t += DT;
            }
            float sum = 0; for (int j = 0; j < np; j++) sum += ax[j] * ax[j] + ay[j] * ay[j]; if (!grow && sum * env * env < 1e-8f && t > 0.05f) live = false; } break;
        case K_STRING: {
            // a plucked string whose pitch starts a touch sharp and drifts, a wooden body, the thump of the palm, and a second pickup for width
            const int N = 2400;
            if (np < 0) {
                np = 0; memset(ks, 0, sizeof ks); const float soft = clampf(bend01(q[1], 1 - k[1]), 0, 0.97f), spot = clampf(q[5] * oct(k[6], 1.5f) * (1 + 0.15f * var[1]), 0.03f, 0.5f); const int len = (int)clampf(SR / tmax(F, 24.0f), 4, (float)N - 8) + 1; float a = 0, a2 = 0, mean = 0, pk = 1e-4f; static thread_local float e[2400];
                for (int i = 0; i < len; i++) { a += (noise() - a) * (1 - soft * 0.9f); a2 += (a - a2) * (1 - soft * 0.7f); e[i] = a2; mean += a2 / len; } const int off = tmax(1, (int)(len * spot)); for (int i = 0; i < len; i++) { ks[i] = e[i] - e[(i + off) % len]; pk = tmax(pk, fabsf(ks[i])); } for (int i = 0; i < len; i++) ks[i] *= 0.8f / pk; ksW = len; env = 1;
            }
            const float dra = q[10] * 2 * k[10] + tmax(0.0f, k[10] - 0.5f) * 5, vib = q[7] * 2 * k[9] + tmax(0.0f, k[9] - 0.5f) * 40, Fn = F * exp2f((wob(dra) + 9 * vel * expf(-t * 9) + vib * clampf(t * 3 - 0.4f, 0, 1) * sinf(TAU * 4.7f * t)) / 1200), ring = q[2] * oct(k[2], 2.5f), g = powf(0.001f, 1 / (ring * F)), bright = bend01(q[0], tmin(1.0f, k[4])), b = 0.5f * (1 - bright) + 0.02f, rk = ek(tmax(p.r * oct(k[3], 4), 0.006f));
            const float L1 = clampf(SR / tmax(Fn, 24.0f) - b, 3, (float)N - 4), dr = q[6] * oct(k[8], 2), norm = 1.1f / tmax(sat(dr), 0.35f), th = q[8] * 2 * k[7], wd = bend01(q[9], k[11]); if (ksL == 0) ksL = L1; const float dL = (L1 - ksL) / n; const SvfC bc = svfc(q[3], 0.45f), lc = svfc(p.cut * oct(k[4], 3), 0.15f + p.res), nf = svfc(260, 0.3f); st = true;
            for (int i = 0; i < n; i++) {
                auto rd = [&](float d) { float rp = ksW - d; if (rp < 0) rp += N; int a = (int)rp; const float fr = rp - a; if (a >= N) a -= N; int a1 = a + 1; if (a1 >= N) a1 = 0; return ks[a] + (ks[a1] - ks[a]) * fr; };
                ksL += dL; const float y = rd(ksL), y2 = rd(tmax(2.0f, ksL * 0.71f)); x[1] = y * (1 - b) + x[0] * b; x[0] = y; ks[ksW] = x[1] * g; if (++ksW >= N) ksW = 0;
                f[0].run(y, bc); f[3].run(noise(), nf); const float m = y * 0.8f + f[0].bp * q[4] * 2 * k[5] + f[3].lp * th * expf(-t * 70), d = y2 * wd * 0.35f; f[1].run(sat((m + d) * dr) * norm, lc); f[2].run(sat((m - d) * dr) * norm, lc);
                if (t >= gate) { env -= env * rk; if (env < 2e-4f) live = false; } const float up = tmin(1.0f, t / tmax(p.a, 0.0005f)); bl[i] = f[1].lp * env * up; br[i] = f[2].lp * env * up; t += DT;
            }
            if (t > ring * 1.3f) live = false; } break;
        case K_CHOIR: {
            // up to four singers, each with their own vibrato and tuning, through a mouth that slowly changes its vowel
            static const float FV[5][3] = { { 320, 800, 2240 }, { 460, 820, 2500 }, { 760, 1150, 2650 }, { 530, 1850, 2500 }, { 280, 2250, 2950 } }; static const float FA[3] = { 1.0f, 0.55f, 0.25f };
            const float ak = 1 - expf(-DT * 1.35f / tmax(p.a * oct(k[1], 5) * (1 + 0.1f * var[5]), 0.003f)), rk = ek(tmax(p.r * oct(k[3], 4), 0.012f)), dk = ek(p.d), air = q[3] * oct(k[2], 2.5f), size = q[9] * oct(k[9], 0.6f), tone = oct(k[4], 1.5f), dra = q[8] * 2 * k[10] + tmax(0.0f, k[10] - 0.5f) * 5, wd = bend01(q[7], k[11]), spread = q[6] * oct(k[7], 1.6f), vd = q[4] * 2 * k[8]; const int nv = clampi((int)q[5], 1, 4);
            const float mv = 0.5f + 0.5f * sinf(TAU * q[2] * 2 * k[6] * t + 3 * var[0]), vo = clampf(lerpf(q[0], q[1], mv) + (k[5] - 0.5f) * 4, 0, 3.99f); const int v0 = (int)vo; const float vf = vo - v0; SvfC fc[3]; for (int j = 0; j < 3; j++) fc[j] = svfc(tmax(lerpf(FV[v0][j], FV[v0 + 1][j], vf) * size * (1 + 0.03f * var[1]), j == 0 ? F * 0.95f : 0), 0.88f); st = true; float inc[4]; const float w = wob(dra), lpk = 1 - expf(-TAU * p.cut * tone * DT);
            for (int j = 0; j < nv; j++) inc[j] = tmin(0.4f, F * exp2f((w + spread * (nv > 1 ? 2.0f * j / (nv - 1) - 1 : 0) + dra * 1.5f * sinf(TAU * (0.37f + 0.13f * j) * t + j * 2 + var[2]) + vd * clampf(t * 1.6f - 0.2f, 0, 1) * sinf(TAU * (4.8f + 0.35f * j) * t + j * 1.7f)) / 1200) * DT);
            for (int i = 0; i < n; i++) {
                float s[2] = { 0, 0 }; for (int j = 0; j < nv; j++) { ph[j] += inc[j]; if (ph[j] >= 1) ph[j] -= 1; const float y = osc(0, ph[j], inc[j], 0), pn = nv > 1 ? 0.5f + 0.5f * wd * ((j & 1) ? 1.0f : -1.0f) : 0.5f; s[0] += y * (1 - pn); s[1] += y * pn; }
                const float e = aenv(ak, dk, p.s, rk), nz = noise(), nz2 = noise(); float o[2]; for (int c2 = 0; c2 < 2; c2++) { const float y = s[c2] * 1.1f / sqrtf((float)nv) + (nz + (c2 ? nz2 : -nz2) * wd * 0.6f) * air; x[c2] += (y - x[c2]) * lpk; float m = 0; for (int j = 0; j < 3; j++) { Svf& z = f[c2 * 3 + j]; z.run(x[c2], fc[j]); m += z.bp * fc[j].k * 3.0f * FA[j]; } o[c2] = sat((m + x[c2] * 0.06f) * q[10]) / tmax(sat(q[10]), 0.4f); }
                bl[i] = o[0] * e; br[i] = o[1] * e; t += DT;
            } } break;
        case K_GRAIN: {
            // six overlapping grains of a made-up tone, each with its own pitch, place and brightness, rolled again every time it comes round
            static const float GR[5][5] = { { 1, 2, 3, 4, 5 }, { 1, 2, 3, 5, 7 }, { 1, 2, 3, 4, 6 }, { 1, 2.76f, 5.40f, 8.93f, 0.5f }, { 1, 2, 3, 4, 5 } }, GA[5][5] = { { 1, 0.40f, 0.15f, 0.05f, 0 }, { 1, 0.70f, 0.45f, 0.25f, 0.12f }, { 0.45f, 0.80f, 0.70f, 0.20f, 0.10f }, { 1, 0.45f, 0.22f, 0.10f, 0.30f }, { 1, 0.62f, 0.45f, 0.35f, 0.28f } }; const int src = (int)q[0];
            const float ak = 1 - expf(-DT * 1.35f / tmax(p.a * oct(k[1], 5) * (1 + 0.1f * var[5]), 0.003f)), dk = ek(p.d), rk = ek(tmax(p.r * oct(k[3], 4), 0.012f)), gi = DT / tmax(q[1] * oct(k[2], 2), 0.02f), scat = q[2] * oct(k[6], 2) + tmax(0.0f, k[6] - 0.5f) * 30, po = q[3] * 2 * k[7] + tmax(0.0f, k[7] - 0.5f) * 0.5f, pf = q[4] * 2 * k[8] + tmax(0.0f, k[8] - 0.5f) * 0.5f, mo = q[6] * 2 * k[9], dra = q[10] * 2 * k[10] + tmax(0.0f, k[10] - 0.5f) * 5, wd = bend01(q[5], k[11]), dr = q[8], norm = 1 / tmax(sat(dr), 0.35f);
            const SvfC lc = svfc(p.cut * oct(k[4], 4) * powf(F / 440, 0.3f) * exp2f(mo * (0.7f * sinf(TAU * 0.13f * t + 3 * var[0]) + 0.4f * sinf(TAU * 0.31f * t + 3 * var[1])) + p.fe * expf(-t / tmax(p.fd, 0.01f))), bend01(p.res, k[5])); st = true; const float fi = F * exp2f(wob(dra) / 1200) * DT;
            auto roll = [&](float* z) { const float c2 = rnd01(rng); z[1] = rnd01(rng); z[2] = exp2f((rnd01(rng) * 2 - 1) * scat / 1200) * (c2 < po ? 2.0f : c2 < po + pf ? 1.5f : c2 > 1 - q[11] ? 0.5f : 1.0f); z[3] = 0.5f + 0.5f * wd * (rnd01(rng) * 2 - 1); z[4] = 1 - tmin(1.0f, mo) * 0.8f * rnd01(rng); z[5] = rnd01(rng) < q[9] ? 1.0f : 0.0f; };
            if (np < 0) { np = 0; for (int j = 0; j < 6; j++) { roll(gp[j]); gp[j][0] = (j + 0.4f * rnd01(rng)) / 6; } }
            for (int i = 0; i < n; i++) {
                float l = 0, r = 0; for (int j = 0; j < 6; j++) {
                    float* z = gp[j]; z[0] += gi * (1 + 0.05f * j); if (z[0] >= 1) { z[0] -= 1; roll(z); } z[1] += fi * z[2]; if (z[1] > 4096) z[1] -= 4096; const float u = z[0], h = fsin(u * 0.5f), win = z[5] > 0 ? 6.75f * u * u * (1 - u) : h * h;
                    float y = GA[src][0] * fsin(fract(z[1])); for (int m = 1; m < 5; m++) if (GA[src][m] > 0 && F * z[2] * GR[src][m] < 14000) y += GA[src][m] * z[4] * fsin(fract(z[1] * GR[src][m])); y *= win; l += y * (1 - z[3]); r += y * z[3];
                }
                const float nz = noise() * q[7]; f[0].run(sat((l * 0.5f + nz) * dr) * norm, lc); f[1].run(sat((r * 0.5f + nz) * dr) * norm, lc); const float e = aenv(ak, dk, p.s, rk); bl[i] = f[0].lp * e; br[i] = f[1].lp * e; t += DT;
            } } break;
