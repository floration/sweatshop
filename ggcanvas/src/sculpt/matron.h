    // ---- 6 -------------------------------------------------------------------------------------------------------------
    // Part of struct Maker, see shows.h. Carved from one block by taking stone away, nothing put on. How deep each place goes is in
    // carve.h; the tools only get where they fit.
    struct Way { v3 d, r, u; };
    static Way way(float az, float el, float roll) { const float g = az * RAD, e = el * RAD; const v3 d = { -sinf(g) * cosf(e), -sinf(e), -cosf(g) * cosf(e) }; v3 r = { cosf(g), 0, -sinf(g) }; r = turn(r, d, roll * RAD); return { d, r, cross(r, d) }; }
    // Straight in from one side, blow beside blow, until only leave is left on it. before: the tool that was here last, so its work is not done twice
    v3 blk = { 80, 286, 61 }; float off = 130; // half width, height and half depth of the block, and how far away a blow starts
    void hew(Depths& D, Way w, v3 c, float W, float H, float R, float leave, float gap, float rag, float before = 0, float beforeLeave = 0) {
        const int nx = (int)(W / gap), ny = (int)(H / gap);
        for (int j = 0; j <= ny; j++) for (int i = 0; i <= nx; i++) {
            const v3 o = c + w.r * ((i - nx * .5f + (j & 1) * .5f) * gap) + w.u * ((j - ny * .5f) * gap) - w.d * off; float t = D.sink(o, w.d, R + leave, off * 2); if (t == -1 && off > 130) { /* nothing in the way: right through and out the other side */ for (t = off * 2; t > 30; t -= 1.5f) { const v3 e = o + w.d * t; if (fabsf(e.x) < blk.x + 1 && fabsf(e.z) < blk.z + 1 && e.y > 20 && e.y < blk.y + 1) break; } } if (t < 30) continue; const v3 q = o + w.d * t; if (q.y < 4) continue;
            if (before > 0) { const v3 n = D.slope(q, .5f); const float more = before + beforeLeave - R - leave; if (D.dist(q + n * more) > before + beforeLeave - .15f) continue; }
            const float L = D.stone(q, -w.d, w.r, w.u, R, blk); if (L <= 0) continue; D.took(q, -w.d, L + R, R - rag); cut(S_LIMB, q, -w.d, w.u, { R, R, L / 2 + R }, 0, .04f, rag); }
    }
    // Along the form, stroke after stroke. A stroke goes on as long as it stays straight and clear of what has to remain.
    std::unordered_map<u64, int> seen; int turnNo = 0;
    void work(const Depths& D, Way w, v3 c, float W, float H, float R, float gap, float before, float fin, float drag) {
        turnNo++;
        const int nx = (int)(W / gap), ny = (int)(H / gap); std::vector<v3> q;
        auto clear = [&](v3 A, v3 d) { for (int k = 1; k < 4; k++) if (D.dist(A + d * (k * .25f)) < R - .06f) return false; return true; };
        auto strokes = [&]() {
            for (size_t a = 0; a < q.size();) { size_t b = a; while (b + 1 < q.size() && b - a < 12) { const v3 A = q[a], d = q[b + 1] - A; const float L = len(d); bool fine = L > .001f && L < 16; for (size_t k = a + 1; fine && k <= b; k++) { const v3 e = q[k] - A; fine = len(e - d * (dot(e, d) / (L * L))) < .03f + R * .004f; } if (!fine || !clear(A, d)) break; b++; }
                const v3 d = q[b] - q[a]; cut(S_LIMB, q[a], norm(d), w.d, { R, R, tmax(len(d), .02f) / 2 }, 0, fin, 0, drag); a =b > a && b + 1 < q.size() ? b : b + 1; }
            q.clear(); };
        for (int j = 0; j <= ny; j++) { for (int i = 0; i <= nx; i++) {
                const v3 o = c + w.r * ((i - nx * .5f) * gap) + w.u * ((j - ny * .5f) * gap) - w.d * off; const float t = D.sink(o, w.d, R, off * 2); if (t < 0) { strokes(); continue; }
                const v3 p_ = o + w.d * t, n = D.slope(p_, tmin(.5f, R * .5f)); const float facing = -dot(n, w.d); if (facing < .1f || p_.y < 14 || (before > 0 && D.dist(p_ + n * (before - R)) > before - .035f)) { strokes(); continue; }
                { const v3 k = (p_ - n * R + v3{ 100, 0, 100 }) * (.8f / gap); int& who = seen[(u64)k.x | (u64)k.y << 20 | (u64)k.z << 40]; if (who && who != turnNo) { strokes(); continue; } if (facing > .65f) who = turnNo; } // done well from another side already. Strokes that only graze a place do not count

                if (!q.empty() && len(q.back() - p_) > gap * 6) strokes(); q.push_back(p_); }
            strokes(); }
    }
    // Pumice over the whole figure: takes the ridges between the strokes down. The base is left alone.
    void rub(int times, v3 c = { 0, 170, 0 }, float r = 170) { for (int i = 0; i < times; i++) { Op o = p.make(K_SMOOTH, S_BALL, c); o.dim[0] = o.dim[1] = r; o.axis[3] = r - 24; o.p1[0] = .6f; o.p1[2] = .5f; o.p1[3] = .3f; o.fl[0] = F_CUT | F_GROW; go(o); if (i % 4 == 3) p.tidy({ 0, c.y - 24, 0 }, 260); } p.tidy({ 0, c.y - 24, 0 }, 260); }
    void matron() {
        fresh(M_CARRARA, 0, { 160, 286, 122 }, .18f); a.title = SHOW[5].name; Studio& s = stage({ -14, 4, 960, { 0, 141, 0 } }, 0, .105f, .098f, .09f); s.nlamp = 3; s.lamp[0] = lamp(0, -66, 44, 760, 170, 260, 190, 5300); s.lamp[1] = lamp(0, 72, 12, 900, 500, 700, 13, 6200); s.iso = 130; s.lamp[2] = lamp(0, 152, 44, 700, 140, 500, 90, 6000); s.lamp[0].aim = .6f; s.stop = 8; s.focal = 105; s.aspect = 4; s.amb = .035f; s.backDist = 900; s.vignette = .3f;
        step("Marking the block and measuring the depths", 0); Depths D; D.measure({ -86, 0, -66 }, { 86, 292, 66 }, .5f); { const v3 c = D.fromHead({ 0, -20, 40 }); D.measure({ -34, 146, 6 }, { 22, 292, 62 }, .3f); D.measure(c - v3{ 20, 27, 20 }, c + v3{ 20, 27, 20 }, .2f); }
        const v3 mid = { 0, 146, 0 }; static const float AZ[7] = { 0, 45, -45, 90, -90, 135, -135 };
        step("Knocking off the waste with the pitching tool", .03f); for (int i = 0; i < 7; i++) { hew(D, way(AZ[i], 0, 0), mid, i ? 190.0f : 160.0f, 292, 11, 6, 10, 2); part = .03f + .08f * i / 7; } hew(D, way(0, 60, 0), mid, 160, 200, 11, 6, 10, 2); hew(D, way(180, 50, 0), mid, 160, 200, 11, 5, 10, 2);
        step("Closer, with the point chisel", .11f); for (int i = 0; i < 5; i++) hew(D, way(AZ[i] * .9f, i ? 12.0f : 0.0f, 24), mid, 260, 320, 5.5f, 2.2f, 4.6f, .7f, 11, 6); hew(D, way(0, 62, 10), mid, 170, 200, 5.5f, 2.2f, 4.6f, .7f, 11, 6);
        hew(D, way(180, 0, 24), mid, 260, 320, 5.5f, 2.2f, 4.6f, .7f, 11, 6);
        step("Into the hollows with the drill and the round gouge", .2f); for (int i = 0; i < 5; i++) { hew(D, way(AZ[i] * .8f, i ? 8.0f : 0.0f, 0), mid, 180, 292, 2.6f, .5f, 2.1f, .15f, 5.5f, 2.2f); part = .2f + .1f * i / 5; } for (int i = 0; i < 3; i++) hew(D, way(AZ[i] * .6f, 4, 0), mid, 180, 292, 1.2f, .12f, .95f, 0, 2.6f, .5f);
        static const float FZ[11] = { 0, 40, -40, 80, -80, 0, 30, -30, 180, 130, -130 }, FE[11] = { 0, 5, 5, 0, 0, 42, -38, -38, 5, 15, 15 }, FR[11] = { 62, 50, -50, 70, -70, 20, 60, -60, 60, 70, -70 };
        struct Pass { float R, gap, before, fin; const char* say; }; static const Pass P[4] = { { 12, 2.2f, 0, .3f, "Flat chisel over the broad places" }, { 5, 1.5f, 12, .3f, "Round gouge along the folds" }, { 2.1f, .8f, 5, .34f, "Smaller gouges, down into the channels" }, { .95f, .5f, 2.1f, .36f, "Rasps and rifflers" } };
        for (int n = 0; n < 4; n++) { step(P[n].say, .38f + n * .12f); seen.clear(); for (int i = 0; i < 11; i++) { if (n > 1 && i > 7) continue; work(D, way(FZ[i], FE[i], FR[i]), mid, 300, 330, P[n].R, P[n].gap, P[n].before, P[n].fin, 0); part = .38f + .12f * (n + i / 11.0f); }
            if (n >= 2) rub(n == 2 ? 10 : 7); }
        // a plain molding around the plinth: a hollow, and the upper edge rounded off by a flat cut at 45 degrees
        for (int k = -1; k < 2; k += 2) { cut(S_LIMB, { -90, 11, k * 62.0f }, { 1, 0, 0 }, { 0, 1, 0 }, { 3, 3, 90 }, 0, .4f); cut(S_LIMB, { k * 81.0f, 11, -70 }, { 0, 0, 1 }, { 0, 1, 0 }, { 3, 3, 70 }, 0, .4f); cut(S_BOX, { 0, 18.5f, k * 60.0f }, norm(v3{ 0, 1, (float)k }), { 1, 0, 0 }, { 95, 8, 5 }, .1f, .4f); cut(S_BOX, { k * 79.0f, 18.5f, 0 }, norm(v3{ (float)k, 1, 0 }), { 0, 0, 1 }, { 75, 8, 5 }, .1f, .4f); }
        step("The face and the hand, with the smallest tools", .86f); seen.clear(); const v3 c = D.fromHead({ 0, -20, 60 }), h = v3{ -9, 152, 34 } * D.S; static const float DZ[7] = { -17, 20, -55, -17, -17, 25, -60 }, DE[7] = { -5, 0, 0, 35, -42, -35, -35 }; for (int i = 0; i < 7; i++) { const Way w = way(DZ[i], DE[i], 30.0f * i); work(D, w, c, 46, 58, .45f, .3f, .95f, .45f, 0); work(D, w, h, 46, 50, .45f, .32f, .95f, .45f, 0); }
        step("Rubbing the skin down with pumice", .94f); smooth(D.fromHead({ 0, -20, 78 }), 14, 2, .5f, .5f); smooth(h, 14, 2, .5f, .5f); p.tidy({ 0, 146, 0 }, 260); p.fallOff();
        { Op o = p.all(K_COAT); o.fl[1] = 7; o.fl[2] = 0; o.drag[0] = -9; o.col[0] = .82f; o.col[1] = .79f; o.col[2] = .73f; o.p1[0] = .8f; go(o); } p.weigh(true); step("Done", 1);
    }
