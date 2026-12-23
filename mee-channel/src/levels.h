// levels.h - the eight marked trees, in the order you meet them along the trail. Landing one on its stake pays double.
#pragma once
#include "tree.h"

struct Job {
    TreeDef t; float z, side;       // place along the trail, and how far off it
    float stake;                    // bearing to drop it on, degrees from the +x axis toward +z
    int par; float haft;            // strokes for a clean job, haft length you have by now
    int age; const char* note;
};
static const float DEG = PI / 180;
// lean is given along and across the stake: a few trees want to go somewhere else
static inline TreeDef job(int sp, float D, float H, float stake, float along, float across, u32 seed, float hollow = 0) {
    float a = stake * DEG, c = cosf(a), s = sinf(a); TreeDef t = { sp, D, H, along * c - across * s, along * s + across * c, seed, hollow, a }; return t;
}
static const int NJOB = 8;
static inline const Job* jobs() {
    static const Job J[NJOB] = {
        { job(SP_BIRCH,   0.10f,  7.5f,  60, 0.05f,  0.00f, 11), 24,  4.0f,  60,   9, 0.42f,  14, "A sapling. Light enough to learn on." },
        { job(SP_ASPEN,   0.18f, 12.5f, 130, 0.09f,  0.00f, 12), 52, -5.0f, 130,  34, 0.42f,   27, "Soft and straight. Good practice for a proper notch." },
        { job(SP_HICKORY, 0.27f, 17.0f,  35, 0.10f,  0.06f, 13), 86,  6.0f,  35,  95, 0.42f,   71, "The hardest wood on the trail. It makes the best hafts." },
        { job(SP_PINE,    0.42f, 24.0f, 150, 0.10f, -0.10f, 14), 126, -8.0f, 150, 175, 0.60f,   96, "Tall, and leaning a little off the stake." },
        { job(SP_OAK,     0.62f, 21.0f,  20, -0.12f, 0.20f, 15), 170,  9.0f,  20, 580, 0.60f,  188, "Its crown hangs away from the stake. Cut well past the middle." },
        { job(SP_FIR,     1.00f, 46.0f, 140, 0.30f,  0.15f, 16), 226, -11.0f, 140, 1300, 0.75f, 312, "Forty-six meters. Look up before you start." },
        { job(SP_SPRUCE,  1.70f, 63.0f,  40, 0.50f, -0.30f, 17), 296, 13.0f,  40, 4800, 0.75f,  540, "Thirty-six tons. Know where you'll run." },
        { job(SP_REDWOOD, 3.70f, 92.0f, 115, 1.20f,  0.30f, 18, 0.62f), 380, -10.0f, 115, 25000, 0.90f, 1412, "Take your time." },
    };
    return J;
}
