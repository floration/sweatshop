// band.h - a small band that never plays the same night twice. Walking bass, organ, vibraphone, a guitar with too much spring on it, two
// trumpets, drums, and something that whines. It makes up a tune, plays it, changes it a little, and passes it round. The worse the night
// gets, the more of them play along and the faster they go.
#pragma once
#include "rules.h"

struct Band {
    static const int RATE = 44100;
    // set from the game
    volatile float want = .2f, muffle = 0, tape = 1, anger = 0; // tape: how fast it runs. 0 is somebody's hand on the reel
    volatile int boss = 0, place = 0, day = 0, calm = 0;        // calm: between two waves
    float heat = .2f, mf = 0, lpL = 0, lpR = 0, reel = 1;
    u32 r = 4242;
    int step = 0, bar = 0, root = 0, chord = 0, was = 0, mood = 0;
    float left = 0;
    enum Who { BASS, ORGAN, VIBES, KICK, SNARE, HAT, GUITAR, HORN, CYMBAL, TOM };
    struct Note {
        int kind;
        float f, t, len, v, pan, ph, ph2, lp, hp;
    };
    std::vector<Note> n;
    float th = 0, thF = 440, thA = 0, thWant = 440, thGain = 0, vib = 0;
    int tune[32], bassWas = 0;
    bool hit[32];
    float sine[1025];
    Band() {
        for (int i = 0; i <= 1024; i++) sine[i] = sinf(2 * PI * i / 1024);
        n.reserve(80);
        compose();
    }
    float sn(float ph) const { // ph: turns
        ph = (ph - floorf(ph)) * 1024;
        int i = (int)ph & 1023;
        return sine[i] + (sine[i + 1] - sine[i]) * (ph - (int)ph);
    }
    float R() { return rnd01(r); }
    static float hz(int k) { return 55.0f * powf(2, k / 12.0f); } // 0 is a low A
    void add(int kind, float f, float len, float v, float pan) {
        if (n.size() < 72) n.push_back({ kind, f, 0, len, v * (.92f + .16f * R()), pan, 0, 0, 0, 0 });
    }
    // ---- the tune: two bars, a rhythm and a line that mostly walks and sometimes jumps
    void compose() {
        int at = 2 + (int)(R() * 4);
        for (int i = 0; i < 32; i++) {
            bool on = i % 16 == 0 ? R() < .75f : i % 4 == 0 ? R() < .55f : i % 2 == 0 ? R() < .45f : R() < .10f;
            if (i % 16 > 12) on = false; // it has to breathe
            hit[i] = on;
            if (on) at += R() < .22f ? (R() < .5f ? 3 : -3) : (int)(R() * 3) - 1;
            if (at < 0) at += 3;
            if (at > 9) at -= 4;
            tune[i] = at;
        }
        hit[28] = R() < .5f;
    }
    // the chord on top of a root: what goes with it, in semitones
    static void tones(int c, int* o) {
        bool minor = c == 0 || c == 5, seventh = c == 7;
        o[0] = c, o[1] = c + (minor || c == 2 ? 3 : 4), o[2] = c + (c == 2 ? 6 : 7), o[3] = c + (seventh || minor || c == 2 ? 10 : 11);
    }
    int note(int i, bool strong) const { // the i-th step of the scale, pulled onto the chord where it counts
        static const int NAT[7] = { 0, 2, 3, 5, 7, 8, 10 };
        int k = NAT[((i % 7) + 7) % 7] + 12 * (i >= 0 ? i / 7 : -1);
        if (chord == 7 && k % 12 == 10) k++; // spooky for free
        if (!strong) return k;
        int c[4], best = k, bd = 99;
        tones(chord, c);
        for (int q = 0; q < 3; q++)
            for (int o = -12; o <= 24; o += 12) {
                int d = abs(c[q] + o - k);
                if (d < bd) bd = d, best = c[q] + o;
            }
        return best;
    }
    void lead(int who, int k, float len, float v) {
        if (who == VIBES) add(VIBES, hz(root + 36 + k), 1.3f, v * .16f, .3f);
        if (who == GUITAR) add(GUITAR, hz(root + 24 + k), .9f, v * .24f, -.35f);
        if (who == HORN) add(HORN, hz(root + 24 + k), len, v * .13f, .15f), add(HORN, hz(root + 24 + k) * 1.004f, len, v * .10f, -.45f);
        if (who == 100) thWant = hz(root + 36 + k), thA = .055f * v;
    }
    void tick() { // sixteen of these to a bar, and it swings
        static const int CH[5][8] = { { 0, 0, 5, 5, 8, 7, 0, 7 }, { 0, 10, 8, 7, 0, 10, 8, 7 }, { 0, 3, 8, 7, 5, 0, 2, 7 }, { 0, 8, 5, 7, 0, 8, 1, 7 }, { 3, 3, 8, 10, 3, 0, 8, 10 } }; // the last one is for when the sun is up
        const float h = calm ? heat * .5f : heat;
        const int ph = bar % 8, sect = bar / 8;
        if (step == 0) {
            if (ph == 0) {
                mood = day ? 4 : (place + sect / 4) % 4;
                if (sect % 2 == 0) compose();
                if (sect % 4 == 0) root = (int)(R() * 5) - 2;
                if (h > .45f && sect) add(CYMBAL, 0, 1.6f, .20f, .3f);
            }
            chord = CH[mood][ph];
            if (boss) chord = bar % 4 == 3 ? 1 : 0;
        }
        int c[4];
        tones(chord, c);
        const bool fill = ph == 7 && step >= 10 && h > .35f;
        // bass: walks when there is time, runs when there is not
        if (boss) {
            static const int RIFF[16] = { 0, -1, 0, 12, -1, 0, 11, -1, 0, -1, 0, 12, 13, -1, 12, 7 };
            int w = RIFF[step];
            if (w >= 0) add(BASS, hz(root + (chord ? 1 : 0) + w), .16f, .52f, 0);
        } else if (step % 4 == 0 || (h > .4f && step % 4 == 2 && R() < .5f)) {
            int k = step == 0 ? c[0] : step == 12 ? CH[mood][(ph + 1) % 8] + (R() < .5f ? 1 : -1) : c[1 + (int)(R() * 3)];
            while (k - bassWas > 9) k -= 12;
            while (bassWas - k > 9) k += 12;
            while (k < -2) k += 12;
            while (k > 16) k -= 12;
            bassWas = k;
            add(BASS, hz(root + k), .24f, step % 4 ? .34f : .50f, 0);
        }
        // organ: stabs off the beat, and long chords in the quiet
        if (calm || h < .22f) {
            if (step == 0)
                for (int q = 0; q < 3; q++) add(ORGAN, hz(root + 24 + c[q]), 1.7f, .030f, -.25f);
        } else if (step == 6 || step == 14 || (h > .55f && step == 3))
            for (int q = 0; q < 4; q++) add(ORGAN, hz(root + 24 + c[q]), .10f + .07f * R(), .075f, -.25f);
        // who has the tune
        static const int WHO[8] = { -1, VIBES, GUITAR, VIBES, HORN, 100, GUITAR, HORN };
        int who = WHO[sect % 8];
        if (h < .3f && (who == HORN || who == 100)) who = VIBES;
        if (boss) who = (sect & 1) ? HORN : 100;
        if (calm) who = VIBES;
        const int i = (bar % 2) * 16 + step;
        thA = who == 100 ? thA : 0;
        if (who >= 0) {
            bool last = ph == 7;
            if (last ? step == 0 : hit[i]) {
                int k = tune[i] + (ph == 4 || ph == 5 ? 2 : 0) + (ph == 3 && step > 7 ? 1 : 0); // the third time it goes up
                k = last ? c[0] + 12 : note(k, step % 4 == 0);
                float v = step % 4 == 0 ? 1.0f : .75f;
                lead(who, k, last ? .7f : .15f, v);
                if (h > .7f && who == VIBES) lead(GUITAR, k, .2f, v * .6f);
            } else if (who == 100 && step % 8 == 4 && R() < .4f)
                thA = 0;
        }
        // answers from the trumpets when it is busy
        if (h > .6f && who != HORN && (ph == 1 || ph == 5) && (step == 10 || step == 13))
            for (int q = 0; q < 3; q++) add(HORN, hz(root + 24 + c[q]), .10f, .060f, .4f - .4f * q);
        // drums
        if (h > .25f && !fill) {
            if (step == 0 || step == 10 || (h > .7f && step == 7) || (boss && step % 4 == 0)) add(KICK, 0, .30f, .8f, 0);
            if (step == 4 || step == 12) add(SNARE, 0, .25f, .34f, .08f);
            if (h > .5f && (step == 7 || step == 15) && R() < .5f) add(SNARE, 0, .12f, .10f, .08f);
        }
        if (fill && (step % 2 == 0 || R() < .6f)) add(TOM, 190.0f - 14 * (step - 10) , .30f, .42f, .5f - (step - 10) * .2f);
        if (boss && step % 8 == 3) add(TOM, 95, .3f, .4f, -.4f);
        if (!calm && (step % 2 == 0 || (h > .5f && R() < .6f))) add(HAT, 0, step == 14 ? .16f : .05f, .05f + .07f * (step % 4 == 2) + .05f * h, .35f);
        if (calm && step % 4 == 2) add(HAT, 0, .05f, .06f, .35f);
        // a grudge: two notes that should not be played together, right behind you
        if (anger > .05f && step % 4 == 0) add(ORGAN, hz(root + 12 + (step % 8 ? 6 : 0)), .09f, .05f + .10f * anger, .5f), add(ORGAN, hz(root + 13 + (step % 8 ? 6 : 0)), .09f, .10f * anger, -.5f);
        step = (step + 1) & 15;
        if (!step) bar++;
        static const float BPM[6] = { 112, 104, 120, 98, 116, 108 };
        float beat = 60.0f / (BPM[place % 6] + 34 * h + 14 * (boss != 0) + 22 * anger - 6 * (day != 0)) * .25f, sw = boss ? 1 : step & 1 ? 1.16f : .84f;
        left += beat * sw * RATE;
    }
    void render(float& l, float& rr) {
        reel += (tape - reel) * .00006f;
        if ((left -= reel) <= 0) {
            heat += clampf(want - heat, -.05f, .05f);
            tick();
        }
        l = rr = 0;
        const float dt = reel / RATE;
        for (size_t i = 0; i < n.size(); i++) {
            Note& q = n[i];
            float x = 0, t = q.t;
            q.ph += q.f * dt;
            if (q.ph > 1) q.ph -= 1;
            switch (q.kind) {
            case BASS: {
                float s = q.ph < .5f ? 4 * q.ph - 1 : 3 - 4 * q.ph, e = expf(-t * 5);
                q.lp += (s + .5f * (q.ph < .3f ? 1 : -1) * e * e * e - q.lp) * (.07f + .10f * e);
                x = q.lp * e * tmin(1.0f, t * 300) + (t < .012f ? (R() - .5f) * .25f : 0); // the finger on the string
                break;
            }
            case ORGAN: {
                q.ph2 += 6.1f * dt; // the speaker goes round
                float w = 1 + .22f * sn(q.ph2);
                x = (sn(q.ph) + .6f * sn(q.ph * 2) + .35f * sn(q.ph * 3) + .15f * sn(q.ph * 8)) * w * tmin(1.0f, t * 160) * (t > q.len - .03f ? tmax(0.0f, (q.len - t) * 33) : 1);
                break;
            }
            case VIBES: x = (sn(q.ph) + .30f * sn(q.ph * 4) * expf(-t * 14) + .10f * sn(q.ph * 10) * expf(-t * 40)) * expf(-t * 3.6f) * (1 + .3f * sn(5.5f * t)) * tmin(1.0f, t * 700); break;
            case KICK:
                q.ph2 += (47 + 120 * expf(-t * 34)) * dt;
                x = sn(q.ph2) * expf(-t * 12) * tmin(1.0f, (q.len - t) * 40) + (t < .004f ? (R() - .5f) * .5f : 0);
                break;
            case SNARE: {
                float w = R() * 2 - 1;
                q.lp += (w - q.lp) * .55f;
                q.hp += (q.lp - q.hp) * .08f;
                x = (q.lp - q.hp) * expf(-t * 19) + (.4f * sn(188 * t) + .2f * sn(331 * t)) * expf(-t * 30);
                break;
            }
            case HAT: {
                float w = R() * 2 - 1;
                q.lp += (w - q.lp) * .35f;
                x = (w - q.lp) * expf(-t * (q.len > .1f ? 20.0f : 62.0f)) * tmin(1.0f, (q.len + .06f - t) * 60);
                break;
            }
            case GUITAR: { // plucked near the bridge, through a bad amplifier
                float e = expf(-t * 4.2f), s = 2 * q.ph - 1, bent = .12f + .5f * expf(-t * 11);
                q.lp += ((s - (q.ph > .82f ? .8f : -.17f)) - q.lp) * bent;
                q.hp += (q.lp - q.hp) * .02f;
                x = (q.lp - q.hp) * e * (1 + .35f * sn(7.4f * t)) * tmin(1.0f, t * 900) * tmin(1.0f, (q.len - t) * 30);
                x = x / (1 + .5f * fabsf(x));
                break;
            }
            case HORN: {
                float s = 2 * q.ph - 1, e = tmin(1.0f, t * 45);
                q.lp += (s - q.lp) * (.05f + .24f * e * (.6f + .4f * expf(-t * 9)));
                x = q.lp * e * (t > q.len ? expf(-(t - q.len) * 30) : 1) * (1 + (t > .2f ? .15f * sn(5.6f * t) : 0));
                break;
            }
            case CYMBAL: {
                float w = R() * 2 - 1;
                q.lp += (w - q.lp) * .45f;
                x = ((w - q.lp) + .25f * sn(3173 * t) * sn(4711 * t)) * expf(-t * 2.8f) * tmin(1.0f, (q.len - t) * 8);
                break;
            }
            case TOM:
                q.ph2 += q.f * (.8f + .7f * expf(-t * 22)) * dt;
                x = sn(q.ph2) * expf(-t * 11) * tmin(1.0f, (q.len - t) * 40) + (t < .006f ? (R() - .5f) * .4f : 0);
                break;
            }
            q.t += dt;
            x *= q.v;
            l += x * (1 - tmax(0.0f, q.pan));
            rr += x * (1 + tmin(0.0f, q.pan));
            float tail = q.kind == BASS ? .3f : q.kind == HORN ? .15f : q.kind == HAT ? .05f : 0;
            if (q.t > q.len + tail) n[i] = n.back(), n.pop_back(), i--;
        }
        thF += (thWant - thF) * .00016f;
        if ((vib += 5.6f * dt) > 1) vib -= 1;
        th += thF * (1 + .014f * sn(vib)) * dt;
        if (th > 1) th -= 1;
        thGain += (thA - thGain) * .00012f;
        float w = (sn(th) + .18f * sn(th * 2)) * thGain * tmin(1.0f, reel * 2);
        l += w * .7f;
        rr += w;
        mf += (muffle - mf) * .0004f;
        float k = lerpf(1, .05f, mf);
        lpL += (l - lpL) * k;
        lpR += (rr - lpR) * k;
        l = lpL;
        rr = lpR;
    }
};
