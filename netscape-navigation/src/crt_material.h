// crt_material.h - turns the settings (crt_params.h) into the numbers the shaders read. No Vulkan in here.
#pragma once

// The same fields in the same order as "uniform Mat" in shaders/crt_common.glsl, which explains each of them
struct CrtMat {
    float win[4], pic[4], tube[4], arc[4], beam[4], mask[4], glow[4], conv[4], sync[4], sig[4], keep[4], power[4], cab[4], seed[4];
    float lamp[4], show[4], qual[4], look[4], plastic[4], wear[4], room[4], res[4], sky[4], pane[4], air[4], scan[4], guns[4];
};
static void set4(float* to, float a, float b, float c, float d) { to[0] = a; to[1] = b; to[2] = c; to[3] = d; }

// Everything about one frame that is not a setting
struct CrtMoment {
    float w, h;                                            // the window
    double now; float dt, dtLight;                         // seconds; since the last frame, and since the last look at the light
    bool held;                                             // there is a last frame
    int quality, bake;                                     // 1..3; samples across a dot of the baked pictures
    int mask; bool cable, glass;                           // which mask, whether the signal has the faults of the cable, whether the glass is on
    float warm, hdrWhite, hdrPeak;                         // warm-up 0..1; the monitor in units of 80 nits, white 0 = not HDR
};

// Lines and mask belong to the dots of the desktop. A scan line, or a group of red, green and blue, needs 2.4 window dots to be seen
// without false patterns; where a desktop dot has fewer than that, two or three of them share one. Always whole numbers, so that
// every dot of the desktop sits in the same place of its group.
static const float CRT_SEEN = 2.4f;
static int crtShare(float windowDots) { return clampv((int)ceilf(CRT_SEEN / std::max(windowDots, .1f) - 1e-3f), 1, 24); }

static CrtMat crtMaterial(const CrtMoment& f, Rng& rng) {
    CrtMat m = {};
    float ox, oy, sw, sh;
    fitPicture(f.w, f.h, ox, oy, sw, sh);
    const float dots = sh / SH, hw = f.w / sh, hh = f.h / sh;      // window dots for each picture dot; half the window, in half screen heights

    // A line for every row costs three times the samples, so not in low quality
    const int share = crtShare(dots);
    set4(m.win, f.w, f.h, ox, oy);
    set4(m.pic, sw, sh, (float)std::max(share, f.quality > 1 ? 1 : 2), f.dt);
    set4(m.res, (float)SW, (float)SH, 0, 0);

    // the glass
    float ax, ay;
    tubeArc(ax, ay);
    set4(m.tube, TV.tube_radius, TUBE_EYE, TV.yoke, TV.corner_radius);
    set4(m.arc, ax, ay, TUBE_PAST, TV.dispersion * 1e-3f);
    set4(m.glow, TV.halation, TV.halo_ring, TV.phosphor_gray * .01f, TV.glass_tint);

    // beam and mask
    const TubeBeam b = powerBeam(f.now);
    set4(m.scan, b.w, b.h, b.spot, (float)b.state);
    set4(m.guns, b.gun[0], b.gun[1], b.gun[2], 0);
    set4(m.beam, TV.spot_dark * b.blur, TV.spot_bright * b.blur, TV.brightness, TV.gamma);
    set4(m.mask, (float)f.mask, floorf(share * TV.mask_size + .5f), TV.mask_depth, f.mask == 1 ? 1.f : 0.f);
    const float miss = TV.convergence * SW / 1024;                 // the guns miss by the same distance on the glass, whatever they paint
    set4(m.conv, .30f * miss, -.10f * miss, -.27f * miss, .12f * miss);
    set4(m.look, TV.corner_falloff, TV.damper_wires, TV.sag * .01f, TV.glass_reflection);

    // the phosphor: green glows a little longer than red, and red longer than blue
    auto left = [&](float ms) { return expf(-f.dt * 1000 / ms); };
    set4(m.keep, left(TV.phosphor_ms), left(TV.phosphor_ms * 1.065f), left(TV.phosphor_ms * .913f), f.held ? left(TV.phosphor_tail_ms) : 0);

    // the power supply: a fast flicker, a slow drift and some chance
    auto wave = [&](double hz) { return (float)sin(fmod(f.now * hz, 1.) * 6.283185307); };
    const float restless = .73f * wave(9.7) + wave(.41) + .83f * (rng.f() - .5f);
    set4(m.power, 1 + TV.flicker * .01f * restless, TV.hum_bar * .01f, (float)fmod(f.now * .11, 1.), f.warm * f.warm);

    if (f.cable) {
        set4(m.sync, TV.line_jitter, TV.wobble, TV.top_bend, (float)fmod(f.now * 1.3, 6.283185307));
        set4(m.sig, TV.noise, TV.ghost, TV.ghost_delay, TV.ringing);
    }

    // the cabinet, and the room around it. The light that has bounced off the walls comes from both the lamp and the window
    const float cw = cabinetHalf(hw);
    set4(m.cab, cw, std::min(hh, 1.155f), .035f, cabinetWide(cw) ? 1.f : 0.f);
    set4(m.plastic, TV.yellowing, TV.roughness, TV.scratches, TV.dust * .01f);
    set4(m.wear, TV.dirt, TV.rim_gloss, TV.smears, 0);
    const Daylight day = dayNow();
    const float lamp = TV.lamp * day.lamp, wi = TV.window, walls = .6f * lamp;
    set4(m.room, lamp, powerLed(f.now) ? TV.power_light : 0, 0, 0);
    set4(m.sky, day.sky[0] * wi, day.sky[1] * wi, day.sky[2] * wi, day.shade);
    set4(m.pane, day.pane[0] * wi, day.pane[1] * wi, day.pane[2] * wi, day.soft);
    set4(m.air, walls + .4f * wi * day.air[0], walls + .4f * wi * day.air[1], walls + .4f * wi * day.air[2], 0);

    // light of the screen on all of that. The room follows more slowly than the bezel
    auto follow = [&](float ms) { return f.held ? 1 - expf(-f.dtLight * 1000 / ms) : 1.f; };
    set4(m.lamp, follow(TV.light_smooth_ms), follow(TV.light_smooth_ms * 1.82f), f.held ? 1.f : 0.f, TV.screen_light);

    const float s0 = rng.f(), s1 = rng.f(), s2 = rng.f(), s3 = rng.f();
    set4(m.seed, s0, s1, s2, s3);
    set4(m.show, TV.exposure, f.quality > 1 ? TV.bloom : 0, f.hdrWhite, f.hdrPeak);
    set4(m.qual, (float)f.quality, (float)f.bake, hw, f.glass ? 0.f : 1.f);
    return m;
}
