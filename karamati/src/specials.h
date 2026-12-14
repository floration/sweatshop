// specials.h - the staged cutscenes: a fixed camera on a little diorama, the cast acting out each line.
// lineIdx says which line of the script is showing, lineT how long it has been up, so every beat of the play
// happens on the right line, whether the player reads fast or slow.
#pragma once

void Game::buildStage(FrameDesc& f, int w, int h) {
    F = &f; W = w; H = h; f.clear(); layer = 0;
    const SpecialDef& S = specials()[special]; const int li = lineIdx; const float lt = lineT, T = time;
    // ---- camera: a slow drift around a fixed spot
    vec3 eye = V(sinf(T * 0.15f) * 0.8f, 2.3f, -8.5f), look = V(0, 1.3f, 0);
    if (special == 1) { eye = V(-1.5f, 3.2f, -12); look = V(-1, 2.0f, 0); }
    if (special == 3) { eye = V(sinf(T * 0.15f) * 0.6f, 3.4f, -8); look = V(0, 0.8f, 1); }
    if (special == 4) { float up = (li >= 4 ? tmin(10.0f, tmax(0.0f, lt - 1.5f) * 2) : 0) + (li >= 5 ? 10 : 0); eye = V(0.5f, 2.6f, -12); look = V(0, 2.5f + up * 0.5f, 2); }
    camPos = eye; camF = norm(look - eye); camR = norm(cross(camF, V(0, 1, 0))); camU = cross(camR, camF);
    f.camR = camR; f.camU = camU; f.camF = camF; f.tanY = tanf(30.0f * PI / 180); f.tanX = f.tanY * (float)w / (float)h; f.zn = 0.05f; f.zf = 400; tanX = f.tanX; tanY = f.tanY;
    f.camWorld = camPos; f.time = time; f.fogEnd = 160; f.outline = 0.0012f; f.curve = 1.0f / 4000; f.horizonDip = sinf(atanf(sqrtf(2 * eye.y * f.curve)));
    f.patScale = 1; f.patBlend = 0; f.skyStyle = (float)S.sky; f.sunDir = norm(V(0.45f, 0.6f, -0.7f));
    vec3 top = rgb(S.top), hor = rgb(S.hor);
    f.fogCol[0] = hor.x; f.fogCol[1] = hor.y; f.fogCol[2] = hor.z; f.skyTop[0] = top.x; f.skyTop[1] = top.y; f.skyTop[2] = top.z; f.skyHor[0] = hor.x; f.skyHor[1] = hor.y; f.skyHor[2] = hor.z;
    static const int GROUND[6] = { 3, 2, 4, 6, 5, 0 }; static const u32 GA[6] = { 0xE8F4FF, 0x7ACE6A, 0x8A6AC8, 0x7A5A6A, 0xE8D8A8, 0xFF9AC8 }, GB[6] = { 0xC8DCF0, 0xA8E890, 0xA88AE0, 0x6A4A5A, 0xF4E4B8, 0xFFE14D };
    { Xf g = xfIdent(); float s = 500; g.x = V(s, 0, 0); g.z = V(0, 0, s); g.t = V(eye.x, 0, eye.z); inst(PR_PLANE, g, rgb(GA[special]), 1, rgb(GB[special]), (float)(GROUND[special] + 1)); }
    // ---- helpers
    auto box = [&](int prim, vec3 p, vec3 s, u32 col, float rx = 0, float ry = 0, float rz = 0, int kind = 0) { Xf m = xfEuler(rx, ry, rz); m = scaled(m, s.x, s.y, s.z); m.t = p; inst(prim, m, rgb(col), kind); };
    auto face = [&](vec3 p, vec3 dir) { Xf o; o.x = norm(dir); o.y = V(0, 1, 0); o.z = cross(o.x, o.y); o.t = p; return o; };
    auto sh = [&](vec3 p, float rad) { Xf m = xfIdent(); m.x = V(rad * 2, 0, 0); m.y = V(0, 0.01f, 0); m.z = V(0, 0, rad * 2); m.t = V(p.x, 0.005f, p.z); inst(PR_CYL, m, V(0, 0, 0), 2, V(0, 0, 0), 0.35f); };
    auto talk = [&](int who) { return !script.empty() && script[li].who == who && lineShown < (int)strlen(script[li].text); };
    auto hop = [&](float speed, float hgt) { return fabsf(sinf(T * speed)) * hgt; };
    auto pip = [&](vec3 p, vec3 dir, float hh, bool walking) { actorPip(xfYaw(atan2f(dir.x, dir.z), p), hh, walking ? T * 10 : 0); sh(p, hh * 0.3f); };
    auto tree = [&](vec3 p, float s, u32 col) { box(PR_CYL, p + V(0, s * 0.5f, 0), V(s * 0.18f, s, s * 0.18f), 0x8A5A3A); box(PR_SPHERE, p + V(0, s * 1.25f, 0), V(s * 0.9f, s * 0.8f, s * 0.9f), col); box(PR_SPHERE, p + V(s * 0.25f, s * 1.55f, 0), V(s * 0.55f, s * 0.5f, s * 0.55f), col); };
    auto burst = [&](vec3 c, float t, u32 seed) {   // a firework, t in 0..1
        u32 hh = seed; for (int i = 0; i < 26; i++) { float z = rnd01(hh) * 2 - 1, a = rnd01(hh) * 2 * PI, rr = sqrtf(1 - z * z); vec3 d = V(rr * cosf(a), z, rr * sinf(a));
            float s = 0.25f * (1 - t); box(PR_SPHERE, c + d * (t * 4) - V(0, t * t * 1.5f, 0), V(s, s, s), PALETTE[(seed + i / 9) % NPAL], 0, 0, 0, 0); } };
    const vec3 toR = V(-1, 0, 0), toL = V(1, 0, 0), toCam = V(0, 0, -1);   // screen right is -x, the camera is at -z

    if (special == 0) {   // ---- A VERY IMPORTANT BATH
        box(PR_CUBE, V(0, 0.08f, 4), V(14, 0.16f, 0.2f), 0xFFFFFF);
        for (int i = -6; i <= 6; i++) box(PR_CUBE, V(i * 1.4f, 2.5f, 6), V(1.3f, 5, 0.1f), (i & 1) ? 0xBFE8FF : 0xE8F8FF);   // bathroom tiles on the back wall
        box(PR_CYL, V(3.2f, 3.6f, 5.8f), V(1.2f, 0.12f, 1.2f), 0xFFE14D, 90, 0, 0);   // a mirror
        // the tub: four walls and a floor on golden feet, full to the brim with bubbles
        box(PR_CUBE, V(0, 0.55f, 0), V(3.4f, 0.2f, 1.7f), 0xFFFFFF); box(PR_CUBE, V(0, 0.9f, -0.8f), V(3.4f, 0.9f, 0.16f), 0xFFFFFF); box(PR_CUBE, V(0, 0.9f, 0.8f), V(3.4f, 0.9f, 0.16f), 0xFFFFFF);
        box(PR_CUBE, V(1.65f, 0.95f, 0), V(0.16f, 1.0f, 1.7f), 0xFFFFFF); box(PR_CUBE, V(-1.65f, 0.95f, 0), V(0.16f, 1.0f, 1.7f), 0xFFFFFF);
        for (int i = 0; i < 4; i++) box(PR_SPHERE, V((i & 1) ? 1.4f : -1.4f, 0.22f, (i & 2) ? 0.6f : -0.6f), V(0.35f, 0.45f, 0.35f), GOLD, 0, 0, 0, 5);
        box(PR_CYL, V(-1.5f, 1.8f, 0.6f), V(0.12f, 0.9f, 0.12f), 0xC8C8D8); box(PR_CYL, V(-1.25f, 2.25f, 0.6f), V(0.1f, 0.5f, 0.1f), 0xC8C8D8, 0, 0, 90);   // the tap
        box(PR_CUBE, V(0, 1.2f, 0), V(3.1f, 0.06f, 1.45f), 0x9ADCFF);
        u32 bh = 77; for (int i = 0; i < 34; i++) { float x = rnd01(bh) * 2.8f - 1.4f, z = rnd01(bh) * 1.2f - 0.6f; float s = 0.25f + rnd01(bh) * 0.3f;
            float wob = sinf(T * 2 + i) * 0.03f; box(PR_SPHERE, V(x, 1.28f + wob, z), V(s, s * 0.8f, s), 0xFFFFFF); }
        for (int i = 0; i < 10; i++) { float ph = fmodf(T * 0.25f + i * 0.1f, 1.0f); float s = 0.12f + 0.08f * (i % 3); box(PR_SPHERE, V(sinf(i * 2.3f) * 1.3f + sinf(T + i) * 0.2f, 1.4f + ph * 4, cosf(i * 1.7f) * 0.5f), V(s, s, s), 0xE8FCFF); }
        // the Mayor, soaking, then struck by an idea
        float jump = (li == 3) ? hop(9, 0.35f) * tmax(0.0f, 1 - lt * 0.4f) : 0;
        actorDuck(face(V(0.2f, 1.0f + jump + sinf(T * 1.5f) * 0.04f, 0), norm(toR + toCam * 0.9f)), 1.0f, talk(WHO_DUCK), li == 5 ? 1.0f : 0.0f);
        if (li >= 3) { float k = clampf((li == 3 ? lt : 9) * 4, 0, 1), p = k * (1 + 0.15f * sinf(T * 8)); vec3 c = V(0.45f, 3.1f, 0);
            box(PR_SPHERE, c, V(0.6f, 0.7f, 0.6f) * p, 0xFFF4A0, 0, 0, 0, 5); box(PR_CYL, c - V(0, 0.45f * p, 0), V(0.3f, 0.25f, 0.3f) * p, 0xB8B8C8);
            for (int i = 0; i < 8; i++) { float a = i * PI / 4 + T * 0.5f; box(PR_CUBE, c + V(cosf(a), sinf(a), 0) * (0.75f * p), V(0.08f, 0.32f, 0.08f) * p, 0xFFE14D, 0, 0, a * 57.3f - 90); } }
        // Pip comes in from the right with a ball
        if (li >= 4) { float k = li == 4 ? smooth(0, 1, lt / 1.6f) : 1; vec3 p = V(lerpf(-8, -3.0f, k), (li == 6 ? hop(8, 0.5f) : 0), -0.6f);
            pip(p, k < 1 ? toL : norm(toL + toCam), 1.3f, k < 1); actorBall(p + V(1.0f, 0.55f, -0.3f), 0.55f, 5, -p.x * 1.8f); }
    }
    else if (special == 1) {   // ---- THE CAMPAIGN BUS: the world scrolls past a bouncing bus
        float sp = T * 7;
        for (int i = 0; i < 18; i++) { float x = fmodf(i * 7.3f - sp, 126.0f); if (x < 0) x += 126; x = 63 - x; float z = 8 + (i % 4) * 5.5f; tree(V(x, 0, z), 1.6f + (i % 3) * 0.5f, (i % 3) ? 0x5ACE5A : 0x8ADE6A); }
        for (int i = 0; i < 6; i++) { float x = fmodf(i * 21 - sp * 0.9f, 126.0f); if (x < 0) x += 126; x = 63 - x; vec3 p = V(x, 0, 30);   // little houses far away
            box(PR_CUBE, p + V(0, 1.5f, 0), V(4, 3, 3), PALETTE[i % NPAL]); box(PR_CONE, p + V(0, 3.9f, 0), V(5, 1.8f, 4), 0xE04A4A); }
        for (int i = 0; i < 14; i++) { float x = fmodf(i * 4.5f - sp, 63.0f); if (x < 0) x += 63; x = 31.5f - x; box(PR_CUBE, V(x, 0.07f, -1.6f), V(1.8f, 0.04f, 0.25f), 0xFFFFFF); }   // road markings
        box(PR_CUBE, V(0, 0.03f, 0.5f), V(140, 0.06f, 6.5f), 0x7A7A90);
        // the bus
        float bb = fabsf(sinf(T * 6)) * 0.12f; vec3 bp = V(0, 1.6f + bb, 0.5f);
        box(PR_CUBE, bp, V(6.5f, 2.2f, 2.4f), 0xFFE14D); box(PR_CUBE, bp + V(0, -0.75f, 0), V(6.55f, 0.35f, 2.45f), 0xFF6FA8);
        for (int i = 0; i < 5; i++) box(PR_CUBE, bp + V(-2.4f + i * 1.15f, 0.35f, -1.22f), V(0.9f, 0.7f, 0.04f), 0x9ADCFF);
        box(PR_CUBE, bp + V(3.27f, 0.35f, 0), V(0.04f, 0.8f, 2.0f), 0x9ADCFF); box(PR_SPHERE, bp + V(3.28f, -0.4f, -0.8f), V(0.2f, 0.2f, 0.2f), 0xFFF8D0); box(PR_SPHERE, bp + V(3.28f, -0.4f, 0.8f), V(0.2f, 0.2f, 0.2f), 0xFFF8D0);
        for (int i = 0; i < 4; i++) { vec3 wp = V((i & 1) ? 2.1f : -2.1f, 0.5f, (i & 2) ? 1.3f : -0.3f); box(PR_CYL, wp, V(1.0f, 0.4f, 1.0f), 0x2A2238, 90, T * 400, 0); box(PR_CYL, wp, V(0.45f, 0.42f, 0.45f), 0xD8D8E8, 90, 0, 0); }
        box(PR_CUBE, bp + V(0, -0.1f, -1.24f), V(3.4f, 0.45f, 0.03f), 0xFF3A5A);   // the VOTE DUCK banner
        for (int i = 0; i < 5; i++) box(PR_SPHERE, bp + V(-1.4f + i * 0.7f, -0.1f, -1.27f), V(0.22f, 0.22f, 0.05f), 0xFFFFFF);
        // the Mayor on the roof with a megaphone, waving at everything
        { Xf o = face(bp + V(0.5f, 1.1f + hop(5, 0.1f), 0), norm(toCam + toR * 0.3f)); actorDuck(o, 1.0f, talk(WHO_DUCK), 1);
          box(PR_CONE, bp + V(1.0f, 2.0f, -0.6f), V(0.35f, 0.7f, 0.35f), 0xFF8A20, 90, 0, 30); }
        // Pip, tied to the back, rolling a ball that picks up bits of the scenery
        { vec3 pp = V(-5.8f, 0, 0.2f); box(PR_CYL, V(-4.4f, 0.9f, 0.3f), V(0.04f, 2.6f, 0.04f), 0xC8A070, 0, 0, 70);
          pip(pp + V(0, hop(7, 0.08f), 0), toL, 1.2f, true); actorBall(pp + V(-1.2f, 0.75f, 0), 0.75f + 0.02f * li, 9, T * 9); }
        // Goose flies over with a banner, from line 4
        if (li >= 4) { float k = li == 4 ? lt / 5.0f : 1 + (li - 5) * 0.3f + lt / 5; vec3 gp = V(lerpf(22, -26, clampf(k, 0, 1)), 7.5f + sinf(T * 2) * 0.3f, 10);
          box(PR_CUBE, gp, V(3, 0.5f, 0.7f), 0xFFFFFF); box(PR_CUBE, gp + V(0.2f, 0, 0), V(0.8f, 0.1f, 4.5f), 0xC02040); box(PR_CUBE, gp + V(1.5f, 0.6f, 0), V(0.5f, 0.9f, 0.1f), 0xC02040);
          box(PR_CUBE, gp + V(-1.6f, 0, 0), V(0.08f, 1.6f * fabsf(sinf(T * 40)), 0.15f), 0xD8D8E8);
          actorGoose(face(gp + V(0.3f, 0.2f, 0), toR + toCam * 0.4f), 0.8f, talk(WHO_GOOSE));
          box(PR_CUBE, gp + V(5.5f, -0.2f, 0), V(6, 1.2f, 0.05f), 0xFFF4C8); for (int i = 0; i < 6; i++) box(PR_SPHERE, gp + V(3.3f + i * 0.9f, -0.2f, -0.05f), V(0.4f, 0.4f, 0.05f), GOLD, 0, 0, 0, 5);
          box(PR_CYL, gp + V(2.6f, -0.1f, 0), V(0.03f, 2.2f, 0.03f), 0x5A5A6A, 0, 0, 90); }
    }
    else if (special == 2) {   // ---- THE GREAT DEBATE
        box(PR_CUBE, V(0, 0.4f, 0.5f), V(12, 0.8f, 5), 0x5A3A8A); box(PR_CUBE, V(0, 0.82f, -1.95f), V(12, 0.06f, 0.1f), GOLD, 0, 0, 0, 5);
        for (int i = -5; i <= 5; i++) box(PR_CUBE, V(i * 1.3f, 4, 3.6f), V(1.25f, 6.5f, 0.2f), (i & 1) ? 0xC02040 : 0xE04060);   // curtain
        box(PR_CUBE, V(0, 6.6f, 3.4f), V(14, 1.0f, 0.3f), 0xC02040);
        for (int i = 0; i < 2; i++) { float a = T * 0.7f + i * PI; box(PR_CONE, V(sinf(a) * 4, 0.84f, 1.2f + cosf(a) * 0.5f), V(2.2f, 0.02f, 2.2f), 0xFFF4C8); }   // spotlights on the floor
        // podiums: the Duck's on the left (+x), the Goose's on the right, until it gets rolled up
        bool gone = li >= 6 || (li == 5 && lt > 1.3f);
        auto podium = [&](float x, u32 c) { box(PR_CUBE, V(x, 1.5f, 0), V(1.3f, 1.4f, 0.9f), c); box(PR_CUBE, V(x, 2.25f, -0.05f), V(1.5f, 0.12f, 1.1f), 0xFFFFFF); box(PR_SPHERE, V(x, 1.6f, -0.47f), V(0.6f, 0.6f, 0.05f), 0xFFFFFF);
            box(PR_CYL, V(x - 0.2f, 2.6f, -0.2f), V(0.04f, 0.6f, 0.04f), 0x2A2238, 20, 0, 0); box(PR_SPHERE, V(x - 0.2f, 2.9f, -0.3f), V(0.14f, 0.14f, 0.14f), 0x2A2238); };
        podium(2.6f, 0xFFD83A);
        if (!gone) podium(-2.6f, 0xF6F6FA);
        bool angry = li >= 6; float gj = angry ? hop(10, 0.4f) : 0;
        actorDuck(face(V(2.6f, 2.3f + hop(3, 0.05f), 0.6f), norm(toR + toCam * 1.2f)), 1.0f, talk(WHO_DUCK), li == 4 ? 1 : 0);
        actorGoose(face(V(gone ? -1.4f : -2.6f, (gone ? 0.82f : 2.25f) + gj, gone ? -0.4f : 0.6f), norm(toL + toCam * 1.2f)), 1.05f, talk(WHO_GOOSE));
        if (li >= 5) { float k = li == 5 ? smooth(0, 1, lt / 1.4f) : 1; float bx = li == 5 ? lerpf(-12, -3.4f, k) : -3.4f - tmin(3.0f, lt * 0.5f); float rad = 0.9f + (gone ? 0.25f : 0);
            actorBall(V(bx, 0.82f + rad, -0.9f), rad, 21, -bx * 1.2f); pip(V(bx - rad - 0.4f, 0.82f, -0.9f), toL, 1.1f, true);
            if (gone) { Xf o = xfEuler(0, 0, -bx * 69); vec3 c = V(bx, 0.82f + rad, -0.9f) + rot(o, V(0, rad * 1.05f, 0)); box(PR_CUBE, c, V(0.8f, 0.9f, 0.6f), 0xF6F6FA, 0, 0, -bx * 69); } }
        // the audience: rows of bobbing heads in front of the stage
        for (int row = 0; row < 3; row++) for (int i = 0; i < 16; i++) { u32 hh = (u32)(row * 31 + i) * 2654435761u; float x = -7.5f + i + (row & 1) * 0.5f; float b = fabsf(sinf(T * (5 + rnd01(hh) * 3) + i)) * 0.15f * (li >= 6 ? 2.0f : 1.0f);
            vec3 p = V(x * 0.8f, 0.1f + row * 0.2f + b, -3.6f - row * 0.6f); box(PR_SPHERE, p, V(0.48f, 0.48f, 0.48f), PALETTE[rnd32(hh) % NPAL]); }
    }
    else if (special == 3) {   // ---- HOT TUB TRUCE
        // the mountain, the spa lodge, pine trees, and a string of party lights
        box(PR_CONE, V(-6, 8, 60), V(50, 18, 30), 0x6A6AA8); box(PR_CONE, V(-6, 14.8f, 60), V(14, 5, 8.4f), 0xFFFFFF);
        box(PR_CUBE, V(0, 1.8f, 8), V(7, 3.6f, 3), 0x9A6A4A); box(PR_CONE, V(0, 4.6f, 8), V(9, 2.4f, 4.2f), 0x5A3A4A);
        for (int i = 0; i < 3; i++) box(PR_CUBE, V(-2.2f + i * 2.2f, 2.0f, 6.48f), V(1.1f, 1.0f, 0.05f), 0xFFD88A, 0, 0, 0, 5);   // warm windows
        box(PR_CUBE, V(0, 3.4f, 6.45f), V(3.4f, 0.5f, 0.06f), 0xFFF4C8);   // the SPA sign
        for (int i = 0; i < 6; i++) { float x = (i < 3 ? -7.5f : 7.5f) + (i % 3) * (i < 3 ? -2.2f : 2.2f); box(PR_CONE, V(x, 2.2f, 6 + (i % 2) * 2), V(2.2f, 4.4f, 2.2f), 0x2A5A4A); box(PR_CONE, V(x, 3.8f, 6 + (i % 2) * 2), V(1.6f, 1.2f, 1.6f), 0xF4F4FF); }
        for (int i = 0; i < 6; i++) { float x = -6 + i * 2.4f; if (fabsf(x) < 1.5f) continue; box(PR_CYL, V(x, 1.0f, 4.5f), V(0.1f, 2.0f, 0.1f), 0x5A4A3A); }
        for (int i = 0; i < 24; i++) { float x = -4.8f + i * 0.42f, sag = 0.35f * sinf(fmodf(x + 4.8f, 2.4f) / 2.4f * PI); box(PR_SPHERE, V(x, 2.0f - sag, 4.5f), V(0.16f, 0.2f, 0.16f), fmodf(T * 2 + i * 0.4f, 2.0f) < 1.2f ? PALETTE[i % NPAL] : 0xFFF4C8, 0, 0, 0, 5); }
        // the pool: a ring of rocks, warm water, steam rising
        for (int i = 0; i < 22; i++) { float a = i * 2 * PI / 22; u32 hh = (u32)i * 7919u; float s = 0.7f + rnd01(hh) * 0.5f; box(PR_SPHERE, V(cosf(a) * 3.6f, 0.2f, 1 + sinf(a) * 2.3f), V(s * 1.2f, s * 0.7f, s), 0x8A8AA0); }
        box(PR_CYL, V(0, 0.15f, 1), V(7.0f, 0.12f, 4.6f), 0x7ADCE0);
        for (int i = 0; i < 12; i++) { float ph = fmodf(T * 0.2f + i / 12.0f, 1.0f); float s = (0.2f + ph * 0.45f) * tmin(1.0f, (1 - ph) * 4); box(PR_SPHERE, V(sinf(i * 2.1f) * 2.5f + sinf(T * 0.5f + i) * 0.3f, 0.5f + ph * 3.0f, 1.6f + cosf(i * 1.3f) * 1.0f), V(s, s * 0.7f, s), 0xF4F4FF); }
        // the bathers, each with a little towel folded on the head
        float dj = li >= 6 ? hop(9, 0.7f) : 0, bobD = sinf(T * 1.2f) * 0.04f, bobG = sinf(T * 1.1f + 1) * 0.04f;
        actorDuck(face(V(1.4f, -0.05f + bobD + dj, 1.0f), norm(toR + toCam * 1.5f)), 1.0f, talk(WHO_DUCK));
        box(PR_CUBE, V(1.65f, 1.52f + bobD + dj, 1.0f), V(0.4f, 0.1f, 0.35f), 0xFFFFFF, 0, 20, 0);
        if (li >= 2) { float k = li == 2 ? smooth(0, 1, lt / 1.0f) : 1; actorGoose(face(V(-1.6f, lerpf(-1.2f, -0.15f, k) + bobG, 1.2f), norm(toL + toCam * 1.5f)), 1.0f, talk(WHO_GOOSE));
            box(PR_CUBE, V(-1.9f, lerpf(-1.2f, -0.15f, k) + bobG + 1.55f, 1.2f), V(0.4f, 0.1f, 0.35f), 0xFFFFFF, 0, -20, 0); }
        pip(V(0.1f, 0.3f, -1.7f), toCam, 1.0f, false);   // Pip sits on the edge, feet in
        for (int i = 0; i < 5; i++) { float a = T * 0.3f + i * 1.256f; vec3 p = V(cosf(a) * 2.2f, 0.3f + sinf(T * 2 + i) * 0.03f, 1 + sinf(a) * 1.1f);   // a flotilla of rubber ducks
            box(PR_SPHERE, p, V(0.3f, 0.22f, 0.25f), 0xFFD83A); box(PR_SPHERE, p + V(0.08f, 0.15f, 0), V(0.18f, 0.18f, 0.18f), 0xFFD83A); box(PR_CUBE, p + V(0.2f, 0.15f, 0), V(0.1f, 0.03f, 0.08f), 0xFF8A20); }
    }
    else if (special == 4) {   // ---- LAUNCH NIGHT
        float launch = li >= 4 ? tmax(0.0f, lt - 1.5f) : 0; if (li >= 5) launch = 6 + lt;
        float up = launch * launch * 1.2f, shakeX = (li == 4 && lt > 0.5f) ? sinf(T * 60) * 0.05f : 0;
        box(PR_CUBE, V(0, 0.25f, 3), V(5, 0.5f, 5), 0x8A8AA0); box(PR_CUBE, V(0, 0.52f, 3), V(4.6f, 0.05f, 4.6f), 0xFFE14D);
        for (int i = 0; i < 2; i++) { float x = i ? 1.8f : -1.8f; box(PR_CUBE, V(x, 3.5f, 4.6f), V(0.3f, 6.5f, 0.3f), 0xC04040); }   // the gantry
        if (up < 200) { vec3 rp = V(shakeX, 0.6f + up, 3);
            box(PR_CYL, rp + V(0, 3, 0), V(1.6f, 6, 1.6f), 0xF6F6FA); box(PR_CYL, rp + V(0, 4.5f, 0), V(1.62f, 0.5f, 1.62f), 0xC02040); box(PR_CONE, rp + V(0, 6.9f, 0), V(1.6f, 1.8f, 1.6f), 0xC02040);
            box(PR_CYL, rp + V(0, 3.5f, -0.78f), V(0.6f, 0.6f, 0.1f), 0x9ADCFF, 90, 0, 0);
            for (int i = 0; i < 4; i++) { float a = i * 90.0f + 45; box(PR_CUBE, rp + V(sinf(a / 57.3f) * 0.95f, 0.6f, cosf(a / 57.3f) * 0.95f), V(0.12f, 1.4f, 0.9f), 0xC02040, 0, a, 0); }
            actorGoose(face(rp + V(0, 7.6f, 0), norm(toCam + toR * 0.3f)), 1.1f, false, true);   // the solid gold statue on top
            if (li >= 4 && lt > 0.4f) { float fl = 1 + 0.25f * sinf(T * 50); box(PR_CONE, rp + V(0, -0.9f * fl, 0), V(1.2f, 2.0f * fl, 1.2f), 0xFF8A20, 180, 0, 0, 5); box(PR_CONE, rp + V(0, -0.6f, 0), V(0.7f, 1.3f * fl, 0.7f), 0xFFF4A0, 180, 0, 0, 5); }
            u32 hh = 3; if (li >= 4 && lt > 0.4f) for (int i = 0; i < 20; i++) { float ph = fmodf(T * 0.8f + i * 0.05f, 1.0f); float s = (0.4f + ph * 1.2f) * tmin(1.0f, (1 - ph) * 3); float a = rnd01(hh) * 2 * PI;
                box(PR_SPHERE, V(cosf(a) * ph * 5, 0.6f + ph * 0.8f + tmin(up, 3.0f) * (1 - ph), 3 + sinf(a) * ph * 3), V(s, s * 0.7f, s), ph < 0.2f ? 0xFFE8C8 : 0xD8D8E8); } }
        // the control desk, Goose at it
        box(PR_CUBE, V(4.6f, 0.7f, 1.6f), V(1.8f, 1.4f, 1.0f), 0x5A5A7A); box(PR_CUBE, V(4.6f, 1.45f, 1.5f), V(1.9f, 0.1f, 1.1f), 0x3A3A5A, -20, 0, 0);
        for (int i = 0; i < 6; i++) box(PR_SPHERE, V(4.0f + (i % 3) * 0.6f, 1.55f, 1.35f + (i / 3) * 0.3f), V(0.16f, 0.1f, 0.16f), fmodf(T * 3 + i * 0.7f, 2.0f) < 1 ? PALETTE[i % NPAL] : 0x2A2238);
        actorGoose(face(V(3.4f, hop(li >= 4 ? 8.0f : 2.0f, li >= 4 ? 0.3f : 0.04f), 0.6f), norm(toCam + toR * 0.6f)), 1.2f, talk(WHO_GOOSE));
        // Duck and Pip, peeking out of a bush
        bool peek = li >= 3; float py = peek ? 0.5f + hop(2, 0.05f) : -1.5f;
        actorDuck(face(V(-4.6f, py, 1.4f), norm(toL + toCam * 0.6f)), 1.0f, talk(WHO_DUCK)); if (li >= 5) pip(V(-3.4f, 0.2f, 0.6f), norm(toL + toCam), 1.1f, false);
        for (int i = 0; i < 6; i++) box(PR_SPHERE, V(-4.6f + (i % 3) * 0.7f - 0.7f, 0.45f + (i / 3) * 0.35f, 1.0f + (i & 1) * 0.3f), V(1.1f, 0.9f, 0.9f), (i & 1) ? 0x3A8A4A : 0x4AA05A);
        for (int i = 0; i < 6; i++) tree(V(-14 + i * 5.6f + (i & 1), 0, 14 + (i % 3) * 3), 2.2f, 0x2A6A4A);
    }
    else {   // ---- ELECTION NIGHT
        box(PR_CUBE, V(0, 0.5f, 1.5f), V(10, 1.0f, 4), 0x3A2A6A); for (int i = 0; i < 12; i++) box(PR_SPHERE, V(-4.6f + i * 0.84f, 1.0f, -0.48f), V(0.25f, 0.25f, 0.1f), fmodf(T * 4 + i * 0.5f, 2.0f) < 1 ? 0xFFE14D : 0xFF6FA8, 0, 0, 0, 5);   // marquee bulbs
        box(PR_CUBE, V(0, 4.8f, 4), V(9, 4.5f, 0.2f), 0xFFF4C8); box(PR_CUBE, V(0, 4.8f, 3.85f), V(8.4f, 3.9f, 0.05f), 0xFF6FA8);
        for (int i = 0; i < 9; i++) box(PR_SPHERE, V(-3.6f + i * 0.9f, 4.8f + sinf(T * 3 + i) * 0.2f, 3.75f), V(0.6f, 0.6f, 0.05f), PALETTE[i % NPAL]);
        for (int i = 0; i < 10; i++) { float x = (i < 5 ? -5.3f : 5.3f) + sinf(T + i) * 0.1f; float y = 2 + (i % 5) * 0.9f + sinf(T * 1.5f + i) * 0.15f; box(PR_CYL, V(x, y - 0.8f, 1.5f), V(0.02f, 1.6f, 0.02f), 0xFFFFFF); box(PR_SPHERE, V(x, y, 1.5f), V(0.6f, 0.72f, 0.6f), PALETTE[(i * 3) % NPAL]); }   // balloons
        bool won = li >= 3; float dance = won ? hop(6, 0.35f) : 0;
        actorDuck(face(V(0, 1.0f + dance, 1.2f), norm(toCam + toR * (won ? sinf(T * 3) : 0.0f))), 1.25f, talk(WHO_DUCK), won ? 1.0f : 0.0f);
        if (won) box(PR_CYL, V(0.2f, 3.35f + dance, 1.2f), V(0.5f, 0.08f, 0.5f), GOLD, 0, 0, 0, 5);   // a little crown on the hat
        actorGoose(face(V(-2.8f, 1.0f + (li >= 8 ? hop(5, 0.2f) : 0), 1.4f), norm(toCam + toL * 0.8f)), 1.0f, talk(WHO_GOOSE));
        pip(V(2.6f, 1.0f + (li >= 8 ? hop(7, 0.9f) : hop(3, 0.05f)), 1.0f), norm(toCam + toR * 0.5f), 1.3f, false);
        // fireworks and confetti once the winner is announced
        if (li >= 3) { for (int k = 0; k < 5; k++) { float per = 2.2f + k * 0.3f, t0 = fmodf(T + k * 0.9f, per) / per; u32 sd = (u32)((T + k * 0.9f) / per) * 97 + k * 13;
                vec3 c = V((k & 1 ? 1 : -1) * (7.5f + (sd % 3) * 1.5f) + (k == 4 ? 7.5f : 0), 7.5f + (sd % 4) * 0.8f + (k == 4 ? 2 : 0), 12); if (t0 < 0.25f) box(PR_SPHERE, c - V(0, (0.25f - t0) * 30, 0), V(0.25f, 0.6f, 0.25f), 0xFFF4A0, 0, 0, 0, 5); else burst(c, (t0 - 0.25f) / 0.75f, sd); }
            for (int i = 0; i < 60; i++) { u32 hh = (u32)i * 2246822519u; float x = rnd01(hh) * 14 - 7, ph = fmodf(T * (0.15f + rnd01(hh) * 0.1f) + rnd01(hh), 1.0f);
                box(PR_CUBE, V(x + sinf(T * 2 + i) * 0.3f, 8 - ph * 8, rnd01(hh) * 4 - 1.5f), V(0.12f, 0.02f, 0.18f), PALETTE[i % NPAL], T * 200 + i * 30, i * 40.0f, T * 150); } }
        // the crowd, cheering
        for (int row = 0; row < 3; row++) for (int i = 0; i < 16; i++) { u32 hh = (u32)(row * 37 + i) * 2654435761u; float x = -7.5f + i + (row & 1) * 0.5f;
            float b = fabsf(sinf(T * (5 + rnd01(hh) * 3) + i)) * (li >= 3 ? 0.3f : 0.06f); box(PR_SPHERE, V(x * 0.8f, 0.1f + row * 0.2f + b, -3.6f - row * 0.6f), V(0.48f, 0.48f, 0.48f), PALETTE[rnd32(hh) % NPAL]); }
    }
    buildUI(f);
}
