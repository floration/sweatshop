// endless.h - downtown without an end. What stands around the player is a piece of 7 x 7 tiles (9.4 km across). Going to the edge of the middle
// tile has the next piece built on another thread, and when it is ready it takes the place of the old one, moved by whole tiles.
// Everything comes from numbers of the world's own blocks, so what both pieces have in common is the same in both: nobody sees it happen.
#pragma once
#include "scene.h"

struct Endless {
    City D; Game G2; Scene S2; Renderer::Ready rd; std::thread w; std::atomic<int> state; // 0: nothing to do, 1: building, 2: ready
    int swaps = 0; double took = .5, began = 0, build_ = 0, card_ = 0, swap_ = 0;
    Endless() : G2(D), S2(G2), state(0) {}
    static double sec() { LARGE_INTEGER f, t; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t); return t.QuadPart / (double)f.QuadPart; }
    static float tile() { return TILE * CELL; }

    void start(u32 seed, int a, int b, Renderer* R) {
        if (w.joinable()) w.join(); state = 1; began = sec();
        w = std::thread([this, seed, a, b, R] {
            for (;;) try { // when other programs have all the memory: again in a moment, the piece that is there will do for so long
                const double t0 = sec(); D.buildEndless(seed, a, b); D.tick(0, 1); G2.ready(); G2.T.park(D); S2.newCity(); const double t1 = sec();
                if (R) R->prepare(D, rd); card_ = sec() - t1; build_ = t1 - t0; state = 2; return;
            } catch (const std::exception& e) { LOG("next piece: %s, trying again", e.what()); if (quit) return; Sleep(500); }
        });
    }
    // every frame. True when the piece was changed for the next one
    bool tick(Game& G, Scene& S, Renderer* R) {
        City& C = G.C; if (!C.endless) return false;
        if (state == 0) {
            const vec3 v = G.mode == FOOT ? G.vel : G.veh[G.cur].vel, p = G.me(), q = p + v * clampf((float)took * 1.3f + .3f, .8f, 3.f); const float off = tile() / 2 + 250;
            if (fabsf(q.x - CITY_X / 2) < off && fabsf(q.z - CITY_Z / 2) < off) return false;
            const int a = C.ti + ifloor(q.x / tile()) - SPAN / 2, b = C.tj + ifloor(q.z / tile()) - SPAN / 2; if (a != C.ti || b != C.tj) start(C.seed, a, b, R); return false;
        }
        if (state != 2 || !G.settled()) return false;
        const double t0 = sec(); w.join(); state = 0; const vec3 d = V((float)(D.ti - C.ti) * tile(), 0, (float)(D.tj - C.tj) * tile());
        std::swap(C, D); G.adopt(G2, D, d); S.adopt(S2, d); if (R) R->adopt(rd, d); swap_ = sec() - t0; took = sec() - began; swaps++;
        LOG("piece %d at %d %d: built in %.0f ms, sent to the card in %.0f ms, put in place in %.1f ms", swaps, C.ti, C.tj, build_ * 1000, card_ * 1000, swap_ * 1000); return true;
    }
    std::atomic<bool> quit{ false };
    void stop(Renderer* R) { quit = true; if (w.joinable()) w.join(); quit = false; state = 0; if (R) R->cool(rd); }
};
