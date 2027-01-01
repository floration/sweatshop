// laybones.h - part of struct Game: what bones.h says, put into a zone. The trenches are dug while the ground is still being made, the bones come last.
    static void digTrenches(World& w, const ZoneD& Z) {   // as deep as it says in the middle, and what was dug out lies along its edges
        for (auto& b : Z.bones) {
            if (b.kind != BK_TRENCH || b.deep <= 0) continue;
            const float half = trenchWide(b) * .5f, rim = tmax(1.3f, CELL), out_ = half + rim * 2; std::vector<float> by(HN * HN, 1e9f); const int R = (int)(out_ / CELL) + 2; const size_t n = b.line.size();
            for (size_t i = 0; i < n; i++) {
                const vec3 a = V(b.line[i].first, 0, b.line[i].second), d = i + 1 < n ? delta(V(b.line[i + 1].first, 0, b.line[i + 1].second), a) : V(0, 0, 0); const float q = d.x * d.x + d.z * d.z; const int S = tmax(1, (int)(sqrtf(q) / CELL) + 1); std::vector<int> cells;
                for (int s = 0; s <= S; s++) { const int cx_ = (int)floorf((a.x + d.x * s / S) / CELL + .5f), cz_ = (int)floorf((a.z + d.z * s / S) / CELL + .5f); for (int z = -R; z <= R; z++) for (int x = -R; x <= R; x++) cells.push_back(((cz_ + z) & (HN - 1)) * HN + ((cx_ + x) & (HN - 1))); } std::sort(cells.begin(), cells.end()); cells.erase(std::unique(cells.begin(), cells.end()), cells.end());
                for (int c : cells) { const vec3 p = delta(V((c % HN) * CELL, 0, (c / HN) * CELL), a); const float t = q > .0001f ? clampf((p.x * d.x + p.z * d.z) / q, 0, 1) : 0, ex = p.x - d.x * t, ez = p.z - d.z * t; by[c] = tmin(by[c], sqrtf(ex * ex + ez * ez)); } }
            for (int c = 0; c < HN * HN; c++) if (by[c] < out_) w.h[c] += by[c] < half ? -b.deep * (1 - smooth(half * .45f, half, by[c])) : tmin(.35f, b.deep * .2f) * sinf(PI * (by[c] - half) / (out_ - half));
            auto near_ = [&](vec3 p, float gap) { return boneDist(b, p.x, p.z) < gap; }; w.removeProps([&](const Prop& p) { return near_(p.pos, out_ + .6f); }); std::vector<Wire> keep; for (auto& q : w.wires) if (!near_(q.a, out_ + 1) && !near_(q.b, out_ + 1)) keep.push_back(q); w.wires = keep; } }

    static const size_t BONES_MOST = 20000;   // in one zone
    static void layBones(Area& a, const ZoneD& Z, const std::function<float(vec3)>& ground) {
        for (auto& o : Z.obs) if (o.kind == OB_BONE) { vec3 p = canon(V(o.x, 0, o.z)); p.y = ground(p); if (p.y > -100) { p.y += o.up; a.bones.push_back({ p, o.yaw, o.big, o.full, 1, o.type }); } }
        static const int OF[2][20] = { { 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 5, 5, 6, 7, 1, 8, 8, 9 }, { 2, 2, 2, 2, 2, 3, 3, 4, 4, 5, 6, 7, 1, 8, 9, 9, 9, 9, 9, 9 } };   // what lies there besides skulls, in the open and in a trench
        for (auto& b : Z.bones) {
            u32 r = b.seed * 48271u | 1; const bool pit = b.kind == BK_TRENCH; const float L = boneLen(b), w = pit ? trenchWide(b) : b.wide; const int n = tmin(boneCount(b), (int)BONES_MOST);
            std::vector<float> at(b.line.size(), 0); for (size_t i = 1; i < at.size(); i++) { const vec3 d = delta(V(b.line[i].first, 0, b.line[i].second), V(b.line[i - 1].first, 0, b.line[i - 1].second)); at[i] = at[i - 1] + sqrtf(d.x * d.x + d.z * d.z); }
            for (int k = 0; k < n && a.bones.size() < BONES_MOST; k++) {
                const float u = rnd01(r) * (L + w * .785f) - w * .39f, v1 = rnd01(r), v2 = rnd01(r), v3 = rnd01(r), v = pit ? (v1 - .5f) * .84f : (v1 + v2 + v3 - 1.5f) * .667f, an = rnd01(r) * 2 * PI, far_ = sqrtf(v1) * w * (pit ? .42f : .25f + .25f * v2); size_t i = 1; while (i + 1 < at.size() && at[i] < u) i++; vec3 p;
                if (u < 0 || u > L || b.line.size() < 2) { const auto& e = u > L ? b.line.back() : b.line.front(); p = V(e.first + sinf(an) * far_, 0, e.second + cosf(an) * far_); }   // the round ends
                else { const vec3 s = V(b.line[i - 1].first, 0, b.line[i - 1].second), d = delta(V(b.line[i].first, 0, b.line[i].second), s); const float q = tmax(.001f, at[i] - at[i - 1]), t = clampf((u - at[i - 1]) / q, 0, 1); p = s + d * t + V(-d.z / q, 0, d.x / q) * (v * w); }
                p = canon(p); const float g = ground(p); const u32 h = rnd32(r); const float pick = rnd01(r), s1 = rnd01(r), s2 = rnd01(r), s3 = rnd01(r), yaw = rnd01(r) * 2 * PI; if (g < -100 || (!a.sky() && a.w.poolAt(V(p.x, g, p.z)) >= 0)) continue; const int kind = pick < b.skulls ? 0 : OF[pit][(h >> 3) % 20];
                Bone q; q.pic = BONE_AT[kind] + (int)((h >> 10) % (u32)(BONE_AT[kind + 1] - BONE_AT[kind])); q.yaw = yaw; q.size = b.size * (.90f + .2f * s1); q.age = clampf(b.age + (s2 - .5f) * .45f, 0, 1);
                const float mid = pit ? 1 - tmin(1.0f, boneDist(b, p.x, p.z) / (w * .5f)) : 0, pile = pit ? tmin(.38f, b.deep * .24f) * tmin(1.0f, mid * 2.2f) : 0; q.light = pit ? .50f + .5f * s3 : .86f + .14f * s1; p.y = g + pile * s3 - .03f * s1 * q.size; q.pos = p; a.bones.push_back(q); } } }

    static float caveFloor(const World& w, float x, float z, float below) {   // the floor of the highest acid tunnel or hollow there that's lower than that. -1e9: there is none
        const float h = w.height(x, z); float best = -1e9f; auto offer = [&](float y) { if (y > h - .6f) return; const float g = w.ground(V(x, y, z)); if (g < below - .25f && g > best && g < y - .2f) best = g; };
        for (auto& q : w.halls) { const vec3 d = delta(V(x, 0, z), q.c); if (d.x * d.x + d.z * d.z < q.r * q.r * .9f) offer(tmin(q.c.y, h - 1)); }
        for (auto& q : w.bores) { const vec3 ab = delta(q.b, q.a), p = delta(V(x, 0, z), q.a); const float dd = ab.x * ab.x + ab.z * ab.z; if (dd < .5f) continue; const float t = clampf((p.x * ab.x + p.z * ab.z) / dd, 0, 1), ex = p.x - ab.x * t, ez = p.z - ab.z * t; if (ex * ex + ez * ez < q.r * q.r * .8f) offer(q.a.y + ab.y * t); }
        return best; }
