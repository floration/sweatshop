// swing.h - the axe as a weight on the end of two arms.
//
// th is the angle back from the cut: 0 is the bit touching wood, about 2.6 is right behind the shoulder.
// The mouse doesn't move the axe, it says how hard the arms pull. Muscles are limited and get weaker the faster they move,
// so speed has to be built over the whole arc. Far back the body winds up like a spring and gives that back, but only
// for a moment: turn round without waiting and the backswing's momentum ends up in the cut.
#pragma once
#include "base.h"

struct Swing {
    float th = 0.45f, om = 0, haft = 0.42f, head = 1.3f, rest = 1.5f, wind = 1, tilt = 0; bool stuck = false; float grip = 0;
    float peak = 0, work = 0;
    float arms = 1, lungs = 1;   // a hatchet is swung from the elbows. A long haft lets back and legs pull too: more force, and it tires you less for the same work
    float reach() const { return haft + 0.45f; }
    float inertia() const { return head * reach() * reach() + 0.35f; }
    float strength() const { return 44 * arms * (0.50f + 0.50f * smooth(0.0f, 0.55f, wind)); }
    float energy() const { return 0.5f * inertia() * om * om * 0.88f; }
    float speed() const { return fabsf(om) * reach(); }
    void stick(float depth) { stuck = true; grip = 5 + depth * 260; th = 0; om = 0; }
    // drive: -1 full pull into the tree .. +1 full pull back. Returns true at the moment the bit arrives
    bool step(float dt, float drive) {
        float T = drive * strength() * tmax(0.0f, 1 - (drive * om > 0 ? fabsf(om) / 16 : 0));
        if (stuck) { // wedged in the kerf: it takes work to rock it loose
            th = 0; om = 0; grip -= fabsf(drive) * (drive > 0 ? 34 : 9) * arms * dt; wind -= fabsf(drive) * 0.02f * dt; if (grip <= 0) { stuck = false; th = 0.02f; om = 0.8f; } return false;
        }
        if (T * om > 0) { work += T * om * dt; wind -= T * om * dt / (1500 * lungs); }
        float coil = th > rest ? -30 * (th - rest) : 0; if (th > 1.5f) rest += (th - rest) * tmin(1.0f, dt / 0.42f); else rest = 1.5f; if (rest < 1.5f) rest = 1.5f;
        float g = -head * GRAV * reach() * cosf(th) * sinf(tilt); float hold = fabsf(drive) < 0.05f ? -g * 0.9f - om * 7 : 0; float stop = th > 2.7f ? -500 * (th - 2.7f) - 12 * om : 0;
        om += (T + coil * (drive > 0.05f ? 0.6f : 1.0f) + g + hold + stop - om * 0.25f) / inertia() * dt; th += om * dt; peak = tmax(peak, th); wind = clampf(wind, 0, 1);
        return th <= 0 && om < 0;
    }
    void rebound(float k) { th = 0.01f; om = k; peak = 0; }
};
