// flesh.h - included inside struct Game. Poses the sculpted parts from sculpt.h and draws the shapes everything else is
// made of. Whatever moves carries its own texture space (VV::m), so the skin sticks to the body.

    // a sculpted part. own: what its M_OWN surface is made of. ortho: the bones are plain scalings, possibly squashed
    void emit(std::vector<VV>& out, const Sculpt& s, int lod, const BoneM* m, int own, int L, int G = 0, bool ortho = false) {
        const SMesh& q = s.lod[lod]; if (q.ix.empty()) return; static std::vector<VV> t; if (t.size() < q.v.size()) t.resize(q.v.size()); if (own == SKIN) own = T_DEAD;
        BoneM nm; if (ortho) { nm.x = m[0].x * (1 / tmax(dot(m[0].x, m[0].x), 1e-12f)); nm.y = m[0].y * (1 / tmax(dot(m[0].y, m[0].y), 1e-12f)); nm.z = m[0].z * (1 / tmax(dot(m[0].z, m[0].z), 1e-12f)); }
        for (size_t i = 0; i < q.v.size(); i++) { const SVert& v = q.v[i]; const BoneM& a = m[v.b0]; vec3 p = a.x * v.p.x + a.y * v.p.y + a.z * v.p.z + a.t, n = ortho ? nm.x * v.n.x + nm.y * v.n.y + nm.z * v.n.z : a.x * v.n.x + a.y * v.n.y + a.z * v.n.z;
            if (v.w < 1) { const BoneM& b = m[v.b1]; p = p * v.w + (b.x * v.p.x + b.y * v.p.y + b.z * v.p.z + b.t) * (1 - v.w); n = n * v.w + (b.x * v.n.x + b.y * v.n.y + b.z * v.n.z) * (1 - v.w); }
            int ty = v.mat == M_OWN ? own : v.mat == M_HOLE ? T_PUPIL : v.mat; VV& o = t[i]; o.x = p.x; o.y = p.y; o.z = p.z; o.d = packD(ty, 3, L, 0, v.mat == M_HOLE ? 255 : 0, G); o.n = packN(norm(n)) | (u32)v.occ << 24; o.m = v.loc; }
        size_t n0 = out.size(); out.resize(n0 + q.ix.size()); VV* w_ = out.data() + n0; for (u32 i : q.ix) *w_++ = t[i];
    }
    // the coarsest mesh that still looks smooth from here
    int lodFor(const Sculpt& s, vec3 at, float scale) { if (!meaty) return 3; float k = scale * 500 / tmax(0.2f, len(at - lastCam.pos)); return s.cell[3] * k < 4.0f ? 3 : s.cell[2] * k < 4.2f ? 2 : s.cell[1] * k < 4.2f ? 1 : 0; }
    // could a ball of radius r at c be on the screen? (generous: good for very wide windows)
    bool onScreen(vec3 c, float r) { vec3 d = c - lastCam.pos; float z = dot(d, lastCam.f); return z > -r && fabsf(dot(d, lastCam.r)) < tmax(z, 0.0f) * 1.9f + r * 2.2f && fabsf(dot(d, lastCam.u)) < tmax(z, 0.0f) * 1.2f + r * 1.6f; }
    static BoneM frameM(vec3 o, vec3 x, vec3 y, vec3 z) { BoneM m = { x, y, z, o }; return m; }

    // an arm: shoulder, elbow, wrist, thickness. curl 0..1 closes the fingers towards u, the palm's side; f: where the hand points
    void bodyArm(vec3 sh, vec3 el, vec3 hn, float th, int type, int L, float curl) { vec3 f = norm(hn - el), t = fabsf(f.y) < 0.9f ? V(0, 1, 0) : V(1, 0, 0); arm(sh, el, hn, th, type, L, curl, f, cross(norm(cross(f, t)), f)); }
    void arm(vec3 sh, vec3 el, vec3 hn, float th, int type, int L, float curl, vec3 f, vec3 u) {
        if (!onScreen(el, tmax(len(sh - el), len(hn - el) + th * 8) + th)) return; const Sculpt& s = g_sc[SC_ARM]; f = norm(f); u = norm(u - f * dot(u, f)); vec3 x = cross(f, u); BoneM m[13]; m[0] = s.pose(0, sh, el, u, th); m[1] = s.pose(1, el, hn, u, th); m[2] = s.pose(2, hn, hn + f * (2.6f * th), u, th);
        for (int i = 0; i < 4; i++) { float dy = 0.30f * (1 - fabsf(i - 1.4f) * 0.8f), c1 = curl * (1.0f + 0.08f * i), c2 = c1 + 0.15f + curl * 1.25f; vec3 out = x * ((i - 1.5f) * 0.10f * (1.3f - curl)), a = hn + (x * ((i - 1.5f) * 0.60f) + f * (2.4f + dy)) * th, b = a + norm(f * cosf(c1) + u * sinf(c1) + out) * (2.1f * th), c = b + norm(f * cosf(c2) + u * sinf(c2) + out * 0.6f) * (1.8f * th);
            m[3 + i * 2] = s.pose(3 + i * 2, a, b, u * cosf(c1) - f * sinf(c1), th); m[4 + i * 2] = s.pose(4 + i * 2, b, c, u * cosf(c2) - f * sinf(c2), th); }
        vec3 a = hn + (x * 0.85f + f * 1.0f + u * 0.1f) * th, b = a + norm(x * (0.95f - 0.5f * curl) + f * 1.35f + u * (0.15f + curl * 0.9f)) * (1.67f * th), c = b + norm(x * (0.45f - 0.8f * curl) + f * 1.35f + u * (0.1f + curl * 1.5f)) * (1.45f * th); m[11] = s.pose(11, a, b, u, th); m[12] = s.pose(12, b, c, u, th);
        emit(dyn, s, lodFor(s, hn, th), m, type, L);
    }
    // a leg: ft is the ankle, 0.85 of the thickness above the floor
    void leg(vec3 hip, vec3 kn, vec3 ft, float th, int type, int L, vec3 fwd) {
        if (!onScreen(kn, tmax(len(hip - kn), len(ft - kn) + th * 4) + th)) return; const Sculpt& s = g_sc[SC_LEG]; BoneM m[3]; m[0] = s.pose(0, hip, kn, fwd, th); m[1] = s.pose(1, kn, ft, fwd, th); vec3 up = norm(kn - ft); up = norm(up - fwd * (dot(up, fwd) * 0.999f)); m[2] = s.pose(2, ft, ft + (fwd * 2.6f - up * 0.6f) * th, up, th); emit(dyn, s, lodFor(s, kn, th), m, type, L);
    }
    // a torso through four points: seat, waist, between the shoulders, top of the neck (0, 0.30, 0.66 and 0.92 up when s = 1)
    void torso(vec3 p0, vec3 p1, vec3 p2, vec3 p3, vec3 front, float s, int type, int L) { if (!onScreen(p1, len(p3 - p1) + s * 0.4f)) return; const Sculpt& q = g_sc[SC_TORSO]; BoneM m[3] = { q.pose(0, p0, p1, front, s), q.pose(1, p1, p2, front, s), q.pose(2, p2, p3, front, s) }; emit(dyn, q, lodFor(q, p1, s), m, type, L); }
    // an eyeball looking along g
    void eyeball(vec3 c, float r, vec3 g, int L) {
        g = norm(g); vec3 t = fabsf(g.y) < 0.9f ? V(0, 1, 0) : V(1, 0, 0), x = norm(cross(t, g)), y = cross(g, x); int N = (int)clampf(5 + r * 500 / tmax(0.2f, len(c - lastCam.pos)) * 0.35f, 6, 22), M = N * 2 / 3 + 1; u32 dd = packD(EYE, 3, L, 0, 200); static std::vector<VV> gr; gr.resize((N + 1) * (M + 1));
        for (int j = 0; j <= M; j++) for (int i = 0; i <= N; i++) { float a = i * 2 * PI / N, e = PI * j / M; vec3 q = V(cosf(a) * sinf(e), sinf(a) * sinf(e), cosf(e)), n = x * q.x + y * q.y + g * q.z, p = c + n * (r * (1 + 0.06f * smooth(0.80f, 0.97f, q.z))); VV v = { p.x, p.y, p.z, dd, packN(n), packDir(q) }; gr[j * (N + 1) + i] = v; }
        for (int j = 0; j < M; j++) for (int i = 0; i < N; i++) { const VV *a = &gr[j * (N + 1) + i], *b = a + N + 1; VV v[6] = { a[0], b[0], b[1], a[0], b[1], a[1] }; dyn.insert(dyn.end(), v, v + 6); }
    }
    vec3 toCam(vec3 p, vec3 front, float lim = 0.75f) { vec3 g = norm(lastCam.pos - p); return norm(front * lim + g); }   // looks at you as far as the socket allows
    // a head of radius R facing g. open 0..1: the jaw
    void headAt(vec3 c, float R, vec3 g, vec3 up, int type, int L, float open, float fine = 1) {
        if (!onScreen(c, R * 1.4f)) return; const Sculpt& s = g_sc[SC_HEAD]; g = norm(g); up = norm(up - g * dot(up, g)); vec3 x = cross(up, g); BoneM m[2]; m[0] = frameM(c, x * R, up * R, g * R); float a = open * 0.55f, ca = cosf(a), sa = sinf(a); vec3 h = V(0, -0.25f, -0.05f), ht = V(0, h.y - (h.y * ca - h.z * sa), h.z - (h.y * sa + h.z * ca));
        m[1].x = m[0].x; m[1].y = m[0].y * ca + m[0].z * sa; m[1].z = m[0].z * ca - m[0].y * sa; m[1].t = c + m[0].y * ht.y + m[0].z * ht.z; emit(dyn, s, lodFor(s, c, R * fine), m, type, L);
        for (int q = -1; q <= 1; q += 2) { vec3 e = c + (x * (q * 0.30f) + up * 0.10f + g * 0.575f) * R; eyeball(e, 0.185f * R, toCam(e, g), L); }
    }
    void head(vec3 c, float R, int L, int type = SKIN) { vec3 g = norm(lastCam.pos - c), up = V(0, 1, 0), x = norm(cross(up, g)); float id = floorf(R * 1000) * 1.7f, a = sinf(time * 0.4f + id) * 0.22f; headAt(c, R, g, up * cosf(a) + x * sinf(a), type, L, 0.45f + 0.55f * sinf(time * (1.1f + fmodf(id, 1.3f)) + id)); }

    // a soft rope through n points: guts, tongues, worms. bulge: how much it pinches in and out, per: pinches per point
    void tube(const vec3* p, const float* r, int n, int type, int L, float bulge = 0, float per = 1, int G = 0) {
        float rm = 0, ln = 0; for (int i = 0; i < n; i++) rm = tmax(rm, r[i]); for (int i = 1; i < n; i++) ln += len(p[i] - p[i - 1]); if (!onScreen(p[n / 2], ln * 0.7f + rm)) return; float px = rm * 500 / tmax(0.2f, len(p[n / 2] - lastCam.pos)); int N = !meaty || px < 5 ? 5 : px < 14 ? 7 : px < 50 ? 10 : 16, sub = !meaty || px < 5 ? 2 : px < 14 ? 3 : 6, M = (n - 1) * sub + 2; float kf = tmin(6.0f, 7.0f / tmax(ln * 0.5f, 0.01f)); if (rm * kf < 0.25f) kf = tmin(0.25f / rm, 7.0f / tmax(ln * 0.5f, 0.01f));
        static std::vector<VV> gr; gr.resize((N + 1) * (M + 1)); u32 dd = packD(type, 3, L, 0, 0, G); vec3 px_ = V(0, 0, 0), last = p[0]; float run = 0, lr = 0;
        auto pt = [&](float s) { int i = tmin(n - 2, tmax(0, (int)s)); float t = s - i; vec3 a = p[tmax(0, i - 1)], b = p[i], c = p[i + 1], d = p[tmin(n - 1, i + 2)]; return (b * 2 + (c - a) * t + (a * 2 - b * 5 + c * 4 - d) * (t * t) + (b * 3 - a - c * 3 + d) * (t * t * t)) * 0.5f; };
        for (int j = 0; j <= M; j++) { float s = j == 0 ? 0 : j == M ? n - 1.0f : j == 1 ? 0.35f / sub : j == M - 1 ? n - 1 - 0.35f / sub : (j - 1.0f) / sub; vec3 q = pt(s), d = norm(pt(tmin(n - 1.0f, s + 0.05f)) - pt(tmax(0.0f, s - 0.05f))); if (j == 0) px_ = norm(cross(d, fabsf(d.y) < 0.9f ? V(0, 1, 0) : V(1, 0, 0))); px_ = norm(px_ - d * dot(px_, d)); vec3 y = cross(d, px_); run += len(q - last); last = q;
            int i = tmin(n - 2, (int)s); float R = lerpf(r[i], r[i + 1], s - i) * (1 + bulge * sinf(s * per * 2 * PI)); if (j == 0 || j == M) R *= 0.05f; else if (j == 1 || j == M - 1) R *= 0.72f; float sl = j == 0 ? -1.5f : j == M ? 1.5f : (lr - R) / tmax(1e-4f, (float)(ln / M)); lr = R; sl = clampf(sl, -1.5f, 1.5f);
            for (int k = 0; k <= N; k++) { float a = k * 2 * PI / N, w1 = 1 + 0.10f * sinf(a * 2 + s * 1.7f); vec3 o = px_ * cosf(a) + y * sinf(a), v = q + o * (R * w1); VV e = { v.x, v.y, v.z, dd, packN(norm(o + d * sl)) | (u32)(clampf(-bulge * sinf(s * per * 2 * PI) * 2.2f, 0, 0.7f) * 127) << 24, packLoc(V(cosf(a) * rm * kf, (run - ln * 0.5f) * kf, sinf(a) * rm * kf), 1) }; gr[j * (N + 1) + k] = e; } }
        for (int j = 0; j < M; j++) for (int i = 0; i < N; i++) { const VV *a = &gr[j * (N + 1) + i], *b = a + N + 1; VV v[6] = { a[0], b[0], b[1], a[0], b[1], a[1] }; dyn.insert(dyn.end(), v, v + 6); }
    }

    // a tooth, claw or spike: curved, and stained at the root
    void cone(vec3 base, vec3 tip, float r, int type, int L) {
        vec3 ax = tip - base, d = norm(ax), t = fabsf(d.y) < 0.9f ? V(0, 1, 0) : V(1, 0, 0), x = norm(cross(d, t)), y = cross(x, d); float px = r * 500 / tmax(0.2f, len(base - lastCam.pos)), l = len(ax); int N = px < 2.5f ? 5 : 8, M = px < 2.5f ? 2 : 4; u32 dd = packD(type, 3, L, 0, 77); static const float RK[2][5] = { { 1, 0.62f, 0.02f }, { 1, 0.93f, 0.74f, 0.44f, 0.02f } }; VV g[5][9];
        for (int j = 0; j <= M; j++) { float s = (float)j / M, R = r * RK[M == 4][j]; vec3 c = base + ax * s + y * (sinf(s * PI) * l * 0.07f); for (int i = 0; i <= N; i++) { float a = i * 2 * PI / N; vec3 n = x * cosf(a) + y * sinf(a), p = c + n * R; VV v = { p.x, p.y, p.z, dd, packN(norm(n + d * (r / tmax(l, 1e-4f) + s * s * 0.5f))), packLoc(V(n.x * 0.5f, s, n.z * 0.5f), 1) }; g[j][i] = v; } }
        for (int j = 0; j < M; j++) for (int i = 0; i < N; i++) { VV v[6] = { g[j][i], g[j + 1][i], g[j + 1][i + 1], g[j][i], g[j + 1][i + 1], g[j][i + 1] }; dyn.insert(dyn.end(), v, v + 6); }
    }
    // a gum with a curved row of teeth. up: +1 teeth point up, -1 down. hw: half width, ln: tooth length
    void jaw(vec3 p, float yw, float y, float z, float hw, float ln, int n, int up, int L, float k = 1) {
        for (int i = 0; i < 5; i++) { float x = -1 + i * 0.5f; box(dyn, locY(p, yw, x * hw * k, y * k, (z - x * x * hw * 0.35f) * k), V(hw * 0.36f, ln * 0.42f, hw * 0.24f) * k, yw - x * 0.5f, T_RAW, L); }
        for (int i = 0; i < n; i++) { float x = -1 + 2.0f * (i + 0.5f) / n, l = ln * (0.7f + 0.5f * hashf(i, up, n, 77)), zz = z - x * x * hw * 0.35f + hw * 0.10f, lean = (hashf(i, n, up, 78) - 0.5f) * hw * 0.2f;
            cone(locY(p, yw, x * hw * k, (y + up * ln * 0.2f) * k, zz * k), locY(p, yw, (x * hw + lean) * k, (y + up * (ln * 0.2f + l)) * k, (zz + hw * 0.08f) * k), hw / n * 0.95f * k, TEETH, L); }
    }
    int wobNext = 0;  // 1: the next boxes breathe with the terrain (so splats stay glued to it)
    static int shade(int t) { return t == I_CLUB ? BONE : (t == I_SPEAR || t == I_JAW) ? TEETH : t; }
    static int organOf(int t) { return t == HEART ? SC_HEART : t == LIVER ? SC_LIVER : t == BRAIN ? SC_BRAIN : t == STOMACH ? SC_STOMACH : t == TEETH ? SC_MOLAR : -1; }
    void part(std::vector<VV>& out, int id, vec3 c, vec3 ax, vec3 ay, vec3 az, int own, int L, int G = 0) { const Sculpt& s = g_sc[id]; BoneM m = frameM(c, ax, ay, az); emit(out, s, lodFor(s, c, len(ay)), &m, own, L, G, true); }
    void obb(std::vector<VV>& out, vec3 c, vec3 ax, vec3 ay, vec3 az, int type, int L, int extra = 0, int G = 0) {
        vec3 a[3] = { ax, ay, az }; type = shade(type);
        if (meaty) {
            float la = len(ax), lb = len(ay), lc = len(az), mx = tmax(la, tmax(lb, lc)), mn = tmin(la, tmin(lb, lc)); int org = organOf(type); if (org >= 0 && mx < mn * 2.3f) { part(out, org, c, ax * 1.12f, ay * 1.12f, az * 1.12f, type, L, G); return; }
            // a lump: a box half melted into a ball, no two the same
            struct P { vec3 p, n; }; static std::vector<P> TT[2][4]; const int var = (int)(hash3((int)(la * 4096), (int)(lb * 4096), (int)(lc * 4096), 5) & 3); std::vector<P>& T = TT[detail][var];   // detail 1: for things big enough to see the facets
            if (T.empty()) { const int N = detail ? 9 : 4; static const int ix[6][2] = { {0,0},{1,0},{1,1},{0,0},{1,1},{0,1} }; auto bump = [&](vec3 s) { return 1 + 0.15f * noise3(s.x * 1.9f + var * 7, s.y * 1.9f, s.z * 1.9f, 77) + (detail ? 0.05f * noise3(s.x * 5, s.y * 5 + var * 3, s.z * 5, 78) : 0); };
                for (int f = 0; f < 6; f++) for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) for (int k = 0; k < 6; k++) {
                    vec3 q; float* qp = &q.x; int m = f / 2; qp[m] = (f & 1) ? -1.0f : 1.0f; qp[(m + 1) % 3] = -1 + 2.0f * (i + ix[k][0]) / N; qp[(m + 2) % 3] = -1 + 2.0f * (j + ix[k][1]) / N;
                    vec3 s = norm(q); float b = bump(s), e = 0.03f; vec3 gr = V(bump(norm(s + V(e, 0, 0))) - b, bump(norm(s + V(0, e, 0))) - b, bump(norm(s + V(0, 0, e))) - b) * (1 / e); P p = { (q * 0.34f + s * 0.74f) * b, norm(s - (gr - s * dot(gr, s)) * 1.1f) }; T.push_back(p); } }
            const bool ball = type == EYE || type == T_PUPIL || type == T_VOMIT || type == BLOOD || type == EGG || type == BOIL || type == PUS; const bool own = !ball && type != FACE; float kf = tmin(6.0f, 7.2f / (mx * 1.3f)); if (mx * kf < 0.3f) kf = 0.3f / mx;
            vec3 na = ax * (1 / tmax(la * la, 1e-9f)), nb = ay * (1 / tmax(lb * lb, 1e-9f)), nc = az * (1 / tmax(lc * lc, 1e-9f)); u32 dd = packD(type, 3, L, wobNext, extra, G);
            for (const P& p : T) { vec3 s = ball ? norm(p.p) : p.n, e = ball ? s * 1.05f : p.p, q = c + ax * e.x + ay * e.y + az * e.z; VV o = { q.x, q.y, q.z, dd, packN(norm(na * s.x + nb * s.y + nc * s.z)), own ? packLoc(V(e.x * la, e.y * lb, e.z * lc) * kf, 1) : 0 }; out.push_back(o); }
            return;
        }
        for (int f = 0; f < 6; f++) {
            int k = f / 2; float s = (f & 1) ? -1.0f : 1.0f; vec3 n = a[k] * s, u = a[(k + 1) % 3], v = a[(k + 2) % 3]; vec3 fc = c + n;
            vec3 p[4] = { fc - u - v, fc + u - v, fc + u + v, fc - u + v }; u32 nn = packN(norm(n)), dd = packD(type, 3, L, wobNext, extra, G);
            int ix[6] = { 0, 1, 2, 0, 2, 3 }; for (int i = 0; i < 6; i++) { VV q = { p[ix[i]].x, p[ix[i]].y, p[ix[i]].z, dd, nn }; out.push_back(q); }
        }
    }
    void box(std::vector<VV>& out, vec3 c, vec3 h, float yw, int type, int L, int extra = 0) {
        vec3 r = V(cosf(yw), 0, sinf(yw)), f = V(sinf(yw), 0, -cosf(yw)); obb(out, c, r * h.x, V(0, h.y, 0), f * -h.z, type, L, extra);
    }
    // a length of something: bones have knuckles, muscles have bellies, the rest is just thick in the middle
    void seg(std::vector<VV>& out, vec3 a, vec3 b, float th, int type, int L) {
        vec3 ay = (b - a) * 0.5f; vec3 dn = norm(ay); vec3 t = fabsf(dn.y) < 0.9f ? V(0, 1, 0) : V(1, 0, 0); vec3 ax = norm(cross(dn, t)) * th, az = norm(cross(ax, dn)) * th; if (!meaty) { obb(out, (a + b) * 0.5f, ax, ay, az, type, L); return; }
        const int kind = type == BONE ? 1 : type == T_RAW || type == MUSCLE || type == T_HIDE || type == FLESH || type == SKIN ? 2 : 0; const vec3 c = (a + b) * 0.5f; const float px = th * 500 / tmax(0.2f, len(c - lastCam.pos)), hl = len(ay); const int lo = px < 4; if (type == SKIN) type = T_DEAD;
        struct P { vec3 p, n; }; static std::vector<P> TT[3][2]; std::vector<P>& T = TT[kind][lo]; if (T.empty()) { const int N = lo ? 6 : 12, M = lo ? 6 : 14;
            auto at = [&](float s, float an) { float y = s, r; float cap = sqrtf(tmax(0.0f, 1 - powf(fabsf(s) / 1.08f, 9.0f))); if (kind == 1) { float k = expf(-powf((fabsf(s) - 0.90f) / 0.15f, 2.0f)); r = (0.60f + 0.10f * s * s + 0.62f * k * (1 + 0.24f * cosf(2 * an + (s > 0 ? 0.6f : 2.0f)))) ; } else if (kind == 2) r = 0.70f + 0.42f * powf(tmax(0.0f, 1 - (s + 0.15f) * (s + 0.15f) / 1.4f), 1.2f) * (1 + 0.14f * cosf(3 * an + s * 1.2f)); else r = 0.92f + 0.10f * (1 - s * s); r *= cap; return V(cosf(an) * r, y * 1.06f, sinf(an) * r); };
            auto smp = [&](int i, int j) { float an = i * 2 * PI / N, s = -1.08f + 2.16f * j / M; s = s * (1.5f - 0.5f * s * s / 1.1664f); s = clampf(s, -1.08f, 1.08f); vec3 p = at(s, an), du = at(s, an + 0.05f) - at(s, an - 0.05f), dv = at(tmin(1.08f, s + 0.02f), an) - at(tmax(-1.08f, s - 0.02f), an), n = cross(dv, du); if (dot(n, n) < 1e-9f) n = V(0, s, 0); P q = { p, norm(n) }; return q; };
            for (int j = 0; j < M; j++) for (int i = 0; i < N; i++) { P p[6] = { smp(i, j), smp(i, j + 1), smp(i + 1, j + 1), smp(i, j), smp(i + 1, j + 1), smp(i + 1, j) }; T.insert(T.end(), p, p + 6); } }
        float kf = tmin(6.0f, 7.0f / tmax(hl, th)); if (th * kf < 0.22f) kf = tmin(0.22f / th, 7.0f / tmax(hl, th)); vec3 na = ax * (1 / (th * th)), nb = ay * (1 / tmax(hl * hl, 1e-9f)); u32 dd = packD(type, 3, L, 0, 0); const float ih = (float)(hash3((int)(hl * 2048), (int)(th * 8192), kind, 9) & 7) * 0.06f;
        for (const P& p : T) { vec3 q = c + ax * p.p.x + ay * p.p.y + az * p.p.z; VV o = { q.x, q.y, q.z, dd, packN(norm(na * p.n.x + nb * p.n.y + az * (p.n.z / (th * th)))), packLoc(V(p.p.x * th * kf + ih, p.p.y * hl * kf, p.p.z * th * kf), 1) }; out.push_back(o); }
    }
    // the ones you grow: body, upper jaw, lower jaw. sq: squash and stretch
    void beast(int id, vec3 p, float yw, float k, float up, float lo, vec3 sq, int L, int G = 0) { const Sculpt& s = g_sc[id]; vec3 r = V(cosf(yw), 0, sinf(yw)), f = V(sinf(yw), 0, -cosf(yw)); BoneM m[3]; for (auto& q : m) q = frameM(p, r * (k * sq.x), V(0, k * sq.y, 0), f * (k * sq.z)); m[1].t.y += up * k; m[2].t.y -= lo * k; emit(dyn, s, lodFor(s, p, k), m, T_DEAD, L, G); }
    vec3 fwdOf(float yw) { return V(sinf(yw), 0, -cosf(yw)); }

    // --shots only: the models by themselves, up close
    int gallery = -1;
    void drawGallery(const Cam& c) {
        auto at = [&](float x, float y, float z) { return c.pos + c.r * x + c.u * y + c.f * z; }; const int L = 31; meaty = true; vec3 me = -c.f, U = c.u, X = c.r; float yw = atan2f(me.x, -me.z);
        if (gallery == 0) { headAt(at(-1.05f, 0.15f, 1.75f), 0.36f, me + X * 0.35f, U, SKIN, L, 0.25f); headAt(at(-0.20f, 0.15f, 1.75f), 0.36f, me - X * 0.7f, U, T_RAW, L, 0.9f); vec3 h = at(0.60f, -0.55f, 1.9f); torso(h, h + U * 0.30f, h + U * 0.66f, h + U * 0.92f, me - X * 0.45f, 1, T_RAW, L); arm(at(-1.5f, -0.62f, 1.6f), at(-0.95f, -0.52f, 1.5f), at(-0.42f, -0.58f, 1.5f), 0.075f, T_RAW, L, 0.35f, X, me * 0.4f + U); vec3 k = at(1.25f, 0.0f, 1.8f); leg(at(1.15f, 0.55f, 1.8f), k, at(1.22f, -0.5f, 1.85f), 0.088f, T_RAW, L, norm(me - X * 0.9f)); }
        if (gallery == 1) { const int o[] = { HEART, LIVER, BRAIN, STOMACH, TEETH, FLESH }; for (int i = 0; i < 6; i++) { float s = 0.27f; vec3 p = at((i % 3 - 1) * 0.85f, i < 3 ? 0.36f : -0.36f, 1.7f), z = norm(me + U * 0.35f + X * 0.3f), y = norm(U - z * dot(U, z)), x = cross(y, z); part(dyn, i == 5 ? SC_CHUNK : organOf(o[i]), p, x * s, y * s, z * s, o[i], L); } eyeball(at(-0.43f, 0, 1.6f), 0.10f, me + X * 0.3f, L); vec3 g[9]; float r[9]; for (int i = 0; i < 9; i++) { g[i] = at(0.15f + i * 0.09f, 0.05f * sinf(i * 1.6f), 1.6f); r[i] = 0.045f; } tube(g, r, 9, INTESTINE, L, 0.22f, 1.5f); }
        if (gallery == 2 || gallery == 3) { const int a[] = { M_MAW, M_TICK, M_GRUB, M_DRAGGER, M_LEECH, M_MEATLING }; for (int i = 0; i < 6; i++) { Mob m = {}; m.type = a[i]; m.hp = 50; m.anim = 1.3f; m.onGround = true; m.yaw = yw + (i % 2 ? 0.55f : -0.5f); m.p = gallery == 2 ? at((i % 3 - 1) * 1.75f, i < 3 ? 0.25f : -1.15f, i == 0 ? 3.3f : i < 3 ? 2.2f : 2.4f) : m.p; if (gallery == 2) { if (i == 0) m.p = at(-1.75f, -0.35f, 3.3f); if (i == 1) m.p = at(0.1f, 0.35f, 1.9f); if (i == 2) m.p = at(1.35f, 0.30f, 1.9f); drawMob(m); meaty = true; } }
            if (gallery == 3) for (int i = 0; i < C_COUNT; i++) { Creature q = {}; q.type = i; q.id = i + 1; q.hp = 999; q.yaw = yw + (i % 3 - 1) * 0.5f + 0.35f; q.p = at((i % 3 - 1) * 1.7f, i < 3 ? 0.10f : -1.45f, i < 3 ? 2.9f : 2.9f); drawCreature(q); } }
    }
