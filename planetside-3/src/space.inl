// space.inl - part of struct Audio: everything out in the world. It goes through ears measured on a real head (microhrtf), so it has a place, above and
// behind you too, and keeps that place while you turn. Walls and hills stand in its way, and what comes closer sounds higher.
    struct Ears { // where you are and which way you look, new for every picture
        vec3 p, r, u, f, v;
    } ears = { { 0, 0, 0 }, { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, -1 }, { 0, 0, 0 } };
    float earGain = 1;
    u32 voiceNo = 0, turn = 0;
    float away(const Voice& v) const { return len(v.p + v.v * v.age - ears.p); }
    static float fall(float d) { return 13 / (13 + d); } // a battle over the next ridge is a rumble
    static const nhListener& ahead() {
        static const nhListener L = { { 0, 0, 0 }, { 0, 0, -1 }, { 0, 1, 0 } };
        return L;
    }
    bool place(Voice& v, float* out) { // the next hundredth of a second of one sound. False: it is over
        const std::vector<float>& s = *v.s;
        const vec3 rel = v.p + v.v * v.age - ears.p;
        const float d = len(rel), toward = d > .5f ? -dot(v.v - ears.v, rel) / d : 0; // it comes closer: higher. It leaves: lower
        const double rate = v.rate * clampf(343 / (343 - clampf(toward, -150, 100)), .7f, 1.4f);
        const float dull = clampf(1 / (1 + d * .016f), .06f, 1) * (1 - .78f * v.wall);
        float x[N];
        bool any = false, done = false;
        for (int i = 0; i < N; i++) {
            x[i] = 0;
            if (done) continue;
            if (v.pos < 0) {
                v.pos += v.rate;
                continue;
            }
            const size_t p = (size_t)v.pos;
            if (p + 1 >= s.size() || v.vol <= .001f) {
                done = true;
                continue;
            }
            const float fr = (float)(v.pos - p);
            v.zl += ((s[p] + (s[p + 1] - s[p]) * fr) * v.vol - v.zl) * dull;
            x[i] = v.zl, any = true;
            v.vol -= v.vol * v.fade, v.pos += rate;
        }
        if (!any) return !done;
        v.age += N / (float)RATE, v.wall += (v.wallTo - v.wall) * .15f;
        const float near_ = .3f * tmax(0.0f, 1 - d); // inside your own head there is no direction: a little in front then
        const nhVec3 at_ = { dot(rel, ears.r), dot(rel, ears.u), -dot(rel, ears.f) - near_ };
        nh_binauralize_mix(ahead(), &v.head, at_, v.gain * fall(d) * (1 - .45f * v.wall) * earGain, x, N, out);
        return !done;
    }
    void tune() { // the measured ears have a loudness of their own: straight ahead has to come out as loud as it went in
        static nhSource s;
        memset(&s, 0, sizeof s);
        Dice d = { 4711 };
        double in = 0, out = 0;
        float x[N], y[N * 2];
        for (int k = 0; k < 20; k++) {
            memset(y, 0, sizeof y);
            for (float& q : x) q = d.n(), in += q * q;
            nh_binauralize_mix(ahead(), &s, { 0, 0, -1 }, 1, x, N, y);
            for (float q : y) out += q * q * .5;
        }
        earGain = (float)sqrt(in / tmax(out, 1e-9));
        LOG("audio: ears on %s at %u Hz, gain %.2f", nh_instruction_set(), nh_sample_rate(), earGain);
    }
    // is something between the ear and a sound? 0 open, .5 it still comes over the top, 1 no way around
    static float behind(const World& w, vec3 ear, vec3 p) {
        const float d = len(p - ear);
        if (d < 2) return 0;
        const vec3 a = p + (ear - p) * (tmin(.6f, d * .2f) / d) + V(0, .5f, 0), up = V(0, 5, 0);
        if (w.clear(ear, a)) return 0;
        return w.clear(ear, ear + up) && w.clear(a, a + up) && w.clear(ear + up, a + up) ? .5f : 1;
    }
    void listen(vec3 p, vec3 r_, vec3 u, vec3 f, float dt, const World& w) { // once for every picture
        if (!ok) return;
        struct Look {
            u32 no;
            vec3 p;
            float wall;
        } look[6];
        int n = 0;
        EnterCriticalSection(&cs);
        const vec3 go = (p - ears.p) * (1 / tmax(dt, .001f));
        ears.v = len(go) < 150 ? mix(ears.v, go, .3f) : V(0, 0, 0); // faster than that is a new place, not a way
        ears.p = p, ears.r = r_, ears.u = u, ears.f = f;
        const u32 all = (u32)voices.size();
        for (u32 k = 0; k < all && n < 6; k++) {
            const Voice& v = voices[(turn + k) % all];
            if (!v.own) look[n].no = v.no, look[n++].p = v.p + v.v * v.age;
        }
        turn += 6;
        LeaveCriticalSection(&cs);
        for (int i = 0; i < n; i++) look[i].wall = behind(w, p, look[i].p);
        EnterCriticalSection(&cs);
        for (Voice& v : voices)
            for (int i = 0; i < n; i++)
                if (!v.own && v.no == look[i].no) v.wallTo = look[i].wall;
        LeaveCriticalSection(&cs);
    }
    void at(int id, vec3 p, float gain, float rate, vec3 v, const World* w) {
        const float d = len(p - ears.p);
        if (id >= S_KIT0 && GUN[G_KIT0 + id - S_KIT0].trait & (TR_AIR | TR_HUSH)) { if (d > 60) return; } // nobody hears those from far away
        else if ((id < S_TUBE || id >= S_KIT0) && d > 95) gain *= id == S_CANNON ? 1.6f : 1.1f, id = S_FAR; // the crack is lost on the way, the thump arrives
        if ((id == S_BOOM || id == S_BIGBOOM) && d > 170) id = S_FARBOOM;
        const float g = gain * fall(d);
        if (!ok || g < .008f || d > 420) return;
        const float wall = w ? behind(*w, ears.p, p) : 0;
        EnterCriticalSection(&cs);
        int same = 0, fresh = 0, count = 0, weak = -1, weakSame = -1;
        float low = 1e9f, lowSame = 1e9f;
        for (int i = 0; i < (int)voices.size(); i++) {
            const Voice& q = voices[i];
            if (q.own || q.fade > 0) continue;
            const float l = q.gain * fall(away(q));
            count++;
            if (l < low) low = l, weak = i;
            if (q.id != id) continue;
            same++, fresh += q.pos < 700 && q.pos >= 0;
            if (l < lowSame) lowSame = l, weakSame = i;
        }
        bool room = fresh < 3 && voices.size() < ROOM + MINE_ROOM + 40;
        if (room && (same >= 8 || count >= ROOM)) { // full: a louder one takes the place of the quietest
            const int out = same >= 8 ? weakSame : weak;
            if (g > (same >= 8 ? lowSame : low) * 1.2f) voices[out].fade = .003f;
            else room = false;
        }
        if (room) {
            Voice q = {};
            q.s = &snd[id][take(id)], q.pos = -(double)d / 343 * RATE * rate, q.rate = rate, q.vol = 1, q.id = id, q.no = ++voiceNo;
            q.p = p, q.v = v, q.gain = gain, q.wall = q.wallTo = wall;
            voices.push_back(q);
        }
        LeaveCriticalSection(&cs);
    }
