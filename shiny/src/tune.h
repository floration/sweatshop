// How many light rays to ask of this graphics card. The card's own clock says how long the last frames took (render.h), and
// these work out how many rays fit in a frame. Nothing here knows any card by name, so a faster one simply gets more.
#pragma once

struct RayTuner {   // for the traced stone: rays through every pixel, every frame
    static constexpr float MOVING = 13.5f, STILL = 28;   // milliseconds of graphics work in a frame. A stone that holds still can take its time, a turning one has to stay smooth, unless that leaves it fewer than four rays and all grain
    static const int MOST = 512;
    float per = 0, rest = 2, cap = 8, last[3] = {}; u32 seen = 0, risk = 0; int settle = 0, had = 0;
    // count, trace, all, rays: the newest measurement and the rays it was made with. risky: changes when the view may suddenly cost far more
    int next(u32 count, float trace, float all, int rays, bool still, float most, u32 risky) {
        if (risky != risk) { risk = risky; cap = tmin(cap, 12.f); settle = 3; }   // the next measurements are still of the old view: go carefully until they have passed
        const bool fresh = count != seen, trust = fresh && settle <= 0; seen = count; if (fresh && settle > 0) settle--;
        if (settle > 0) had = 0;
        if (trust && rays > 0) {   // the middle one of the last three, so one hiccup from some other program does not count
            last[0] = last[1]; last[1] = last[2]; last[2] = tmax(trace, .01f) / rays; if (had < 3) had++; const float m = had < 3 ? last[2] : tmax(tmin(last[0], last[1]), tmin(tmax(last[0], last[1]), last[2])); per = per <= 0 || m > per ? m : lerpf(per, m, .35f); rest = lerpf(rest, tmax(all - trace, 0.f), .2f); }
        auto fits = [&](float ms) { return per > 0 ? tmax(ms - rest, 3.f) / per : 4.f; }; const float want = still ? fits(STILL) : tmax(fits(MOVING), tmin(fits(STILL), 4.9f)), out = clampf(tmin(want, cap), 1, most);
        if (trust) cap = out * 1.5f + 1;   // down at once, up in steps
        return (int)out;
    }
};
struct LevelTuner {   // for the quick view in the shop, on the walls and on small stones: 1, 2, 4 or 8 rays a pixel
    int level = 2, wait = 30; float avg = 0; u32 seen = 0;
    int next(u32 count, float scene, bool gems) {   // gems: there were stones to draw. Without them the time says nothing
        if (count == seen || !gems) return level; seen = count; avg = avg <= 0 ? scene : lerpf(avg, scene, .1f); if (scene > 14 && level > 1 && wait < 40) { level /= 2; avg = scene * .5f; wait = 45; return level; } if (wait > 0) { wait--; return level; }
        if (avg > 7 && level > 1) { level /= 2; avg *= .5f; wait = 45; } else if (avg < 3 && level < 8) { level *= 2; avg *= 2; wait = 45; }   // the gap between the two limits keeps it from flickering back and forth
        return level;
    }
};
static RayTuner g_rayTune; static LevelTuner g_levelTune; static int g_rayCap; static bool g_hadGems;
