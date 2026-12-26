// ears.h - what the player hears: takes what happened in a frame, works out where it was and what is in the way, and tells the mixer and
// the band. No windows in here, so the tests can listen in too.
#pragma once
#include "app.h"
#include "audio.h"

struct Ears {
    float ringT = 0, probeT = 0, heartT = 0, townT = 6, deadT = 0, voiceT[E_COUNT] = {};
    float close = .4f; // how built up it is round me
    int rays = 0;
    u32 r = 31337;
    float R(float a, float b) { return a + (b - a) * rnd01(r); }

    static float loud(int s) {
        static const float LOUD[S_COUNT] = { .5f, .5f, .6f, .6f, .8f, .7f, .6f, 1, .5f, .6f, .8f, .7f, .35f, .5f, .6f, .5f, .6f, .8f, .8f, .7f, .5f, .8f, .8f, .5f, .7f, .8f, .5f, 1, .7f, .9f, .9f, .6f, .6f, .8f, 1, .7f, .8f, .9f, .5f, .7f, .5f, .8f, .6f, .8f, .35f, .7f, .85f, 1, .55f, .5f, .6f, .6f, .35f, .4f, .5f, .7f, .7f, .55f, .8f, .5f, .8f, .8f, .6f, .6f, .6f,
                                             .50f, .50f, .65f, .55f, .42f, .70f, .70f, .80f, .75f, .62f,                               // hits, kills
                                             .42f, .50f, .48f, .42f, .40f, .60f, .45f, .75f, .60f, .34f, .40f, .32f, .42f, .60f, .42f, // on their way
                                             .95f, .90f, .50f, .55f, .50f, .40f, .30f };
        return LOUD[s];
    }
    void listen(App& P, Audio& A, float dt) {
        Game& g = P.g;
        const vec3 cam = P.f.view.cam, right = P.f.view.r, ahead = P.f.view.f;
        const bool night = P.page == PG_PLAY, live = night && g.mode == MD_PLAY;
        rays = 12; // looking through houses is not free
        auto from = [&](int s, vec3 p, float gain, float rate) {
            vec3 d = delta(p, cam);
            float L = len(d), walls = 0;
            if (night && L > 5 && L < 70 && gain * loud(s) / (9 + L) > .010f && rays > 0) {
                rays--;
                vec3 top = p + V(0, .8f, 0);
                walls = g.land.sees(cam, top) ? 0.0f : 1.0f;
            }
            A.at(s, d, right, ahead, gain * loud(s), rate, walls);
        };
        for (const Cue& c : g.cues) {
            if (c.here) {
                bool gun = c.snd == S_REVOLVER || c.snd == S_RIFLE || c.snd == S_MP9 || c.snd == S_BOOM || c.snd == S_SLAM;
                A.ui(c.snd, c.gain * loud(c.snd) * .7f, c.rate, gun ? .55f : c.snd == S_LEVEL || c.snd == S_PICK || c.snd == S_CLICK ? .04f : .14f);
            } else
                from(c.snd, c.p, c.gain, c.rate);
        }
        g.cues.clear();
        for (int i = 0; i < P.nSounds; i++) A.ui(P.sounds[i], .5f * loud(P.sounds[i]));

        if (live) {
            // the town answers: how far are the houses?
            if ((probeT -= dt) <= 0) {
                probeT = .25f;
                float sum = 0, side[2] = { 40, 40 };
                for (int k = 0; k < 8; k++) {
                    vec3 d = norm(right * cosf(k * PI / 4) + V(ahead.x, 0, ahead.z) * sinf(k * PI / 4));
                    Hit h;
                    float L = g.land.cast(g.eye() + V(0, .6f, 0), d, 40, h) ? h.t : 40;
                    sum += 1 - L / 40;
                    if (k == 0) side[1] = L;
                    if (k == 4) side[0] = L;
                }
                close = sum / 8;
                A.wallL = clampf(side[0], 4, 40) * 2 / 343 * Audio::RATE + 900;
                A.wallR = clampf(side[1], 4, 40) * 2 / 343 * Audio::RATE + 1270;
            }
            A.space += (clampf(close * 1.35f, 0, 1) - A.space) * tmin(1.0f, dt * 2);
            // who is coming? the closest of every kind says so
            const Mob* near_[E_COUNT] = {};
            float nd[E_COUNT];
            int many[E_COUNT] = {};
            for (float& q : nd) q = 1e9f;
            for (const Mob& e : g.mobs) {
                if (e.dead || e.stun > 0 || (e.kind == E_MIMIC && e.alt)) continue;          // it is a box. boxes are quiet
                if (e.kind == E_GNOME && e.v.x * e.v.x + e.v.z * e.v.z < .2f) continue;      // stone, as long as you look
                float L = len(delta(e.p, cam));
                many[e.kind] += L < 20;
                if (L < nd[e.kind]) nd[e.kind] = L, near_[e.kind] = &e;
            }
            int said = 0;
            for (int k = 0; k < E_COUNT; k++) {
                voiceT[k] -= dt;
                const float reach = k >= BOSS0 ? 60.0f : 30.0f;
                if (voiceT[k] > 0 || !near_[k] || nd[k] > reach || said > 2) continue;
                const Mob& e = *near_[k];
                const MDef& m = MADE[k];
                vec3 d = delta(e.p, cam);
                bool behind = dot(d, ahead) < -.2f * len(d);
                float busy = 1 + .10f * tmin(many[k], 6);
                voiceT[k] = m.every * R(.85f, 1.35f) / busy / (1 + .25f * (g.fury() - 1));
                from(m.voice, e.p, m.gain * (behind ? 1.5f : .9f) * (e.elite ? 1.3f : 1), m.vrate * R(.92f, 1.09f) / sqrtf(clampf(e.size, .6f, 2)) * (1 + .12f * (g.fury() - 1)));
                said++;
            }
            // my own
            float hp = g.me.hp / tmax(1.0f, g.me.maxHp);
            heartT -= dt;
            if (hp < .35f && heartT <= 0) {
                heartT = lerpf(.52f, .95f, hp / .35f);
                A.ui(S_HEART, lerpf(.85f, .35f, hp / .35f) * loud(S_HEART));
            }
            // and somebody else's evening
            if ((townT -= dt) <= 0) {
                townT = R(9, 26);
                float a = R(0, 2 * PI);
                bool up = g.nightT() > .93f && g.nightT() < 1.95f;
                A.at(up ? S_BIRD : rnd01(r) < .55f ? S_DOG : S_OWL, dirFrom(a, .15f) * R(30, 55), right, ahead, 1.5f * loud(S_DOG), R(.88f, 1.12f), up ? 0 : .5f);
            }
        }
        ringT -= dt;
        if (live && ringT <= 0) {
            ringT = 3;
            for (const Spot& s : g.spots)
                if (s.kind == SP_PHONE && !s.state && len(delta(s.p, g.me.pos)) < 40) from(S_RING, s.p, .30f, .8f);
            for (const Mob& e : g.mobs)
                if (e.kind == E_VAN && !e.dead && e.st == 0) from(S_JINGLE, e.p, .7f, 1);
        }

        A.volume = P.cfg.volume / 100.0f;
        A.musicVol = P.cfg.music / 100.0f;
        A.speed = night ? P.s.fovK : 0;
        A.rain = night ? g.rain : 0;
        A.night = night ? P.f.air.night : .6f;
        A.bend = live && g.slowmo > 0 ? .62f : 1;
        Band& b = A.band;
        const bool inside = night || P.page == PG_PAUSE;
        b.place = inside ? g.stage : 0;
        b.day = night && g.day();
        b.calm = live && g.lull > 0 && g.bosses.empty() && g.now > 5;
        b.boss = night && !g.bosses.empty();
        b.anger = night ? clampf(g.grudge / 8.0f, 0, 1) : 0;
        b.want = !night ? .22f : clampf(.22f + g.mobs.size() / 170.0f + tmin(g.now, NIGHT * 1.5f) / NIGHT * .38f, 0, 1);
        if (live && g.hand.frenzy > 0) b.want = 1;
        b.muffle = live ? 0 : P.page == PG_TITLE ? .15f : .75f;
        // the last thing it does is run down like a record somebody put a thumb on
        if (g.mode == MD_DEAD && (night || P.page == PG_OVER))
            deadT += dt;
        else
            deadT = 0;
        b.tape = deadT > 0 && deadT < 3.2f ? 0.0f : live && g.slowmo > 0 ? .8f : 1.0f;
    }
};
